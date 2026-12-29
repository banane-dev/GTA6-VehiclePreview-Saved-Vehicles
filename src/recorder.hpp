#pragma once
#include "surface.hpp"
#include "exposure.hpp"
#include "car_photo.hpp"
#include "photos.hpp"
#include "sight.hpp"

namespace vp::photo {
// Capture and disk writes run off the game fiber. Between them the fiber
// checks the entity, garage ID, game window and framing a second time.
struct Job {
    enum class State { idle, grabbing, ready, writing, finished };
    std::atomic<State> state{State::idle};
    HMODULE pin{};
    HWND window{};
    Box area{};
    Entity entity{};
    Vehicle key{};
    ttpf::Picture tile{};
    fs::path file;
    bool ok{},expose{};
    static void CALLBACK work(PTP_CALLBACK_INSTANCE call,void* context) {
        auto& self=*static_cast<Job*>(context);
        FreeLibraryWhenCallbackReturns(call,self.pin);
        const bool grab=self.state.load(std::memory_order_acquire)==State::grabbing;
        self.ok=false;
        try {
            if (grab) self.ok=capture(self.window,self.area,self.tile);
            else {
                std::error_code ec;
                fs::create_directories(self.file.parent_path(),ec);
                if (self.expose) Exposure::balance(self.tile);
                self.ok=!ec && savePicture(self.file,self.tile);
                self.tile={};
            }
        } catch (...) {}
        self.state.store(grab?State::ready:State::finished,std::memory_order_release);
    }
    bool start(State next) {
        state.store(next,std::memory_order_release);
        if (GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS,reinterpret_cast<LPCWSTR>(&work),&pin)) {
            if (TrySubmitThreadpoolCallback(work,this,nullptr)) return true;
            FreeLibrary(pin);
        }
        state.store(State::idle,std::memory_order_release);
        return false;
    }
};
template<class Api> Vehicle identify(const Api& api,Entity entity) {
    Vehicle car{};
    if (!entity) return car;
    car.id=carId(api,entity);
    if (car.id && car.id!=UINT32_MAX)
        car.model=api.template read<U64>(carNative::model,entity.a,entity.b);
    return car;
}
struct Recorder {
    Job job{};
    Entity riding{};
    Vehicle current{};
    Box fixed{};
    U64 next{},stableSince{},requested{},deadline{};
    bool done{},down{},cancelled{},warned{},walking{},upgrade{},side{};
    showroom::Identity identity{};
    U32 stampCode{};
    U64 recheck{};
    unsigned attempts{};

    void leave() {
        cancelled=true; stableSince=requested=0;
    }
    void reset() {
        leave(); riding={}; current={}; done=down=false; stampCode=0; walking=upgrade=side=false; recheck=0; identity={}; next=0; attempts=0;
    }
    bool stillValid(HWND window,Entity car,const Vehicle& key,Box area,U64 now) const {
        return !cancelled && window && window==job.window && now<=deadline &&
               car==job.entity && key.valid() && key==job.key && job.area.stable(area);
    }
    template<class Api>
    void poll(const Api& api,const Settings& settings,Photos& photos,Entity ped,bool allowed,U64 now,Addr image=0,Heap heap={}) {
        const auto state=job.state.load(std::memory_order_acquire);
        if (state==Job::State::finished) {
            if (job.ok) {
                photos.updated(job.key);
                char msg[152]{};
                std::snprintf(msg,sizeof(msg),"VehiclePreview: saved actual GTA photo %08X-%016llX, %s, %s.",
                              job.key.id,job.key.model,walking?"on foot":"seated",side?"side view":"standard");
                api.log(msg);
            } else api.log("VehiclePreview: cannot save garage photo. Check the local cache folder.");
            job.state.store(Job::State::idle,std::memory_order_release);
        }
        const HWND window=allowed ? surface::foreground() : nullptr;
        if (!window) leave();
        if (state==Job::State::grabbing || state==Job::State::writing) return;
        if (state==Job::State::ready) {
            const auto seat=window?currentCar(api,ped):Entity{};
            const auto entity=window && walking && !seat && validCar(api,job.entity)?job.entity:seat;
            const auto key=identify(api,entity);
            auto verified=key;
            const auto signature=settings.nativeUI ? identity.resolve(image,heap,verified) : 0u;
            const auto area=entity?bounds(api,entity,key.model):Box{};
            if (job.ok && (!walking || requested || clearView(api,ped,entity,area)) &&
                (!side || goodAngle(api,entity)) && signature==stampCode && (!settings.nativeUI || (signature && verified.saveKey==current.saveKey)) &&
                stillValid(window,entity,verified,area,now)) {
                done=true; upgrade=settings.nativeUI && !side && !requested;
                requested=stableSince=0;
                if (!job.start(Job::State::writing)) api.log("VehiclePreview: could not queue photo save.");
                return;
            }
            if (!job.ok && !cancelled) {
                if (!warned) api.log("VehiclePreview: window capture unavailable. No photo cached.");
                warned=true;
                if (++attempts>=2) done=true;
            }
            job.tile={}; job.state.store(Job::State::idle,std::memory_order_release);
            next=now+1800; requested=stableSince=0;
        }
        if (!window) return;
        const bool keyDown=api.key(VK_CONTROL) && api.key('O');
        const bool manual=keyDown && !down;
        down=keyDown;
        // An automatic shoot is permitted only on the confirmed phone
        // list. A parked photo is always a separate explicit request.
        if (!manual && !requested) return;
        if (!manual && now<next) return;
        next=now+175;
        const auto seated=currentCar(api,ped);
        const auto entity=seated?seated:settings.nativeUI ? parkedInView(api,heap,ped,manual || now<requested):Entity{};
        if (!entity) {
            if (riding) reset();
            if (manual) api.log("VehiclePreview: no owned car fully in view. Face the parked car with the phone closed.");
            next=now+360;
            return;
        }
        if (walking==bool(seated)) { stableSince=requested=0;walking=!seated; }
        if (riding!=entity || manual || now>=recheck) {
            auto key=identify(api,entity);
            const auto signature=settings.nativeUI ? identity.resolve(image,heap,key) : 0u;
            recheck=now+1200;
            if (riding!=entity || key!=current || signature!=stampCode) {
                riding=entity; current=key; stampCode=signature; requested=stableSince=0; attempts=0;
                const auto original=settings.nativeUI ? buildPath(settings,key,signature) : garagePath(settings,key);
                const auto file=settings.nativeUI ? latestPhoto(original) : original;
                done=file.empty() || !key.resolve() || completePhoto(file);
                upgrade=done && !file.empty() && settings.nativeUI && file==original && completePhoto(original);
            }
        }
        if (!current.valid() || !current.resolve() || (settings.nativeUI && !stampCode)) return;
        if (manual) {
            requested=now+4500; stableSince=0; attempts=0;
            api.log("VehiclePreview: refresh requested. Keep the parked vehicle in view.");
        }
        if (requested && now>requested) requested=0;
        if (done && !requested && !upgrade) return;
        const bool better=settings.nativeUI && !requested && goodAngle(api,entity);
        if (done && !requested && !better) {stableSince=0;return;}
        if (side!=better) {side=better;stableSince=0;}
        const Box box=bounds(api,entity,current.model);
        RECT client{};
        if (!surface::size(window,client) || !crop(box,client.right,client.bottom)) {
            stableSince=0; return;
        }
        if (!stableSince || !fixed.stable(box)) {
            fixed=box; stableSince=now; return;
        }
        if (now-stableSince<(requested?130u:walking?300u:570u)) return;
        auto verify=identify(api,entity);
        const auto code=settings.nativeUI ? identity.resolve(image,heap,verify) : 0u;
        if (verify!=current || code!=stampCode) { reset(); return; }
        job.file=settings.nativeUI ? buildPath(settings,current,code) : garagePath(settings,current);
        if (settings.nativeUI && requested) job.file=newPhoto(job.file);
        else if (side) job.file=sidePhoto(job.file);
        job.entity=entity; job.key=current; job.window=window; job.area=box;
        cancelled=false; deadline=now+1800;
        if (!job.start(Job::State::grabbing)) {
            done=true; requested=0;
            api.log("VehiclePreview: could not queue vehicle photo.");
        }
    }
};
} // namespace vp::photo
