#include <filesystem>
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <cstring>
int wmain(int argc, wchar_t** argv) {
    HMODULE mock=LoadLibraryW(std::filesystem::absolute(L"build/sim/ViceHook.dll").c_str());
    if (!mock) return 2;
    const auto symbol=GetProcAddress(mock,"simulate");
    int (*simulate)(int,const wchar_t*){};
    static_assert(sizeof(simulate)==sizeof(symbol));
    std::memcpy(&simulate,&symbol,sizeof(symbol));
    if (!simulate) return 3;
    int code=simulate(argc,argc>1 ? argv[1] : L"");
    FreeLibrary(mock);
    return code;
}

