#pragma once
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <string>
#include <string_view>

namespace modhost {
// Import a real core dependency by name. VISE and ViceHook both inspect
// the PE imports before loading an ASI. Other exports remain versioned
// capabilities. Never explicitly load another provider from the plugin.
extern "C" __declspec(dllimport) void scriptRegister(HMODULE,void(*)());
inline bool sameProvider(void (*resolved)(HMODULE,void(*)())) {
    return resolved && resolved == &scriptRegister;
}

// These functions run on startup, outside DllMain. Never use the process
// working directory to find user settings or to store persistent game data.
inline std::wstring modulePath(HMODULE module) {
    if (!module) return {};
    std::wstring path(32768, L'\0');
    const DWORD n=GetModuleFileNameW(module,path.data(),static_cast<DWORD>(path.size()));
    if (!n || n>=path.size()) return {};
    path.resize(n);
    return path;
}
inline std::wstring folder(const std::wstring& path) {
    const auto pos=path.find_last_of(L"\\/");
    return pos==std::wstring::npos ? std::wstring{} : path.substr(0,pos+1);
}
inline bool regular(const std::wstring& path) {
    const DWORD attrs=GetFileAttributesW(path.c_str());
    return attrs!=INVALID_FILE_ATTRIBUTES && !(attrs&FILE_ATTRIBUTE_DIRECTORY);
}
inline bool ends(std::wstring_view path,std::wstring_view suffix) {
    return path.size()>=suffix.size() &&
        CompareStringOrdinal(path.data()+path.size()-suffix.size(),static_cast<int>(suffix.size()),
                             suffix.data(),static_cast<int>(suffix.size()),TRUE)==CSTR_EQUAL;
}
inline std::wstring selectFolder(const wchar_t* name,const std::wstring& plugin,
                                 const std::wstring& hook,const std::wstring& vise) {
    const auto direct=folder(plugin), host=folder(hook), root=folder(vise);
    const auto asi=std::wstring(name)+L".asi";
    const bool own=ends(plugin,L"\\"+asi);
    // VISE loads ordinary ASIs in place, often from bin\plugins, while
    // ViceHook.dll can live in bin or compat. Keep their files together.
    if (own && (ends(direct,L"\\plugins\\") || ends(direct,L"\\mods\\"))) return direct;
    // A standalone ViceHook may map a private reload copy. The persistent
    // ASI in mods wins over a second copy in VISE's plugins directory.
    if (!host.empty() && regular(host+asi)) return host;
    if (!root.empty() && regular(root+L"plugins\\"+asi)) return root+L"plugins\\";
    if (own && !direct.empty() && regular(direct+name+L".ini")) return direct;
    return host;
}
inline std::wstring directory(const wchar_t* name) {
    static const wchar_t anchor[]=L"ASI";
    HMODULE self{};
    if (!GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS |
                            GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,anchor,&self)) return {};
    return selectFolder(name,modulePath(self),modulePath(GetModuleHandleW(L"ViceHook.dll")),
                        modulePath(GetModuleHandleW(L"vise_core.dll")));
}
inline std::wstring ini(const wchar_t* name) {
    const auto dir=directory(name);
    return dir.empty() ? std::wstring{} : dir+name+L".ini";
}
} // namespace modhost
