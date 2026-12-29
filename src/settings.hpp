#pragma once
#include "bitmap.hpp"
#include "focus.hpp"
#include "../build/locale_data.hpp"
#include <cstdlib>
#include <string>
#include <fstream>
#include <cwchar>

namespace vp {
inline std::wstring fromUtf8(const std::string& value) {
    if (value.empty() || value.size()>32768) return {};
    int n = MultiByteToWideChar(CP_UTF8,MB_ERR_INVALID_CHARS,value.c_str(),-1,nullptr,0);
    if (n<=1) return {};
    std::wstring w(n,L'\0');
    if (!MultiByteToWideChar(CP_UTF8,MB_ERR_INVALID_CHARS,value.c_str(),-1,w.data(),n)) return {};
    w.pop_back();
    return w;
}
inline std::string asUtf8(const fs::path& path) {
    const auto u=path.u8string();
    return {reinterpret_cast<const char*>(u.data()),u.size()};
}
inline fs::path environment(const wchar_t* name) {
    std::wstring value(32768,L'\0');
    DWORD n=GetEnvironmentVariableW(name,value.data(),static_cast<DWORD>(value.size()));
    if (n==0 || n>=value.size()) return {};
    value.resize(n);
    return value;
}
inline fs::path launcherDir(const fs::path& config) {
    std::ifstream input(config,std::ios::binary);
    if (!input) return {};
    std::string data(1024*1024,'\0');
    input.read(data.data(),static_cast<std::streamsize>(data.size()));
    data.resize(static_cast<size_t>(input.gcount()));
    auto i=data.find("\"gameDir\"");
    if (i==std::string::npos) return {};
    i=data.find_first_not_of(" \t\r\n",i+9);
    if (i==std::string::npos || data[i]!=':') return {};
    i=data.find_first_not_of(" \t\r\n",i+1);
    if (i==std::string::npos || data[i]!='"') return {};
    std::string path;
    while (++i<data.size()) {
        char c=data[i];
        if (c=='"') return fromUtf8(path);
        if (c=='\\') {
            if (++i==data.size()) return {};
            c=data[i];
            if (c!='\\' && c!='/' && c!='"') return {};
        }
        path+=c;
    }
    return {};
}
struct Settings {
    Options hud{};
    l10n::Selection language;
    bool nativeUI=true;
    bool picture=true;
    bool garagePhotos=true;
    bool inspection=true;
    fs::path store, cache, photos, legacyPhotos;
    void read(const fs::path& mods) {
        const auto ini=mods/L"VehiclePreview.ini";
        auto field=[&](const wchar_t* key){
            std::wstring value(4096,L'\0');
            const auto n=GetPrivateProfileStringW(L"VehiclePreview",key,L"",value.data(),
                                                  static_cast<DWORD>(value.size()),ini.c_str());
            value.resize(n);
            return value;
        };
        auto integer=[&](const wchar_t* key,int initial,int low,int high) {
            const auto s=field(key);
            wchar_t* end=nullptr;
            const auto v=std::wcstol(s.c_str(),&end,10);
            return s.empty() || *end || v<low || v>high ? initial : static_cast<int>(v);
        };
        nativeUI=integer(L"NativeUI",1,0,1)!=0;
        hud.phone=integer(L"ScooterBros",1,0,1)!=0;
        hud.service=integer(L"Service",1,0,1)!=0;
        hud.rename=integer(L"Rename",1,0,1)!=0;
        hud.workshop=integer(L"StoredVehicles",1,0,1)!=0;
        hud.price=integer(L"SalePrice",1,0,1)!=0;
        hud.compare=integer(L"Compare",1,0,1)!=0;
        hud.pages=integer(L"DetailsPage",1,0,1)!=0;
        // Ignore deprecated Preview3D keys in existing configurations.
        picture=integer(L"Picture",1,0,1)!=0;
        inspection=integer(L"PreviewCamera",1,0,1)!=0;
        garagePhotos=integer(L"GaragePhotos",1,0,1)!=0;
        hud.trace=integer(L"Diagnostics",0,0,1)!=0;
        hud.scale=integer(L"Scale",100,75,135);
        hud.phoneX=integer(L"PhoneLeftMargin",5,2,60)/100.f;
        hud.shopX=1-integer(L"WorkshopRightMargin",5,2,60)/100.f;
        hud.centerY=integer(L"CenterY",49,10,90)/100.f;
        language.read(ini.c_str(),L"VehiclePreview");
        const auto game=field(L"GameFolder");
        const auto dir=game.empty() ? launcherDir(environment(L"APPDATA")/L"app.skuza.vodka"/L"launcher-config.json")
                                     : fs::path(game);
        if (dir.is_absolute()) store=dir/L"data"/L"ttdb"/L"ui"/L"ttdb_ui.ttpf";
        const auto local=environment(L"LOCALAPPDATA");
        if (local.is_absolute()) cache=local/L"VehiclePreview"/L"1.0.2.1";
        photos=mods/L"VehiclePreview"/L"Photos";
        // V1.0 looked up personal PNGs beside the provider. Keep them
        // discoverable on split installs, without moving or copying files.
        legacyPhotos.clear();
        const fs::path previous=modhost::folder(modhost::modulePath(GetModuleHandleW(L"ViceHook.dll")));
        if (previous.is_absolute() && previous.lexically_normal()!=mods.lexically_normal())
            legacyPhotos=previous/L"VehiclePreview"/L"Photos";
    }
};
} // namespace vp
