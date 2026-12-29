#pragma once
#include "spin.hpp"
#include "garage_key.hpp"
#include "photos.hpp"
#include <cstdio>

namespace vp::showroom {
// No second window. The worker receives a detached snapshot, never a game
// pointer. A single immutable texture is loaded from the script thread.
struct Render {
    std::atomic<bool> running{};
    HMODULE pin{};
    Mesh mesh;
    fs::path file;
    bool ok{};
    static void CALLBACK work(PTP_CALLBACK_INSTANCE instance,void* context) {
        auto& self=*static_cast<Render*>(context);
        FreeLibraryWhenCallbackReturns(instance,self.pin);
        try {
            ttpf::Picture frame{512,256,std::vector<U32>(512*256)};
            Studio studio;
            studio.draw(self.mesh,.94f,512,256,frame.bgra.data());
            std::error_code ec;
            fs::create_directories(self.file.parent_path(),ec);
            self.ok=!ec && savePicture(self.file,frame);
        } catch (...) {self.ok=false;}
        self.mesh={};
        self.running.store(false,std::memory_order_release);
    }
    bool start(const fs::path& output,Mesh&& snapshot) {
        if (!snapshot.valid() || !GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS,
            reinterpret_cast<LPCWSTR>(&work),&pin)) return false;
        file=output;mesh=std::move(snapshot);ok=false;running=true;
        if (TrySubmitThreadpoolCallback(&work,this,nullptr)) return true;
        FreeLibrary(pin);running=false;mesh={};return false;
    }
};
inline fs::path studioPath(const Settings& settings,const Vehicle& car,const Look& saved,U64 quality) {
    if (!car.valid() || !car.saveKey || !saved.signature || settings.cache.empty()) return {};
    return (settings.cache/L"Studio"/hexName((U64(car.saveKey)<<32)|saved.signature)/
        hexName(quality)/photoName(car)).replace_extension(L".bmp");
}
constexpr U64 paintColor=0xcc9674c536710c5c,request=0x9db903cf05d701c5,
    ready=0x622a2e49ed7c4747,release=0xd742b065b5269106;
inline bool color(const Hook& api,U32 item,Vec& value) {
    if (!item || !api.exists(paintColor)) return false;
    alignas(16) int r[4]{},g[4]{},b[4]{};
    if (!(api.read(paintColor,item,Addr(r),Addr(g),Addr(b))&255)) return false;
    value={float(std::clamp(*r,0,255)),float(std::clamp(*g,0,255)),float(std::clamp(*b,0,255))};
    return true;
}
struct Turntable {
    Render render{};
    std::map<fs::path,int> loaded;
    Identity identity{};
    Vehicle selected{},resolved{};
    Photo actual{};
    Look saved{};
    bool pending{};
    U64 since{},next{},requested{},verifyAt{};
    bool warned{};
    void releaseAsset(const Hook& api) {
        if (requested) api.read(release,std::exchange(requested,0ull));
    }
    void close(const Hook& api) {
        releaseAsset(api);
        pending=false; selected={}; resolved={}; saved={}; actual={};
        since=next=verifyAt=0; warned=false;
    }
    void problem(const Hook& api,const char* text) {
        if (!warned) api.log(text);
        warned=true;
    }
    void tick(const Hook& api,Addr base,Heap heap,const Vehicle& car,const Model& item,U64 now,
              const Settings& settings,Photos& photos,const PictureWindow& windowFrame,float aspect) {
        Data read{base,&local};
        if (car!=selected) {
            close(api);
            selected=car; since=now; next=now+90;
        }
        if (pending) {
            if (render.running.load(std::memory_order_acquire)) return;
            pending=false;
            const int id=render.ok ? api.texture(asUtf8(render.file).c_str()) : -1;
            if (id<0) {
                problem(api,"VehiclePreview: saved build texture unavailable.");next=now+1200;return;
            }
            loaded.emplace(render.file,id);
            actual={ImageState::available,id,false};
            verifyAt=now;
            api.log("VehiclePreview: saved build texture ready in UI.");
        }
        if (actual.id>=0 && now>=verifyAt) {
            std::vector<U32> ids;
            U32 code{};
            verifyAt=now+620;
            if (!read.codes(resolved,ids,code) || code!=saved.signature) {close(api);return;}
            // A capture can finish on the same frame the phone opens.
            if (settings.garagePhotos && !actual.personal) {
                auto newer=photos.exact(settings,resolved,code,api);
                if (newer.personal) actual=newer;
            }
        }
        if (actual.id>=0) {windowFrame.draw(api,actual,aspect);return;}
        if (!render.running.load(std::memory_order_acquire)) {
            if (now<next) return;
            next=now+80;
            if (!saved.model) {
                resolved=car;
                auto signature=identity.resolve(base,heap,resolved);
                if (signature && settings.garagePhotos) {
                    actual=photos.exact(settings,resolved,signature,api);
                    if (actual.personal) {
                        saved.signature=signature; verifyAt=now+600;
                        windowFrame.draw(api,actual,aspect);
                        api.log("VehiclePreview: verified build photo drawn in UI.");
                        return;
                    }
                }
            }
            if (!saved.model && !read.look(resolved,saved)) {
                saved={}; next=now+520;
                if (now-since>800 && !warned) {
                    char msg[180]{};
                    std::snprintf(msg,sizeof(msg),"VehiclePreview: no saved build %08X %016llX (%08X %08X %08X %08X).",
                        car.id,car.model,car.variant,car.saveKey,car.data38,car.data3c);
                    problem(api,msg);
                }
                return;
            }
            if (!read.drawable(car.model)) {
                if (now-since>5400) {
                    problem(api,"VehiclePreview: model streaming timed out. No catalog image substituted.");
                    releaseAsset(api); next=now+1400; since=now; return;
                }
                if (api.exists(request) && api.exists(ready) && api.exists(release) && read.info(car.model)) {
                    if (!requested) api.log("VehiclePreview: streaming showroom model without spawning.");
                    requested=car.model;
                    api.read(request,requested,0);
                }
                return;
            }
            if (requested && !(api.read(ready,requested)&255) && now-since<1200) return;
            U64 quality=1;
            Assembly build;
            if (!build.chassis(read,saved,std::strstr(item.group,"Bike")!=nullptr)) {
                releaseAsset(api);
                problem(api,"VehiclePreview: unreadable model geometry.");
                next=now+800;return;
            }
            unsigned resident=0;
            for (const auto& attachment:saved.parts) {
                if (read.drawable(attachment.key)) {++resident;quality=(quality^attachment.key)*1099511628211ull;}
                build.part(read,saved,attachment);
            }
            build.finish();
            unsigned colors=0;
            for (int j=0;j<4;++j) {
                if (color(api,saved.paint[j],build.mesh.paint[j])) colors|=1u<<j;
                else if (j) build.mesh.paint[j]=build.mesh.paint[0];
            }
            releaseAsset(api);
            if (!(colors&1)) {
                build.mesh.paint[0]={114,120,128};
                problem(api,"VehiclePreview: paint not exposed, neutral shading.");
            }
            const auto c=build.mesh.paint[0];
            char line[256]{};
            std::snprintf(line,sizeof(line),"VehiclePreview: 3D %s save %08X, %u parts, %zu triangles, extras %u, loaded %u/%zu, wheels %u, paint %08X RGB %d/%d/%d (mask %X).",
                item.name,resolved.saveKey,saved.count,build.mesh.indices.size()/3,build.used,resident,saved.parts.size(),
                build.wheels,saved.paint[0],int(c.x),int(c.y),int(c.z),colors);
            api.log(line);
            quality=(quality^build.mesh.indices.size())*1099511628211ull;
            for (auto paint:build.mesh.paint) quality=(quality^rgb(paint))*1099511628211ull;
            const auto file=studioPath(settings,resolved,saved,quality);
            if (auto i=loaded.find(file);i!=loaded.end()) {
                actual={ImageState::available,i->second,false};verifyAt=now+600;
                windowFrame.draw(api,actual,aspect);
            } else {
                pending=!file.empty() && render.start(file,std::move(build.mesh));
                if (!pending) {
                    problem(api,"VehiclePreview: cannot queue saved build preview.");
                    next=now+1200;
                }
            }
        }
    }
};
} // namespace vp::showroom
