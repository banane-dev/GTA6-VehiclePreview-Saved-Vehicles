#pragma once
#include "game_ui.hpp"
#include "vice.hpp"
#include "../third_party/minhook/include/MinHook.h"
#include <atomic>

// Scooter Bros uses the same native picker view as other vehicle selectors.
// The game owns positioning, text, controls, bar animation and localization.
// Adapted for ViceHook from Says24's ws_hooks_scooter (MIT, NOTICES.txt).
namespace vp::ui {
struct Visibility {
    using Tree=void(*)(Addr,Addr,U32);
    static inline Tree next{};
    static inline std::atomic<bool> wanted{},shown{},photographing{};
    static inline Addr image{};
    static inline bool ownHooks{};
    static inline std::atomic<Addr> forced{};
    static inline std::atomic<U32> before{};
    static bool pausedAt(Addr module) {
        return fit::get<Byte>(module+0x07446278) || fit::get<Byte>(module+0x0abbe2e0) ||
               fit::get<Byte>(module+0x0abbe2e1);
    }
    static void update(Addr node,Addr manager,U32 parent) {
        const bool active=wanted.load(std::memory_order_acquire) && !photographing.load();
        if ((active || forced.load()) && node && manager &&
            fit::get<Addr>(manager+0x20+0x6b*8)==node) {
            U32 value=fit::get<U32>(node+4);
            if (active && !(parent&10) && !pausedAt(image) && value<=3) {
                if (forced!=node || value!=1) before=value;
                constexpr U32 visible=1;
                if (value==1 || fit::exchange(node+4,&value,&visible,sizeof(value))) {
                    forced=node; shown=true; parent=0;
                }
            } else {
                shown=false;
                if (forced.exchange(0)==node && value==1) {
                    const U32 original=before.load();
                    fit::exchange(node+4,&value,&original,sizeof(value));
                }
            }
        }
        next(node,manager,parent);
    }
    static bool init(Addr base) {
        if (image) return image==base;
        if (fit::get<U64>(base+0x4f4e2c0)!=0x5756544156415741) return false;
        auto init=MH_Initialize();
        ownHooks=init==MH_OK;
        if (!ownHooks && init!=MH_ERROR_ALREADY_INITIALIZED) return false;
        const auto location=reinterpret_cast<void*>(base+0x4f4e2c0);
        image=base;
        if (MH_CreateHook(location,reinterpret_cast<void*>(&update),reinterpret_cast<void**>(&next))!=MH_OK ||
            MH_EnableHook(location)!=MH_OK) {
            if (ownHooks) MH_Uninitialize();
            next=nullptr; image=0; return false;
        }
        return true;
    }
    static void stop() {
        wanted=false; shown=false; photographing=false;
        if (!image) return;
        MH_DisableHook(reinterpret_cast<void*>(image+0x4f4e2c0));
        const Addr p=forced.exchange(0);
        if (p) {
            constexpr U32 one=1;
            const U32 old=before.load();
            fit::exchange(p+4,&one,&old,sizeof(old));
        }
        MH_RemoveHook(reinterpret_cast<void*>(image+0x4f4e2c0));
        if (ownHooks) MH_Uninitialize();
        image=0; next=nullptr;
    }
};

struct Display {
    Addr make{},name{},brand{},road{},off{},kind{},era{},seats{},reference{};
};
inline U32 vehicleClass(Addr image,U64 model) {
    // The catalog entry carries the model's actual localization tags.
    // Avoid spawning a vehicle or substituting a generic class string.
    constexpr U32 tags[]={0x79d9f935,0x7b447dd1,0x71951a8c,0x772201b8,0x683c8f2e,0x6999a47c,
        0x5ba9602c,0x5c1a0ce8,0x586d7d8e,0x58d5a45b,0x42baa594,0x503898da,0x380aeaa6,
        0x389a1d6a,0x2a117b00,0x2b2e7451,0x1eca823c,0x274d14f6,0x0ec93b76,0x1a96abfe,
        0x0504ac68,0x0c5ed8de,0xf33c44ac,0xf441a965,0xe6de6b0e,0xf02ad8ab,0xdb3f6097,
        0xe6444fbb,0xb7b874f9,0xd0bbc886,0x9fc0dcc8,0xb144d462};
    const auto catalog=fit::get<Addr>(image+0xa922f30), pool=fit::get<Addr>(image+0xab83ec0);
    if (!catalog || !pool) return 0;
    const auto count=fit::get<U32>(catalog+20);
    const auto offsets=fit::get<Addr>(catalog+24);
    if (!offsets || count>65536) return 0;
    for (U32 i=0;i<count;++i) {
        auto off=fit::get<U32>(offsets+i*4);
        const auto entry=pool+off;
        if (!off || fit::get<U64>(entry+32)!=model || fit::get<Byte>(entry+25)!=1) continue;
        const auto record=fit::get<Addr>(entry+16);
        if (!record) break;
        const auto n=fit::get<U32>(record+0x54);
        const auto list=fit::get<Addr>(record+0x58);
        if (!list || n>128) break;
        for (U32 j=0;j<n;++j) {
            const U32 tag=fit::get<U32>(list+4*j);
            if (std::find(std::begin(tags),std::end(tags),tag)!=std::end(tags)) return tag;
        }
        break;
    }
    return 0;
}
inline Display labels(const Hook& api,const Engine& e,Roots& roots,const Focus& f,const Details& d) {
    const auto text=[&](U32 key,int v=-1) {return roots.keep(e,e.label(key,v));};
    const U64 key=f.car.model;
    const auto query=[&](U64 native)->U64 {return api.exists(native)?api.read<U64>(native,key):0;};
    Display out{};
    out.make=text(static_cast<U32>(query(0xc25d404cf77fa2cd)));
    out.name=text(static_cast<U32>(query(0x18e48fd30685e9fa)));
    out.brand=query(0x925cced065f1d275);
    if (d.values.scores()) { out.road=text(number,d.values.road); out.off=text(number,d.values.dirt); }
    if (d.details || f.page==Page::stored) {
        if (d.base && d.base.values.scores() && api.exists(0x18e48fd30685e9fa))
            out.reference=text(api.read(0x18e48fd30685e9fa,d.base.item->key));
        out.kind=text(vehicleClass(e.image,key));
        if (d.info.year) out.era=text(0x3731983c,d.info.year/10);
        if (d.info.seats) out.seats=text(0xc777f9c9,d.info.seats);
    }
    return out;
}

struct alignas(16) Wrapper { Addr type{},value{}; U32 key{},pad{}; Addr reserved{}; };
struct alignas(16) Row { Addr type{}; U32 key{},pad{}; U64 blank[2]{}; Addr text{},unused{}; Byte active{},tail[15]{}; };
struct alignas(16) List { Addr type{},array{}; U32 count{},version{}; Addr extra{}; };
struct alignas(16) Provider { Addr type{},pad[2]{},panel{},unused[12]{}; };
static_assert(offsetof(Row,text)==0x20 && offsetof(Row,active)==0x30 && offsetof(Provider,panel)==0x18);
struct alignas(16) Data {
    Provider provider{};
    alignas(16) Byte panel[0x110]{};
    List list{};
    Array array{};
    Wrapper wrappers[5]{};
    Bar bars[5]{};
    U64 alignRows{};
    Row rows[5]{};
    Race race{};
    template<class T> void put(size_t index,T v) {std::memcpy(panel+index,&v,sizeof(v));}
    void init(const Types& t) {
        *this={};
        provider.type=t.hud; provider.panel=reinterpret_cast<Addr>(panel);
        put(0,t.panel);
        list.type=t.list; list.array=reinterpret_cast<Addr>(&array);
        array.type=t.array;
        array.aux[0]=1; array.aux[1]=10;
        std::memcpy(array.aux+3,&t.wrapper,sizeof(Addr));
        put(0x98,reinterpret_cast<Addr>(&list));
        race.type=t.race;
        put(0xf0,reinterpret_cast<Addr>(&race));
    }
    // The compact phone presenter renders icon, arrow and value only.
    // Ask its localized value layout to reserve the actual difference
    // before the total. Leave the game's full workshop and scan rows alone.
    std::array<int,2> compact(const Engine& e,Roots& roots,const Details& d) {
        std::array<int,2> applied{};
        if (!panel[0xe8] || d.details || !d.base || !d.base.values.scores() || !d.values.scores()) return applied;
        auto pair=[&](Addr& value,Addr& difference,int change) {
            if (!change || !difference || !value || !e.create) return 0;
            Array args{};
            args.count=2;args.items[0]=difference;args.items[1]=value;
            Addr out{};
            e.create(&out,0,0x84092ebc,reinterpret_cast<Addr>(&args));
            if (!roots.keep(e,out)) return 0;
            value=out;
            difference=0; // never draw the difference twice
            return change;
        };
        applied[0]=pair(race.secondary,race.difference2,d.values.dirt-d.base.values.dirt);
        applied[1]=pair(race.primary,race.difference,d.values.road-d.base.values.road);
        return applied;
    }
    void fill(const Engine& e,Roots& roots,const Display& out,const Details& d) {
        const auto& t=e.types;
        init(t);
        const bool compareAgainst=static_cast<bool>(d.base);
        const bool specs=d.details || !d.values.rated();
        const bool pages=d.pageable && d.values.rated();
        const auto add=[&](Addr value,U32 key){
            auto& w=wrappers[list.count];
            w={t.wrapper,value,key,0};
            array.items[list.count++]=reinterpret_cast<Addr>(&w);
        };
        if (specs) {
            auto item=[&](U32 k,Addr v){
                if (!v) return;
                auto& row=rows[list.count];
                row.type=t.row; row.key=k; row.text=v; row.active=1;
                add(reinterpret_cast<Addr>(&row),detailTemplate);
            };
            item(makeLabel,out.kind); item(eraLabel,out.era); item(seatsLabel,out.seats);
            // On the second page the same icons give the original values
            // and the label identifies the vehicle being compared against.
            if (out.reference && compareAgainst && d.base.values.scores()) {
                race.label=out.reference;
                race.primary=roots.keep(e,e.label(number,d.base.values.road));
                race.secondary=roots.keep(e,e.label(number,d.base.values.dirt));
                panel[0xe8]=race.primary && race.secondary;
            }
        } else {
            for (size_t i=0;i<5;++i) {
                auto& b=bars[i]; b.type=t.bar; b.label=meters[i];
                compare(b,d.values.meters[i],compareAgainst?d.base.values.meters[i]:d.values.meters[i]);
                add(reinterpret_cast<Addr>(&b),meterTemplate);
            }
            if (out.road && out.off) {
                race.label=roots.keep(e,e.label(0x00e253a3));
                race.primary=out.road; race.secondary=out.off;
                if (compareAgainst && d.base.values.scores()) {
                    ScoreText road{},off{};
                    road.build(e,roots,d.values.road,d.base.values.road,out.road);
                    off.build(e,roots,d.values.dirt,d.base.values.dirt,out.off);
                    race.primary=road.value; race.direction=road.direction;
                    race.secondary=off.value; race.direction2=off.direction;
                    race.difference=road.difference;
                    race.difference2=off.difference;
                }
                panel[0xe8]=1;
            }
        }
        array.count=list.count; list.version=1;
        panel[8]=1; panel[9]=pages; put(12,pages && specs ? 1:0);
        put(16,pages ? 2:1); put(20,-1);
        panel[0x29]=out.make || out.name;
        put(0x30,out.make); put(0x40,out.name); put(0x48,out.brand);
        panel[0x90]=list.count!=0;
    }
};
struct Picker {
    using Register=void(*)(U32,const Addr*);
    using Unregister=void(*)(const Addr*);
    using All=void(*)(Addr);
    using Add=void(*)(Addr,int);
    Register bind{};
    Unregister unbind{};
    All all{};
    Add added{};
    Data data{};
    std::array<int,2> changes{};
    Addr provider{};
    Roots roots{};
    U64 releaseAt{},last{};
    bool visible{};
    bool attach(Addr image) {
        if (bind) return true;
        if (fit::get<U64>(image+0x59d4340)!=0x4853575656415741 ||
            fit::get<U64>(image+0x1a1b1c0)!=0x5756544156415741 ||
            fit::get<U64>(image+0x44d1430)!=0x4860ec8348535756 ||
            fit::get<U64>(image+0x5915100)!=0xec83485357565641 ||
            !Visibility::init(image)) return false;
        bind=reinterpret_cast<Register>(image+0x59d4340);
        unbind=reinterpret_cast<Unregister>(image+0x1a1b1c0);
        all=reinterpret_cast<All>(image+0x44d1430);
        added=reinterpret_cast<Add>(image+0x5915100);
        return true;
    }
    void detach(const Engine& e) {
        if (provider) unbind(&provider);
        provider=releaseAt=0;changes={};
        roots.release(e);
    }
    void show(const Engine& e,const Hook& api,const Focus& f,const Details& d,U64 now) {
        detach(e);
        const auto out=labels(api,e,roots,f,d);
        data.fill(e,roots,out,d);
        changes=data.compact(e,roots,d);
        provider=reinterpret_cast<Addr>(&data.provider);
        bind(0x5aa04bb4,&provider);
        const auto field=reinterpret_cast<Addr>(data.panel+0x98);
        all(field);
        for (U32 i=0;i<data.list.count;++i) added(field,i);
        // The reused picker provider does not get the workshop's per-field
        // notifications automatically. Publish both totals, then their
        // directions and localized differences, even when clearing a seat.
        e.notify(reinterpret_cast<Addr>(data.panel+0xe8));
        if (data.panel[0xe8]) {
            auto& race=data.race;
            const auto update=[&](auto& value) {e.notify(reinterpret_cast<Addr>(&value));};
            update(race.primary); update(race.potentialIcon); update(race.direction); update(race.difference);
            update(race.secondary); update(race.potentialIcon2); update(race.direction2); update(race.difference2);
        }
        last=now; visible=true;
        Visibility::wanted=true;
    }
    void hide(const Engine& e,U64 now,bool discard=false) {
        Visibility::wanted=false;
        if (discard) { detach(e); visible=false; return; }
        if (visible) {
            detach(e);
            // A hidden frame clears the game's last picker selection.
            data.init(e.types);
            provider=reinterpret_cast<Addr>(&data.provider);
            bind(0x5aa04bb4,&provider);
            releaseAt=now+100;
            visible=false;
        } else if (releaseAt && now>=releaseAt) detach(e);
    }
};
} // namespace vp::ui
