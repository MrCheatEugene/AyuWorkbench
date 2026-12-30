// HTTPS requests are started only for an explicit lookup. Currency amounts and chat
// context stay on the client. A pending result is discarded after a change of chat.
struct HttpHandle {
    HINTERNET h;
    ~HttpHandle(){if(h)WinHttpCloseHandle(h);}
};
J fetchJson(const S &host,const S &path){
#ifdef WB_PROBE
    if(!GetEnvironmentVariableW(L"WB_LIVE_RATES",nullptr,0)){
        if(host=="open.er-api.com" && path=="/v6/latest/USD")return {{"rates",{{"RUB",89}}}};
        if(host=="api.coingecko.com")return nullptr;
        if(host=="api.coinpaprika.com" && path=="/v1/tickers/btc-bitcoin?quotes=USD")
            return {{"quotes",{{"USD",{{"price",100},{"percent_change_24h",2}}}}}};
    }
    if(host=="open.er-api.com" && path=="/v6/latest/ZZZ")return nullptr;
#endif
    if((host!="open.er-api.com" && host!="api.coingecko.com" && host!="api.coinpaprika.com" && host!="ru.wikipedia.org")
        || !path.starts_with("/") || path.size()>2000 || path.find_first_of("\r\n")!=S::npos)return nullptr;
    HttpHandle session{WinHttpOpen(L"AyuWorkbench/2.0",WINHTTP_ACCESS_TYPE_AUTOMATIC_PROXY,nullptr,nullptr,0)};
    if(!session.h)return nullptr;
    WinHttpSetTimeouts(session.h,3500,4000,4000,6500);
    HttpHandle connection{WinHttpConnect(session.h,std::wstring(host.begin(),host.end()).c_str(),443,0)};
    if(!connection.h)return nullptr;
    HttpHandle req{WinHttpOpenRequest(connection.h,L"GET",std::wstring(path.begin(),path.end()).c_str(),
        nullptr,nullptr,nullptr,WINHTTP_FLAG_SECURE|WINHTTP_FLAG_ESCAPE_DISABLE)};
    if(!req.h)return nullptr;
    DWORD options=WINHTTP_DISABLE_REDIRECTS|WINHTTP_DISABLE_COOKIES;
    WinHttpSetOption(req.h,WINHTTP_OPTION_DISABLE_FEATURE,&options,sizeof(options));
    if(!WinHttpSendRequest(req.h,nullptr,0,nullptr,0,0,0)||!WinHttpReceiveResponse(req.h,nullptr))return nullptr;
    DWORD code=0,size=sizeof(code);
    if(!WinHttpQueryHeaders(req.h,WINHTTP_QUERY_STATUS_CODE|WINHTTP_QUERY_FLAG_NUMBER,nullptr,&code,&size,nullptr)||code!=200)return nullptr;
    S data;
    char block[8192];
    DWORD read=0;
    while(WinHttpReadData(req.h,block,sizeof(block),&read)&&read) {
        data.append(block,read);
        if(data.size()>1024*1024)return nullptr;
    }
    auto j=J::parse(data,nullptr,false);
    return j.is_object()?j:J(nullptr);
}

J fallbackCrypto(const S &path){
    const auto prefix=std::string_view("/api/v3/simple/price?ids=");
    const auto separator=std::string_view("&vs_currencies=");
    if(!path.starts_with(prefix))return nullptr;
    auto ids=std::string_view(path).substr(prefix.size());
    const auto quoteStart=ids.find(separator);
    if(quoteStart==std::string_view::npos)return nullptr;
    auto quote=ids.substr(quoteStart+separator.size());
    quote=quote.substr(0,quote.find('&'));
    ids=ids.substr(0,quoteStart);
    if(quote.size()!=3 || quote.find_first_not_of("abcdefghijklmnopqrstuvwxyz")!=std::string_view::npos)return nullptr;
    static const std::map<std::string_view,std::string_view> coins={
        {"bitcoin","btc-bitcoin"},{"ethereum","eth-ethereum"},{"the-open-network","toncoin-the-open-network"},
        {"solana","sol-solana"},{"tether","usdt-tether"},{"ripple","xrp-xrp"},
        {"usd-coin","usdc-usd-coin"},{"dogecoin","doge-dogecoin"},{"binancecoin","bnb-binance-coin"},
    };
    double rate=1.;
    if(quote!="usd"){
        S code(quote);
        for(auto &c:code)c=char(c-'a'+'A');
        const auto fx=fetchJson("open.er-api.com","/v6/latest/USD");
        if(!fx.contains("rates") || !fx["rates"].contains(code) || !fx["rates"][code].is_number())return nullptr;
        rate=fx["rates"][code].get<double>();
    }
    auto result=J::object();
    for(int count=0;!ids.empty() && count<2;++count){
        const auto end=ids.find(',');
        const auto id=ids.substr(0,end);
        const auto coin=coins.find(id);
        if(coin==coins.end())return nullptr;
        const auto data=fetchJson("api.coinpaprika.com","/v1/tickers/"+S(coin->second)+"?quotes=USD");
        if(!data.contains("quotes") || !data["quotes"].contains("USD"))return nullptr;
        const auto &usd=data["quotes"]["USD"];
        if(!usd.contains("price") || !usd["price"].is_number())return nullptr;
        auto &value=result[S(id)];
        value[S(quote)]=usd["price"].get<double>()*rate;
        if(usd.contains("percent_change_24h") && usd["percent_change_24h"].is_number())
            value[S(quote)+"_24h_change"]=usd["percent_change_24h"];
        ids=end==std::string_view::npos?std::string_view():ids.substr(end+1);
    }
    return ids.empty()&&!result.empty()?result:J(nullptr);
}

J fetch(const S &host,const S &path){
    auto result=fetchJson(host,path);
    if(host=="api.coingecko.com" && (result.is_null() || result.empty() || result.contains("status")))
        return fallbackCrypto(path);
    return result;
}
