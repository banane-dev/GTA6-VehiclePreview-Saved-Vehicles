#include "fixtures.hpp"
#include "studio.hpp"
#include "car_photo.hpp"
#include <cstring>
#include <functional>
using namespace studio;
static void checkSize(size_t actual,size_t expected) { CHECK(actual==expected); }

struct Engine {
    Entity player{5,6},realCar{17,19},prop{};
    Vec location{44,56,4},stand{},eye{},aim{};
    U64 key{},missing{};
    U32 save{},stateId{},setup{};
    float velocity{},yaw{},lift=.145f;
    int placements{},lensRays{};
    bool onWheels=true,obstacle{},leaves{},lensRay{},brake{},tilted{},drifting{};
    bool good=true,created{},active{},priorScript{},stolen{},riding{},collision{},shown{},frozen{};
    bool noFloor{},wall{},tooSteep{},underwater{},firstRoad{},post{},refuseSpawn{},refuseCamera{},wrongSetup{},noSetup{},badState{},noDelete{},busyScene{},alias{};
    int lamps{},probes{},pins{},releases{};
    bool hasRoom{},roomReady{},noSurface{},streaming{};
    int detail{},restores{},loads{},stops{};
    U32 dealerId() const { return hasRoom?1324u:0u; }
    Vec rayFrom{},rayTo{};
    int changes{},deletes{},cameraCreates{},enables{},disables{},restored{},vehicles{},renders{},errors{};
    std::function<void()> suspend;
    std::function<bool(U64,Vec,float,Entity*)> spawn=[this](U64 m,Vec p,float h,Entity* ref){
        CHECK(!prop && (h==0 || pins>releases) && p.squared(location)>250.f);
        yaw=h;brake=false;
        CHECK(std::abs(p.z-location.z)<.6f || (pins>releases && p.squared(Showroom::anchor)<1600.f));
        if (suspend) suspend();
        if (refuseSpawn) return false;
        if (alias) { *ref=realCar; return true; }
        ++vehicles; key=m; prop={100+static_cast<U64>(vehicles),0x357};
        *ref=prop; stand=p; shown=collision=true; frozen=false; setup=stateId=0;
        return true;
    };
    void log(const char*) { ++errors; }
    bool exists(U64 id) const { return id!=missing; }
    template<class T=U32,class... A> T read(U64 id,A... args) const {
        return const_cast<Engine*>(this)->invoke<T>(id,args...);
    }
    template<class T,class... A> T invoke(U64 id,A... args) {
        const U64 a[10]{static_cast<U64>(args)...};
        const Entity entity{a[0],a[1]};
        const auto asVec=[](U64 xy,U64 z){
            const auto v=std::bit_cast<std::array<float,2>>(xy);
            return Vec{v[0],v[1],std::bit_cast<float>(static_cast<U32>(z))};
        };
        const auto output=[](auto value) {
            T out{};
            checkSize(sizeof(out),sizeof(value));
            if constexpr(sizeof(out)==sizeof(value)) std::memcpy(&out,&value,sizeof(out));
            return out;
        };
        if (id==0xf206d80b2d261fb3) {
            checkSize(sizeof...(args),7);
            CHECK(asVec(a[0],a[1]).squared(stand)<64.f && a[2]>0 && a[2]<=255 && a[6]!=0);
            ++lamps;return {};
        }
        if (id==Scene::fullDetail || id==Scene::lod || id==Scene::restoreAlpha) {
            CHECK(entity && entity==prop && ((frozen && !collision) || (collision && brake)));
            if (id==Scene::restoreAlpha) ++restores;else ++detail;
            return {};
        }
        if (id==Showroom::loading) return output(U32(streaming));
        if (id==Showroom::startLoad) {CHECK(!streaming);streaming=true;++loads;return output(1u);}
        if (id==Showroom::stopLoad) {CHECK(streaming);streaming=false;++stops;return {};}
        if (id==Showroom::collision) {CHECK(asVec(a[0],a[1]).squared(Showroom::anchor)<.1f);return {};}
        if (id==Showroom::interior) return output(hasRoom?1324u:0u);
        if (id==Showroom::valid) return output(U32(hasRoom && a[0]==1324));
        if (id==Showroom::pin) {CHECK(a[0]==1324 && pins==releases);++pins;return {};}
        if (id==Showroom::unpin) {CHECK(a[0]==1324 && pins==releases+1);++releases;return {};}
        if (id==Showroom::ready) {CHECK(pins==releases+1);return output(U32(roomReady));}
        if (id==ground) {
            *reinterpret_cast<float*>(a[2])=location.z-1;
            *reinterpret_cast<Vec*>(a[3])={0,0,tooSteep?.63f:1.f};
            return output(U32(!noFloor));
        }
        if (id==onRoad) {
            checkSize(sizeof...(args),4);
            auto pos=asVec(a[0],a[1]);
            return output(U32(firstRoad && pos.y<location.y-18.f));
        }
        if (id==waterLevel) {
            checkSize(sizeof...(args),3);
            *reinterpret_cast<float*>(a[2])=location.z+2;
            return output(U32(underwater));
        }
        if (id==probe) {
            lensRay=a[4]==511 && a[7]==0;
            if (lensRay) ++lensRays;
            ++probes;rayFrom=asVec(a[0],a[1]);rayTo=asVec(a[2],a[3]);return output(12u);
        }
        if (id==probeResult) {
            if (rayFrom.y>1400 && rayFrom.z-rayTo.z>4.f && !noSurface && rayFrom.x==rayTo.x && rayFrom.y==rayTo.y) {
                *reinterpret_cast<U64*>(a[1])=1;
                *reinterpret_cast<Vec*>(a[2])={rayFrom.x,rayFrom.y,Showroom::anchor.z};
                *reinterpret_cast<Vec*>(a[3])={0,0,1};return output(2u);
            }
            const bool edge=lensRay && (obstacle || (leaves && lensRays==2));
            *reinterpret_cast<U64*>(a[1])=wall || edge || (post && probes==5)?1:0;return output(2u);
        }
        if (id==playerPed) return output(player);
        if (id==carNative::current) return output(riding?realCar:Entity{});
        if (id==carNative::model) return output(key);
        if (id==carNative::exists || id==carNative::vehicle)
            return output(U32(entity && (entity==prop || entity==realCar)));
        if (id==carNative::registered) return output(1u);
        if (id==carNative::hasId) return output(U32(entity==realCar));
        if (id==carNative::getId) return output(411u);
        if (id==position) return output(entity==player?location:stand);
        if (id==Scene::parkBrake) {
            CHECK(entity==prop && !collision && frozen && a[2] && setup && stateId==save);
            brake=true;return {};
        }
        if (id==Scene::groundWheels) {
            CHECK(entity==prop && brake && collision && !frozen && stateId==save && setup);
            checkSize(sizeof...(args),5);CHECK(!a[2] && !a[3] && !a[4]);
            ++placements;
            if (onWheels) stand.z=Showroom::anchor.z+.55f+lift;
            return output(U32(onWheels));
        }
        if (id==Scene::allWheels || id==Scene::touchingGround) {
            CHECK(entity==prop && brake && collision);return output(U32(onWheels));
        }
        if (id==speed && prop && entity==prop) return output(drifting?.23f:0.f);
        if (id==speed) { CHECK(entity==(riding?realCar:player)); return output(velocity); }
        if (id==fadedIn) return output(1u);
        if (id==cutscene) return output(U32(busyScene));
        if (id==dead || id==occupied) return output(0u);
        if (id==forward) {
            auto f=headingVector(entity==prop?yaw:0.f);
            if (tilted) f.z=.6f;
            return output(f);
        }
        if (id==dimensions) {
            checkSize(sizeof...(args),3); CHECK(a[0]);
            *reinterpret_cast<Vec*>(a[1])={-1,-2.5f,-.5f};
            *reinterpret_cast<Vec*>(a[2])={1,2.5f,1};
            return {};
        }
        if (id==makeSetup) {
            checkSize(sizeof...(args),3); CHECK(!a[1] && !a[2] && !shown && !collision && frozen);
            save=static_cast<U32>(a[0]);
            return output(noSetup ? 0u : (save^0xbeeefu));
        }
        if (id==fits) { CHECK(a[0]==key && a[1]==(save^0xbeeefu)); return output(U32(!wrongSetup)); }
        if (id==erase || id==eraseEntity) {
            auto out=reinterpret_cast<Entity*>(a[0]);
            CHECK(*out==prop && *out!=realCar && !shown);
            if (!noDelete) { *out=prop={}; ++deletes; }
            return {};
        }
        if (id==freeze || id==visible || id==collide || id==protect || id==applyParts || id==applyState) {
            CHECK(entity && entity==prop && entity!=realCar && entity!=player);
            ++changes;
            if (id==freeze) frozen=a[2]!=0;
            if (id==visible) shown=a[2]!=0;
            if (id==collide) collision=a[2]!=0;
            if (id==applyParts) { CHECK(a[2]==(save^0xbeeefu)); setup=static_cast<U32>(a[2]); }
            if (id==applyState) {
                CHECK(!shown && !collision && frozen && a[2]==save && a[3]==(save^0xbeeefu) && !a[4]);
                CHECK(wrongSetup ? !setup : setup==a[3]);
                stateId=save; ++restored;
                return output(U32(!badState));
            }
            return {};
        }
        if (id==gameplay) return output(U32(!priorScript));
        if (id==newCam) {
            CHECK(!created && a[0]==scripted && frozen && !collision && stateId==save && setup);
            if (refuseCamera) return output(-1);
            ++cameraCreates;
            created=true;
            return output(12);
        }
        if (id==cameraAt) return output(eye);
        if (id==scriptCams) {
            checkSize(sizeof...(args),6); CHECK(!priorScript && a[3]==1);
            if (a[0]) { ++enables; CHECK(active); } else ++disables;
            return {};
        }
        CHECK(a[0]==12);
        if (id==hasCam) return output(U32(created));
        if (id==rendering) return output(U32(!stolen && active));
        if (id==setCam) { checkSize(sizeof...(args),4); eye=asVec(a[1],a[2]); ++renders; }
        else if (id==pointCam) { checkSize(sizeof...(args),3); aim=asVec(a[1],a[2]); }
        else if (id==setFov) { CHECK(a[1]==std::bit_cast<U32>(stand.y>1400?Showroom::fov:Shot::fov)); }
        else if (id==activate) { active=a[1]!=0; if (active) CHECK(shown); }
        else if (id==freeCam) { CHECK(created && !active); created=false; }
        else CHECK(false);
        return {};
    }
};

struct Run {
    Scene s{};
    Config opts{};
    Engine api;
    Vehicle v=vehicle(emerus,road);
    U64 clock=100;
    Run() { s.init(api,opts,true); }
    Status advance(int elapsed=20,bool toggle=false,bool foreground=true) {
        clock+=elapsed;
        return s.tick(api,opts,v,api.player,clock,toggle,foreground,16.f/9,.38f);
    }
    void queue() {
        CHECK(advance()==Status::waiting);
        CHECK(advance(opts.delay)==Status::waiting && s.pending);
        s.load(api);
    }
    void run() {
        queue();
        CHECK(advance()==Status::waiting && !api.active && !api.shown && api.save==v.saveKey);
        CHECK(advance(420)==Status::waiting && api.active && api.shown);
        CHECK(advance()==Status::live && api.aim.squared(api.stand)<1 && api.eye.squared(api.stand)>4);
        if (opts.booth) {
            CHECK(!s.resting && api.collision && api.brake && !api.frozen);
            CHECK(advance(45)==Status::live && !s.resting);
            CHECK(advance(220)==Status::live && s.resting && api.frozen && api.collision);
            CHECK(std::abs(s.origin.z-s.room.floor.z-.55f-api.lift)<.002f);
            CHECK(s.bounds.lo.z+s.origin.z<=s.room.floor.z+.001f);
        }
    }
    void close() {
        s.close(api,api.player);
        CHECK(!api.active && !api.created && !api.prop && !s.pending && !s.clone);
    }
};
static void lifecycle() {
    Run r;
    r.api.riding=true;r.opts.rotate=5;
    for (U32 j=0;j<320;++j) {
        r.v.id=road+j;
        CHECK(r.advance(40)==Status::waiting && !r.s.pending);
    }
    CHECK(!r.api.vehicles);
    r.run();
    const auto eye=r.api.eye;
    for (int i=0;i<100;++i) CHECK(r.advance()==Status::live);
    CHECK(eye.squared(r.api.eye)>.3f && r.api.vehicles==1 && r.api.restored==1);
    // Same base model, same record, different saved setup.
    ++r.v.saveKey; CHECK(r.advance()==Status::waiting && !r.api.active && r.api.deletes==1);
    r.run();
    CHECK(r.api.stateId==457);
    r.v.id=rider; r.v.model=sanchez; r.v.saveKey=750;
    r.run();
    CHECK(r.api.stateId==750 && r.api.key==sanchez);
    CHECK(r.advance(20,true)==Status::manual && !r.api.active);
    CHECK(r.advance(20,true)==Status::manual && !r.api.prop);
    CHECK(r.advance()==Status::manual);
    CHECK(r.advance(20,true)==Status::waiting);
    r.run();
    r.api.velocity=3;
    CHECK(r.advance()==Status::parked && !r.api.prop);
    r.api.velocity=0;
    CHECK(r.advance(20,false,false)==Status::parked && !r.api.prop);
    r.run();
    r.close();
    CHECK(r.api.enables==r.api.disables && r.api.vehicles==r.api.deletes);

    Run shop;
    shop.api.priorScript=true;
    shop.run();
    shop.close();
    CHECK(!shop.api.enables && !shop.api.disables);
    Run taken;
    taken.run(); taken.api.stolen=true;
    CHECK(taken.advance()==Status::failed && !taken.api.disables && !taken.api.prop);

    Run manual;
    manual.opts.mode=2;
    CHECK(manual.advance()==Status::manual && manual.advance(800)==Status::manual);
    CHECK(manual.advance(20,true)==Status::waiting);
    manual.run(); manual.close();
}
static void reject() {
    for (int reason=0;reason<3;++reason) {
        Run blocked;
        blocked.api.wall=reason==0;
        blocked.api.tooSteep=reason==1;
        blocked.api.noFloor=reason==2;
        CHECK(blocked.advance()==Status::waiting);
        CHECK(blocked.advance(1300)==Status::failed && !blocked.s.pending && !blocked.api.vehicles);
    }
    Run booth;
    booth.opts.booth=true;booth.opts.delay=40;
    booth.api.hasRoom=booth.api.roomReady=true;
    CHECK(booth.s.room.poll(booth.api,booth.api.player,100));
    booth.queue();
    CHECK(booth.advance()==Status::waiting);
    booth.clock+=130;
    CHECK(booth.s.tick(booth.api,booth.opts,booth.v,booth.api.player,booth.clock,false,true,16.f/9,.4f,false)==Status::waiting);
    CHECK(!booth.api.cameraCreates && !booth.api.lamps && !booth.api.shown);
    CHECK(booth.advance()==Status::waiting && booth.api.active && booth.api.lamps==3);
    CHECK(booth.advance()==Status::live && booth.api.lamps==6);
    booth.api.velocity=5.f;
    CHECK(booth.advance()==Status::parked && !booth.api.active && !booth.api.prop);
    booth.close();booth.s.room.close(booth.api);
    Run missing;
    missing.v.saveKey=0; CHECK(missing.advance()==Status::noRecord);
    missing.v.saveKey=UINT32_MAX; CHECK(missing.advance()==Status::noRecord);
    CHECK(!missing.api.changes && !missing.api.vehicles);
    for (U64 id:required) {
        Run r;
        r.api.missing=id; r.s={}; r.s.init(r.api,r.opts,false);
        CHECK(!r.s.available && r.advance()==Status::unavailable && !r.api.vehicles);
    }
    Run bad;
    bad.api.wrongSetup=true; bad.queue();
    CHECK(bad.advance()==Status::failed && !bad.api.cameraCreates && !bad.api.setup && !bad.api.prop);
    Run notFound;
    notFound.api.noSetup=true; notFound.queue();
    CHECK(notFound.advance()==Status::failed && !notFound.api.restored && !notFound.api.prop);
    Run restore;
    restore.api.badState=true; restore.queue(); CHECK(restore.advance()==Status::failed && !restore.api.prop);
    Run camera;
    camera.api.refuseCamera=true; camera.queue(); camera.advance();
    CHECK(camera.advance(420)==Status::failed && !camera.api.prop);
    Run spawn;
    spawn.api.refuseSpawn=true; spawn.queue(); CHECK(spawn.advance()==Status::failed && !spawn.api.prop);
    Run alias;
    alias.api.riding=true; alias.api.alias=true; alias.queue();
    CHECK(alias.advance()==Status::failed && !alias.api.changes && !alias.api.deletes);
    Run delayed;
    delayed.api.suspend=[&]{delayed.v.id=rider; delayed.advance();};
    delayed.queue();
    CHECK(!delayed.api.created && !delayed.api.prop && !delayed.api.restored);
    delayed.api.suspend={};
    delayed.run(); delayed.close();
    Run closed;
    closed.api.suspend=[&]{closed.s.close(closed.api,closed.api.player);};
    closed.queue(); CHECK(!closed.api.created && !closed.api.prop && !closed.api.restored);
    Run retry;
    retry.run(); retry.api.noDelete=true;
    retry.s.close(retry.api,retry.api.player);
    CHECK(retry.s.retiring && !retry.api.shown && !retry.api.created);
    retry.api.noDelete=false; retry.close();
}
static void interiors() {
    Run room;
    auto& r=room.s.room;
    auto& api=room.api;
    room.opts.booth=true;api.hasRoom=true;
    CHECK(!r.poll(api,api.player,100) && api.pins==1);
    api.roomReady=true;
    CHECK(r.poll(api,api.player,300) && r.usable);
    CHECK(!api.vehicles && r.heading==1.57f && r.look==-.76f && api.lensRays==15);
    Vec fixed{};
    for (int i=0;i<10;++i) {
        ++room.v.id;
        room.run();
        CHECK(room.s.inside && api.stand.y>1400 && room.s.clearView(api));
        if (!i) fixed=api.stand;
        CHECK(api.stand.squared(fixed)<.001f && api.detail>=4 && api.restores==i+1);
        room.close();
    }
    CHECK(api.pins==1 && api.releases==0 && api.placements==10);
    room.opts.attempt=1;
    room.run();
    CHECK(room.s.inside && api.stand.squared(fixed)<.001f && api.restores==11);
    room.close();
    r.close(api);r.close(api);
    CHECK(api.pins==1 && api.releases==1);
    for (int j=0;j<4;++j) {
        Run fallback;
        auto& world=fallback.api;
        auto& stage=fallback.s.room;
        world.hasRoom=j!=0;world.roomReady=j==2;world.noSurface=j==2;
        CHECK(stage.poll(world,world.player,100)==(j==0));
        if (j<3) {
            CHECK(stage.poll(world,world.player,3300)==(j==0));
            CHECK(stage.poll(world,world.player,8120) && !stage.usable);
            CHECK(world.loads==world.stops && !world.streaming);
        }
        stage.close(world);
        CHECK(world.pins==world.releases);
    }
}
static void wheelsAndGlass() {
    for (int reason=0;reason<7;++reason) {
        Run batch;
        auto& api=batch.api;
        auto& scene=batch.s;
        batch.opts.booth=true;
        api.hasRoom=api.roomReady=true;
        api.leaves=true;
        CHECK(scene.room.poll(api,api.player,100));
        CHECK(scene.room.usable && scene.room.heading==1.46f && api.lensRays==17);
        if (reason==0) {
            api.lift=-.09f;
            batch.run();
            CHECK(scene.clearView(api));
            api.obstacle=true;
            CHECK(!scene.clearView(api));
        } else {
            batch.queue();
            CHECK(batch.advance()==Status::waiting);
            if (reason==1) api.onWheels=false;
            if (reason==2) api.drifting=true;
            if (reason==3) api.tilted=true;
            if (reason==4) api.lift=-.8f;
            if (reason==5) api.obstacle=true;
            if (reason==6) api.missing=Scene::groundWheels;
            for (int t=0;t<42 && !scene.failed;t++) {
                batch.advance(100);
                CHECK(!scene.resting);
            }
            CHECK(scene.failed && !api.prop && !api.active && !api.created && api.deletes==1);
        }
        batch.close();scene.room.close(api);
        CHECK(api.pins==api.releases && api.enables==api.disables);
    }
}
static void locations() {
    Run invalid;
    invalid.opts.booth=true;
    CHECK(invalid.advance()==Status::waiting);
    CHECK(invalid.advance(999)==Status::failed && !invalid.s.pending && !invalid.api.vehicles);
    Run water;
    water.api.underwater=true;
    CHECK(water.advance()==Status::waiting && water.advance(1100)==Status::failed && !water.api.vehicles);
    Run parked;
    parked.api.firstRoad=true;
    parked.run();
    const auto first=parked.api.stand;
    CHECK(first.y>=parked.api.location.y-18.f);
    parked.close();
    parked.run();
    CHECK(parked.api.stand.squared(first)<.001f);
    parked.api.wall=true;
    CHECK(!parked.s.clearView(parked.api));
    parked.close();
    parked.api.wall=false;parked.opts.attempt=1;
    parked.run();
    CHECK(parked.api.stand.squared(first)>1.f);
    parked.close();
    Run obstacle;
    obstacle.api.post=true;
    obstacle.run();
    CHECK(obstacle.s.angle<0.f);
    obstacle.close();
}
// Project world-space coordinates, including yaw, through the same bounds
// queries used by the window capture worker. The suspension may put the
// floor below the stock model. Loop through every real showroom heading.
struct Projection {
    Vec position{},front{};
    Bounds shape{};
    Shot shot{};
    float aspect{};
    bool exists(U64) const {return false;}
    template<class T=U32,class... A> T read(U64 id,A... args) const {
        const U64 a[6]{static_cast<U64>(args)...};
        if constexpr(std::is_same_v<T,photo::Vec>) {
            return std::bit_cast<photo::Vec>(id==cameraAt?shot.eye:id==forward?front:position);
        } else if constexpr(std::is_same_v<T,float>) {
            CHECK(id==speed);return 0.f;
        } else {
            if (id==fadedIn) return 1;
            if (id==dimensions) {
                std::memcpy(reinterpret_cast<void*>(a[1]),&shape.lo,sizeof(Vec));
                std::memcpy(reinterpret_cast<void*>(a[2]),&shape.hi,sizeof(Vec));
                return 0;
            }
            CHECK(id==photo::screen);
            const auto v=std::bit_cast<Vec>(std::array{a[0],a[1]});
            auto x=shot.target.x-shot.eye.x,y=shot.target.y-shot.eye.y,z=shot.target.z-shot.eye.z;
            const float length=std::hypot(x,y,z);
            x/=length;y/=length;z/=length;
            const float flat=std::hypot(x,y);
            const auto dx=v.x-shot.eye.x,dy=v.y-shot.eye.y,dz=v.z-shot.eye.z;
            const float depth=x*dx+y*dy+z*dz;
            CHECK(depth>0.f && flat>.9f);
            const float h=2.f*depth*std::tan(Showroom::fov*.00872664626f);
            *reinterpret_cast<float*>(a[2])=.5f+(dx*y-dy*x)/(flat*h*aspect);
            *reinterpret_cast<float*>(a[3])=.5f-(dz*flat-z*(x*dx+y*dy)/flat)/h;
            return 1;
        }
    }
};
// Combine the camera's actual lens, 3D projection and the exact 2:1
// capture code for a low coupe, a bike, a tall truck and a long van.
static void photoFraming() {
    int photos=0,rotated=0,clearFloor=0;
    for (auto res:{SIZE{640,480},SIZE{800,600},SIZE{1280,720},SIZE{1280,800},SIZE{1366,768},SIZE{1600,900},
                   SIZE{1680,1050},SIZE{1920,1080},SIZE{1920,1200},SIZE{2560,1080},SIZE{2560,1440},SIZE{3440,1440},
                   SIZE{3840,2160},SIZE{5120,1440},SIZE{5120,2160},SIZE{7680,4320}})
    for (auto b:{Bounds{{-1.10f,-2.5f,-.5f},{1.10f,2.1f,.77f}},
                 Bounds{{-.42f,-1.2f,-.3f},{.4f,1.1f,.88f}},
                 Bounds{{-1.24f,-2.8f,-.63f},{1.24f,2.6f,1.65f}},
                 Bounds{{-1.49f,-3.9f,-.97f},{1.49f,3.8f,2.1f}}})
    for (bool indoor:{true,false}) for (float a:{.76f,-.76f,.77f,-.77f,.96f,-.96f,1.21f,-1.21f}) {
        const float aspect=float(res.cx)/res.cy;
        const float fov=indoor?Showroom::fov:Shot::fov;
        const float tv=std::tan(fov*.00872664626f);
        if (indoor && std::abs(a)<.8f) {
            for (float yaw:{0.f,.54f,.80f,1.57f,1.46f,1.68f,-.54f,-.80f,-1.57f}) for (float shift:{-.09f,0.f,.20f}) {
                const auto floor=Showroom::anchor;
                const Vec at{floor.x,floor.y,floor.z-b.lo.z+shift};
                const auto front=headingVector(yaw);
                auto loaded=b;loaded.lo.z=std::min(b.lo.z,floor.z-at.z);
                const auto pose=compose(at,front,loaded,a,aspect,Showroom::aperture,fov);
                Projection api{at,front,b,pose,aspect};
                const auto full=photo::bounds(api,Entity{5,6},emerus,true,floor.z);
                const auto rect=photo::crop(full,res.cx,res.cy);
                CHECK(rect && rect.w==2*rect.h && rect.x>=0 && rect.y>=0 &&
                      rect.x+rect.w<=res.cx && rect.y+rect.h<=res.cy);
                CHECK(full.x0*res.cx>rect.x && full.x1*res.cx<rect.x+rect.w &&
                      full.y0*res.cy>rect.y && full.y1*res.cy<rect.y+rect.h);
                CHECK(full.showroom && full.y1*res.cy<=rect.y+.971f*rect.h);
                auto standard=full; standard.showroom=false;
                const auto before=photo::crop(standard,res.cx,res.cy);
                CHECK(before.h==rect.h && before.x==rect.x && rect.y<=before.y);
                // In the old coupe and pickup photos the pale pad reached
                // row 208 of 256. At the same camera angle, project that
                // edge onto the floor and back into the new preferred shot.
                if (yaw==1.57f && a==-.76f && b.hi.y<3.7f && b.hi.y>1.3f) {
                    const auto dx=Showroom::bays[0].x+569.20f,dy=Showroom::bays[0].y-1459.3f;
                    const float travel=((pose.target.x-pose.eye.x)*dx+(pose.target.y-pose.eye.y)*dy) /
                        std::hypot(pose.target.x-pose.eye.x,pose.target.y-pose.eye.y);
                    const float v0=(before.y+before.h*(208.f/256.f))/res.cy;
                    for (float padHeight:{0.f,.12f}) {
                        const float height=pose.eye.z-floor.z-padHeight;
                        const float distance=height/std::tan(Shot::pitch+std::atan((2*v0-1)*tv));
                        const float theta=std::atan2(height,distance-travel);
                        const float v1=.5f+.5f*std::tan(theta-Shot::pitch)/tv;
                        CHECK(v1*res.cy>rect.y+rect.h);
                    }
                    ++clearFloor;
                }
                ++rotated;
            }
        }
        const auto shot=compose({},{0,1,0},b,a,aspect,indoor?Showroom::aperture:.405f,fov);
        const float dist=std::sqrt(shot.eye.squared(shot.target));
        photo::Box area;
        for (float x:{b.lo.x,b.hi.x}) for (float y:{b.lo.y,b.hi.y}) for (float z:{b.lo.z,b.hi.z}) {
            const float dx=x-shot.target.x,dy=y-shot.target.y,dz=z-shot.target.z;
            const float along=dx*std::sin(a)+dy*std::cos(a);
            const float depth=dist-along*std::cos(Shot::pitch)-dz*std::sin(Shot::pitch);
            CHECK(depth>0 && area.include(.5f+.5f*(dx*std::cos(a)-dy*std::sin(a))/(depth*tv*aspect),
                                 .5f-.5f*(dz*std::cos(Shot::pitch)-along*std::sin(Shot::pitch))/(depth*tv)));
        }
        auto crop=photo::crop(area,res.cx,res.cy);
        CHECK(crop && crop.w==crop.h*2 && crop.x>=0 && crop.y>=0 &&
              crop.x+crop.w<=res.cx && crop.y+crop.h<=res.cy);
        CHECK(area.x0*res.cx>crop.x && area.x1*res.cx<crop.x+crop.w &&
              area.y0*res.cy>crop.y && area.y1*res.cy<crop.y+crop.h);
        CHECK(area.x1-area.x0>.065f && area.y1-area.y0>.09f);
        ++photos;
    }
    CHECK(clearFloor==96);
    printf("Foreground pad below crop in %d preferred-bay projections.\n",clearFloor);
    printf("Wheel clearance and rotated capture in %d projections.\n",rotated);
    printf("Full model inside frame for %d showroom and outdoor projections.\n",photos);
}
static void framing() {
    constexpr float tv=.27732455f;
    const Vec origin{45,-100,185};
    for (auto b: {Bounds{{-1.25f,-2.8f,-.5f},{1.25f,2.3f,1.1f}},
                  Bounds{{-.42f,-1.2f,-.3f},{.4f,1.1f,.88f}},
                  Bounds{{-1.6f,-6.f,-.8f},{1.6f,4.2f,3.8f}}})
        for (auto aspect:{4.f/3,16.f/9,21.f/9,32.f/9}) for (int i=0;i<72;++i) {
            const float a=i*.08726646f, s=std::sin(a), c=std::cos(a);
            const auto shot=compose(origin,{0,1,0},b,a,aspect,.36f);
            const float d=std::sqrt(shot.eye.squared(shot.target));
            for (float x:{b.lo.x,b.hi.x}) for (float y:{b.lo.y,b.hi.y}) for (float z:{b.lo.z,b.hi.z}) {
                const float dx=x+origin.x-shot.target.x,dy=y+origin.y-shot.target.y,dz=z+origin.z-shot.target.z;
                const float along=dx*s+dy*c;
                const float depth=d-along*std::cos(Shot::pitch)-dz*std::sin(Shot::pitch);
                CHECK(depth>0 && std::abs((dx*c-dy*s)/(depth*tv*aspect))<.36f);
                CHECK(std::abs((dz*std::cos(Shot::pitch)-along*std::sin(Shot::pitch))/(depth*tv))<.57f);
            }
        }
}
int main() {
    lifecycle(); reject(); interiors(); wheelsAndGlass(); locations(); framing(); photoFraming();
    printf("3D checks passed: %d\n",checks);
}
