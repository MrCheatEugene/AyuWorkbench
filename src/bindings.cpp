#include <Windows.h>
#include <dia2.h>
#include <wrl/client.h>
#include <array>
#include <cstdio>
#include <filesystem>
#include <mutex>
#include <string>
#include "bindings.h"

extern "C" {
void *wbImports[std::size(names)]{};
}

namespace {

using Microsoft::WRL::ComPtr;

std::once_flag initialized;
bool ready = false;
std::array<char, 1024> bindingError{};
using Addresses = std::array<void*, std::size(names)>;

struct CodeViewId {
    DWORD signature;
    GUID guid;
    DWORD age;
};

const CodeViewId *ReadCodeView(
        HMODULE host, const IMAGE_NT_HEADERS &nt) {
    const auto base = reinterpret_cast<const char*>(host);
    const auto debug = nt.OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_DEBUG];
    const auto imageSize = nt.OptionalHeader.SizeOfImage;
    if (debug.VirtualAddress > imageSize || debug.Size > imageSize - debug.VirtualAddress) {
        return nullptr;
    }
    const auto entries = reinterpret_cast<const IMAGE_DEBUG_DIRECTORY*>(base + debug.VirtualAddress);
    for (size_t i = 0; i != debug.Size / sizeof(*entries); ++i) {
        const auto &entry = entries[i];
        if (entry.Type == IMAGE_DEBUG_TYPE_CODEVIEW && entry.SizeOfData >= sizeof(CodeViewId)
            && entry.AddressOfRawData <= imageSize - sizeof(CodeViewId)) {
            const auto id = reinterpret_cast<const CodeViewId*>(base + entry.AddressOfRawData);
            if (id->signature == 0x53445352) return id;
        }
    }
    return nullptr;
}

HRESULT OpenDia(const std::filesystem::path &path, IDiaDataSource **source,
        HMODULE &library) {
    HRESULT result = CoCreateInstance(__uuidof(DiaSource), nullptr, CLSCTX_INPROC_SERVER,
        __uuidof(IDiaDataSource), reinterpret_cast<void**>(source));
    if (SUCCEEDED(result)) return result;

    wchar_t overridePath[32768]{};
    const auto length = GetEnvironmentVariableW(L"AYUWORKBENCH_DIA", overridePath, DWORD(std::size(overridePath)));
    std::array candidates{
        length && length < std::size(overridePath) ? std::filesystem::path(overridePath) : std::filesystem::path(),
        path.parent_path() / L"msdia140.dll",
        std::filesystem::path(WB_DIA_PATH),
    };
    for (const auto &candidate : candidates) {
        if (!candidate.is_absolute()) continue;
        library = LoadLibraryExW(candidate.c_str(), nullptr,
            LOAD_LIBRARY_SEARCH_DLL_LOAD_DIR | LOAD_LIBRARY_SEARCH_SYSTEM32);
        if (!library) continue;
        using FactoryFunction = HRESULT (WINAPI*)(REFCLSID, REFIID, void**);
        const auto getFactory = reinterpret_cast<FactoryFunction>(GetProcAddress(library, "DllGetClassObject"));
        if (getFactory) {
            ComPtr<IClassFactory> factory;
            result = getFactory(__uuidof(DiaSource), IID_PPV_ARGS(&factory));
            if (SUCCEEDED(result)) {
                result = factory->CreateInstance(nullptr, __uuidof(IDiaDataSource),
                    reinterpret_cast<void**>(source));
                if (SUCCEEDED(result)) return result;
            }
        }
        FreeLibrary(library);
        library = nullptr;
    }
    return FAILED(result) ? result : E_FAIL;
}

bool CheckSymbol(const IMAGE_NT_HEADERS &nt, DWORD rva, bool data) {
    auto section = IMAGE_FIRST_SECTION(&nt);
    for (WORD i=0; i!=nt.FileHeader.NumberOfSections; ++i,++section) {
        if (rva >= section->VirtualAddress
            && rva-section->VirtualAddress < section->Misc.VirtualSize) {
            return bool(section->Characteristics & IMAGE_SCN_MEM_EXECUTE) != data;
        }
    }
    return false;
}

bool FindPrivateSymbols(HMODULE host, const std::filesystem::path &pdb,
        const IMAGE_NT_HEADERS &nt, Addresses &addresses) {
    const auto id = ReadCodeView(host, nt);
    if (!id) {
        std::snprintf(bindingError.data(), bindingError.size(), "AyuGram.exe has no PDB identifier");
        return false;
    }
    const auto com = CoInitializeEx(nullptr, COINIT_MULTITHREADED);
    if (FAILED(com) && com != RPC_E_CHANGED_MODE) {
        std::snprintf(bindingError.data(), bindingError.size(), "Cannot initialize DIA");
        return false;
    }
    struct DiaScope {
        HRESULT com;
        HMODULE library = nullptr;
        ~DiaScope() {
            if (library) FreeLibrary(library);
            if (SUCCEEDED(com)) CoUninitialize();
        }
    } scope{com};
    ComPtr<IDiaDataSource> source;
    if (FAILED(OpenDia(pdb, &source, scope.library))) {
        std::snprintf(bindingError.data(), bindingError.size(),
            "DIA is unavailable. Set AYUWORKBENCH_DIA to the x64 msdia140.dll path.");
        return false;
    }
    ComPtr<IDiaSession> session;
    ComPtr<IDiaSymbol> global;
    auto guid = id->guid;
    if (FAILED(source->loadAndValidateDataFromPdb(pdb.c_str(), &guid, 0, id->age))
        || FAILED(source->openSession(&session)) || FAILED(session->get_globalScope(&global))) {
        std::snprintf(bindingError.data(), bindingError.size(), "Cannot read the matching AyuGram.pdb");
        return false;
    }
    for (size_t i = 0; i != std::size(names); ++i) {
        if (addresses[i]) continue;
        ComPtr<IDiaEnumSymbols> matches;
        ComPtr<IDiaSymbol> symbol;
        ULONG count = 0;
        DWORD rva = 0;
        const auto name = std::string(names[i]);
        const auto wideName = std::wstring(name.begin(), name.end());
        if (session->findChildren(global.Get(), SymTagPublicSymbol, wideName.c_str(),
                nsfCaseSensitive, &matches) != S_OK
            || matches->Next(1, &symbol, &count) != S_OK
            || FAILED(symbol->get_relativeVirtualAddress(&rva)) || !rva
            || rva >= nt.OptionalHeader.SizeOfImage || !CheckSymbol(nt, rva, i<dataSymbolCount)) {
            std::snprintf(bindingError.data(), bindingError.size(), "Missing symbol: %s", names[i]);
            return false;
        }
        addresses[i] = reinterpret_cast<char*>(host) + rva;
    }
    return true;
}

bool ResolveDesktop() {
    const auto host = GetModuleHandleW(nullptr);
    Addresses addresses{};
    bool needsPdb = false;
    for (size_t i = 0; i != std::size(names); ++i) {
        addresses[i] = reinterpret_cast<void*>(GetProcAddress(host, names[i]));
        needsPdb |= !addresses[i];
    }
    if (needsPdb) {
        wchar_t path[32768]{};
        const auto length = GetModuleFileNameW(host, path, DWORD(std::size(path)));
        if (!length || length == std::size(path)) {
            std::snprintf(bindingError.data(), bindingError.size(), "Cannot locate AyuGram.exe");
            return false;
        }
        const auto pdb = std::filesystem::path(path).replace_extension(L".pdb");
        std::error_code fileError;
        if (!std::filesystem::is_regular_file(pdb, fileError)) {
            std::snprintf(bindingError.data(), bindingError.size(),
                "Place the matching AyuGram.pdb beside AyuGram.exe");
            return false;
        }
        const auto nt = reinterpret_cast<const IMAGE_NT_HEADERS*>(
            reinterpret_cast<const char*>(host) + reinterpret_cast<const IMAGE_DOS_HEADER*>(host)->e_lfanew);
        if (!FindPrivateSymbols(host, pdb, *nt, addresses)) return false;
    }
    for (size_t i = 0; i != std::size(names); ++i) {
        wbImports[i] = addresses[i];
    }
    return true;
}

} // namespace

bool BindDesktop() {
    std::call_once(initialized, [] {
        try {
            ready = ResolveDesktop();
        } catch (...) {
            std::snprintf(bindingError.data(), bindingError.size(), "Desktop symbol lookup failed");
        }
    });
    return ready;
}

extern "C" const char *wbBindingError() {
    BindDesktop();
    return bindingError.data();
}
