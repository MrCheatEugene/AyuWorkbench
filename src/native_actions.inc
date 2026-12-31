J historyAction(const S &id,const J &a,const S &s){
    const auto &rows=a.at("rows");
    if(id=="streak"){
        std::map<int,int> days;
        for(auto &m:rows)days[dayNumber(m.at("date"))]|=m.at("out").get<bool>()?1:2;
        int previous=0,run=0,best=0;
        for(auto [d,mask]:days)if(mask==3){
            run=d==previous+1?run+1:1;
            best=std::max(best,run);previous=d;
        }
        if(previous<dayNumber(std::time(nullptr))-1)run=0;
        return card("Дни взаимного общения\nСейчас — "+std::to_string(run)+"   ·   Рекорд — "+std::to_string(best)+"\nПо загруженной истории",true);
    }
    std::set<long long> mine;
    if(id=="inbox")for(auto &row:rows)if(row.at("out").get<bool>())mine.emplace(row.at("id").get<long long>());
    auto tokens=split(lower(s));
    if(id=="search"){need(!tokens.empty());if(get(a,"mode")=="message"&&tokens.size()>3)tokens.resize(3);}
    S summary;J targets=J::array();
    for(auto &m:rows){
        if(id=="inbox"){
            if(m.at("out").get<bool>()||(!m.at("mention").get<bool>()&&!mine.contains(m.at("reply").get<long long>())))continue;
        }else{
            if(!m.at("allowed").get<bool>())continue;
            S content=lower(get(m,"text")+" "+get(m,"filename"));
            auto test=[&](const S &v){
                if(v.starts_with("from:"))return lower(get(m,"username")+" "+get(m,"author")).find(v.substr(v.starts_with("from:@")?6:5))!=S::npos;
                if(v.starts_with("type:"))return v.substr(5)==get(m,"type");
                if(v.starts_with("before:"))return date(m.at("date"),"%Y-%m-%d")<v.substr(7);
                if(v.starts_with("after:"))return date(m.at("date"),"%Y-%m-%d")>=v.substr(6);
                if(v.starts_with('-'))return content.find(v.substr(1))==S::npos;
                return content.find(v)!=S::npos;
            };
            if(!std::all_of(tokens.begin(),tokens.end(),test))continue;
        }
        auto line=join(split(get(m,"author")+" "+(get(m,"text").empty()?get(m,"filename"):get(m,"text")))," ");
        summary+="\n"+date(m.at("date"),"%d.%m")+"   "+utf(wide(line).substr(0,130));
        targets.push_back(m.at("id"));if(targets.size()>=80)break;
    }
    auto r=card(targets.empty()?"В загруженных сообщениях совпадений нет":"Двойной щелчок для перехода"+summary,true);
    r["targets"]=targets;return r;
}

J action(const S &id,const J &a){
    const auto s=trim(get(a,"body")),cmd=get(a,"command"),mode=get(a,"mode");
    need(s.size()<=48000);
    if((id=="phrase"||id=="typing"||id=="playful")&&mode=="command"&&(s=="on"||s=="off"))
        return {{"automatic",s=="on"},{"clear",true},{"card",s=="on"?"Автостиль включён до смены чата":"Автостиль выключен"}};
    if(a.contains("response")&&a["response"].empty())return card("Сервис недоступен. Черновик сохранён.");
    if(id=="calculator"){
        auto expr=wide(s);
        while(expr.ends_with(L'='))expr.pop_back();
        std::replace(expr.begin(),expr.end(),L',',L'.');
        expr=std::regex_replace(expr,std::wregex(L"\\^"),L"**");
        return draft(num(Expression(expr).evaluate()));
    }
    if(id=="currency"||id=="trade")return money(id,a,s);
    if(id=="mentions"||id=="phrase")return phraseOrGroup(id,a,s);
    if(id=="cyrillic"||id=="typing"||id=="playful")return styling(id,a,s);
    if(id=="notes"){
        Local local(a,"notes",J::array());
        auto &items=local.data;
        if(mode!="message"&&(s.empty()||s=="list")){
            std::vector<S> lines;
            for(size_t i=0;i<items.size();i++)lines.push_back(std::to_string(i+1)+". "+items[i].get<S>());
            return card(lines.empty()?"Заметок пока нет":join(lines,"\n\n"),true);
        }
        if(mode=="command"&&s.starts_with("del ")){
            need(std::regex_match(s.substr(4),std::regex("[0-9]+")));
            auto i=std::stoul(s.substr(4));need(i&&i<=items.size());items.erase(i-1);
        } else {
            need(!s.empty() && wide(s).size()<=2000 && items.size()<500);
            items.push_back(s);
        }
        local.save();return card("Заметок: "+std::to_string(items.size()),true);
    }
    if(id=="link_guard"){
        std::vector<S> details;
        auto result=transformMatches(s,std::regex(R"(https?://[^\s<>]+)",std::regex::icase),[&](const auto &match){
            auto url=match.str();
            auto pos=url.find("://")+3, end=url.find_first_of("/?#",pos);
            auto host=lower(url.substr(pos,end-pos));need(!host.empty());
            auto risk=lower(url).starts_with("http:")||host.find('@')!=S::npos||host.find("xn--")!=S::npos
                ||std::any_of(host.begin(),host.end(),[](unsigned char c){return c>=128;})
                ||std::regex_search(lower(url),std::regex(R"(\.(exe|bat|scr|cmd|msi|apk)($|[?#]))"));
            auto hash=url.find('#'),question=url.find('?');
            if(question<hash){
                std::vector<S> keep;
                for(auto &kv:split(url.substr(question+1,hash-question-1),'&')){
                    auto key=lower(kv.substr(0,kv.find('=')));
                    if(!key.starts_with("utm_")&&key!="fbclid"&&key!="gclid"&&key!="yclid"&&key!="mc_eid"&&key!="mc_cid")keep.push_back(kv);
                }
                url=url.substr(0,question)+(keep.empty()?"":"?"+join(keep,"&"))+(hash==S::npos?"":url.substr(hash));
            }
            details.push_back((risk?"⚠ ":"")+host+"\n"+url);return url;
        });
        need(!details.empty());
        return mode=="message"?card(join(details,"\n\n")):draft(result);
    }
    if(id=="telegram_links"){
        auto key=std::regex_replace(s,std::regex(R"(^(?:https?://)?t\.me/|^@)",std::regex::icase),"");
        S link;
        if(std::regex_match(key,std::regex(R"(\+\d{7,15})")))link="tg://resolve?phone="+key.substr(1);
        else if(std::regex_match(key,std::regex(R"(\d{1,18})")))link="tg://user?id="+key;
        else{need(std::regex_match(key,std::regex(R"([a-zA-Z0-9_]{3,32}(?:/\d+)?)")));link="https://t.me/"+key;}
        return {{"link",link},{"clear",true}};
    }
    if(id=="message_info"||id=="reactions"){
        auto &m=a.at("message");
        long long total=0;for(auto &row:m.at("reactions"))total+=row.at(1).get<int>();
        if(id=="message_info"){
            return card(get(m,"author")+"  @"+get(m,"username")+"  ·  ID "+encode(m.at("uid"))+"\n"+
                get(m,"chat_name")+"  ·  "+encode(m.at("chat"))+"\n№ "+encode(m.at("id"))+"  ·  "+date(m.at("date"),"%d.%m.%Y %H:%M")+
                "\nПросмотры "+std::to_string(std::max(0,m.at("views").get<int>()))+"  ·  Реакции "+std::to_string(total),true);
        }
        S result="Всего реакций — "+std::to_string(total);
        for(auto &row:m.at("reactions")){
            auto n=row[1].get<int>();auto label=row[0].get<S>();
            result+="\n"+(label.empty()?"★":label)+"  "+std::to_string(n)+"  ·  "+num(n*100./std::max(1LL,total),0,true)+"%";
        }
        return card(result,true);
    }
    if(id=="search"||id=="streak"||id=="inbox")return historyAction(id,a,s);
    if(id=="documents"){
        fs::path file=wide(get(a.at("message"),"path"));
        need(fs::is_regular_file(file)&&fs::file_size(file)<=1000000);
        std::ifstream in(file,std::ios::binary);
        S contents(96000,0);in.read(contents.data(),contents.size());contents.resize(in.gcount());
        need(contents.find('\0')==S::npos);
        if(contents.starts_with("\xEF\xBB\xBF"))contents.erase(0,3);
        if(file.extension()==L".json"&&contents.size()<96000)contents=J::parse(contents).dump(2);
        return card(utf(file.filename().wstring())+"\n\n"+utf(wide(contents).substr(0,45000)),true);
    }
    if(id=="quote"){
        auto token=cmd.empty()?S(".q"):lower(cmd);
        if(token==".qset"||token==".qstats")return {{"quote_tool",token.substr(2)},{"clear",true}};
        bool fake=token.starts_with(".fq");
        auto suffix=token.substr(fake?3:2);
        J opts={{"fake",fake},{"bg",suffix=="b"||suffix=="m"},{"avatar",suffix=="a"||suffix=="m"},{"command",token}};
        auto items=J::array();
        if(fake){
            auto sep=a.value("separator",S("|"));
            auto splitAt=sep.empty()?S::npos:s.rfind(sep);
            auto text=trim(s.substr(0,splitAt));
            auto who=splitAt==S::npos?S{}:trim(s.substr(splitAt+sep.size()));
            need(!text.empty()&&wide(text).size()<=8192);
            opts["who"]=who;
            items.push_back({{"text",text},{"author",who.empty()?a.value("self",S("Я")):who}});
        } else {
            opts["who"]=mode=="command"?s:S{};
            auto rows=a.value("selected_rows",J::array());
            if(rows.empty()){
                if(!a.contains("message"))return card("Ответьте на сообщение или выберите «Создать цитату» в его меню.");
                auto &m=a.at("message");
                if(token==".quote2"||token==".quote3"){
                    auto &history=a.at("rows");
                    size_t n=token.back()-'0',pos=0;
                    while(pos<history.size()&&history.at(pos).at("id")!=m.at("id"))++pos;
                    need(pos+n<=history.size());
                    for(size_t i=pos+n;i>pos;--i)rows.push_back(history.at(i-1));
                }else {
                    auto value=m;
                    if(a.contains("rows"))for(auto &row:a.at("rows"))if(row.at("id")==m.at("id")){value=row;break;}
                    rows.push_back(value);
                }
            }
            if(rows.size()>12)return card("Выберите до 12 сообщений для одной цитаты.");
            for(auto &row:rows){
                if(!row.at("allowed").get<bool>())return card("Автор ограничил копирование сообщения.");
                items.push_back({{"id",row.at("id")},{"text",get(row,"text")},{"author",get(row,"author")}});
            }
            if(items.size()==1&&!get(a,"fragment").empty()){
                items[0]["text"]=get(a,"fragment");
                opts["fragment"]=true;
            }
        }
        return {{"image","quote"},{"items",items},{"options",opts},{"clear",true}};
    }
    if(id=="gold"){
        auto &rows=a.at("rows");auto &m=a.at("message");
        size_t n=!cmd.empty()&&isdigit(cmd.back())?cmd.back()-'0':1;
        size_t pos=0;while(pos<rows.size()&&rows[pos].at("id")!=m.at("id"))++pos;
        need(n>=1&&n<=4&&pos+n<=rows.size());J items=J::array();
        for(size_t i=pos+n;i>pos;--i){
            auto &row=rows.at(i-1);
            need(row.at("allowed").get<bool>()&&!get(row,"text").empty());
            items.push_back({{"text",get(row,"text")},{"author",get(row,"author")},{"uid",row.value("uid",0LL)},{"date",row.value("date",0LL)}});
        }
        return {{"image",id},{"items",items},{"clear",true}};
    }
    if(id=="wiki"){
        need(!s.empty()&&wide(s).size()<=150);
        if(!a.contains("response"))return {{"host","ru.wikipedia.org"},{"path","/w/api.php?action=query&prop=extracts&exintro=1&explaintext=1&redirects=1&format=json&formatversion=2&titles="+urlquote(s)}};
        auto &page=a.at("response").at("query").at("pages").at(0);
        auto intro=trim(get(page,"extract")),title=get(page,"title");need(!intro.empty());
        std::replace(title.begin(),title.end(),' ','_');
        return draft(utf(wide(intro.substr(0,intro.find('\n'))).substr(0,1600))+"\nhttps://ru.wikipedia.org/wiki/"+urlquote(title));
    }
    if(id=="vignette")return {{"strength",s.empty()?90:std::stoi(s)},{"clear",true}};
    if(id=="halo"||id=="collapse")return {{"toggle",true},{"clear",true}};
    if(id=="wide")return {{"wide",true},{"clear",true}};
    if(id=="frame")return {{"image","frame"},{"caption",s},{"clear",true}};
    if(id=="palette"){
        auto text=upper(s);
        static const std::regex rx("#[A-F0-9]{6}(?![A-F0-9])");
        std::vector<S> colors;
        for(std::sregex_iterator it(text.begin(),text.end(),rx),end;it!=end;++it)
            if(std::find(colors.begin(),colors.end(),it->str())==colors.end())colors.push_back(it->str());
        need(!colors.empty()&&colors.size()<=10);
        return {{"image","palette"},{"colors",colors},{"clear",true}};
    }
    if(id=="redact"){
        auto v=std::regex_replace(s,std::regex(R"([\w.+-]+@[\w.-]+\.[\w]{2,})"),"[email]");
        v=std::regex_replace(v,std::regex(R"(@[\w]{3,})"),"[user]");
        return draft(std::regex_replace(v,std::regex(R"(\+?\d(?:[ ()-]?\d){6,14})"),"[phone]"));
    }
    if(id=="plain"){
        auto text=std::regex_replace(s,std::regex(R"(\[([^\]]+)\]\([^)]+\))"),"$1");
        return draft(std::regex_replace(text,std::regex(R"((^|\n)> ?|\*\*|__|~~|\x60|\|\|)"),"$1"));
    }
    if(id=="timestamp"){
        S result;
        if(cmd==".unix"||std::regex_match(s,std::regex(R"(\d{4}-\d\d-\d\d[T ].+)")))result=isoToUnix(s);
        else if(std::regex_match(s,std::regex(R"(\d{1,10})")))result=unixText(std::stoll(s));
        else result=transformMatches(s,std::regex(R"(\d+)"),[](const auto &m){
            return m.length()==13?unixText(std::stoll(m.str())/1000):m.length()==10?unixText(std::stoll(m.str())):m.str();
        });
        need(result!=s);return mode=="message"?card(result):draft(result);
    }
    if(id=="compare"){
        S old,now=s;
        if(mode=="message"){
            auto &ref=a.at("message").at("reply");
            for(auto &row:a.at("rows"))if(row.at("id")==ref){old=get(row,"text");break;}
        }else if(a.contains("message"))old=get(a.at("message"),"text");
        else{auto at=s.find("\n---\n");need(at!=S::npos);old=s.substr(0,at);now=s.substr(at+5);}
        need(!old.empty()&&!now.empty());
        if(old==now)return card("Тексты совпадают",true);
        auto l=split(old,'\n'),r=split(now,'\n');S diff;
        for(size_t i=0;i<std::max(l.size(),r.size());i++){
            if(i<l.size()&&i<r.size()&&l[i]==r[i])diff+="  "+l[i]+"\n";
            else{if(i<l.size())diff+="- "+l[i]+"\n";if(i<r.size())diff+="+ "+r[i]+"\n";}
        }
        if(!diff.empty())diff.pop_back();
        return card(diff,true);
    }
    throw std::invalid_argument("Unknown tool");
}
