#pragma once
#include "story.hpp"
#include "ratings.hpp"
#include <type_traits>

// Native controls/user/stat_info_panel. UI layout and comparison conventions
// adapted from Says24/WainkScanner (MIT, see NOTICES.txt). Only the game's
// bindings render. Both mods use the same field types, labels and rounding.
namespace vp::ui {
using Byte=std::uint8_t;
constexpr U32 meters[]{0x0968799f,0x87fa1f00,0x2094cfec,0x9701e5dc,0x11122c71};
constexpr U32 meterTemplate=0x595e9db1, detailTemplate=0x3cda1865, number=0xd22a124d;
constexpr U32 makeLabel=0x8009f4ba,eraLabel=0xe4c7375a,seatsLabel=0x8fd61782;
struct Bar {
    Addr type{};
    U32 label{};
    float delta{},value{},low{},high{10},base{},target{};
    Byte visible{1},showPotential{},pad[2]{};
    float potential{};
    int direction{-1};
    U64 flags{};
};
// Shared 041716 always returns zero in slot +8, including for deltas.
// 044960 copies it to +24/+4C (potential icons). The comparison itself
// consists of the direction followed by a separate localized number.
struct Race {
    Addr type{},unused{},label{},primary{};
    U32 icon{};
    Byte potentialIcon{},gap[3]{};
    U32 direction{},pad{};
    Addr difference{};
    U64 secondaryVisible{1};
    Addr secondary{};
    U32 icon2{1};
    Byte potentialIcon2{},gap2[3]{};
    U32 direction2{},pad2{};
    Addr difference2{};
};
static_assert(offsetof(Bar,direction)==0x2c && sizeof(Bar)==0x38);
static_assert(offsetof(Race,potentialIcon)==0x24 && offsetof(Race,difference)==0x30 && offsetof(Race,potentialIcon2)==0x4c);
static_assert(offsetof(Race,difference2)==0x58 && sizeof(Race)==0x60);
inline void compare(Bar& bar,int value,int reference) {
    bar.base=reference/10.f;
    bar.value=bar.target=value/10.f;
    bar.delta=(value-reference)/10.f;
    bar.direction=value==reference ? -1 : value>reference ? 0 : 1;
}
inline U32 arrow(int delta) { return !delta ? 0u : delta>0 ? 1u : 2u; }
struct Types {
    Addr module{},hud{},panel{},bar{},row{},wrapper{},list{},race{},array{},integer{};
    static Types from(const fit::Program& gm,Addr image) {
        if (!gm.valid() || !gm.sharedCode()) return {};
        const auto mod=fit::get<Addr>(fit::get<Addr>(gm.object+0x148)+4*24);
        if (!mod || fit::get<U32>(mod+0x10)!=0xe435bf6c || fit::get<U32>(mod+0x28)!=2218) return {};
        const auto table=fit::get<Addr>(mod+0x30);
        const auto type=[&](U32 index,U64 name)->Addr{
            const Addr a=table+0x88ULL*index;
            return fit::get<U64>(a+0x10)==name && fit::get<U32>(a+0x1c)==index &&
                    fit::get<Addr>(a+0x50)==mod ? a : 0;
        };
        Types t{mod,type(500,0x37909fd2dfdba8f8),type(911,0x6c33b551b9d9e4c0),
            type(991,0x7476fe65d0323c89),type(180,0x139bf5c754fa8099),type(2061,0xf01bb5a624d7087a),
            type(723,0x55df1ebc096fa077),type(57,0x0612e7f0baccfc69),image+0xabc4750,image+0xabc4288};
        if (!t.hud || !t.panel || !t.bar || !t.row || !t.wrapper || !t.list || !t.race ||
            fit::get<U32>(t.array+28)!=0x80000014 || fit::get<U32>(t.integer+28)!=0x8000000b) return {};
        return t;
    }
    static bool is(Heap h,Addr p,Addr type,size_t n) {
        return type && h.object(p,n) && (h.get<Addr>(p)&0xffffffffffffffULL)==type;
    }
};
struct alignas(16) Array {
    Addr type{};
    U32 count{},pad{},stride{8},aux[5]{};
    Addr items[5]{};
};
static_assert(offsetof(Array,items)==0x28);
struct alignas(16) Number { Addr type; int value; U32 pad; };
struct Engine {
    using Notify=void(*)(Addr);
    using Create=Addr(*)(Addr*,int,U32,Addr);
    using Pin=int(*)(Addr);
    using Drop=void(*)(int);
    Addr image{};
    Types types{};
    Notify notify{};
    Create create{};
    Pin pin{};
    Drop drop{};
    bool bind(Addr base,const fit::Program& gm) {
        if (image==base && types.module && types.module==fit::get<Addr>(fit::get<Addr>(gm.object+0x148)+96)) return true;
        *this={};
        const auto t=Types::from(gm,base);
        if (!t.module || !fit::gameImage(base) ||
            fit::get<U64>(base+0x1517f10)!=0x4830ec8348535756 ||
            fit::get<U64>(base+0x3758ae0)!=0x244c894c28ec8348 ||
            fit::get<U64>(base+0x5171ec0)!=0x401f0ffae7e13be8 ||
            fit::get<U64>(base+0x5171ef0)!=0x401f0ffae7e10be8) return false;
        image=base; types=t;
        notify=reinterpret_cast<Notify>(base+0x1517f10);
        create=reinterpret_cast<Create>(base+0x3758ae0);
        pin=reinterpret_cast<Pin>(base+0x5171ec0);
        drop=reinterpret_cast<Drop>(base+0x5171ef0);
        return true;
    }
    Addr label(U32 key,int value=-1) const {
        if (!create || !key) return 0;
        Addr out{};
        Number boxed{types.integer,value,0};
        Array args{};
        args.count=1;
        args.items[0]=reinterpret_cast<Addr>(&boxed);
        create(&out,0,key,value<0 ? 0 : reinterpret_cast<Addr>(&args));
        return out;
    }
};
struct Roots {
    int ids[36]{};
    unsigned used{};
    Addr keep(const Engine& e,Addr text) {
        if (!text || used==std::size(ids)) return 0;
        int n=e.pin(text);
        if (n<0) return 0;
        ids[used++]=n;
        return text;
    }
    void release(const Engine& e) { while(used) e.drop(ids[--used]); }
};
// A workshop rating is one total plus an optional, separately colored
// difference. The native widget owns the arrow, tint, font and placement.
struct ScoreText {
    Addr value{},difference{};
    U32 direction{};
    void build(const Engine& e,Roots& roots,int after,int before,Addr current=0) {
        *this={};
        if (!after || !before) return;
        value=current?current:roots.keep(e,e.label(number,after));
        if (after==before || !value) return;
        difference=roots.keep(e,e.label(number,std::abs(after-before)));
        if (difference) direction=arrow(after-before);
    }
};
struct Binding {
    Addr panel{},list{},array{},race{};
    Addr rows[8]{};
    U32 count{};
    bool operator==(const Binding&) const = default;
    static Binding get(Heap h,const Types& t,Addr p) {
        if (!Types::is(h,p,t.panel,0xf8) || h.get<Byte>(p+8)!=1 || h.get<Byte>(p+0x90)!=1) return {};
        Binding b{};
        b.panel=p;
        b.list=h.get<Addr>(p+0x98);
        if (!Types::is(h,b.list,t.list,24)) return {};
        b.array=h.get<Addr>(b.list+8); b.count=h.get<U32>(b.list+16);
        if (!b.count || b.count>std::size(b.rows) || !Types::is(h,b.array,t.array,40+8*b.count) ||
            h.get<U32>(b.array+8)<b.count || h.get<U32>(b.array+16)!=8) return {};
        for (size_t i=0;i<b.count;++i) {
            const auto w=h.get<Addr>(b.array+40+8*i);
            if (!Types::is(h,w,t.wrapper,20)) return {};
            const auto row=h.get<Addr>(w+8);
            const auto key=h.get<U32>(w+16);
            if (key==meterTemplate && Types::is(h,row,t.bar,sizeof(Bar))) b.rows[i]=row;
            if (key==detailTemplate && Types::is(h,row,t.row,0x38)) b.rows[i]=row;
        }
        const auto r=h.get<Addr>(p+0xf0);
        if (h.get<Byte>(p+0xe8)==1 && Types::is(h,r,t.race,sizeof(Race))) b.race=r;
        return b;
    }
};

// Each write is scoped to the currently bound data model. When the game
// refreshes a field our previous value no longer owns it. Never revert
// values belonging to a later page, another screen or a reused object.
struct Fields {
    struct Field {
        Addr object{},type{},address{};
        size_t size{};
        U64 before{},after{};
    };
    Field saved[56]{};
    size_t count{};
    Roots roots{};
    Heap heap{};
    Binding binding{};
    template<class T>
    void set(const Engine& e,Addr obj,size_t off,T v) {
        static_assert(std::is_trivially_copyable_v<T> && sizeof(T)<=8);
        const Addr p=obj+off;
        if (!obj || !heap.has(p,sizeof(T))) return;
        U64 current{},wanted{};
        std::memcpy(&current,reinterpret_cast<void*>(p),sizeof(T));
        std::memcpy(&wanted,&v,sizeof(T));
        if (wanted==current) return;
        auto it=saved;
        for (;it!=saved+count && it->address!=p;++it) {}
        if (it==saved+count) {
            if (count==std::size(saved)) return;
            ++count;
        }
        if (it->address!=p || it->after!=current) {
            if constexpr(sizeof(T)==8) {
                if (current && off!=0x48 && heap.object(current,8) && !roots.keep(e,current)) return;
            }
            *it={obj,heap.get<Addr>(obj),p,sizeof(T),current,wanted};
        }
        it->after=wanted;
        std::memcpy(reinterpret_cast<void*>(p),&v,sizeof(T));
        e.notify(p);
    }
    void clear(const Engine& e,Heap now) {
        if (heap==now && heap.good() && e.notify && binding.panel &&
            Types::is(heap,binding.panel,e.types.panel,0xf8)) {
            while(count) {
                auto& f=saved[--count];
                if (heap.get<Addr>(f.object)!=f.type || !fit::exchange(f.address,&f.after,&f.before,f.size)) continue;
                e.notify(f.address);
            }
        }
        if (e.drop) roots.release(e);
        *this={};
    }
};
struct Live:Fields {
    ScoreText road{},off{};
    std::array<int,4> scores{};
    Roots scoreText{};
    bool apply(const Engine& e,Heap h,Addr panel,const Reference& ref,const Ratings& target,
               bool overrideMeters=false) {
        const auto next=Binding::get(h,e.types,panel);
        const bool compareScores=next.race && target.scores() && ref && ref.values.scores();
        const auto nextScores=compareScores ? std::array{target.road,target.dirt,ref.values.road,ref.values.dirt}
                                            : std::array<int,4>{};
        if (next!=binding || h!=heap || (scores[0] && scores!=nextScores)) {
            reset(e,h);
            heap=h;
            binding=next;
        }
        if (!binding.panel || (!ref && !overrideMeters)) return false;
        unsigned changed{};
        for (const auto row:binding.rows) {
            if (!Types::is(h,row,e.types.bar,sizeof(Bar))) continue;
            const auto data=h.get<Bar>(row);
            if (data.low!=0 || data.high!=10 || !(data.value>=0 && data.value<=10)) continue;
            for (size_t i=0;i<5;++i) {
                if (data.label!=meters[i]) continue;
                int value=overrideMeters ? target.meters[i] : static_cast<int>(std::lround(data.value*10));
                Bar b{};
                compare(b,value,ref?ref.values.meters[i]:value);
                set(e,row,0x1c,b.base); set(e,row,0x20,b.target);
                if (overrideMeters) set(e,row,0x10,b.value);
                set(e,row,0xc,b.delta); set(e,row,0x2c,b.direction);
                ++changed;
            }
        }
        if (changed && compareScores) {
            if (nextScores!=scores) {
                scores=nextScores;
                road.build(e,scoreText,target.road,ref.values.road);
                off.build(e,scoreText,target.dirt,ref.values.dirt);
            }
            const auto update=[&](const ScoreText& text,size_t offset) {
                if (text.value) set(e,binding.race,offset,text.value);
                set(e,binding.race,offset+12,Byte(0));
                set(e,binding.race,offset+16,text.direction);
                set(e,binding.race,offset+24,text.difference);
            };
            update(road,0x18);
            update(off,0x40);
        }
        return changed!=0;
    }
    void reset(const Engine& e,Heap h) {
        clear(e,h);
        if (e.drop) scoreText.release(e);
        road={}; off={}; scores={};
    }
};
} // namespace vp::ui
