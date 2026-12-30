const fs::path &path(){
    static const auto file=[]{
        HMODULE self=nullptr;
        GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS|GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,reinterpret_cast<LPCWSTR>(&path),&self);
        wchar_t value[32768]{};GetModuleFileNameW(self,value,32768);return fs::path(value);
    }();
    return file;
}
const S &key(){static const auto id=utf(path().stem().wstring().substr(3));return id;}
const J &meta(){
    static auto definition=[](){
        auto all=J::parse(
#include "catalog.inc"
        );
        return all.at(key());
    }();
    return definition;
}
J run(const J &a){
    try{return action(key(),a);}
    catch(...){return card(get(meta(),"help"));}
}
using Callback=int(*)(const char*,char*,int);
HMODULE ui=nullptr;
bool ready=false;
// PLE calls pluginInfo and internalSetup on the same worker, appending to
// shared vectors in between. Keep parallel Workbench registrations apart.
thread_local HANDLE registration=nullptr;
void beginRegistration(){
    if(registration||ready||!GetProcAddress(GetModuleHandleW(nullptr),"?getLastText@InputField@Ui@@QEBAAEBVQString@@XZ"))return;
    auto label=L"Local\\AyuWorkbench.Load."+std::to_wstring(GetCurrentProcessId());
    auto gate=CreateMutexW(nullptr,FALSE,label.c_str());
    if(!gate)return;
    auto wait=WaitForSingleObject(gate,2500);
    if(wait==WAIT_OBJECT_0||wait==WAIT_ABANDONED)registration=gate;
    else CloseHandle(gate);
}
template<typename Fn>Fn method(const char *name){return ui?reinterpret_cast<Fn>(GetProcAddress(ui,name)):nullptr;}
bool enabled(){
    static auto check=method<int(*)(const char*,int)>("wbEnabled");
    return ready&&check&&check(key().c_str(),-1);
}
} // namespace

extern "C" int wbRun(const char *data,char *dest,int capacity) noexcept{
    try{
        auto value=encode(run(J::parse(data)));
        if(int(value.size())>=capacity)return 0;
        std::memcpy(dest,value.data(),value.size());return int(value.size());
    }catch(...){return 0;}
}
extern "C" AyuPlugin *pluginInfo(){
    static auto plugin=[]{
        AyuPlugin result{};
        try{
            // PLE converts DLL metadata with wcstombs in the C locale.
            wcsncpy_s(result.name,wide("Workbench / "+key()).c_str(),_TRUNCATE);
            wcsncpy_s(result.description,wide("Chat commands: "+get(meta(),"commands")).c_str(),_TRUNCATE);
            wcsncpy_s(result.moduleName,path().filename().c_str(),_TRUNCATE);
        }catch(...){wcscpy_s(result.name,L"AyuWorkbench - check filename");}
        return result;
    }();
    beginRegistration();
    return &plugin;
}
extern "C" void internalSetup(){
    if(registration){
        ReleaseMutex(registration);CloseHandle(registration);registration=nullptr;
    }
    try{
        ui=LoadLibraryExW((path().parent_path()/L"AyuChatUI.wbmod").c_str(),nullptr,
            LOAD_LIBRARY_SEARCH_DLL_LOAD_DIR|LOAD_LIBRARY_SEARCH_SYSTEM32);
        auto reg=method<int(*)(const char*,Callback)>("wbRegister");
        ready=reg&&reg(encode(meta()).c_str(),wbRun)==1;
    }catch(...){ready=false;}
}
extern "C" void doDrawGUI(void *builder,void*,void*){
    if(auto fn=method<void(*)(void*,const char*)>("wbSettings");ready&&fn)fn(builder,key().c_str());
    else {
        const auto failure=method<const char*(*)()>("wbBindingError");
        const auto reason=failure?failure():nullptr;
        const auto message=reason&&*reason?wide(reason):L"Проверьте AyuChatUI.wbmod и наличие второй копии плагина.";
        MessageBoxW(nullptr,message.c_str(),L"AyuWorkbench",MB_OK|MB_ICONWARNING);
    }
}
extern "C" void doDrawPopup(void *popup,void *item){
    static auto fn=method<void(*)(void*,void*,const char*)>("wbPopup");
    if(ready&&fn)fn(popup,item,key().c_str());
}
extern "C" int doFilterHistoryItem(void *item){
    static auto fn=method<int(*)(void*,const char*,long long)>("wbRepeat");
    return ready&&fn?fn(item,nullptr,0):0;
}
extern "C" void doPreProcessMessageStd(S *in,S *out){
    *out=*in;
    const auto at=in->find(' ');
    auto cmd=in->substr(0,at);
    if((" "+get(meta(),"commands")+" ").find(" "+cmd+" ")==S::npos)return;
    if(key()=="notes"){out->clear();return;}
    if(!enabled())return;
    auto r=run({{"mode","send"},{"body",at==S::npos?S{}:in->substr(at+1)},{"command",cmd}});
    if(r.contains("draft"))*out=get(r,"draft");
}
