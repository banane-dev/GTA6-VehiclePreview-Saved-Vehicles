#pragma once
#include "inspection.hpp"
#include "progress.hpp"
#include "storage.hpp"

namespace vp {
// The first three lists are the app's active, stored and service records.
// The fourth is a merged UI list of pointers, never a Vehicle array.
inline bool garageRows(Heap heap,Addr phone,Addr arrayType,std::vector<Vehicle>& result) {
    if (!phone || !heap.object(phone,0x190) || !arrayType) return false;
    Addr type{},item{};
    std::vector<Vehicle> rows;
    for (Addr off:{0xa8,0xb0,0xb8}) {
        const auto list=heap.get<Addr>(phone+off);
        if (!heap.object(list,24)) return false;
        const auto array=heap.get<Addr>(list+8);
        const auto count=heap.get<U32>(list+16);
        if (count>1024 || !heap.object(array,40+64ull*count) ||
            (heap.get<Addr>(array)&0xffffffffffffffULL)!=arrayType ||
            heap.get<U32>(array+8)<count || heap.get<U32>(array+16)!=64) return false;
        if (!type) {type=heap.get<Addr>(list);item=heap.get<Addr>(array+32);}
        if (!type || !item || type!=heap.get<Addr>(list) || item!=heap.get<Addr>(array+32)) return false;
        for (U32 j=0;j<count;++j) {
            auto car=heap.get<Vehicle>(array+40+64ull*j);
            if (car.valid() && storage::eligible(car.saveKey) && car.resolve()) rows.push_back(car);
        }
    }
    result=std::move(rows);
    return true;
}
struct Album {
    struct Entry {
        Vehicle car{};
        U32 code{};
        unsigned attempt{};
        bool same(const Vehicle& other) const {
            return car.id==other.id && car.model==other.model && car.saveKey==other.saveKey;
        }
    };
    Entry current{};
    std::vector<Entry> todo;
    Addr source{};
    U64 refresh{},lastChange{},next{};
    Vehicle focus{};
    bool paused{},opened{};
    U64 started{},endAt{};
    unsigned initial{};
    size_t phoneCount{},storedCount{};
    PhotoProgress progress{};
    bool covered() const { return started && !paused; }
    void clear(PreviewHook& api,Inspection& camera,Entity ped) {
        camera.close(api,ped);*this={};
    }
    bool rebuild(Addr base,Heap heap,Addr phone,const Settings& settings,const Vehicle& selected,U32 signature,
                 const storage::Slots* slots=nullptr) {
        std::vector<Vehicle> rows;
        showroom::Data data{base,&showroom::local};
        if (garageRows(heap,phone,base+0xabc4750,rows) &&
            std::any_of(rows.begin(),rows.end(),[&](const Vehicle& car){return Entry{car}.same(selected);})) {
            phoneCount=rows.size();
            storedCount=storage::append(data,heap,rows,slots);
        } else {
            rows.clear();rows.push_back(selected);
            phoneCount=1;storedCount=0;
        }
        std::vector<U32> ids;
        std::vector<Entry> queue;
        for (const auto& car:rows) {
            U32 code{};
            if (!car.valid() || !storage::eligible(car.saveKey) || !data.codes(car,ids,code) || !code) continue;
            if (Entry{car}.same(selected) && signature!=code) continue;
            auto exists=[&](const Entry& entry){return entry.code==code && storage::sameBuild(entry.car,car);};
            if (std::any_of(queue.begin(),queue.end(),exists)) continue;
            auto path=buildPath(settings,car,code);
            if (path.empty() || completePhoto(worldPhoto(path))) continue;
            auto latest=verifiedPhoto(settings,car,code);
            if (latest!=path && latest!=sidePhoto(path) && completePhoto(latest)) continue;
            queue.push_back({car,code});
        }
        todo=std::move(queue);
        return !todo.empty();
    }
    // A transient failure goes to the tail once. Count each garage record
    // exactly once, even if a different camera site was needed.
    bool record(bool success,bool fatal) {
        if (!success && !fatal && !current.attempt) {
            ++current.attempt;
            todo.push_back(current);
            return false;
        }
        ++progress.completed;
        if (success) ++progress.saved;
        return true;
    }
    bool tick(PreviewHook& api,Inspection& camera,Entity ped,Addr base,Heap heap,Addr phone,
              const Settings& settings,const Vehicle& selected,U32 signature,U64 now,float aspect,bool permit,
              msg::Text tr,Photos& photos,const storage::Slots& slots) {
        if (!permit || !phone || !camera.scene.available || !signature ||
            !surface::foreground() || api.key(VK_INSERT)) {clear(api,camera,ped);return false;}
        if (source!=phone) {clear(api,camera,ped);source=phone;}
        if (paused) return false;
        auto& stream=camera.feed;
        using Stream=Inspection::Stream;
        auto abort=[&]() {
            camera.close(api,ped);
            if (started) {paused=true;api.log("VehiclePreview: batch stopped. Camera released.");}
        };
        if (focus.id!=selected.id || focus.model!=selected.model) {
            if (started) {abort();return false;}
            focus=selected;lastChange=now;
        }
        if (!started && now<lastChange+500) return false;
        if (!started && now>=refresh) {
            rebuild(base,heap,phone,settings,selected,signature,&slots);
            refresh=now+2500;
        }
        if (!started && todo.empty()) return false;
        const auto seated=currentCar(api,ped),moving=seated?seated:ped;
        if (!(std::abs(api.read<float>(studio::speed,moving.a,moving.b))<.55f) ||
            !api.read(studio::fadedIn) || api.read(studio::dead,ped.a,ped.b) ||
            (api.exists(studio::cutscene) && api.read(studio::cutscene))) {
            abort();lastChange=now;return false;
        }
        if (!started) {
            if (stream.state!=Stream::off || camera.job.state!=Inspection::State::idle) return false;
            auto item=std::find_if(todo.begin(),todo.end(),[&](const Entry& e){return e.same(selected);});
            if (item!=todo.end()) std::iter_swap(item,todo.begin());
            started=now;initial=camera.saved;
            for (const auto& entry:todo) camera.scene.room.reserve(api,entry.car.model);
            progress.total=static_cast<unsigned>(todo.size());
            char msg[156]{};
            std::snprintf(msg,sizeof(msg),"VehiclePreview: full-screen world photos, %u missing or changed. %zu phone, %zu stored only.",
                          progress.total,phoneCount,storedCount);
            api.log(msg);
        }
        if (endAt && now>=endAt) {paused=true;return false;}
        // Suppress the native select action while the list is covered.
        constexpr U64 disable=0xf863094301664992;
        if (api.exists(disable)) api.read(disable,0,0xc7b5340a,1);
        auto end=[&](bool error) {
            camera.close(api,ped);progress.failed=error;progress.complete=!error;
            endAt=now+(progress.saved==progress.total?390u:1050u);
            char msg[133]{};
            std::snprintf(msg,sizeof(msg),"VehiclePreview: album %s. %u/%u saved. Camera and window session released.",
                error?"interrupted":"complete",progress.saved,progress.total);
            api.log(msg);
        };
        if (!endAt && current.code && camera.done && camera.job.state==Inspection::State::idle) {
            const bool stop=camera.trouble;
            const bool success=camera.saved>initial+progress.saved;
            const bool final=record(success,stop);
            if (success) {
                progress.last=current.car.resolve();
                auto picture=photos.exact(settings,current.car,current.code,api);
                progress.picture=picture.personal?picture.id:-1;
            } else {
                char msg[132]{};
                std::snprintf(msg,sizeof(msg),"VehiclePreview: %08X %s.",current.car.id,
                    final?"unavailable, no image cached":"retry queued at same showroom bay");
                api.log(msg);
            }
            current={};next=now;
            camera.reset(api,ped);
            if (stop || todo.empty()) end(stop || progress.saved<progress.total);
        }
        if (!endAt && !current.code && !todo.empty()) {
            current=todo.front();todo.erase(todo.begin());
            progress.current=current.car.resolve();
        }
        if (!endAt && now>=started+100) {
            stream.until=now+2100;
            if (!opened) {
                opened=stream.begin(surface::foreground());
                if (!opened) end(true);
            }
            const auto state=stream.state.load();
            if (!endAt && (state==Stream::off || state==Stream::failed ||
                (state==Stream::opening && now>started+2000))) end(true);
            if (!endAt && state!=Stream::opening && current.code && now>=next &&
                camera.scene.room.poll(api,ped,now,aspect)) {
                if (!camera.scene.room.usable) {end(true);progress.draw(api,aspect,tr,now);return true;}
                camera.daylight.begin(api,stream.window);
                std::vector<U32> ids;
                U32 latest{};
                showroom::Data data{base,&showroom::local};
                if (!camera.done) {
                    if (!data.codes(current.car,ids,latest) || latest!=current.code)
                        camera.finish(api,ped,"VehiclePreview: garage setup changed before photo.");
                    else camera.tick(api,settings,base,current.car,current.code,ped,now,aspect,true,current.attempt);
                }
            }
        }
        progress.draw(api,aspect,tr,now);
        return true;
    }
};
} // namespace vp
