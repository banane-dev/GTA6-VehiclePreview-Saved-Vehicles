#pragma once
#include "recorder.hpp"
namespace garage_test {
using namespace vp::photo;
struct Camera {
    Vec eye{0,-7,2},facing{0,1,0};
    float velocity{};
    U64 blocked{};
    bool cut{};
    bool exists(U64 n) const { return n!=blocked; }
    template<class T=U32,class... A> T read(U64 n,A...args) const {
        const std::array<U64,sizeof...(A)> a{static_cast<U64>(args)...};
        if constexpr(std::is_same_v<T,Vec>) {
            if (n==cameraAt) return eye;
            if (n==forward) return facing;
            CHECK(n==position && a.size()==3 && !a[2]); return {};
        } else if constexpr(std::is_same_v<T,float>) {
            CHECK(n==speed); return velocity;
        } else {
            if (n==screen) {
                CHECK(a.size()==4);
                const auto point=std::bit_cast<Vec>(std::array{a[0],a[1]});
                *reinterpret_cast<float*>(a[2])=.5f+point.x*.125f;
                *reinterpret_cast<float*>(a[3])=.65f-point.z*.185f+point.y*.022f;
                return 1;
            }
            if (n==dimensions) {
                CHECK(a.size()==3 && a[0]==emerus);
                *reinterpret_cast<Vec*>(a[1])={-1,-2,-.4f};
                *reinterpret_cast<Vec*>(a[2])={1,2,1.3f};
                return 0;
            }
            return n==gameplay || n==fadedIn || (n==cutscene && cut);
        }
    }
};
struct OnFoot : Camera {
    Addr list{};
    Entity last{};
    Vec player{-2.6f,-4,0};
    bool covered{},owner=true;
    template<class T=U32,class... A> T read(U64 n,A...args) const {
        const std::array<U64,sizeof...(A)> a{static_cast<U64>(args)...};
        if constexpr(std::is_same_v<T,Entity>) {
            CHECK(n==carNative::previous);return last;
        } else if constexpr(std::is_same_v<T,U64>) {
            CHECK(n==carNative::model); return emerus;
        } else if constexpr(std::is_same_v<T,U32>) {
            if (n==nearby) {CHECK(a.size()==3);*reinterpret_cast<Addr*>(a[2])=list;return 0;}
            if (n==carNative::getId) return road;
            if (n==carNative::hasId) return owner && a[0]==45;
            if (n==carNative::registered || n==carNative::exists || n==carNative::vehicle ||
                n==visible || n==onScreen) return 1;
            if (n==occluded) return covered;
            return Camera::read<T>(n,args...);
        } else {
            if constexpr(std::is_same_v<T,Vec>) if (n==position && a[0]==256) return player;
            return Camera::read<T>(n,args...);
        }
    }
};
inline void run() {
    const Entity own{45,83};
    Camera api{};
    alignas(16) std::array<unsigned char,4096> buf{};
    Heap heap{Addr(buf.data()),buf.size()};
    const Addr list=heap.start+104;
    const auto put=[](Addr at,auto val){std::memcpy(reinterpret_cast<void*>(at),&val,sizeof(val));};
    put(list+16,U64(3));put(list+40,own);put(list+56,own);put(list+72,Entity{133,81});
    OnFoot observer{};
    observer.list=list;
    Entity ped{256,53};
    CHECK(parkedInView(observer,heap,ped,false)==own);
    observer.owner=false;CHECK(!parkedInView(observer,heap,ped,true));
    observer.owner=true;observer.covered=true;CHECK(!parkedInView(observer,heap,ped,false));
    observer.covered=false;observer.cut=true;CHECK(!parkedInView(observer,heap,ped,true));
    observer.cut=false;observer.velocity=5;CHECK(!parkedInView(observer,heap,ped,false));
    observer.velocity=0;observer.player={0,-4,0};CHECK(!parkedInView(observer,heap,ped,false));
    CHECK(parkedInView(observer,heap,ped,true)==own);
    observer.last=own;observer.blocked=nearby;observer.player={3,-4,0};
    CHECK(parkedInView(observer,heap,ped,false)==own);
    LocalCars visibleCars{};
    visibleCars.add(own);visibleCars.append(heap,list);
    CHECK(visibleCars.count==2 && visibleCars.cars[1].a==133);
    visibleCars={};
    put(list+16,U64(1024));visibleCars.append(heap,list);
    CHECK(!visibleCars.count);
    put(list+16,U64(256));visibleCars.append(heap,list);
    CHECK(!visibleCars.count);
    put(list+16,U64(1));visibleCars.append(heap,list+3);
    CHECK(!visibleCars.count);
    CHECK(seen(Box{.3f,.25f,.7f,.72f}) && !seen(Box{.3f,.29f,.33f,.34f}));
    CHECK(!seen(Box{.15f,-.2f,.7f,.72f}) && !seen(Box{.15f,.2f,1.f,.72f}));
    CHECK(rating(Box{.3f,.25f,.7f,.72f})>rating(Box{.4f,.3f,.62f,.60f}));
    CHECK(!goodAngle(api,own));
    api.eye={6,4,2}; CHECK(goodAngle(api,own));
    api.eye={0,-7,2};
    CHECK(supports(api));
    api.blocked=screen; CHECK(!supports(api)); api.blocked=0;
    const auto box=bounds(api,own,emerus);
    CHECK(box.x0==.375f && box.x1==.625f);
    for (auto [w,h]:std::array<std::pair<int,int>,5>{{{1280,720},{1920,1080},{2560,1440},{3440,1440},{3840,2160}}}) {
        for (auto b:{box,Box{.03f,.35f,.48f,.78f},Box{.41f,.59f,.88f,.99f}}) {
            const auto r=crop(b,w,h);
            CHECK(r && r.x>=0 && r.y>=0 && r.x+r.w<=w && r.y+r.h<=h && r.w==2*r.h);
            CHECK(r.x<=b.x0*w && r.x+r.w>=b.x1*w && r.y<=b.y0*h && r.y+r.h>=b.y1*h);
        }
    }
    const auto rejected=[&]{return !crop(bounds(api,own,emerus),2560,1440);};
    api.eye={0,.2f,.3f}; CHECK(rejected());
    api.eye={0,-7,2}; api.velocity=2; CHECK(rejected());
    api.velocity=0; api.cut=true; CHECK(rejected());
    api.cut=false; api.facing.x=NAN; CHECK(rejected());
    CHECK(!crop({.5f,.5f,.51f,.51f},1280,720));
    CHECK(!crop({.1f,.1f,1.1f,.5f},1280,720));
    const auto car=vehicle(emerus,road),other=vehicle(emerus,rider);
    Recorder r;
    r.job.key=car; r.job.entity=own; r.job.area=box;
    const HWND w=reinterpret_cast<HWND>(123);
    r.job.window=w; r.deadline=200;
    CHECK(r.stillValid(w,own,car,box,112));
    CHECK(!r.stillValid(w,own,other,box,112));
    CHECK(!r.stillValid(w,own,car,box,207));
    CHECK(!r.stillValid(w,Entity{45,84},car,box,112));
    CHECK(!r.stillValid(nullptr,own,car,box,112));
    CHECK(!r.stillValid(w,own,car,{.04f,.5f,.8f,.9f},112));
    r.leave(); CHECK(!r.stillValid(w,own,car,box,112));
    struct Textures {
        int n{};
        int texture(const char* file) {
            const auto path=fromUtf8(file);
            if (path.ends_with(L".png")) return 500;
            CHECK(path.ends_with(L"2DA4F125-9132B1FA6B156C7C.bmp"));
            return ++n;
        }
        void log(const char*) {}
    } textures;
    Photos photos;
    Settings s;
    s.cache=fs::absolute(L"build/test-ini/garage-test");
    s.photos=s.cache/L"no-overrides";
    const auto saved=garagePath(s,car);
    CHECK(saved!=garagePath(s,other) && saved!=garagePath(s,vehicle(sanchez,road)));
    CHECK(garagePath(s,{}).empty());
    fs::create_directories(saved.parent_path());
    const ttpf::Picture tile{512,256,std::vector<U32>(512*256,0xff459dc2)};
    CHECK(savePicture(saved,tile));
    CHECK(fs::file_size(saved)==54+512*256*4);
    const auto get=[&](const Vehicle& v){return photos.select(s,v,*v.resolve(),95,textures);};
    const auto pic=get(car);
    CHECK(pic.personal && pic.id==1);
    CHECK(!get(other).personal && get(car).id==1);
    CHECK(!get(vehicle(sanchez,road)).personal);
    photos.updated(car); CHECK(get(car).id==2);
    s.photos=fs::absolute(L"build/test-ini/photos");
    photos.hide(); CHECK(get(car).id==500);
}
} // namespace garage_test
