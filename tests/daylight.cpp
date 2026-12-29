#include "daylight.hpp"
#include <cassert>
#include <limits>
using namespace vp;
using Sun=photo::Daylight;

struct SkyTest {
    mutable Sun::Snapshot state{23,58,39,{0xb350eae8,0x04abcd01,.65f}};
    mutable int times{},skies{},logs{};
    bool unsupported{};
    bool exists(U64 id) const {return !unsupported || id!=Sun::getWeather;}
    void log(const char*) const {++logs;}
    template<class... A> U32 read(U64 id,A... args) const {
        U64 a[5]={static_cast<U64>(args)...};
        if (id==Sun::getWeather) {
            *reinterpret_cast<U32*>(a[0])=state.sky.from;
            *reinterpret_cast<U32*>(a[1])=state.sky.to;
            *reinterpret_cast<float*>(a[2])=state.sky.mix;
        } else if (id==Sun::setWeather) {
            assert(a[3]==0);
            state.sky={U32(a[0]),U32(a[1]),std::bit_cast<float>(U32(a[2]))};++skies;
        } else if (id==Sun::setTime) {
            assert(a[3]==0);
            state.h=U32(a[0]);state.m=U32(a[1]);state.s=U32(a[2]);++times;
        } else if (id==Sun::hours) return state.h;
        else if (id==Sun::minutes) return state.m;
        else if (id==Sun::seconds) return state.s;
        else assert(false);
        return 0;
    }
};
int main() {
    // Message-only window to exercise the exact reload journal.
    auto w=CreateWindowExW(0,L"STATIC",L"",0,0,0,0,0,HWND_MESSAGE,nullptr,nullptr,nullptr);
    assert(w);
    for (bool reload:{false,true}) for (bool midnight:{false,true}) {
        SkyTest api{};
        if (midnight) api.state={0,0,0,{0x352,0x675,0}};
        const auto initial=api.state;
        Sun session;
        session.begin(api,w);
        for (int i=0;i<10;++i) {
            session.begin(api,w); session.check(api);
            assert(api.state.h==13 && api.state.m==0 && api.state.s==0 && api.state.sky.from==Sun::sunny);
        }
        assert(api.times==1 && api.skies==1);
        api.state.m=4; // simulated elapsed game minutes
        if (reload) { session={};Sun::recover(api,w); }
        session.close(api);session.close(api);Sun::recover(api,w);
        assert(api.skies==2 && api.times==2);
        const auto after=api.state;
        assert(after.h==initial.h && after.m==initial.m && after.s==initial.s);
        assert(after.sky.from==initial.sky.from && after.sky.to==initial.sky.to && after.sky.mix==initial.sky.mix);
        for (auto k:Sun::fields) assert(!GetPropW(w,k));
    }
    for (int i=0;i<4;i++) {
        SkyTest api{};
        if (i==0) api.unsupported=true;
        if (i==1) api.state.h=24;
        if (i==2) api.state.sky.from=0;
        if (i==3) api.state.sky.mix=std::numeric_limits<float>::quiet_NaN();
        Sun session;session.begin(api,w);session.close(api);
        assert(!api.times && !api.skies);
    }
    DestroyWindow(w);
    puts("Daylight: single change per batch, exact time + weather blend restore, abort, reload, invalid snapshot passed.");
}
