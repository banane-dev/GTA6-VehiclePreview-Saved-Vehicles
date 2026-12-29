#pragma once
#include "surface.hpp"
#include <bit>
#include <cmath>
#include <cstdio>

namespace vp::photo {
// Stage one daylight change per covered album. The clock isn't paused and
// weather persistence, the weather timer and other mods' freezes stay alone.
struct Daylight {
    static constexpr U64 hours=0x3d4e6e6637d30df7,minutes=0x47dc2440b1e9ddce,seconds=0x9d4a0f7f49efe541;
    static constexpr U64 setTime=0x04d21127c5ad3a60,getWeather=0xcbd0eb0df539864d,setWeather=0x5e2192a205c1c357;
    static constexpr U32 sunny=0x57f53c65; // AM_Sunny
    struct Sky {
        U32 from{},to{};
        float mix{};
        bool valid() const {
            return from && to && from!=UINT32_MAX && to!=UINT32_MAX && mix>=0 && mix<=1;
        }
    };
    struct Snapshot {
        U32 h{},m{},s{};
        Sky sky{};
        bool valid() const { return h<24 && m<60 && s<60 && sky.valid(); }
    } saved{};
    HWND owner{};
    bool tried{},reported{};

    // ViceHook 0.3.4 has no game-thread unload callback. Four scalar
    // window properties survive an Insert reload within this game process.
    // No DLL pointers, files or native calls from DllMain.
    static constexpr const wchar_t* fields[]={L"VP.Photo.From",L"VP.Photo.To",L"VP.Photo.Blend",L"VP.Photo.Time"};
    static void forget(HWND window) {
        for (auto key:fields) RemovePropW(window,key);
    }
    static bool remember(HWND window,const Snapshot& snap) {
        const U32 values[]={snap.sky.from,snap.sky.to,std::bit_cast<U32>(snap.sky.mix),
                            snap.h*3600+snap.m*60+snap.s};
        for (size_t i=0;i<4;i++) {
            if (!SetPropW(window,fields[i],reinterpret_cast<HANDLE>(Addr(values[i])+1))) {
                forget(window);return false;
            }
        }
        return true;
    }
    template<class Api> static bool supported(const Api& api) {
        for (auto f:{hours,minutes,seconds,setTime,getWeather,setWeather}) if (!api.exists(f)) return false;
        return true;
    }
    template<class Api> static Snapshot read(const Api& api) {
        alignas(16) U32 a[4]{},b[4]{};
        alignas(16) float blend[4]{-1.f};
        api.read(getWeather,Addr(a),Addr(b),Addr(blend));
        return {api.read(hours),api.read(minutes),api.read(seconds),{*a,*b,*blend}};
    }
    template<class Api> static void restore(const Api& api,const Snapshot& snap,HWND window) {
        api.read(setTime,snap.h,snap.m,snap.s,0);
        api.read(setWeather,snap.sky.from,snap.sky.to,std::bit_cast<U32>(snap.sky.mix),0);
        forget(window);
        const auto result=read(api);
        char line[204]{};
        std::snprintf(line,sizeof(line),"VehiclePreview: daylight released. Clock %02u:%02u:%02u, weather %08X->%08X %.3f. Requested %02u:%02u:%02u %08X->%08X %.3f.",
            result.h,result.m,result.s,result.sky.from,result.sky.to,result.sky.mix,
            snap.h,snap.m,snap.s,snap.sky.from,snap.sky.to,snap.sky.mix);
        api.log(line);
    }
    template<class Api> static void recover(const Api& api,HWND window) {
        if (!window || !GetPropW(window,fields[3]) || !supported(api)) return;
        auto get=[&](int i){return static_cast<U32>(reinterpret_cast<Addr>(GetPropW(window,fields[i]))-1);};
        const U32 t=get(3);
        Snapshot snap{t/3600,t/60%60,t%60,{get(0),get(1),std::bit_cast<float>(get(2))}};
        if (snap.valid()) restore(api,snap,window);
        else forget(window);
    }
    template<class Api> void begin(const Api& api,HWND window) {
        if (tried || !window) return;
        tried=true;
        if (!supported(api) || !(saved=read(api)).valid() || !remember(window,saved)) {
            api.log("VehiclePreview: daylight snapshot unavailable. Retaining clock and weather, using showroom lights.");
            return;
        }
        owner=window;
        api.read(setTime,13,0,0,0);
        api.read(setWeather,sunny,sunny,0,0);
        char line[150]{};
        std::snprintf(line,sizeof(line),"VehiclePreview: daylight requested. Saved %02u:%02u:%02u %08X->%08X %.3f.",
            saved.h,saved.m,saved.s,saved.sky.from,saved.sky.to,saved.sky.mix);
        api.log(line);
    }
    template<class Api> void check(const Api& api) {
        if (!owner || reported) return;
        const auto actual=read(api);
        char line[135]{};
        std::snprintf(line,sizeof(line),"VehiclePreview: showroom clock %02u:%02u:%02u weather %08X->%08X %.3f.",
            actual.h,actual.m,actual.s,actual.sky.from,actual.sky.to,actual.sky.mix);
        api.log(line);reported=true;
    }
    template<class Api> void close(const Api& api) {
        if (owner) restore(api,saved,owner);
        *this={};
    }
};
} // namespace vp::photo
