#pragma once
#include "vice.hpp"
#include <atomic>
#include <memory>
#include <vector>


namespace vp::surface {
inline HWND foreground() {
    HWND h=GetForegroundWindow();
    DWORD pid=0;
    RECT rc{};
    if (!h || !GetWindowThreadProcessId(h,&pid) || pid!=GetCurrentProcessId() ||
        !IsWindowVisible(h) || IsIconic(h) || GetWindow(h,GW_OWNER) ||
        !GetClientRect(h,&rc) || rc.right<640 || rc.bottom<360) return nullptr;
    return h;
}
// Only the visible game client supplies display dimensions. A separate
// ViceHook overlay can stay on top while another app receives input. Never
// use the cached window for a camera or a frame grab.
inline HWND display() {
    static HWND game{};
    if (auto h=foreground()) game=h;
    DWORD pid{};
    if (!game || !GetWindowThreadProcessId(game,&pid) || pid!=GetCurrentProcessId() ||
        !IsWindowVisible(game) || IsIconic(game) || GetWindow(game,GW_OWNER)) return nullptr;
    return game;
}
struct Session {
    HWND owner{};
    U64 previous{};
    bool initialized{},active{};
    enum class Event {steady,lost,restored};
    Event poll(HWND w,bool paused,U64 now) {
        const bool current=w && !paused;
        const bool gap=previous && now>previous+1100;
        Event event=Event::steady;
        if (initialized) {
            if (active && !current) event=Event::lost;
            if (current && (!active || w!=owner || gap)) event=Event::restored;
        }
        owner=w;active=current;initialized=true;previous=now;
        return event;
    }
};
// The captured window uses physical pixels, even if the script thread
// has inherited a different DPI context from the host.
inline bool size(HWND window,RECT& rc) {
    const auto old=SetThreadDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);
    const bool ok=window && GetClientRect(window,&rc) && rc.right>0 && rc.bottom>0;
    if (old) SetThreadDpiAwarenessContext(old);
    return ok;
}
} // namespace vp::surface
