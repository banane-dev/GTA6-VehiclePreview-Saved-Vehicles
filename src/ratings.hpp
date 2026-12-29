#pragma once
#include "focus.hpp"
#include <cmath>

namespace vp {
struct Entity {
    U64 a{}, b{};
    bool operator==(const Entity&) const = default;
    explicit operator bool() const { return (a|b)!=0; }
};
static_assert(sizeof(Entity)==16);

namespace carNative {
constexpr U64 sitting=0x86dcf03d57f755e2; // IS_PED_SITTING_IN_VEHICLE
constexpr U64 current=0xe5d157829f6b52fe, previous=0xf4f4e615d069188d;
constexpr U64 exists=0xd1f0e9882bd42914, vehicle=0xa03313b33c26950b, model=0x6def2c9a2589560c;
constexpr U64 registered=0x3f960d8d8dcaad87, hasId=0xcb9b2320262e3240, getId=0x889d0264bb249d8d;
constexpr U64 baseRatings=0xc2cd1fde5f355294, seats=0x00c5e83c65a878c9, year=0xe88bdd93351703eb;
constexpr U32 ownerId=0x45eebd7d;
}

template<class Api> bool validCar(const Api& api, Entity h) {
    return h && api.read(carNative::exists,h.a,h.b) && api.read(carNative::vehicle,h.a,h.b);
}
template<class Api> Entity currentCar(const Api& api, Entity ped) {
    using namespace carNative;
    if (!ped || !api.exists(current) || !api.exists(vehicle)) return {};
    auto h=api.template read<Entity>(current,ped.a,ped.b,0);
    return validCar(api,h) ? h : Entity{};
}
// GET_VEHICLE_PED_IS_USING alone may still name the car while exiting.
// Keep the broader test for camera safety and parked-photo ownership.
template<class Api> Entity seatedCar(const Api& api, Entity ped) {
    auto h=currentCar(api,ped);
    if (!h || !api.exists(carNative::sitting)) return {};
    return (api.read(carNative::sitting,ped.a,ped.b,h.a,h.b)&255) ? h : Entity{};
}
template<class Api> U32 carId(const Api& api, Entity h) {
    using namespace carNative;
    if (api.exists(registered) && api.exists(hasId) && api.exists(getId) &&
        api.read(registered,ownerId,3) && api.read(hasId,h.a,h.b,ownerId))
        return api.read(getId,h.a,h.b,ownerId);
    return 0;
}

struct Ratings {
    std::array<uint8_t,5> meters{};
    int road{}, dirt{};
    bool live{};
    bool rated() const { return meters!=std::array<uint8_t,5>{}; }
    bool scores() const { return road>0 && road<5000 && dirt>0 && dirt<5000; }
};
struct Surface { float score,speed,handling,accel,unused,strength; };
static_assert(sizeof(Surface)==24);
struct ScoreRow { U64 key; Ratings stats; };
inline constexpr ScoreRow scores[] = {
#include "scores.inc"
};
inline Ratings fallbackScores(U64 key) {
    const auto end=std::end(scores);
    const auto it=std::lower_bound(std::begin(scores),end,key,
        [](const ScoreRow& row,U64 id){return row.key<id;});
    return it!=end && it->key==key ? it->stats : Ratings{};
}

// Shared 41EEF / 44CFF and 156D80 truncate the five values to tenths.
// The third result cell holds strength, not the fourth road attribute.
inline Ratings unpack(Surface on,Surface off,bool live) {
    Ratings r{};
    if (!(on.score>=1 && on.score<5000 && off.score>=1 && off.score<5000)) return {};
    const float raw[]={on.speed*.1f,on.accel*.1f,on.handling*.1f,off.handling*.1f,off.strength*100.f};
    for (size_t i=0;i<5;++i) {
        if (!(raw[i]>=0 && raw[i]<101)) return {};
        r.meters[i]=static_cast<uint8_t>(raw[i]);
    }
    if (!r.rated() || (on.score==10 && off.score==10)) return {};
    r.road=static_cast<int>(on.score);
    r.dirt=static_cast<int>(off.score);
    r.live=live;
    return r;
}
template<class Api> Ratings stock(const Api& api,const Model& item) {
    Ratings r{item.meters};
    // The base-model query knows nothing about special builds. Do not mix
    // a special edition's meters with a different car's racing classes.
    if (item.special()) return r;
    Ratings data{};
    if (api.exists(carNative::baseRatings)) {
        auto on=api.template read<Surface>(carNative::baseRatings,item.key,0);
        auto off=api.template read<Surface>(carNative::baseRatings,item.key,1);
        data=unpack(on,off,false);
    }
    if (!data.rated()) data=fallbackScores(item.key);
    if (r.rated()) data.meters=r.meters;
    return data;
}
struct Specs { U32 year{}, seats{}; };
template<class Api> Specs specs(const Api& api,U64 key) {
    Specs out{};
    if (api.exists(carNative::year)) out.year=api.read(carNative::year,key);
    if (api.exists(carNative::seats)) out.seats=api.read(carNative::seats,key);
    if (out.year<1900 || out.year>2099) out.year=0;
    if (out.seats>20) out.seats=0;
    return out;
}

// Shared 6BC091 + 442868 publish the completed five-meter array at +18
// and the vehicle's road/off-road scores at +94/+98. Reject the separate
// modification preview (+10, +9C/+A0) and partially populated records.
inline Ratings activeRatings(Heap h,Addr p,Entity car) {
    if (!car || !h.object(p,0xa4) || h.get<Entity>(p+0x80)!=car ||
        !h.object(h.get<Addr>(p+8),0xf8) || (h.get<U32>(p+0x28)&16)) return {};
    Addr a=h.get<Addr>(p+0x18);
    if (!h.object(a,0x28+5*4) || h.get<U32>(a+8)!=5 || h.get<U32>(a+0x10)!=4) return {};
    Ratings r{};
    r.road=h.get<int>(p+0x94); r.dirt=h.get<int>(p+0x98);
    if (!r.scores() || (r.road==10 && r.dirt==10)) return {};
    for (size_t i=0;i<5;++i) {
        U32 value=h.get<U32>(a+0x28+i*4);
        if (value>100) return {};
        r.meters[i]=static_cast<uint8_t>(value);
    }
    r.live=r.rated();
    return r;
}

struct Reference {
    Entity car{};
    const Model* item{};
    U32 id{};
    Ratings values{};
    bool seated{};
    explicit operator bool() const { return seated && car && item && values.rated(); }
    bool same(const Vehicle& other) const {
        return seated && car && item && id && id!=UINT32_MAX && id==other.id && item->key==other.model;
    }
};

// A reference lives only for the current seat. A garage ID can identify
// the same record, but is never required for a borrowed or street vehicle.
struct Comparison {
    Reference base{};
    Reader search{};
    Addr panel{};
    U64 retry{};
    template<class Api>
    void update(const Api& api,Heap h,Entity current,U64 now) {
        using namespace carNative;
        if (h!=search.heap) { *this={}; search.heap=h; }
        if (!current || !h.good() || !api.exists(model) || !api.exists(vehicle)) {
            base={}; panel=search.cursor=retry=0;
            return;
        }
        const Entity car=current;
        const U64 key=api.template read<U64>(model,car.a,car.b);
        if (car!=base.car || !base.item || key!=base.item->key) {
            Vehicle v{};
            v.model=key;
            v.id=carId(api,car);
            base={car,v.resolve(),v.id,{},true};
            panel=search.cursor=retry=0;
            if (base.item) base.values=stock(api,*base.item);
        }
        // The game can attach the garage record a few frames after entry.
        if (base.item && (!base.id || base.id==UINT32_MAX) && now>=retry)
            base.id=carId(api,car);
        if (!base.item || now<retry) return;
        Ratings r=activeRatings(h,panel,car);
        if (!r.live) {
            panel=0;
            const U64 cell=car.a ? car.a : car.b;
            const U32 tag=static_cast<U32>(cell);
            const bool upper=tag<0x10000 && (cell>>32)>tag;
            const U32 offset=(car.a ? 0x80u : 0x88u)+(upper ? 4u : 0u);
            const U32 needle=upper ? static_cast<U32>(cell>>32) : tag;
            search.scan(search.cursor,2u<<20,needle,needle,[&](Addr q,U32) {
                if (q<offset) return false;
                r=activeRatings(h,q-offset,car);
                if (!r.live) return false;
                panel=q-offset;
                return true;
            });
        }
        if (r.live) { base.values=r; retry=now+300; search.cursor=0; }
        else if (!search.cursor) retry=now+1200;
    }
};

// Only completed, owned-vehicle observations are kept. Never persist
// these across loads or match another copy of a model by name.
struct GarageReadings {
    struct Sample { U64 key{}; U32 id{}; Ratings values{}; };
    std::array<Sample,64> entries{};
    size_t index{};
    void observe(const Reference& ref) {
        if (!ref || !ref.id || ref.id==UINT32_MAX || !ref.values.live) return;
        const Sample value{ref.item->key,ref.id,ref.values};
        for (auto& sample:entries) if (sample.id==ref.id) {sample=value; return;}
        entries[index]=value;
        index=(index+1)%entries.size();
    }
    Ratings lookup(const Vehicle& v) const {
        if (v.valid()) for (const auto& sample:entries)
            if (sample.id==v.id && sample.key==v.model) return sample.values;
        return {};
    }
};

struct Details {
    Ratings values{};
    Reference base{};
    Specs info{}, referenceInfo{};
    bool details{}, pageable{}, observed{};
};
struct PageSwitch {
    bool visible{},down{},details{};
    bool poll(bool show,bool pressed) {
        if (!show) { *this={}; return false; }
        if (visible && pressed && !down) details=!details;
        visible=true; down=pressed;
        return details;
    }
};
} // namespace vp
