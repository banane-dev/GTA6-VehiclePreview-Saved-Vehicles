#pragma once
#include "bitmap.hpp"
#include "ratings.hpp"
#include <bit>
#include <cmath>
#include <atomic>

namespace vp::photo {
struct Box {
    float x0{1},y0{1},x1{},y1{};
    bool showroom{};
    bool include(float x,float y) {
        if (!(x>=0 && x<=1 && y>=0 && y<=1)) return false;
        x0=std::min(x,x0); x1=std::max(x,x1);
        y0=std::min(y,y0); y1=std::max(y,y1);
        return true;
    }
    bool stable(Box b) const {
        return showroom==b.showroom && std::abs(x0-b.x0)<.012f && std::abs(y0-b.y0)<.012f &&
               std::abs(x1-b.x1)<.012f && std::abs(y1-b.y1)<.012f;
    }
};
struct Rect {
    int x{},y{},w{},h{};
    explicit operator bool() const { return w>0 && h>0; }
};
// Work in physical client pixels. Fit the vehicle plus margin, move the
// crop at the edges rather than clipping the car or stretching the image.
inline Rect crop(Box b,int width,int height) {
    if (width<480 || height<270 || width>16384 || height>16384 ||
        !(b.x0>=0 && b.x0<b.x1 && b.x1<=1 && b.y0>=0 && b.y0<b.y1 && b.y1<=1)) return {};
    const float w=(b.x1-b.x0)*width,h=(b.y1-b.y0)*height;
    if (w<70 || h<52 || w>width*.85f || h>height*.80f) return {};
    const int size=std::min({width/2,height,static_cast<int>(std::ceil(1.13f*std::max(w*.5f,h)))});
    if (size<h || size*2<w) return {};
    const int x=static_cast<int>((b.x0+b.x1)*.5f*width)-size;
    int y=static_cast<int>((b.y0+b.y1)*.5f*height)-size/2;
    if (b.showroom) {
        // Leave at least 3% under the projected tire contact line and
        // spend surplus floor space on headroom for roof lights.
        const auto room=y+size-static_cast<int>(std::ceil(b.y1*height+size*.03f));
        y-=std::clamp(room,0,static_cast<int>(size*.047f));
    }
    return {std::clamp(x,0,width-2*size),std::clamp(y,0,height-size),2*size,size};
}
struct Vec {
    float x{},y{},z{},w{};
    bool sane() const { return std::abs(x)<50000 && std::abs(y)<50000 && std::abs(z)<3000; }
};
constexpr U64 position=0x6c660bb25792a0f9, speed=0x5acc207e04945aef, dimensions=0x2fab58182347222a;
constexpr U64 cameraAt=0x13d4be90acad1fda, forward=0xa44f6468dbed263f, screen=0x3374f13934af2850;
constexpr U64 gameplay=0xb7cb1bed799f158e, cutscene=0x5729033625eda6f2, fadedIn=0x0430b50dc8065bd9;
constexpr U64 occluded=0x7b9ba9dbebfe7717, cinematic=0xce552407408387f8;
template<class Api> bool supports(const Api& api) {
    for (U64 n:{position,speed,dimensions,cameraAt,forward,screen,gameplay,fadedIn,
                carNative::current,carNative::vehicle,carNative::model,
                carNative::registered,carNative::hasId,carNative::getId})
        if (!api.exists(n)) return false;
    return true;
}
template<class Api> Box bounds(const Api& api,Entity car,U64 model,bool scripted=false,float floorZ=NAN) {
    if (!car || !model || (!scripted && !api.read(gameplay)) || !api.read(fadedIn) ||
        (api.exists(cutscene) && api.read(cutscene)) ||
        (api.exists(cinematic) && api.read(cinematic)) ||
        (!scripted && api.exists(occluded) && api.read(occluded,car.a,car.b)) ||
        !(std::abs(api.template read<float>(speed,car.a,car.b))<.55f)) return {};
    const Vec eye=api.template read<Vec>(cameraAt);
    const Vec at=api.template read<Vec>(position,car.a,car.b,0);
    const Vec dir=api.template read<Vec>(forward,car.a,car.b);
    if (!eye.sane() || !at.sane() || !dir.sane()) return {};
    const float distance=std::hypot(eye.x-at.x,eye.y-at.y,eye.z-at.z);
    const float flat=std::hypot(dir.x,dir.y);
    if (distance<2.1f || distance>45.f || flat<.7f || flat>1.01f || std::abs(dir.z)>.65f) return {};
    alignas(16) Vec lo{},hi{};
    api.read(dimensions,model,reinterpret_cast<Addr>(&lo),reinterpret_cast<Addr>(&hi));
    if (!lo.sane() || !hi.sane() || hi.x<=lo.x || hi.y<=lo.y || hi.z<=lo.z ||
        hi.x-lo.x>20 || hi.y-lo.y>35 || hi.z-lo.z>12) return {};
    if (scripted && std::isfinite(floorZ)) {
        // Allow breathing room below the real contact patch, including
        // larger wheels and raised suspension absent from the model AABB.
        lo.z=std::min(lo.z,floorZ-at.z-.045f);
    }
    const float fx=dir.x/flat,fy=dir.y/flat;
    if (std::abs((eye.x-at.x)*fy-(eye.y-at.y)*fx)<(hi.x-lo.x)*.5f &&
        std::abs((eye.x-at.x)*fx+(eye.y-at.y)*fy)<(hi.y-lo.y)*.5f &&
        eye.z-at.z<hi.z+.3f) return {};
    Box box{}; box.showroom=scripted && std::isfinite(floorZ);
    for (float x:{lo.x,hi.x}) for (float y:{lo.y,hi.y}) for (float z:{lo.z,hi.z}) {
        const Vec point{at.x+x*fy+y*dir.x-z*fx*dir.z,
                        at.y-x*fx+y*dir.y-z*fy*dir.z,at.z+y*dir.z+z*flat};
        const auto cells=std::bit_cast<std::array<U64,2>>(point);
        alignas(16) float sx[4]{-1},sy[4]{-1};
        if (!api.read(screen,cells[0],cells[1],reinterpret_cast<Addr>(sx),reinterpret_cast<Addr>(sy)) ||
            !box.include(sx[0],sy[0])) return {};
    }
    // A wide chase camera can put the rider halfway outside a tight
    // projected rectangle. Preserve both the centre and the lower axle.
    if (!scripted && box.x0<.50f && box.x1>.50f) {
        const float span=std::max(.50f-box.x0,box.x1-.50f);
        box.x0=.50f-span;box.x1=.50f+span;
    }
    return box;
}
// A single private window capture session for a visible batch. Only a
// requested 2:1 crop is ever read on the worker. No game VM calls here.
bool capture(HWND window,Box b,ttpf::Picture& output) noexcept;
struct Feed {
    enum class State {off,opening,idle,requested,ready,failed};
    std::atomic<State> state{State::off};
    std::atomic<bool> stop{};
    std::atomic<U64> until{};
    HMODULE pin{};
    HWND window{};
    bool ok{};
    Box area{};
    ttpf::Picture image{};
    bool begin(HWND owner);
    void close() {
        stop=true;
        State failed=State::failed;
        state.compare_exchange_strong(failed,State::off);
    }
    bool request(Box box) {
        if (state!=State::idle || stop) return false;
        area=box;
        State idle=State::idle;
        return state.compare_exchange_strong(idle,State::requested);
    }
};
} // namespace vp::photo
