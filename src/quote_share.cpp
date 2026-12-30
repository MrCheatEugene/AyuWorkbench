// File selection and final destination belong to the Windows share sheet.
#include <Windows.h>
#include <shobjidl_core.h>
#include <winrt/Windows.Foundation.Collections.h>
#include <winrt/Windows.ApplicationModel.DataTransfer.h>
#include <winrt/Windows.Storage.Streams.h>
#include <winrt/Windows.Storage.h>
#include <memory>

namespace {
using namespace winrt;
using namespace Windows::ApplicationModel::DataTransfer;
using namespace Windows::Storage;
struct ShareRequest {
    DataTransferManager manager{nullptr};
    event_token token{};
    void release(){
        if(manager&&token.value)manager.DataRequested(token);
        token={};
        manager=nullptr;
    }
};
winrt::fire_and_forget requestFile(DataRequest request,hstring path){
    auto hold=request.GetDeferral();
    try{
        auto file=co_await StorageFile::GetFileFromPathAsync(path);
        auto items=single_threaded_vector<IStorageItem>();
        items.Append(file);
        request.Data().Properties().Title(L"Quotify+");
        request.Data().SetStorageItems(items);
        request.Data().SetBitmap(Streams::RandomAccessStreamReference::CreateFromFile(file));
    }catch(...){request.FailWithDisplayText(L"Не удалось открыть файл цитаты.");}
    hold.Complete();
}
} // namespace

bool ShareQuote(HWND owner,const wchar_t *path) noexcept {
    static ShareRequest state;
    try{
        if(!owner)return false;
        state.release();
        auto interop=winrt::get_activation_factory<DataTransferManager,IDataTransferManagerInterop>();
        winrt::check_hresult(interop->GetForWindow(owner,winrt::guid_of<DataTransferManager>(),
            winrt::put_abi(state.manager)));
        state.token=state.manager.DataRequested([file=hstring(path)](auto const&,DataRequestedEventArgs const &args){
            auto path=file;
            state.release();
            requestFile(args.Request(),path);
        });
        winrt::check_hresult(interop->ShowShareUIForWindow(owner));
        return true;
    }catch(...){
        state.release();
        return false;
    }
}
