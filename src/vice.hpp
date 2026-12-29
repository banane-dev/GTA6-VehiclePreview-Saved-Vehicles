#pragma once
#include "focus.hpp"
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <Xinput.h>
#pragma comment(lib,"Xinput9_1_0.lib")

namespace vp {
struct Hook {
    void (*reg)(HMODULE,void(*)()){};
    void (*unreg)(HMODULE){};
    void (*wait)(DWORD){};
    void (*log)(const char*){};
    U32 (*build)(){};
    void* (*base)(){};
    BOOL (*exists)(U64){};
    void (*begin)(U64){};
    void (*push)(U64){};
    U64* (*call)(){};
    void (*rect)(float,float,float,float,U32){};
    void (*text)(const char*,float,float,float,U32,int){};
    int (*texture)(const char*){};
    void (*image)(int,float,float,float,float,float){};
    BOOL (*padState)(XINPUT_GAMEPAD*){};
    BOOL (*keyDown)(int){};

    template<class T> static bool load(HMODULE dll, const char* key, T& out) {
        const auto fn=GetProcAddress(dll,key);
        static_assert(sizeof(out)==sizeof(fn));
        std::memcpy(&out,&fn,sizeof(fn));
        return out!=nullptr;
    }
    bool bind(bool scanOnly=false) {
        HMODULE dll=GetModuleHandleW(L"ViceHook.dll");
        if (!dll) return false;
        load(dll,"getPadState",padState);
        load(dll,"keyIsDown",keyDown);
        const bool core=load(dll,"scriptRegister",reg) && load(dll,"scriptUnregister",unreg) &&
            load(dll,"scriptWait",wait) && load(dll,"logLine",log) &&
            load(dll,"getGameVersion",build) && load(dll,"getGameBase",base);
        if (!core) return false;
        if (!load(dll,"nativeExists",exists) || !load(dll,"nativeInit",begin) ||
            !load(dll,"nativePush64",push) || !load(dll,"nativeCall",call)) {
            exists=nullptr;
            return scanOnly;
        }
        bool drawing=load(dll,"drawRect",rect) && load(dll,"drawText",text);
        const bool textures=load(dll,"createTexture",texture) && load(dll,"drawImage",image);
        return scanOnly || (drawing && textures);
    }
    // ViceHook 0.3.4 predates getPadState and keyIsDown. Keep the legacy
    // input fallback local to the foreground game and observe only.
    bool foreground() const {
        DWORD pid=0;
        GetWindowThreadProcessId(GetForegroundWindow(),&pid);
        return pid==GetCurrentProcessId();
    }
    bool key(int vk) const {
        return keyDown ? keyDown(vk)!=FALSE : foreground() && (GetAsyncKeyState(vk)&0x8000);
    }
    WORD buttons() const {
        XINPUT_STATE state{};
        if (padState) return padState(&state.Gamepad) ? state.Gamepad.wButtons : 0;
        if (!foreground()) return 0;
        // Poll the connected pad each frame. Disconnected slots can be
        // expensive on Windows, so only check them on reconnect.
        static DWORD slot=XUSER_MAX_COUNT;
        static U64 retry{};
        if (slot<XUSER_MAX_COUNT && XInputGetState(slot,&state)==ERROR_SUCCESS) return state.Gamepad.wButtons;
        slot=XUSER_MAX_COUNT;
        const auto now=GetTickCount64();
        if (now<retry) return 0;
        retry=now+1000;
        for (DWORD i=0;i<XUSER_MAX_COUNT;++i) {
            if (XInputGetState(i,&state)!=ERROR_SUCCESS) continue;
            slot=i;
            return state.Gamepad.wButtons;
        }
        return 0;
    }
    template<class T=U32,class... A> T read(U64 id, A... args) const {
        begin(id);
        (push(static_cast<U64>(args)), ...);
        const auto result=call();
        T value{};
        if (result) std::memcpy(&value,result,sizeof(value));
        return value;
    }
};
namespace native {
constexpr U64 switching=0xad6886e212df34e0, black=0x20d007b80ab8d37f, fade=0x184772fffd0c6410;
constexpr U64 pedId=0x6471f11ff69d8a77, entityExists=0xd1f0e9882bd42914;
constexpr U64 phoneTask=0x7d0da88ad501ad08, language=0x397ca033246e825a;
constexpr U64 playerIndex=0x26a8372bb81c7a4f, playerHash=0x6bb683fc651cce47;
inline bool supported(const Hook& hook) {
    for (U64 n : {switching,black,fade,pedId,entityExists,phoneTask,language,playerIndex,playerHash})
        if (!hook.exists(n)) return false;
    return true;
}
} // namespace native

constexpr U32 stamp=1794606036, imageSize=0x0b06d000;
inline bool gameImage(Addr base) {
    if (base<0x10000 || base>0x800000000000ULL-imageSize) return false;
    const Heap module{base,imageSize};
    if (module.get<WORD>(base)!=IMAGE_DOS_SIGNATURE) return false;
    const auto offset=module.get<U32>(base+0x3c);
    if (offset<64 || offset>4096) return false;
    const auto pe=module.get<IMAGE_NT_HEADERS64>(base+offset);
    return pe.Signature==IMAGE_NT_SIGNATURE && pe.FileHeader.Machine==IMAGE_FILE_MACHINE_AMD64 &&
        pe.FileHeader.TimeDateStamp==stamp && pe.OptionalHeader.Magic==IMAGE_NT_OPTIONAL_HDR64_MAGIC &&
        pe.OptionalHeader.SizeOfImage==imageSize;
}
inline Heap storyHeap(Addr base) {
    const Heap image{base,imageSize};
    const Heap h{image.get<Addr>(base+0xabce178),image.get<Addr>(base+0xabce1b0)};
    if (!h.good()) return {};
    for (Addr p=h.start; p<h.start+h.bytes;) {
        MEMORY_BASIC_INFORMATION region{};
        if (VirtualQuery(reinterpret_cast<const void*>(p),&region,sizeof(region))!=sizeof(region) ||
            region.State!=MEM_COMMIT || (region.Type!=MEM_PRIVATE && region.Type!=MEM_MAPPED) ||
            (region.Protect!=PAGE_READWRITE && region.Protect!=PAGE_WRITECOPY)) return {};
        const auto end=reinterpret_cast<Addr>(region.BaseAddress)+region.RegionSize;
        if (end<=p) return {};
        p=end;
    }
    return h;
}

inline float windowAspect() {
    HWND h=nullptr;
    while ((h=FindWindowExW(nullptr,h,L"sgaWindowClass",nullptr))!=nullptr) {
        DWORD pid=0;
        RECT rc{};
        if (GetWindowThreadProcessId(h,&pid) && pid==GetCurrentProcessId() && GetClientRect(h,&rc) &&
            rc.right>=320 && rc.bottom>=200) return static_cast<float>(rc.right)/rc.bottom;
    }
    return 16.f/9.f;
}
} // namespace vp
