#pragma once
#include "ratings.hpp"
#include "dealership.hpp"
#include <cstdio>
#include <bit>
#include <cmath>
#include <algorithm>

namespace vp::studio {
// Story Mode, 1.0.2.1. The calls below operate on a private display copy.
// There is deliberately no add/update/remove-stored-vehicle native here.
constexpr U64 makeSetup=0x07f708582ffba237, fits=0x68495dfa15517d68;
constexpr U64 applyParts=0x6641a3e95c5a9bcf, applyState=0x0bd67fb8d7739376;
constexpr U64 position=0x6c660bb25792a0f9, speed=0x5acc207e04945aef, dimensions=0x2fab58182347222a;
constexpr U64 freeze=0x294e68ab82610485, collide=0xf6bac47309907df6, visible=0x37b27ed0e86b4b03;
constexpr U64 erase=0x73b58f071df56f62, protect=0x3bd903475a3c78c9, occupied=0x8832864da60c0e9a;
constexpr U64 eraseEntity=0x42e65b68b32c7387;
constexpr U64 newCam=0x15b993b9a8320786, hasCam=0x89b028fbeac52ba8, freeCam=0x2802aebab1981f49;
constexpr U64 setCam=0x611b6219061182be, pointCam=0xe3c5bf3d6b74c6cb, setFov=0x77262bd6d89991a6;
constexpr U64 activate=0x9ec7ff3778d6a435, scriptCams=0x1b6bd1b0ccd7ee98, rendering=0x3ac92c60bbea0759;
constexpr U64 gameplay=0xb7cb1bed799f158e, cutscene=0x5729033625eda6f2, fadedIn=0x0430b50dc8065bd9;
constexpr U64 cameraAt=0x13d4be90acad1fda, forward=0xa44f6468dbed263f, dead=0x18afb44582a4e077;
constexpr U64 playerPed=0x6471f11ff69d8a77;
constexpr U32 scripted=0x019286a9; // DEFAULT_SCRIPTED_CAMERA

constexpr U64 ground=0x9ce61954d5d63565,probe=0x5ce1aa79c886f927,probeResult=0xaef704e212175383;
constexpr U64 required[] = {
    ground,probe,probeResult,dimensions,occupied,carNative::registered,carNative::hasId,carNative::getId,
    carNative::exists, carNative::current, carNative::model, carNative::vehicle,
    position, speed, freeze, collide, visible, erase, makeSetup, fits, applyParts, applyState,
    newCam, hasCam, freeCam, setCam, pointCam, setFov, activate, scriptCams, rendering, gameplay,
    cameraAt, fadedIn, dead
};
struct Config {
    int mode=1; // 0 off, 1 automatic when stationary, 2 manual
    int delay=850, rotate=0;
    bool booth{};
    unsigned attempt{};
};
enum class Status { off, manual, parked, waiting, live, unavailable, noRecord, failed };
struct Key {
    U64 model{};
    U32 record{}, saved{}, variant{}, owner{};
    static Key of(const Vehicle& v) { return {v.model,v.id,v.saveKey,v.variant,v.owner}; }
    bool operator==(const Key&) const = default;
    explicit operator bool() const {
        return model && model!=UINT64_MAX && record && record!=UINT32_MAX && saved && saved!=UINT32_MAX;
    }
};
static_assert(offsetof(Vehicle,saveKey)==0x34);

// Vectors occupy two VM cells. Only spawnVehicle takes the vector by value.
#pragma pack(push,1)
struct Vec {
    float x{},y{},z{},w{};
    U64 xy() const { return std::bit_cast<U64>(std::array{x,y}); }
    U32 last() const { return std::bit_cast<U32>(z); }
    bool sane() const { return std::abs(x)<50000 && std::abs(y)<50000 && std::abs(z)<3000; }
    float squared(Vec p) const {
        return (x-p.x)*(x-p.x)+(y-p.y)*(y-p.y)+(z-p.z)*(z-p.z);
    }
};
#pragma pack(pop)
static_assert(sizeof(Vec)==16);
struct Bounds {
    Vec lo{},hi{};
    bool good() const {
        const float width=hi.x-lo.x,length=hi.y-lo.y,height=hi.z-lo.z;
        return width>.14f && width<50 && length>.4f && length<60 && height>.2f && height<25 &&
               lo.squared({})<3600 && hi.squared({})<3600;
    }
};
struct Shot {
    Vec eye{},target{};
    static constexpr float fov=31.f,pitch=.17f;
};

// Angle is relative to the actual forward vector of the display vehicle.
// Fit all eight corners without changing the model scale or the player's FOV.
inline Shot compose(Vec origin,Vec front,Bounds b,float angle,float aspect,float aperture,float fov=Shot::fov) {
    if (!b.good()) b={{-1.10f,-2.75f,-.65f},{1.10f,2.75f,1.35f}};
    if (!(aspect>.6f && aspect<6)) aspect=16.f/9.f;
    float len=std::hypot(front.x,front.y);
    if (!(len>.5f && len<1.5f)) { front={0,1,0}; len=1; }
    const float fx=front.x/len,fy=front.y/len;
    const float cx=(b.hi.x+b.lo.x)*.5f,cy=(b.hi.y+b.lo.y)*.5f;
    const Vec target{origin.x+fy*cx+fx*cy,origin.y-fx*cx+fy*cy,origin.z+(b.hi.z+b.lo.z)*.5f};
    const float a=std::sin(angle),c=std::cos(angle);
    const float up=std::sin(Shot::pitch),flat=std::cos(Shot::pitch);
    const float tv=std::tan(fov*.00872664626f);
    const float horizontal=tv*aspect*std::clamp(aperture,.14f,.55f),vertical=tv*.57f;
    float dist=1.5f;
    for (float x : {b.lo.x-cx,b.hi.x-cx}) for (float y : {b.lo.y-cy,b.hi.y-cy})
        for (float z : {b.lo.z+origin.z-target.z,b.hi.z+origin.z-target.z}) {
            const float along=x*a+y*c;
            const float half=(std::max)(std::abs(x*c-y*a)/horizontal,std::abs(z*flat-along*up)/vertical);
            dist=(std::max)(dist,half+along*flat+z*up);
        }
    dist*=1.08f;
    return {{target.x+(a*fy+c*fx)*flat*dist,target.y+(c*fy-a*fx)*flat*dist,
             target.z+dist*up},target};
}

// Use a level part of the already loaded world. Keep the vehicle and its
// lens clear of walls and traffic, leaving the player and traffic alone.
template<class Api>
bool groundAt(const Api& api,Vec p,float& height) {
    alignas(16) float floor[4]{};
    alignas(16) Vec normal{};
    p.z+=4.f;
    if (!(api.read(ground,p.xy(),p.last(),Addr(floor),Addr(&normal))&255) ||
        !std::isfinite(*floor) || std::abs(*floor-(p.z-4.f))>3.7f ||
        !(normal.z>.96f && normal.z<1.04f)) return false;
    height=*floor;return true;
}
template<class Api>
bool clearLine(const Api& api,Vec a,Vec b,Entity ignore,bool lens=false) {
    // Floor probes must hit a solid support. A lens also cares about leaves,
    // glass and objects that don't participate in vehicle collisions.
    const auto h=api.read(probe,a.xy(),a.last(),b.xy(),b.last(),lens?511:31,ignore.a,ignore.b,lens?0:4);
    if (!h) return false;
    alignas(16) U64 hit[2]{~U64{},0};
    alignas(16) Vec at{},normal{};
    alignas(16) Entity other{};
    return api.read(probeResult,h,Addr(hit),Addr(&at),Addr(&normal),Addr(&other),1)==2 && U32(hit[0])==0;
}
// Prefer one level, dry forecourt for the entire album. A changed vehicle
// size, traffic or a retry can invalidate it. Never clear or move world props.
constexpr U64 onRoad=0x03ac94f6eda40b54,waterLevel=0x5d9d3fc0230c96f5;
struct Site {
    Vec groundPoint{};
    float view{};
    bool valid{};
};
template<class Api>
bool sight(const Api& api,Vec eye,Vec center,Vec front,const Bounds& box,Entity ignore) {
    if (!clearLine(api,eye,center,ignore)) return false;
    // A clear ray to the centre alone misses bollards, parked cars and walls
    // covering the front or the back of the vehicle. Check both axles as well.
    const float h=(box.hi.z-box.lo.z)*.5f;
    const float dx=(box.hi.x-box.lo.x)*.46f,dy=(box.hi.y-box.lo.y)*.45f;
    for (float x:{-dx,dx}) for (float y:{-dy,dy}) {
        Vec corner{center.x+front.y*x+front.x*y,center.y-front.x*x+front.y*y,
                   center.z-h+std::min(.34f,h*.65f)};
        if (!clearLine(api,eye,corner,ignore)) return false;
    }
    return true;
}
template<class Api>
bool location(Api& api,Entity ped,U64 model,Vec from,Vec& at,float& view,float aspect,float aperture,
              Site& site,unsigned attempt) {
    alignas(16) Bounds b{};
    api.read(dimensions,model,Addr(&b.lo),Addr(&b.hi));
    if (!b.good() || b.hi.y-b.lo.y>9.f || b.hi.x-b.lo.x>3.7f ||
        b.hi.z-b.lo.z>4.1f || std::abs(b.lo.z)>2.6f) return false;
    auto front=api.template read<Vec>(forward,ped.a,ped.b);
    const auto start=std::atan2(front.x,front.y)+3.14159265f;
    const auto dx=std::max(std::abs(b.lo.x),std::abs(b.hi.x));
    const auto dy=std::max(std::abs(b.lo.y),std::abs(b.hi.y));
    struct Candidate { Vec p;float penalty;bool reuse; };
    std::array<Candidate,29> spots{};
    size_t count{};
    const bool roads=api.exists(onRoad),water=api.exists(waterLevel);
    const auto previous=site;
    site={};
    for (int j=-1;j<28;++j) {
        Vec p{};
        if (j<0) {
            if (attempt || !previous.valid || previous.groundPoint.squared(from)>42.f*42.f) continue;
            p=previous.groundPoint;p.z=from.z;
        } else {
            const float angle=start+(j%10)*2.39996323f+(j/10)*.381966f+attempt*1.17f;
            const float radius=j<10?20.f:j<20?28.f:35.f;
            p={from.x+std::sin(angle)*radius,from.y+std::cos(angle)*radius,from.z};
        }
        float z{};
        if (!groundAt(api,p,z)) continue;
        p.z=z;
        if (water) {
            alignas(16) float level[4]{};
            if ((api.read(waterLevel,p.xy(),p.last(),Addr(level))&255) && *level>z+.03f) continue;
        }
        const bool inTraffic=roads && (api.read(onRoad,p.xy(),p.last(),ped.a,ped.b)&255);
        const float penalty=(inTraffic?20.f:0.f)+std::abs(from.z-z)*.12f+float(j+1)*.025f;
        spots[count++]={p,j<0?-1.f:penalty,j<0};
        // Check a few quiet alternatives before falling back to a clear road.
        if (j>=10 && count>=8 && !inTraffic) break;
    }
    std::stable_sort(spots.begin(),spots.begin()+count,[](const Candidate& a,const Candidate& b) {
        return a.penalty<b.penalty;
    });
    Site spare{};
    auto choose=[&](Site s) {
        site=s;at=s.groundPoint;at.z+=.015f-b.lo.z;view=s.view;
        return true;
    };
    for (size_t j=0;j<count;++j) {
        const auto p=spots[j].p;
        const float z=p.z;
        float slope=0.f;
        for (auto off:{Vec{dx,dy,0},Vec{-dx,dy,0},Vec{dx,-dy,0},Vec{-dx,-dy,0}}) {
            float other{};
            if (!groundAt(api,{p.x+off.x,p.y+off.y,p.z},other)) {slope=10.f;break;}
            slope=std::max(slope,std::abs(other-z));
        }
        if (slope>.17f) continue;
        const float x=dx+.48f,y=dy+.55f;
        Vec a{p.x-x,p.y-y,z+.57f},c{p.x+x,p.y+y,z+.57f};
        if (!clearLine(api,a,c,ped) || !clearLine(api,{a.x,c.y,a.z},{c.x,a.y,c.z},ped) ||
            !clearLine(api,{p.x,p.y,z+.15f},{p.x,p.y,z+std::max(2.7f,b.hi.z-b.lo.z+.4f)},ped)) continue;
        const Vec base{p.x,p.y,z-b.lo.z+.015f};
        const float side=spots[j].reuse?previous.view:(attempt%2?-.96f:.96f);
        for (float look:{side,-side}) {
            const auto shot=compose(base,{0,1,0},b,look,aspect,aperture);
            if (shot.eye.squared(from)<36.f || !sight(api,shot.eye,shot.target,{0,1,0},b,ped)) continue;
            Site choice{p,look,true};
            // Leave room beyond the car for a natural background. If the
            // only available spot has a wall behind it, keep that as a spare.
            const Vec back{p.x-std::sin(look)*(dy+3),p.y-std::cos(look)*(dy+3),z+1.f};
            if (slope<.085f && clearLine(api,shot.target,back,ped)) return choose(choice);
            if (!spare.valid) spare=choice;
        }
        if (spare.valid && j>=5) break;
    }
    return spare.valid && choose(spare);
}

inline Vec headingVector(float heading) {
    return {-std::sin(heading),std::cos(heading),0.f};
}
inline Vec relative(Vec at,Vec front,float right,float ahead,float up=0.f) {
    return {at.x+front.y*right+front.x*ahead,at.y-front.x*right+front.y*ahead,at.z+up};
}

// Check the whole projected silhouette, including a margin either side
// of the bumpers. A central ray and the four low rays miss tall leaves
// silhouetted against the hood, as well as props close to the camera.
template<class Api>
bool showroomView(const Api& api,Vec eye,Vec center,Vec front,const Bounds& box,Entity ignore) {
    if (!sight(api,eye,center,front,box,ignore)) return false;
    const auto dx=center.x-eye.x,dy=center.y-eye.y,d=std::hypot(dx,dy);
    if (!(d>1.f)) return false;
    const Vec axis{dx/d,dy/d};
    const auto span=(std::abs(axis.x*front.x+axis.y*front.y)*(box.hi.x-box.lo.x)+
                     std::abs(axis.y*front.x-axis.x*front.y)*(box.hi.y-box.lo.y))*.56f+.16f;
    const float half=(box.hi.z-box.lo.z)*.5f;
    for (float u:{-1.f,1.f,-.5f,.5f,0.f}) {
        for (float v:{0.f,.94f,-.79f}) {
            if (!clearLine(api,eye,relative(center,axis,span*u,0,half*v),ignore,true)) return false;
        }
    }
    return true;
}

// Pin just the dealership. One support plane, heading and side per album.
// Never move the player or redirect the global gameplay camera's stream focus.
struct Showroom {
    static constexpr Vec anchor{dealer::x,dealer::y,dealer::z};
    static constexpr U64 interior=0xa3b96f8f322c9361,valid=0xa6086093fe83e4ce,
        pin=0x4097fe9742c2cc15,unpin=0x7eb09faaf802e5f4,ready=0x2ba240376bea9f2d,
        collision=0x9d5fcc36f5c8df0e;
    static constexpr U64 loading=0x3888a0d530ba20af,startLoad=0x40d0e830aec0755a,stopLoad=0x63c1863ca574fee6;
    static constexpr float fov=48.f,aperture=.51f;
    U32 id{};
    U64 started{},next{};
    Vec floor{};
    float look{},heading{};
    bool settled{},usable{},streaming{},asked{};
    unsigned index{};
    Bounds envelope{{-1.22f,-2.95f,-.6f},{1.22f,2.95f,1.52f}};
    // All candidate points are inside the same dealership. Test one per
    // tick until a complete bay with enough space for the whole list fits.
    static constexpr Vec bays[]={
        // Look back toward the office from the dark tiles. Move both car
        // and lens beyond the pale raised display pads in the foreground.
        {-567.30f,1461.15f},{-567.7f,1461.50f},{-566.95f,1460.80f},
        {-568.1f,1460.55f},{-568.65f,1460.30f},{-569.2f,1459.3f},
        {-561.9f,1467.3f},anchor,{-570.6f,1457.9f},{-572.6f,1456.2f},
        {-581.f,1458.f},{-587.6f,1457.f},{-574.f,1467.f},{-567.7f,1473.4f},
        {-558.f,1459.3f},{-553.f,1472.7f},{-562.5f,1478.f},{-577.f,1450.8f},
        {-569.9f,1451.f},{-553.1f,1466.1f},{-558.6f,1475.2f},{-564.5f,1465.f}
    };
    template<class Api>
    void reserve(Api& api,U64 model) {
        alignas(16) Bounds box{};
        api.read(dimensions,model,Addr(&box.lo),Addr(&box.hi));
        if (!box.good() || box.hi.y-box.lo.y>10 || box.hi.x-box.lo.x>4 || box.hi.z-box.lo.z>4) return;
        envelope.lo.x=std::min(envelope.lo.x,box.lo.x);envelope.hi.x=std::max(envelope.hi.x,box.hi.x);
        envelope.lo.y=std::min(envelope.lo.y,box.lo.y);envelope.hi.y=std::max(envelope.hi.y,box.hi.y);
        envelope.lo.z=std::min(envelope.lo.z,box.lo.z);envelope.hi.z=std::max(envelope.hi.z,box.hi.z);
    }
    template<class Api>
    void close(Api& api) {
        if (streaming && api.read(loading)) api.read(stopLoad);
        if (id && (api.read(valid,id)&255)) api.read(unpin,id);
        *this={};
    }
    template<class Api>
    bool surface(const Api& api,Vec p,Entity ped,Vec& hitAt) const {
        const Vec a{p.x,p.y,anchor.z+3.45f},b{p.x,p.y,anchor.z-1.25f};
        const auto h=api.read(probe,a.xy(),a.last(),b.xy(),b.last(),31,ped.a,ped.b,4);
        if (!h) return false;
        alignas(16) U64 hit[2]{};
        alignas(16) Vec point{},normal{};
        alignas(16) Entity other{};
        if (api.read(probeResult,h,Addr(hit),Addr(&point),Addr(&normal),Addr(&other),1)!=2 ||
            !U32(hit[0]) || !point.sane() || !(normal.z>.96f && normal.z<1.02f) ||
            std::abs(point.x-p.x)>.05f || std::abs(point.y-p.y)>.05f || point.z>a.z || point.z<b.z) return false;
        hitAt=point;
        return true;
    }
    template<class Api>
    bool qualify(Api& api,Entity ped,Vec p,float aspect) {
        Vec center{};
        if (!surface(api,p,ped,center)) return false;
        Vec inside=center;inside.z+=1.05f;
        const auto here=api.read(interior,inside.xy(),inside.last());
        if (here && here!=UINT32_MAX && here!=id) return false;
        // A streamed street outside the building can have the same height.
        // Require an interior match or, when the spatial index isn't live,
        // solid cover overhead at the verified dealership coordinates.
        if (here!=id && clearLine(api,inside,{center.x,center.y,center.z+10.f},ped)) return false;
        const float dx=std::max(-envelope.lo.x,envelope.hi.x)+.15f;
        const float dy=std::max(-envelope.lo.y,envelope.hi.y)+.15f;
        // Vehicle yaw and lens azimuth are independent. Verify the rotated
        // footprint, not an axis-aligned box, before committing to a pose.
        struct Pose {float yaw,view;};
        constexpr Pose poses[]={{1.57f,-.76f},{1.46f,-.76f},{1.68f,-.76f},
                                {.54f,-.76f},{.80f,-.76f},
                                {-.54f,.76f},{-.80f,.76f},{-1.57f,.76f},
                                {0.f,-.77f},{0.f,.77f}};
        const Vec base{center.x,center.y,center.z+.05f-envelope.lo.z};
        for (auto [yaw,a]:poses) {
            const Vec front=headingVector(yaw);
            const auto corner=[&](float x,float y){return relative(center,front,x,y,.58f);};
            bool flat=true;
            for (auto foot:{corner(dx,dy),corner(-dx,dy),corner(dx,-dy),corner(-dx,-dy)}) {
                Vec point{};
                if (!surface(api,foot,ped,point) || std::abs(point.z-center.z)>.045f) {flat=false;break;}
            }
            if (!flat || !clearLine(api,corner(-dx,-dy),corner(dx,dy),ped) ||
                !clearLine(api,corner(dx,-dy),corner(-dx,dy),ped)) continue;
            const auto shot=compose(base,front,envelope,a,aspect,aperture,fov);
            if (!showroomView(api,shot.eye,shot.target,front,envelope,ped)) continue;
            floor=center;look=a;heading=yaw;
            return true;
        }
        return false;
    }
    template<class Api>
    bool poll(Api& api,Entity ped,U64 now,float aspect=16.f/9.f) {
        if (settled) return true;
        if (!started) {
            for (auto fn:{interior,valid,pin,unpin,ready,collision}) if (!api.exists(fn)) {
                settled=true;return true;
            }
            started=now;
            const auto key=api.dealerId();
            if (!key || !(api.read(valid,key)&255)) {
                api.log("VehiclePreview: Status Auto Imports unavailable. No outside photos.");
                settled=true;return true;
            }
            id=key;api.read(pin,id);
            api.log("VehiclePreview: Status Auto Imports pinned. Checking the showroom floor.");
        }
        if (now<next) return false;
        next=now+48;
        api.read(collision,anchor.xy(),anchor.last());
        const bool loaded=(api.read(ready,id)&255)!=0;
        if (loaded && qualify(api,ped,bays[index++%std::size(bays)],aspect)) {
            usable=settled=true;
            char line[160]{};
            std::snprintf(line,sizeof(line),"VehiclePreview: showroom %u verified, bay %.2f %.2f %.2f yaw %.2f angle %.2f.",
                id,floor.x,floor.y,floor.z,heading,look);
            api.log(line);
            return true;
        }
        if (!asked && now>=started+850 && api.exists(loading) && api.exists(startLoad) && api.exists(stopLoad)) {
            asked=true;
            if (!(api.read(loading)&255)) {
                streaming=(api.read(startLoad,anchor.xy(),anchor.last(),std::bit_cast<U32>(65.f),0)&255)!=0;
                if (streaming) api.log("VehiclePreview: requested dealership scene streaming.");
            }
        }
        if (now<started+7200) return false;
        api.log(loaded?"VehiclePreview: no clear showroom bay. No outside photos.":
                       "VehiclePreview: showroom did not load. No outside photos.");
        close(api);settled=true;return true;
    }
    template<class Api>
    bool place(Api& api,Entity ped,U64 model,Vec from,Vec& at,float& view,float aspect) const {
        if (!usable || !id || !(api.read(ready,id)&255) || floor.squared(from)<81.f) return false;
        alignas(16) Bounds box{};
        api.read(dimensions,model,Addr(&box.lo),Addr(&box.hi));
        if (!box.good() || box.hi.y-box.lo.y>10 || box.hi.x-box.lo.x>4 ||
            box.hi.z-box.lo.z>4 || std::abs(box.lo.z)>2.6f) return false;
        const Vec p{floor.x,floor.y,floor.z+.05f-box.lo.z};
        const Vec front=headingVector(heading);
        const auto shot=compose(p,front,box,look,aspect,aperture,fov);
        if (shot.eye.squared(from)<25.f || !showroomView(api,shot.eye,shot.target,front,box,ped)) return false;
        at=p;view=look;return true;
    }
};

struct Ticket {
    Key key{};
    Vec at{};
    U64 generation{};
    float heading{};
};
struct Scene {
    Key selected{};
    Ticket request{},copy{};
    Entity clone{};
    Bounds bounds{};
    Site site{};
    Showroom room{};
    bool inside{};
    Vec origin{},face{},lastEye{},lastAim{};
    static constexpr U64 parkBrake=0x3b1668ef6e41ae51,groundWheels=0xfe1f80ad8d9cccda;
    static constexpr U64 allWheels=0xd69ab11ff2a2ee6a,touchingGround=0x27e7b33b0cc9215f;
    bool settling{},placed{},resting{};
    U64 steadySince{},lastPlacement{};
    U64 sequence{},since{},queuedAt{},prepared{},started{},lastTick{};
    int camera=-1;
    float angle{},distance{},chosen{};
    bool available{},enabled{},down{},open{},failed{},pending{},busy{},ready{},ownsRender{},retiring{};
    bool trace{},pushed{},reported{};
    Status status=Status::off;

    template<class Api>
    void init(Api& api,const Config& cfg,bool diagnostic) {
        trace=diagnostic;
        if (!cfg.mode || !api.spawn) return;
        for (const auto id:required) if (!api.exists(id)) {
            api.log("VehiclePreview: missing camera function. Parked photos remain enabled.");
            return;
        }
        available=true;
    }
    template<class Api>
    static Vec coords(Api& api, Entity e) {
        return api.template read<Vec>(position,e.a,e.b,0);
    }
    template<class Api>
    bool ours(Api& api,Entity ped) const {
        if (!ped) ped=api.template read<Entity>(playerPed);
        if (!clone || !validCar(api,clone) ||
            api.template read<U64>(carNative::model,clone.a,clone.b)!=copy.key.model ||
            (ped && currentCar(api,ped)==clone) || carId(api,clone)) return false;
        return true;
    }
    template<class Api>
    void stopCamera(Api& api) {
        if (camera<0) return;
        const int id=camera;
        camera=-1;
        if (api.read(hasCam,id)) {
            // Release global script rendering only if we enabled it and no
            // other camera has taken control in the meantime.
            if (ownsRender && (api.read(rendering,id) || (pushed && status!=Status::live)))
                api.read(scriptCams,0,0,0,1,0,0);
            api.read(activate,id,0);
            api.read(freeCam,id,0);
        }
        ownsRender=pushed=false; started=0;
    }
    template<class Api>
    void dispose(Api& api,Entity ped) {
        if (!clone) { retiring=false; return; }
        if (!ours(api,ped) || (api.exists(occupied) && api.read(occupied,clone.a,clone.b)>0)) {
            clone={}; retiring=false;
            return;
        }
        if (settling) {
            api.read(freeze,clone.a,clone.b,1);
            api.read(collide,clone.a,clone.b,0,0,0);
        }
        api.read(visible,clone.a,clone.b,0);
        auto local=clone;
        api.read(retiring && api.exists(eraseEntity) ? eraseEntity : erase,reinterpret_cast<Addr>(&local));
        retiring=api.read(carNative::exists,clone.a,clone.b)!=0;
        if (!retiring) clone={};
    }
    template<class Api>
    void cancel(Api& api,Entity ped) {
        if (pending || ready || camera>=0 || clone || prepared) {
            ++sequence;
            if (trace && camera>=0) api.log("VehiclePreview: closing stored vehicle camera.");
            stopCamera(api);
            pending=ready=false;
            prepared=queuedAt=started=lastTick=0;
            dispose(api,ped);
        }
    }
    template<class Api>
    void close(Api& api,Entity ped={}) {
        cancel(api,ped);
        open=enabled=down=failed=false; selected={}; status=Status::off;
    }
    template<class Api>
    Status fail(Api& api,Entity ped,const char* why) {
        api.log(why);
        failed=true;
        cancel(api,ped);
        return status=Status::failed;
    }

    // Only the second ViceHook script fiber calls spawnVehicle. It may yield
    // for several frames. The first fiber keeps the original menu responsive.
    // No OS thread calls a native and no managed menu pointer crosses a wait.
    template<class Api>
    void load(Api& api) {
        if (!pending || ready || clone || busy || !available) return;
        settling=placed=resting=false;steadySince=lastPlacement=0;
        const Ticket job=request;
        busy=true;
        Entity vehicle{};
        const bool ok=api.spawn(job.key.model,job.at,job.heading,&vehicle)!=0;
        busy=false;
        if (vehicle) {
            copy=job; clone=vehicle;
            const auto ped=api.template read<Entity>(playerPed);
            if (!ours(api,ped)) {
                // Refuse to treat a player vehicle or unrelated reference as a prop.
                clone={};
            } else {
                api.read(visible,vehicle.a,vehicle.b,0);
                api.read(freeze,vehicle.a,vehicle.b,1);
                api.read(collide,vehicle.a,vehicle.b,0,0,0);
                if (api.exists(protect)) api.read(protect,vehicle.a,vehicle.b,1);
                if (!ok || !pending || job.generation!=sequence || !(coords(api,vehicle).squared(job.at)<36.f))
                    dispose(api,ped);
            }
        }
        if (!pending || job.generation!=sequence) return;
        pending=false;
        ready=ok && clone && !retiring;
        if (!ready) {
            failed=true;
            api.log("VehiclePreview: display vehicle unavailable.");
        }
    }

    template<class Api>
    bool prepare(Api& api) {
        const auto v=clone;
        // GameModes 2682D1, native pair 4A7F120/4A814A0. The stored record
        // is the value at +34, not the menu ID, model hash or preset.
        // A setup for a different model must never reach the display copy.
        const U32 setup=api.read(makeSetup,copy.key.saved,0,0);
        if (!setup || setup==UINT32_MAX) return false;
        const bool correct=(api.read(fits,copy.key.model,setup)&255)!=0;
        if (!correct) return false;
        api.read(applyParts,v.a,v.b,setup);
        const bool applied=(api.read(applyState,v.a,v.b,copy.key.saved,setup,0)&255)!=0;
        if (!applied || !ours(api,{})) return false;
        api.read(freeze,v.a,v.b,1);
        api.read(collide,v.a,v.b,0,0,0);
        origin=coords(api,v);
        if (!(origin.squared(copy.at)<2.25f) || std::abs(origin.z-copy.at.z)>.45f) return false;
        alignas(16) Bounds box{};
        if (api.exists(dimensions)) api.read(dimensions,copy.key.model,
            reinterpret_cast<Addr>(&box.lo),reinterpret_cast<Addr>(&box.hi));
        bounds=box;
        face=api.exists(forward) ? api.template read<Vec>(forward,v.a,v.b) : Vec{0,1,0};
        return true;
    }
    // The catalog's bounding box does not include every saved wheel and
    // suspension combination. Seat only the unoccupied display copy, after
    // applying the saved parts, with collision against the verified floor.
    template<class Api>
    bool lower(Api& api,U64 now) {
        const auto v=clone;
        if (!bounds.good() || !room.usable || !api.exists(groundWheels) ||
            !api.exists(parkBrake) || api.read(occupied,v.a,v.b)) return false;
        settling=true;
        api.read(parkBrake,v.a,v.b,1);
        api.read(collide,v.a,v.b,1,1,0);
        api.read(freeze,v.a,v.b,0);
        placed=(api.read(groundWheels,v.a,v.b,0,0,0)&255)!=0;
        lastPlacement=now;
        return true;
    }
    template<class Api>
    bool settle(Api& api,U64 now) {
        const auto v=clone;
        const Vec at=coords(api,v);
        const auto ahead=api.template read<Vec>(forward,v.a,v.b);
        const float dz=at.z-copy.at.z;
        if (!at.sane() || !ahead.sane() || std::abs(dz)>.65f ||
            std::hypot(at.x-room.floor.x,at.y-room.floor.y)>.24f ||
            std::abs(ahead.z)>.22f || api.read(occupied,v.a,v.b)) return false;
        const bool wheels=api.exists(allWheels) && (api.read(allWheels,v.a,v.b)&255);
        const bool grounded=wheels || (api.exists(touchingGround) && (api.read(touchingGround,v.a,v.b)&255));
        const bool still=origin.squared(at)<.000036f && std::abs(api.template read<float>(speed,v.a,v.b))<.055f;
        origin=at;face=ahead;
        if (!still || (!placed && !grounded)) steadySince=0;
        else if (!steadySince) steadySince=now;
        if (!grounded && !resting && now>=lastPlacement+330 && !placed) {
            placed=(api.read(groundWheels,v.a,v.b,0,0,0)&255)!=0;
            lastPlacement=now;steadySince=0;
        }
        if (!resting && steadySince && now>=steadySince+150 && now>=started+250 &&
            (grounded || (placed && now>=lastPlacement+260))) {
            // The wheels are loaded. Keep collision on during exposure so
            // the suspension is not reset to its hanging pose.
            api.read(freeze,v.a,v.b,1);
            resting=true;
            bounds.lo.z=std::min(bounds.lo.z,room.floor.z-origin.z);
            char line[160]{};
            std::snprintf(line,sizeof(line),
                "VehiclePreview: wheel placement %08X height %.3f correction %+.3f wheels=%d ground=%d native=%d.",
                copy.key.record,origin.z-room.floor.z,dz,int(wheels),int(grounded),int(placed));
            api.log(line);
        }
        return resting || now<started+2000;
    }
    static constexpr U64 fullDetail=0xedca3a43f7a24c2b,lod=0x615133f0a0a1d4e4;
    static constexpr U64 restoreAlpha=0xb88626548bb4610b,alpha=0xb050d415e44afe9d;
    template<class Api>
    void detail(Api& api) const {
        if (api.exists(fullDetail)) api.read(fullDetail,clone.a,clone.b,1);
        if (api.exists(lod)) api.read(lod,clone.a,clone.b,std::bit_cast<U32>(4.f));
    }
    template<class Api>
    void move(Api& api,U64 now,float aspect,float aperture,int rotation) {
        if (rotation && now>started+1300 && lastTick)
            angle+=float((std::min)(now-lastTick,U64{80}))*rotation*.0000174532925f;
        lastTick=now;
        const Shot shot=compose(origin,face,bounds,angle,aspect,inside?Showroom::aperture:aperture,
                                inside?Showroom::fov:Shot::fov);
        // Keep the lens away from the vehicle while smoothing changes in
        // projected width as it turns from a head-on to a side view.
        const float d=std::sqrt(shot.eye.squared(shot.target));
        distance=(std::max)(d,distance*.985f);
        const float ratio=distance/d;
        const auto t=shot.target;
        lastAim=t;
        lastEye={t.x+(shot.eye.x-t.x)*ratio,t.y+(shot.eye.y-t.y)*ratio,t.z+(shot.eye.z-t.z)*ratio};
        api.read(setCam,camera,lastEye.xy(),lastEye.last(),0);
        api.read(pointCam,camera,t.xy(),t.last());
    }
    template<class Api>
    bool clearView(const Api& api) const {
        if (inside) return showroomView(api,lastEye,lastAim,face,bounds,clone);
        return sight(api,lastEye,lastAim,face,bounds,clone);
    }
    template<class Api>
    void lights(Api& api) const {
        constexpr U64 light=0xf206d80b2d261fb3;
        if (!api.exists(light)) return;
        const float dx=lastEye.x-origin.x,dy=lastEye.y-origin.y;
        const float d=std::max(1.f,std::hypot(dx,dy));
        auto lamp=[&](float toward,float side,float up,int r,int g,int b,float power) {
            Vec p{origin.x+(dx*toward-dy*side)/d,origin.y+(dy*toward+dx*side)/d,origin.z+up};
            api.read(light,p.xy(),p.last(),r,g,b,std::bit_cast<U32>(10.f),std::bit_cast<U32>(power));
        };
        lamp(3.4f,2.2f,2.6f,255,251,246,24.f);
        lamp(3.1f,-3.4f,2.1f,241,247,255,16.f);
        lamp(-2.2f,.4f,3.1f,247,249,255,10.f);
    }
    template<class Api>
    Status tick(Api& api,const Config& cfg,const Vehicle& car,Entity ped,U64 now,bool toggle,
                bool foreground,float aspect,float aperture,bool shielded=true) {
        if (retiring) dispose(api,ped);
        if (!cfg.mode) return status=Status::off;
        if (!available) return status=Status::unavailable;
        if (!open) { open=true; enabled=cfg.mode==1; down=toggle; }
        const Key key=Key::of(car);
        if (key!=selected) {
            cancel(api,ped); since=now; selected=key; failed=false;
        }
        if (toggle && !down) { enabled=!enabled; since=now; failed=false; }
        down=toggle;
        if (!key) return status=Status::noRecord;
        if (!enabled) { cancel(api,ped); return status=Status::manual; }
        if (failed) return status=Status::failed;
        const auto seated=currentCar(api,ped);
        const auto moving=seated ? seated : ped;
        if (!foreground || !ped || !api.read(fadedIn) || api.read(dead,ped.a,ped.b) ||
            (api.exists(cutscene) && api.read(cutscene)) ||
            !(std::abs(api.template read<float>(speed,moving.a,moving.b))<.75f)) {
            cancel(api,ped); since=now; return status=Status::parked;
        }
        if (retiring) return status=Status::failed;
        if (busy || pending) {
            if (pending && now>=queuedAt+9000) return fail(api,ped,"VehiclePreview: display request timed out.");
            return status=Status::waiting;
        }
        if (!ready) {
            if (now<since+cfg.delay) return status=Status::waiting;
            auto at=coords(api,ped);
            if (!at.sane()) return fail(api,ped,"VehiclePreview: no safe display position.");
            inside=cfg.booth;
            if (inside) {
                if (!room.place(api,ped,key.model,at,at,chosen,aspect))
                    return fail(api,ped,"VehiclePreview: fixed showroom bay obstructed.");
            } else if (!location(api,ped,key.model,at,at,chosen,aspect,aperture,site,cfg.attempt))
                return fail(api,ped,"VehiclePreview: no clear level photo spot nearby.");
            request={key,at,++sequence,inside?room.heading:0.f};
            pending=true; queuedAt=now;
            return status=Status::waiting;
        }
        if (copy.generation!=sequence || copy.key!=selected || !ours(api,ped))
            return fail(api,ped,"VehiclePreview: display vehicle changed.");
        if (!prepared) {
            if (!prepare(api)) return fail(api,ped,"VehiclePreview: stored setup unavailable or wrong model.");
            if (inside) detail(api);
            prepared=now;
            if (trace) api.log("VehiclePreview: restored saved parts and state on display copy.");
        }
        if (now<prepared+(cfg.booth?65u:400u) || (cfg.booth && !shielded))
            return status=Status::waiting;
        if (camera<0) {
            ownsRender=api.read(gameplay)!=0;
            camera=api.template read<int>(newCam,scripted,0);
            if (camera<0 || !api.read(hasCam,camera))
                return fail(api,ped,"VehiclePreview: no display camera.");
            angle=chosen; distance=0; started=now;
            move(api,now,aspect,aperture,cfg.rotate);
            if (!clearView(api))
                return fail(api,ped,"VehiclePreview: display camera path obstructed.");
            api.read(setFov,camera,std::bit_cast<U32>(inside?Showroom::fov:Shot::fov));
            if (cfg.booth) lights(api);
            api.read(visible,clone.a,clone.b,1);
            if (inside && api.exists(restoreAlpha)) api.read(restoreAlpha,clone.a,clone.b);
            if (inside && !lower(api,now))
                return fail(api,ped,"VehiclePreview: cannot position the showroom copy on its wheels.");
            api.read(activate,camera,1);
            if (ownsRender) { api.read(scriptCams,1,0,0,1,0,0); pushed=true; }
            return status=Status::waiting;
        }
        if (!api.read(hasCam,camera) || !api.read(rendering,camera) ||
            !(api.template read<Vec>(cameraAt).squared(lastEye)<16.f)) {
            if (now<started+850 && status!=Status::live) return status=Status::waiting;
            return fail(api,ped,"VehiclePreview: camera taken over or not rendering.");
        }
        if (inside && !resting && !settle(api,now))
            return fail(api,ped,"VehiclePreview: showroom wheels did not settle. Copy released.");
        if (!(coords(api,clone).squared(origin)<(inside && resting?.0025f:4.f)))
            return fail(api,ped,"VehiclePreview: display vehicle moved.");
        move(api,now,aspect,aperture,cfg.rotate);
        if (cfg.booth) {detail(api);lights(api);}
        if (!reported || (trace && status!=Status::live)) {
            api.log("VehiclePreview: saved 3D active. Setup matched, state applied, camera rendering.");
            reported=true;
        }
        return status=Status::live;
    }
};
} // namespace vp::studio
