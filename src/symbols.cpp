// Build-time lookup for the desktop application's statically linked Qt.
#include <Windows.h>
#include <dia2.h>
#include <diacreate.h>
#include <iostream>
#include <string>
#include <iomanip>
int wmain(int argc, wchar_t **argv) {
    if (argc != 2) return 1;
    CoInitialize(nullptr);
    IDiaDataSource *source{};
    IDiaSession *session{};
    IDiaSymbol *scope{};
    if (FAILED(NoRegCoCreate(L"L:\\VS\\DIA SDK\\bin\\amd64\\msdia140.dll",
            __uuidof(DiaSource),__uuidof(IDiaDataSource),(void**)&source))
        || FAILED(source->loadDataFromPdb(argv[1]))
        || FAILED(source->openSession(&session))
        || FAILED(session->get_globalScope(&scope))) return 2;
    GUID id{};
    DWORD age{};
    scope->get_guid(&id);
    scope->get_age(&age);
    std::cout << std::hex << std::setfill('0');
    for (auto c:std::string((char*)&id,sizeof(id))) std::cout << std::setw(2) << int((unsigned char)c);
    std::cout << " " << age << "\n";
    for (std::string name;std::getline(std::cin,name);) {
        IDiaEnumSymbols *items{};
        const auto key=std::wstring(name.begin(),name.end());
        if (session->findChildren(scope,SymTagPublicSymbol,key.c_str(),nsfCaseSensitive,&items)!=S_OK) continue;
        IDiaSymbol *symbol{};
        ULONG count{};
        if (items->Next(1,&symbol,&count)==S_OK) {
            DWORD rva=0;
            if(symbol->get_relativeVirtualAddress(&rva)==S_OK && rva)std::cout << name << " " << rva << "\n";
            symbol->Release();
        }
        items->Release();
    }
    return 0;
}
