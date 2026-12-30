#include <Windows.h>
#include <json.hpp>
#include <algorithm>
#include <chrono>
#include <cwctype>
#include <cmath>
#include <filesystem>
#include <functional>
#include <fstream>
#include <iomanip>
#include <map>
#include <random>
#include <regex>
#include <set>
#include <sstream>
#include <string>
#include <vector>
#include "expression.h"

using S=std::string;
using W=std::wstring;
using J=nlohmann::json;
using namespace std::string_literals;
namespace fs=std::filesystem;
struct MemData {uintptr_t application,user,session;void (*enqueue)(const std::function<void()> &);};
struct AyuPlugin {wchar_t name[128],description[255],moduleName[128];MemData context;};
static_assert(sizeof(AyuPlugin)==1056 && offsetof(AyuPlugin,context)==1024);

namespace {
W wide(const S &s){
    W w(MultiByteToWideChar(CP_UTF8,MB_ERR_INVALID_CHARS,s.data(),int(s.size()),nullptr,0),0);
    if(!w.empty())MultiByteToWideChar(CP_UTF8,MB_ERR_INVALID_CHARS,s.data(),int(s.size()),w.data(),int(w.size()));
    return w;
}
S utf(const W &w){
    S s(WideCharToMultiByte(CP_UTF8,0,w.data(),int(w.size()),nullptr,0,nullptr,nullptr),0);
    if(!s.empty())WideCharToMultiByte(CP_UTF8,0,w.data(),int(w.size()),s.data(),int(s.size()),nullptr,nullptr);
    return s;
}
S lower(S s){
    auto w=wide(s);
    if(!w.empty())CharLowerBuffW(w.data(),DWORD(w.size()));
    return utf(w);
}
S upper(S s){
    auto w=wide(s);
    if(!w.empty())CharUpperBuffW(w.data(),DWORD(w.size()));
    return utf(w);
}
void need(bool x){Require(x,"invalid input");}
S get(const J &j,const char *k){return j.value(k,S{});}
S encode(const J &j){return j.dump(-1,' ',false,J::error_handler_t::replace);}
J card(const S &v,bool clear=false){return {{"card",v},{"clear",clear}};}
J draft(const S &v){need(!Trim(wide(v)).empty());return {{"draft",v}};}
S trim(const S &v){return utf(Trim(wide(v)));}
std::vector<S> split(const S &v,char delim=' '){
    std::istringstream in(v);
    std::vector<S> values;
    if(delim==' '){for(S word;in>>word;)values.push_back(word);}
    else for(S line;std::getline(in,line,delim);)if(!line.empty())values.push_back(line);
    return values;
}
S join(const std::vector<S> &values,const S &sep){
    S s;for(auto &v:values){if(!s.empty())s+=sep;s+=v;}return s;
}
S urlquote(const S &s){
    S out;const char *hex="0123456789ABCDEF";
    for(unsigned char c:s){
        if(std::isalnum(c)||c=='-'||c=='.'||c=='_'||c=='~')out+=c;
        else {out+='%';out+=hex[c>>4];out+=hex[c&15];}
    }
    return out;
}
S num(double v,int precision=12,bool fixed=false,bool sign=false){
    need(std::isfinite(v)&&std::abs(v)<=1e100);
    std::ostringstream s;
    if(fixed)s<<std::fixed;
    if(sign)s<<std::showpos;
    s<<std::setprecision(precision)<<v;
    return s.str();
}
std::tm localTime(long long when){
    std::tm tm{};need(!_localtime64_s(&tm,&when));return tm;
}
S date(long long when,const char *format){
    auto tm=localTime(when);
    std::ostringstream s;
    s<<std::put_time(&tm,format);
    return s.str();
}
int dayNumber(long long when){
    auto tm=localTime(when);
    return int(std::chrono::sys_days(std::chrono::year(tm.tm_year+1900)/unsigned(tm.tm_mon+1)/unsigned(tm.tm_mday)).time_since_epoch().count());
}
struct Local {
    fs::path file;
    J data;
    Local(const J &a,const S &name,J init):data(std::move(init)){
        wchar_t base[32768]{};
        auto n=GetEnvironmentVariableW(L"LOCALAPPDATA",base,32768);need(n&&n<32768);
        file=fs::path(base)/"AyuWorkbench"/std::to_string(a.at("account").get<uint64_t>())/(name+".json");
        if(fs::exists(file)){std::ifstream in(file,std::ios::binary);in>>data;}
    }
    void save(){
        fs::create_directories(file.parent_path());
        auto tmp=file;tmp.replace_extension(".new");
        {std::ofstream out(tmp,std::ios::binary);out<<encode(data);out.close();need(!out.fail());}
        need(MoveFileExW(tmp.c_str(),file.c_str(),MOVEFILE_REPLACE_EXISTING)!=0);
    }
};
template<class T,class F>
T transformMatches(const T &s,const std::basic_regex<typename T::value_type>& rx,F f){
    T out;
    auto last=s.begin();
    using It=std::regex_iterator<typename T::const_iterator>;
    for(It it(s.begin(),s.end(),rx),end;it!=end;++it){
        out.append(last,(*it)[0].first);out+=f(*it);last=(*it)[0].second;
    }
    out.append(last,s.end());return out;
}
S isoToUnix(const S &s){
    std::smatch m;
    need(std::regex_match(s,m,std::regex(R"((\d{4})-(\d\d)-(\d\d)(?:[T ](\d\d):(\d\d)(?::(\d\d))?)?(Z|[+-]\d\d:\d\d)?)")));
    std::tm v{};v.tm_year=std::stoi(m[1])-1900;v.tm_mon=std::stoi(m[2])-1;v.tm_mday=std::stoi(m[3]);v.tm_isdst=-1;
    if(m[4].matched){v.tm_hour=std::stoi(m[4]);v.tm_min=std::stoi(m[5]);}
    if(m[6].matched)v.tm_sec=std::stoi(m[6]);
    need(std::chrono::year_month_day(std::chrono::year(v.tm_year+1900),std::chrono::month(v.tm_mon+1),std::chrono::day(v.tm_mday)).ok()&&v.tm_hour<24&&v.tm_min<60&&v.tm_sec<60);
    auto result=m[7].matched?_mkgmtime64(&v):_mktime64(&v);
    if(m[7].length()>1){
        auto z=m[7].str();
        auto h=std::stoi(z.substr(1,2)),min=std::stoi(z.substr(4,2));
        need(h<24&&min<60);result-=(z[0]=='-'?-1:1)*(3600*h+60*min);
    }
    return std::to_string(result);
}
S unixText(long long t){
    auto tm=localTime(t);
    auto offset=(_mkgmtime64(&tm)-t)/60;
    char zone[24];sprintf_s(zone," %c%02lld%02lld",offset>=0?'+':'-',std::abs(offset)/60,std::abs(offset)%60);
    return date(t,"%d.%m.%Y %H:%M:%S")+zone;
}
J money(S id,const J &a,S s){
    std::replace(s.begin(),s.end(),',','.');
    auto p=split(lower(s));
    auto cmd=get(a,"command");
    if(cmd==".pnl"){
        need(p.size()==4);
        std::vector<double> v;
        for(auto &x:p){v.push_back(ParseNumber(wide(x)));need(v.back()>=0);}
        return draft("PnL: "+num((v[1]-v[0])*v[2]-v[3],2,true));
    }
    if(id=="currency"){
        need(p.size()==2||p.size()==3);
        auto amount=ParseNumber(wide(p[0]));
        auto base=upper(p[1]);need(std::regex_match(base,std::regex("[A-Z]{3}")));
        if(!a.contains("response"))return {{"host","open.er-api.com"},{"path","/v6/latest/"+base}};
        auto &rates=a.at("response").at("rates");
        std::vector<S> targets={"RUB","USD","EUR","CNY"},result;
        if(p.size()==3)targets={upper(p[2])};
        for(auto &t:targets)if(t!=base||p.size()==3)
            result.push_back(num(amount*rates.at(t).get<double>(),2,true)+" "+t);
        return draft(num(amount,6)+" "+base+" = "+join(result," · "));
    }
    const std::map<S,S> ids={{"btc","bitcoin"},{"eth","ethereum"},{"ton","the-open-network"},{"sol","solana"},
        {"usdt","tether"},{"xrp","ripple"},{"usdc","usd-coin"},{"doge","dogecoin"},{"bnb","binancecoin"}};
    const std::set<S> fiat={"usd","eur","rub","cny","gbp","kzt","uah"};
    bool price=cmd==".ccr";need(p.size()==(price?1:3));
    auto amount=price?1.:ParseNumber(wide(p[0]));
    auto src=price?p[0]:p[1],dst=price?S("usd"):p[2];
    std::vector<S> coins;
    for(auto &key:{src,dst})if(!fiat.contains(key))coins.push_back(ids.at(key));
    need(!coins.empty());
    auto vs=fiat.contains(src)?src:fiat.contains(dst)?dst:"usd";
    if(!a.contains("response"))return {{"host","api.coingecko.com"},{"path","/api/v3/simple/price?ids="+join(coins,",")+"&vs_currencies="+vs+"&include_24hr_change=true"}};
    const auto &data=a.at("response");
    auto rate=[&](S key){return key==vs?1.:data.at(ids.at(key)).at(vs).get<double>();};
    auto result=num(amount,6)+" "+upper(src)+" = "+num(amount*rate(src)/rate(dst),8)+" "+upper(dst);
    if(price)result+=" · 24 ч "+num(data.at(ids.at(src)).at(vs+"_24h_change").get<double>(),2,true,true)+"%";
    return draft(result);
}
J phraseOrGroup(const S &id,const J &a,const S &s){
    auto cmd=get(a,"command");
    if(id=="phrase"){
        Local phrases(a,"phrases",J::array({"Спасибо!","До связи.","Что думаешь?"}));
        if(cmd==".phrases"){
            if(!s.empty()){
                auto list=split(s,'|');need(!list.empty()&&list.size()<=100);
                for(auto &v:list){v=trim(v);need(!v.empty());}
                phrases.data=list;phrases.save();
            }
            return card(join(phrases.data.get<std::vector<S>>(),"\n"),true);
        }
        return draft(s+" "+phrases.data.at(GetTickCount64()%phrases.data.size()).get<S>());
    }
    Local groups(a,"mentions",J::object());
    auto parts=split(s);
    if(cmd==".group" && parts.empty()){
        S text;for(const auto &[k,v]:groups.data.items())text+=k+"  "+v.get<S>()+"\n";
        return card(text.empty()?"Нет групп":trim(text),true);
    }
    need(!parts.empty());auto key=lower(parts[0]);
    if(cmd==".tag")return draft(groups.data.at(key).get<S>()+s.substr(parts[0].size()));
    need(parts.size()>=2 && key.size()<=64);
    if(key=="del")groups.data.erase(lower(parts[1]));
    else{
        auto rest=s.substr(parts[0].size());
        std::replace(rest.begin(),rest.end(),',',' ');
        std::set<S> seen;std::vector<S> users;
        for(auto name:split(rest)){
            if(name.starts_with("@"))name.erase(0,1);
            need(std::regex_match(name,std::regex("[A-Za-z0-9_]{3,32}")));
            if(seen.emplace(lower(name)).second)users.push_back("@"+name);
        }
        need(!users.empty()&&users.size()<=50);groups.data[key]=join(users," ");
    }
    groups.save();return card("Список групп обновлён",true);
}
J styling(const S &id,const J &a,S s){
    W text=wide(s);
    if(id=="cyrillic"){
        return draft(utf(transformMatches(text,std::wregex(L"[А-Яа-яЁёѣѢ]+"),[](const auto &m){
            W word=m.str();
            std::replace(word.begin(),word.end(),L'е',L'ѣ');std::replace(word.begin(),word.end(),L'Е',L'Ѣ');
            if(word.size()>2 && W(L"бвгджзклмнпрстфхцчшщБВГДЖЗКЛМНПРСТФХЦЧШЩ").find(word.back())!=W::npos)word+=L'ъ';
            return word;
        })));
    }
    static thread_local std::mt19937 rng(GetTickCount());
    if(id=="typing"){
        int pct=50;auto pos=s.find(' ');
        if(get(a,"mode")=="command"&&pos<=3&&pos>0&&s.find_first_not_of("0123456789")==pos){
            pct=std::stoi(s.substr(0,pos));need(pct<=100);text=wide(s.substr(pos+1));
        }
        return draft(utf(transformMatches(text,std::wregex(L"[А-Яа-яЁёa-zA-Z]{2,}"),[&](const auto &m){
            W word=m.str();
            if(m.position() && W(L"@/").find(text[m.position()-1])!=W::npos)return word;
            return int(rng()%100)<pct?word.substr(0,1)+L"-"+word:word;
        })));
    }
    const std::map<S,S> dict={{"привет","привееет"},{"спасибо","спасибки"},{"да","дэс"},{"нет","нэт-нэт"},
        {"круто","кавайно"},{"хорошо","хорошенько"},{"ок","окей-дэс"},{"ладно","лады"},{"точно","точнюсенько"}};
    auto result=transformMatches(text,std::wregex(L"[А-Яа-яЁё]+"),[&](const auto &m){
        W word=m.str();auto key=lower(utf(word));
        if(!dict.contains(key))return word;
        auto repl=wide(dict.at(key));if(IsCharUpperW(word[0]))CharUpperBuffW(repl.data(),1);
        return repl;
    });
    const char *ends[]={"ня~","мур~","мяу~","хихи~"};
    return draft(utf(result)+" "+ends[rng()%4]);
}
#include "native_actions.inc"
#include "entry.inc"

