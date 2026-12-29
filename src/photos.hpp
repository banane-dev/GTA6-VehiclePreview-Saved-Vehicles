#pragma once
#include "panel.hpp"
#include "settings.hpp"
#include <atomic>
#include <map>

namespace vp {
inline std::string hexName(U64 key) {
    char s[17]{};
    std::snprintf(s,sizeof(s),"%016llX",key);
    return s;
}
inline std::string photoName(const Vehicle& v) {
    char s[40]{};
    std::snprintf(s,sizeof(s),"%08X-%016llX.png",v.id,v.model);
    return s;
}

inline fs::path garagePath(const Settings& s,const Vehicle& car) {
    if (s.cache.empty() || !car.valid()) return {};
    return (s.cache/L"Garage"/photoName(car)).replace_extension(L".bmp");
}

inline fs::path buildPath(const Settings& s,const Vehicle& car,U32 code) {
    if (!car.valid() || !car.saveKey || !code || s.cache.empty()) return {};
    return (s.cache/L"Garage"/L"physical"/hexName((U64(car.saveKey)<<32)|code)/photoName(car)).replace_extension(L".bmp");
}

// ViceHook caches texture IDs by path, even if a file is replaced. Keep
// manual retakes in the same build-specific directory under immutable names.
// A new automatic path also bypasses cached textures of failed cutouts.
// Keep only explicit manual retakes above a single-exposure world photo.
inline fs::path retakePath(const fs::path& original,U64 captureTime) {
    if (original.empty() || !captureTime) return {};
    return original.parent_path()/original.stem()/(hexName(captureTime)+".bmp");
}
inline fs::path sidePhoto(const fs::path& original) {
    if (original.empty()) return {};
    return original.parent_path()/original.stem()/L"side.bmp";
}
inline fs::path worldPhoto(const fs::path& original) {
    if (original.empty()) return {};
    return original.parent_path()/original.stem()/L"showroom185.bmp";
}
inline bool completePhoto(const fs::path& file) {
    std::error_code ec;
    return !file.empty() && fs::file_size(file,ec)==54+512*256*4 && !ec;
}
inline fs::path latestPhoto(const fs::path& original) {
    if (original.empty()) return {};
    auto directory=original.parent_path()/original.stem();
    fs::path best;
    std::error_code ec;
    for (fs::directory_iterator i(directory,ec),end;!ec && i!=end;i.increment(ec)) {
        const auto& file=i->path();
        const auto stem=file.stem().wstring();
        if (stem.size()!=16 || stem.find_first_not_of(L"0123456789ABCDEF")!=std::wstring::npos ||
            file.extension()!=L".bmp" || (!best.empty() && file<=best)) continue;
        std::error_code check;
        if (!i->is_symlink(check) && !check && i->is_regular_file(check) && !check &&
            i->file_size(check)==54+512*256*4 && !check) best=file;
    }
    if (!best.empty()) return best;
    auto world=worldPhoto(original);
    if (completePhoto(world)) return world;
    auto side=sidePhoto(original);
    return completePhoto(side)?side:original;
}
// The workshop knows the garage ID, but a hotel/garage-only save may
// have no row in Scooter Bros. The same setup, model and parts signature
// must match, even if the player subsequently registers this exact car.
inline fs::path verifiedPhoto(const Settings& s,const Vehicle& car,U32 code) {
    const auto exact=buildPath(s,car,code);
    if (exact.empty()) return {};
    auto latest=latestPhoto(exact);
    if (latest!=exact && latest!=sidePhoto(exact)) return latest;
    if (car.id!=car.saveKey) {
        auto stored=car;
        stored.id=car.saveKey;
        const auto file=worldPhoto(buildPath(s,stored,code));
        if (completePhoto(file)) return file;
    } else {
        // The inverse transition (registered to storage only) retains
        // the original capture. Never search outside this exact build.
        const auto suffix=L"-"+fs::path(hexName(car.model)).wstring();
        std::error_code ec;
        for (fs::directory_iterator i(exact.parent_path(),ec),end;!ec && i!=end;i.increment(ec)) {
            const auto leaf=i->path().filename().wstring();
            if (leaf.size()!=25 || !leaf.ends_with(suffix) ||
                leaf.find_first_not_of(L"0123456789ABCDEF")!=8) continue;
            std::error_code check;
            if (i->is_symlink(check) || check || !i->is_directory(check) || check) continue;
            auto alias=i->path();alias+=L".bmp";
            auto existing=latestPhoto(alias);
            if (existing!=alias && existing!=sidePhoto(alias) && completePhoto(existing)) return existing;
        }
    }
    return latest;
}
inline fs::path newPhoto(const fs::path& original) {
    FILETIME now{};
    GetSystemTimePreciseAsFileTime(&now);
    U64 captureTime=(U64(now.dwHighDateTime)<<32)|now.dwLowDateTime;
    const auto previous=latestPhoto(original);
    if (!previous.empty() && previous!=original && previous!=sidePhoto(original) && previous!=worldPhoto(original)) {
        const U64 last=std::wcstoull(previous.stem().c_str(),nullptr,16);
        if (last<UINT64_MAX) captureTime=std::max(captureTime,last+1);
    }
    return retakePath(original,captureTime);
}

struct PhotoJob {
    enum class State { idle, working, finished };
    std::atomic<State> state{State::idle};
    HMODULE pin{};
    U64 key{};
    fs::path store, output;
    bool ok{};
    std::string reason;

    void run() noexcept {
        ok=false;
        try {
            reason.clear();
            std::error_code ec;
            if (fs::file_size(output,ec)==sizeof(BITMAPFILEHEADER)+sizeof(BITMAPINFOHEADER)+512*256*4 && !ec) {
                ok=true;
                return;
            }
            if (store.empty()) { reason="Set GameFolder in VehiclePreview.ini."; return; }
            if (!ttpf::open(store.wstring(),&reason)) return;
            ttpf::Picture pic;
            if (!ttpf::decode(key,&pic,1,&reason)) return;
            fs::create_directories(output.parent_path(),ec);
            if (!ec && savePicture(output,pic)) ok=true;
            else reason="Cannot write the picture cache.";
        } catch (...) { ok=false; }
    }

    // Only the texture reader and file IO run here. The ViceHook API and
    // the game are exclusively accessed from the script fiber.
    static void CALLBACK work(PTP_CALLBACK_INSTANCE instance, void* context) {
        auto& job=*static_cast<PhotoJob*>(context);
        FreeLibraryWhenCallbackReturns(instance,job.pin);
        job.run();
        job.state.store(State::finished,std::memory_order_release);
    }
    void submit(const Settings& s, U64 picture) {
        key=picture;
        store=s.store;
        output=s.cache/(hexName(picture)+".bmp");
        state.store(State::working,std::memory_order_release);
        // Keep the ASI loaded through the end of this callback, including
        // when a plugin reload is requested halfway through a decode.
        if (GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS,
                               reinterpret_cast<LPCWSTR>(&work),&pin)) {
            if (TrySubmitThreadpoolCallback(work,this,nullptr)) return;
            FreeLibrary(pin);
        }
        run();
        state.store(State::finished,std::memory_order_release);
    }
};

struct Photos {
    PhotoJob job{};
    std::map<U64,int> textures;
    std::map<std::pair<U32,U64>,int> garage;
    fs::path exactPath;
    int exactID=-1;
    template<class Api>
    Photo exact(const Settings& s,const Vehicle& car,U32 code,Api& api) {
        const auto file=buildPath(s,car,code);
        if (file.empty()) return {};
        if (file!=exactPath || exactID<0) {
            exactPath=file; exactID=-1;
            std::error_code ec;
            const auto latest=verifiedPhoto(s,car,code);
            if (fs::file_size(latest,ec)==54+512*256*4 && !ec)
                exactID=api.texture(asUtf8(latest).c_str());
        }
        return exactID>=0 ? Photo{ImageState::available,exactID,true} : Photo{};
    }
    void updated(const Vehicle& car) {
        exactPath.clear(); exactID=-1;
        garage.erase({car.id,car.model});
        if (car.id==record && car.model==model) hide();
    }
    U32 record{};
    U64 model{}, wanted{}, since{};
    int custom=-1;
    void hide() { record=0; wanted=0; custom=-1; }

    template<class Hook>
    Photo select(const Settings& s,const Vehicle& car,const Model& m,U64 now,Hook& hook) {
        if (job.state.load(std::memory_order_acquire)==PhotoJob::State::finished) {
            if (job.ok) {
                const int id=hook.texture(asUtf8(job.output).c_str());
                if (id>=0) textures[job.key]=id;
                else {
                    textures[job.key]=-1;
                    hook.log("VehiclePreview: ViceHook could not load a cached picture.");
                }
            } else {
                textures[job.key]=-1;
                hook.log(("VehiclePreview: Picture unavailable. "+job.reason).c_str());
            }
            job.state.store(PhotoJob::State::idle,std::memory_order_release);
        }
        if (car.id!=record || model!=car.model) {
            model=car.model; record=car.id; custom=-1;
            const auto name=photoName(car);
            std::error_code ec;
            for (const auto* folder:{&s.photos,&s.legacyPhotos}) {
                if (folder->empty()) continue;
                const auto file=*folder/name;
                if (!fs::is_regular_file(file,ec)) continue;
                custom=hook.texture(asUtf8(file).c_str());
                break;
            }
            if (custom<0 && car.valid() && !s.cache.empty()) {
                const auto key=std::pair{car.id,car.model};
                if (auto t=garage.find(key); t!=garage.end()) custom=t->second;
                else {
                    const auto saved=garagePath(s,car);
                    if (fs::is_regular_file(saved,ec)) {
                        custom=hook.texture(asUtf8(saved).c_str());
                        if (custom>=0) garage[key]=custom;
                    }
                }
            }
        }
        if (custom>=0) return {ImageState::available,custom,true};
        if (!m.picture || s.cache.empty()) return {};
        if (wanted!=m.picture) { wanted=m.picture; since=now; }
        if (const auto i=textures.find(wanted);i!=textures.end())
            return i->second>=0 ? Photo{ImageState::available,i->second} : Photo{};
        // Skip fast scroll-throughs. A finished job can only populate its
        // own cache entry, never another vehicle's card.
        if (now-since>=35 && job.state.load(std::memory_order_acquire)==PhotoJob::State::idle)
            job.submit(s,wanted);
        return {ImageState::waiting};
    }
};
} // namespace vp
