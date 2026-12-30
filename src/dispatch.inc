void Chat::timerEvent(QTimerEvent *e) {
    if(e->timerId()!=networkTimer || !pending
        || pending->response.wait_for(std::chrono::seconds(0))!=std::future_status::ready)return;
    killTimer(networkTimer);
    networkTimer=0;
    auto done=std::move(*pending);
    pending.reset();
    reset();
    if(done.serial!=serial || !field || !enabled(done.id)
        || (root && !root->isVisible()) || done.original!=field->getLastText())return;
    try {
        auto response=done.response.get();
        if(response.is_null()){
            show("Сервис не ответил. Черновик сохранён.");
            return;
        }
        done.args["response"]=std::move(response);
        apply(done.id,call(*tool(done.id),done.args),done.args);
    } catch(...) {show("Не удалось получить ответ.");}
}
void Chat::apply(const S &id,const J &r,const J &args) {
    if(r.contains("host")){
        if(pending){show("Дождитесь предыдущего запроса.");return;}
        auto url=get(r,"path"),host=get(r,"host");
        if(!field)return;
        std::packaged_task<J()> request([host,url]{
            return fetch(host,url);
        });
        auto response=request.get_future();
        auto original=field->getLastText();
        networkTimer=startTimer(50);
        auto cleanup=qScopeGuard([&]{
            if(!pending){killTimer(networkTimer);networkTimer=0;}
        });
        std::thread(std::move(request)).detach();
        pending.emplace(Pending{std::move(response),serial,id,args,std::move(original)});
        show("Загрузка…  "+host);
        return;
    }
    if(id=="quote" && (r.contains("quote_tool") || r.contains("image"))){
        Quote::open(this,r,args);
        return;
    }
    if(card)card->hide();
    if(r.contains("automatic")){
        if(r.at("automatic").get<bool>())automatic.insert(id);
        else automatic.erase(id);
        lastStyled.clear();
    }
    if(r.contains("draft")){
        auto value=q(get(r,"draft"));
        if(!field || !field->isVisible()) {show(str(value));return;}
        replace(value,args.value("selected",false));
    } else if(r.value("clear",false) && get(args,"mode")=="command")replace({},false);
    if(r.contains("card")){
        show(get(r,"card"));
        if(r.contains("targets"))targets=r["targets"].get<std::vector<long long>>();
    }
    if(r.contains("jump"))jump(r["jump"].get<long long>());
    if(r.contains("toggle")){
        auto &flag=id=="collapse"?hideRepeats:hoverEnabled;
        flag=!flag;
        if(id=="collapse")FiltersCacheController::fireUpdate();
        show(flag?"Включено":"Выключено");
        if(inner)inner->update();
    }
    if(r.contains("image"))image(r);
    if(r.contains("strength")){
        strength=std::clamp(r.value("strength",90),0,180);
        if(inner)inner->update();
        show("Виньетка: "+std::to_string(strength));
    }
    if(r.contains("wide")){
        auto &option=base::options::lookup<bool>("unlimited-message-width");
        option.set(!option.value());
        show(option.value()?"Широкие сообщения включены. Переоткройте чат для обновления старых постов.":
            "Стандартная ширина восстановлена. Переоткройте чат.");
    }
    if(r.contains("link")){
        auto link=get(r,"link");
        if(link.starts_with("https://t.me/")||link.starts_with("tg://user?id=")||link.starts_with("tg://resolve?phone="))
            if(!Core::App().openLocalUrl(Core::TryConvertUrlToLocal(q(link)),{}))
                show("Не удалось открыть этот адрес в Telegram.");
    }
}
void Chat::invoke(const S &id,S mode,long long mid,S command,S body,const Selection *chosen){
    auto t=tool(id);
    if(!t||!t->enabled||busy||((mode=="command"||mode=="field")&&!field))return;
    auto history=this->history();
    if(root&&!history)return;
    busy=true;
    auto guard=qScopeGuard([&]{busy=false;});
    try{
        reset();
        const auto selected=mode=="field" && input && input->textCursor().hasSelection();
        if(mode=="field" && field)body=selected
            ?str(input->textCursor().selectedText().replace(QChar(0x2029),QChar('\n')))
            :str(field->getLastText());
        if(root && mode=="command" && !mid
            && (id=="message_info"||id=="reactions"||id=="gold"||id=="quote"||id=="compare"||id=="documents"))
            mid=replyId();
        J args={{"mode",mode},{"command",command},{"body",body},{"selected",selected}};
        if(history){
            args["chat"]=peerId(history->peer);
            args["account"]=history->session().userId().bare;
        }
        if(id=="quote"&&history){
            args["self"]=str(history->session().user()->name());
            args["separator"]=Quote::config()["fake_name_separator"];
            if(mode=="command" && mid && !command.starts_with(".fq")){
                auto target=reply();
                if(!target.quote.text.isEmpty())args["fragment"]=str(target.quote.text);
            }
            if(mode=="selection" || mode=="message"){
                const auto ids=chosen?chosen->ids:selection();
                if(ids.size()>12){show("Выберите до 12 сообщений для одной цитаты.");return;}
                auto selected=J::array();
                bool use=mode=="selection";
                for(auto full:ids){
                    auto item=history->session().data().message(full);
                    if(!item || item->history().get()!=history || !item->allowsForward()){
                        show("Среди выбранных сообщений есть недоступные для копирования.");return;
                    }
                    if(item->id.bare==mid)use=true;
                    selected.push_back(message(item,false));
                }
                if(use && !selected.empty())args["selected_rows"]=std::move(selected);
                if(chosen&&!chosen->fragment.empty())args["fragment"]=chosen->fragment;
            }
        }
        auto wantRows=id=="search"||id=="inbox"||id=="streak"||id=="gold"
            ||(id=="quote"&&(command==".quote2"||command==".quote3"))||id=="compare";
        if(wantRows)args["rows"]=J::array();
        if(history&&(mid||wantRows)){
            size_t bytes=0;
            each([&](HistoryView::Element *view){
                auto m=view->data().get();
                if(!m->isRegular())return true;
                if(mid && mid==m->id.bare)args["message"]=message(m,true);
                if(wantRows && args["rows"].size()<2500 && bytes<2000000){
                    auto row=message(m,false);
                    bytes+=get(row,"text").size();
                    if(id=="streak")row.erase("text");
                    args["rows"].push_back(std::move(row));
                }
                return (mid && !args.contains("message")) ||
                    (wantRows && args["rows"].size()<2500 && bytes<2000000);
            });
            if(mid && !args.contains("message")){
                auto m=history->session().data().message(history->peer->id,MsgId(mid));
                if(m && m->isRegular())args["message"]=message(m,true);
            }
        }
        if(history&&id=="inbox"){
            inboxTargets.clear();
            for(auto target:incoming){
                if(target.peer==history->peer->id)continue;
                auto item=history->session().data().message(target);
                if(!item)continue;
                auto row=message(item,false);
                inboxTargets.push_back(target);
                row["id"]=-static_cast<long long>(inboxTargets.size());
                row["mention"]=true;
                row["author"]=str(item->history()->peer->name())+" · "+get(row,"author");
                args["rows"].push_back(std::move(row));
            }
            auto &rows=args["rows"];
            std::stable_sort(rows.begin(),rows.end(),[](const J &a,const J &b){return a["date"]>b["date"];});
        }
        if(mode=="message" && !args.contains("message"))return;
        if(args.contains("message") && mode=="message")args["body"]=args["message"]["text"];
        auto result=call(*t,args);
        apply(id,result,args);
    }catch(...){show("Не удалось выполнить действие. Проверьте формат команды.");}
}
void Chat::styleDraft(){
    if(!root || !field || !history() || automatic.empty())return;
    reset();
    if(automatic.empty() || !field->getTextWithTags().tags.empty())return;
    auto text=str(field->getLastText());
    if(text.empty()||text==lastStyled||text.size()>4000||text[0]=='.'||text[0]=='/'||
        text.find("://")!=S::npos||text.find('@')!=S::npos)return;
    try {
        auto value=text;
        for(const auto &id:automatic){
            if(!enabled(id))continue;
            auto result=call(*tool(id),{{"mode","auto"},{"body",value},{"command",""},
                {"account",history()->session().userId().bare}});
            if(result.contains("draft"))value=get(result,"draft");
        }
        if(value!=text && q(value).size()<=4096){lastStyled=value;replace(q(value),false);}
    }catch(...){}
}
bool Chat::eventFilter(QObject *obj,QEvent *event) {
    auto type=event->type();
    if(obj==root && (type==QEvent::Resize || type==QEvent::Show))layout();
    if(obj==root && type==QEvent::Hide){
        ++serial;
        if(card)card->hide();
    }
    if(obj==close && type==QEvent::MouseButtonPress){card->hide();return true;}
    if(card && obj==card->viewport() && type==QEvent::MouseButtonDblClick && !targets.empty()) {
        auto row=card->cursorForPosition(static_cast<QMouseEvent*>(event)->pos()).blockNumber()-1;
        if(row>=0&&row<int(targets.size()))jump(targets[row]);
        return true;
    }
    if(obj==inner && enabled("halo") && (type==QEvent::MouseMove || type==QEvent::Leave)){
        hover=type==QEvent::Leave?QPoint(-1,-1):static_cast<QMouseEvent*>(event)->pos();
        inner->update();
    }
    if(obj==inner && type==QEvent::MouseButtonRelease && std::exchange(swallowLink,false))return true;
    if(obj==inner && type==QEvent::MouseButtonPress &&
        static_cast<QMouseEvent*>(event)->button()==Qt::LeftButton && enabled("link_guard")){
        auto handler=ClickHandler::getActive();
        auto url=handler?str(handler->url()):S{};
        if(url.starts_with("https://")||url.starts_with("http://")){
            reset();
            if(url!=checkedLink||GetTickCount64()>checkedUntil){
                checkedLink=url;
                checkedUntil=GetTickCount64()+12000;
                swallowLink=true;
                auto result=call(*tool("link_guard"),{{"mode","message"},{"body",url},{"command",""}});
                show("Проверка ссылки  ·  Повторите щелчок в течение 12 с, чтобы открыть исходную ссылку.\n\n"+get(result,"card"));
                return true;
            }
            checkedLink.clear();
            if(card)card->hide();
        }
    }
    if(obj==send && type==QEvent::MouseButtonRelease && std::exchange(swallowSend,false))return true;
    if(obj==send && type==QEvent::MouseButtonPress && input && field &&
        static_cast<QMouseEvent*>(event)->button()==Qt::LeftButton && send->type()==Ui::SendButton::Type::Send){
        if(!field->getLastText().startsWith(QChar('.'))){styleDraft();return false;}
        QKeyEvent submit(QEvent::KeyPress,Qt::Key_Return,Qt::NoModifier);
        swallowSend=eventFilter(input,&submit);
        return swallowSend;
    }
    if(type!=QEvent::KeyPress && type!=QEvent::ShortcutOverride)return false;
    auto key=static_cast<QKeyEvent*>(event);
    if(type==QEvent::KeyPress && key->key()==Qt::Key_Escape && card && card->isVisible()){
        card->hide();
        if(field)field->setFocus();
        return true;
    }
    if(obj!=input||!field || (root&&!history()) || (key->modifiers() & (Qt::ShiftModifier|Qt::AltModifier|Qt::MetaModifier)))return false;
    const auto tab=key->key()==Qt::Key_Tab;
    const auto equal=key->key()==Qt::Key_Equal;
    if((equal||tab) && (key->modifiers() & Qt::ControlModifier))return false;
    if(!tab && !equal && key->key()!=Qt::Key_Enter && key->key()!=Qt::Key_Return)return false;
    auto text=str(field->getLastText());
    if(text.empty())return false;
    auto first=text.find_first_not_of(" \t\r\n");
    if(first==S::npos)return false;
    text.erase(0,first);
    auto space=text.find_first_of(" \n\r\t");
    auto cmd=text.substr(0,space);
    auto body=space==S::npos?S{}:text.substr(space+1);
    if(equal && cmd!=".calc")return false;
    S id;
    if(text[0]=='.'){
        std::lock_guard guard(lock);
        if(enabled("quote")){
            if(auto canonical=Quote::canonical(cmd);!canonical.empty()){id="quote";cmd=canonical;}
        }
        for(auto &[name,t]:tools){
            if(!id.empty())break;
            if(name!="quote" && t.enabled && (" "+t.commands+" ").find(" "+cmd+" ")!=S::npos){id=name;break;}
        }
    }
    if(tab&&id.empty()&&enabled("calculator")&&text.find_first_not_of("0123456789.+-*/^% (),")==S::npos
        && text.find_first_of("+-*/^%")!=S::npos){id="calculator";body=text;cmd=".calc";}
    if(id.empty()){
        if(type==QEvent::KeyPress&&!tab&&!equal&&!key->isAutoRepeat())styleDraft();
        return false;
    }
    if(type==QEvent::KeyPress&&!key->isAutoRepeat())invoke(id,"command",0,cmd,body);
    key->accept();
    return true;
}
