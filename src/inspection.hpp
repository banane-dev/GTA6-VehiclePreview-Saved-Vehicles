#pragma once
#include "studio.hpp"
#include "recorder.hpp"
#include "exposure.hpp"
#include "daylight.hpp"

namespace vp {
struct PreviewHook : Hook {
    BOOL (*spawn)(U64,studio::Vec,float,Entity*){};
    U32 dealerId() const {
        return dealer::find(reinterpret_cast<Addr>(base()),&showroom::local);
    }
    bool connect() {
        if (!bind()) return false;
        load(GetModuleHandleW(L"ViceHook.dll"),"spawnVehicle",spawn);
        return true;
    }
};

// The menu owns a single window-only capture worker. Each private
// vehicle is retired before advancing to the next saved record.
struct Inspection {
    studio::Scene scene{};
    studio::Config config{};
    photo::Feed feed{};
    photo::Job job{};
    studio::Key key{};
    U32 code{};
    U64 startTime{},guardAt{},snapAt{},deadline{};
    bool done{},accepted{},trouble{};
    unsigned liveFrames{};
    photo::Exposure exposure{};
    photo::Daylight daylight{};
    unsigned saved{};
    using State=photo::Job::State;
    using Stream=photo::Feed::State;
    void init(PreviewHook& api,const Settings& settings) {
        config.mode=settings.nativeUI && settings.picture && settings.garagePhotos && settings.inspection ? 1:0;
        config.delay=0;config.rotate=0;config.booth=true;
        scene.init(api,config,settings.hud.trace);
        if (scene.available) api.log("VehiclePreview: saved-car showroom ready. Scooter Bros only.");
    }
    void reset(PreviewHook& api,Entity ped) {
        if (scene.open || scene.clone || scene.pending || scene.camera>=0) scene.close(api,ped);
        key={};code=0;startTime=guardAt=snapAt=deadline=0;
        done=accepted=trouble=false;liveFrames=0;exposure={};
    }
    void close(PreviewHook& api,Entity ped={}) {
        daylight.close(api);
        reset(api,ped);
        scene.room.close(api);scene.site={};
        feed.close();
    }
    void finish(PreviewHook& api,Entity ped,const char* why=nullptr) {
        scene.close(api,ped);done=true;accepted=false;
        if (why) api.log(why);
    }
    void collect(PreviewHook& api,Photos& photos) {
        if (scene.retiring) scene.dispose(api,{});
        if (job.state.load(std::memory_order_acquire)!=State::finished) return;
        char line[160]{};
        if (job.ok) {
            photos.updated(job.key);++saved;
            std::snprintf(line,sizeof(line),"VehiclePreview: world photo saved %08X-%016llX. Camera released, copy %s.",
                job.key.id,job.key.model,scene.clone?"retiring":"removed");
        } else std::snprintf(line,sizeof(line),"VehiclePreview: world photo write failed %08X.",job.key.id);
        api.log(line);
        job.state.store(State::idle,std::memory_order_release);
    }
    void tick(PreviewHook& api,const Settings& settings,Addr base,const Vehicle& car,U32 signature,Entity ped,
              U64 now,float aspect,bool covered,unsigned attempt) {
        const auto id=studio::Key::of(car);
        const auto window=surface::foreground();
        if (!covered || !scene.available || !id || !signature || !ped || !window || window!=feed.window ||
            feed.stop || api.key(VK_INSERT)) {close(api,ped);return;}
        if (id!=key || code!=signature) {reset(api,ped);key=id;code=signature;startTime=now;}
        if (done || job.state.load()!=State::idle) return;
        const auto state=feed.state.load();
        if (state==Stream::off || state==Stream::failed || now>startTime+12500) {
            trouble=state==Stream::off || state==Stream::failed;
            finish(api,ped,"VehiclePreview: window session lost or display timed out.");return;
        }
        config.attempt=attempt;
        const auto result=scene.tick(api,config,car,ped,now,false,true,aspect,.405f,covered);
        if (result==studio::Status::failed || result==studio::Status::noRecord) {
            finish(api,ped);return;
        }
        if (result!=studio::Status::live) {
            if (accepted || snapAt) {finish(api,ped,"VehiclePreview: photo interrupted.");}
            return;
        }
        if (!snapAt) {
            daylight.check(api);
            guardAt=now;snapAt=now+(attempt?640u:340u);deadline=now+(attempt?2800u:1850u);
        }
        ++liveFrames;
        if (now>deadline) {
            char msg[168]{};
            std::snprintf(msg,sizeof(msg),"VehiclePreview: %08X timeout, frames %u, detail %u/%u, changing cells %u.",
                          car.id,liveFrames,exposure.strong,exposure.edges,exposure.changed);
            finish(api,ped,msg);return;
        }
        if ((scene.inside && !scene.resting) || now<snapAt || liveFrames<9 || state==Stream::requested || state==Stream::opening) return;
        // A cancelled or obstructed shot can finish on the worker after the
        // vehicle has been retired. Never attach it to the next garage entry.
        if (state==Stream::ready && !accepted) {
            Stream ready=Stream::ready;
            feed.state.compare_exchange_strong(ready,Stream::idle);
            return;
        }
        const auto area=photo::bounds(api,scene.clone,car.model,true,scene.room.floor.z);
        RECT client{};
        const bool fit=surface::size(window,client) && photo::crop(area,client.right,client.bottom) &&
            (area.x1-area.x0)>.065f && (area.y1-area.y0)>.09f;
        if (state==Stream::ready) {
            U32 latest{};
            std::vector<U32> ids;
            showroom::Data data{base,&showroom::local};
            const bool matched=data.codes(car,ids,latest) && latest==code;
            const bool visible=fit && scene.clearView(api);
            const bool valid=visible && window==job.window && job.key==car &&
                scene.clone==job.entity && job.area.stable(area) && matched;
            const bool pixels=feed.ok;
            const bool stable=valid && pixels && exposure.ready(feed.image);
            if (stable) job.tile=std::move(feed.image);
            Stream ready=Stream::ready;
            feed.state.compare_exchange_strong(ready,Stream::idle);
            if (!valid) {
                char msg[168]{};
                std::snprintf(msg,sizeof(msg),"VehiclePreview: discarded frame %08X, pixels=%d view=%d fit=%d stable=%d build=%08X.",
                    car.id,int(pixels),int(visible),int(fit),int(job.area.stable(area)),latest);
                finish(api,ped,msg);return;
            }
            if (!stable) {
                accepted=false;snapAt=now+60;
                return;
            }
            // Retire the display copy before the asynchronous write.
            job.expose=true;
            finish(api,ped);
            if (job.start(State::writing)) {
                char msg[168]{};
                std::snprintf(msg,sizeof(msg),"VehiclePreview: %s %08X in %llu ms, camera %llu ms, luma %u, detail %u/%u, build %08X.",
                    scene.inside?"showroom":"local",car.id,now-startTime,now-guardAt,exposure.mid,exposure.strong,exposure.edges,code);
                api.log(msg);
            } else api.log("VehiclePreview: could not submit world photo.");
            return;
        }
        if (state!=Stream::idle || !fit) return;
        constexpr U64 shown=0x805bfb3500369134;
        if (api.exists(shown) && !(api.read(shown,scene.clone.a,scene.clone.b)&255)) return;
        if (api.exists(studio::Scene::alpha)) {
            const auto opacity=api.read(studio::Scene::alpha,scene.clone.a,scene.clone.b)&255;
            if (opacity<250) {
                if (api.exists(studio::Scene::restoreAlpha))
                    api.read(studio::Scene::restoreAlpha,scene.clone.a,scene.clone.b);
                return;
            }
        }
        if (!scene.clearView(api)) {
            finish(api,ped,"VehiclePreview: photo view blocked. Copy released.");return;
        }
        job.file=worldPhoto(buildPath(settings,car,code));
        job.window=window;job.key=car;job.entity=scene.clone;job.area=area;
        accepted=!job.file.empty() && feed.request(job.area);
        if (!accepted) {trouble=true;finish(api,ped,"VehiclePreview: window frame unavailable.");}
    }
};
} // namespace vp
