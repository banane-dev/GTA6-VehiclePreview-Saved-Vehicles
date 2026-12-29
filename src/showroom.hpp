#pragma once
#include "catalog.hpp"
#include <vector>
#include <cmath>
#include <cstring>
#include <limits>

// Read-only snapshot of a saved vehicle. No entity is ever created. The
// runtime layouts below apply only to 1794606036, checked by the caller.
// See NOTICES for the chomp drawable/meshlet and material documentation.
namespace vp::showroom {
using Half=uint16_t;
using Octet=uint8_t;
struct Vec {
    float x{},y{},z{};
    Vec operator+(Vec b) const {return {x+b.x,y+b.y,z+b.z};}
    Vec operator-(Vec b) const {return {x-b.x,y-b.y,z-b.z};}
    Vec operator*(float f) const {return {x*f,y*f,z*f};}
    float dot(Vec b) const {return x*b.x+y*b.y+z*b.z;}
    Vec unit() const {return *this*(1.f/std::sqrt(std::max(.000001f,dot(*this))));}
    bool ok(float bound) const {return dot(*this)<bound*bound;}
};
struct Mount {
    Vec x{1,0,0},y{0,1,0},z{0,0,1},origin{};
    Vec rotate(Vec p) const {return x*p.x+y*p.y+z*p.z;}
    Vec point(Vec p) const {return rotate(p)+origin;}
};
struct Vertex { Vec p,n; Octet slot{},kind{}; };
struct Mesh {
    std::vector<Vertex> vertices;
    std::vector<U32> indices;
    Vec low{100,100,100},high{-100,-100,-100};
    Vec paint[4]{};
    bool valid() const {return vertices.size()>40 && indices.size()>100 && (high-low).dot(high-low)>.25f;}
    void extend(Vec p) {
        low={std::min(p.x,low.x),std::min(p.y,low.y),std::min(p.z,low.z)};
        high={std::max(p.x,high.x),std::max(p.y,high.y),std::max(p.z,high.z)};
    }
};
struct Part {
    U64 key{};
    U32 bone{},slot{};
    Octet type{};
};
struct Look {
    U64 model{};
    U32 paint[4]{};
    Octet channel[256]{};
    std::vector<Part> parts;
    U32 signature{},count{};
};
inline constexpr U32 paints[]={0xfdb508cb,0x96853611,0x5a3d8325,0x32a87bf6};
inline constexpr U32 groups[]={0x7ed76b9f,0x4c440679,0xa16130b6,0xe506a8bb};
inline constexpr Addr fragments=0xa92e8a0,drawables=0xa92e7d0;

// A bounded reader is shared with the offline tests. Never retain a
// pointer to a streaming asset across a frame or pass one to a worker.
template<class Read> struct Data {
    Addr base;
    Read copy;
    template<class T> T get(Addr p) const {
        T t{};
        if (p>=65536 && p<0x800000000000ull && copy(p,&t,sizeof t)) return t;
        return {};
    }
    U32 u(Addr p) const {return get<U32>(p);}
    Half h(Addr p) const {return get<Half>(p);}
    Addr q(Addr p) const {return get<Addr>(p);}
    Addr info(U64 key) const {
        auto table=base+0x76d5cd0;
        auto n=u(table+4);
        if (!key || !n || n>65536) return 0;
        auto bucket=table+8+(key%n)*88;
        const auto count=u(bucket+4);
        if (count>65535) return 0;
        auto keys=q(bucket+8);
        for (U32 j=0;j<count;++j) if (q(keys+8ull*j)==key) {
            U32 id=u(q(bucket+24)+4ull*j)&0x3fffff;
            auto p=q(q(base+0x76d5c98)+size_t(id)*u(base+0x76d5ca0));
            return p && q(p+96)==key ? p : 0;
        }
        return 0;
    }
    Addr item(U32 key) const {
        const Addr index=q(base+0xab83eb8),pool=q(base+0xab83ec0),offsets=q(index+24);
        U32 lo=0,hi=u(index+20);
        if (!pool || !offsets || hi>4000000) return 0;
        while (lo<hi) {
            U32 mid=(lo+hi)/2;
            auto p=pool+u(offsets+4ull*mid);
            U32 id=u(p+32);
            if (id==key) return p;
            if (id<key) lo=mid+1; else hi=mid;
        }
        return 0;
    }
    Addr saved(const Vehicle& car) const {
        auto table=q(base+0xa4b9c30);
        auto count=u(base+0xa4b9c2c);
        if (!car.saveKey || !table || count>8192) return 0;
        for (U32 i=0;i<count;++i) {
            const auto p=q(table+i*8ull);
            if (p && u(p+16)==car.saveKey) {
                auto mi=info(car.model);
                if (mi && u(mi+104)==u(p+28)) return p;
            }
        }
        return 0;
    }
    bool codes(const Vehicle& car,std::vector<U32>& ids,U32& signature) const {
        auto p=saved(car);
        auto n=u(p+36);
        if (!p || !n || n>1024) return false;
        ids.resize(n);
        auto ptr=q(p+40);
        if (!ptr || !copy(ptr,ids.data(),n*4ull) || ptr!=q(p+40) || u(p+16)!=car.saveKey) return false;
        signature=(2166136261u^u(p+24))*16777619u;
        for (auto id:ids) signature=(signature^id)*16777619u;
        return true;
    }
    bool look(const Vehicle& car,Look& out) const {
        std::vector<U32> ids;
        out={};
        if (!codes(car,ids,out.signature)) return false;
        out.model=car.model;
        struct Set { U32 name,priority; std::vector<Octet> slots; };
        struct Link { U32 name,channel,priority; };
        std::vector<Set> sets;
        std::vector<Link> links;
        size_t effects=0;
        bool matched=false;
        for (auto id:ids) {
            const auto p=item(id);
            if (!p) continue;
            ++out.count;
            auto slot=u(q(p+16)+12);
            for (int j=0;j<4;++j) if (paints[j]==slot) out.paint[j]=id;
            auto count=u(p+44);
            if (count>512 || (effects+=count)>8192) return false;
            auto table=q(p+48);
            for (U32 i=0;i<count;++i) {
                const auto a=q(q(table+8ull*i)+16);
                if (!a) continue;
                switch(q(a)-base) {
                case 0x63e21f0:{
                    Part part{q(a+32),u(a+12),slot,get<Octet>(a+43)};
                    if (!part.key) break;
                    if (part.type==1) {matched|=part.key==car.model;break;}
                    if (part.type==2 || part.type==10) {
                        if (out.parts.size()>=192) return false;
                        out.parts.push_back(part);
                    }
                    break;
                }
                case 0x63e0e60:{
                    const auto n=u(a+24);
                    if (n && n<=256) {
                        Set set{u(a+16),u(a+20),std::vector<Octet>(n)};
                        if (copy(q(a+32),set.slots.data(),n)) sets.push_back(std::move(set));
                    }
                    break;
                }
                case 0x63e0ec0:
                    for (U32 j=0;j<4;++j) if (groups[j]==u(a+16))
                        links.push_back({u(a+20),j+1,u(a+24)});
                    break;
                }
            }
        }
        U64 weight[256]{};
        for (const auto& link:links) for (const auto& set:sets) if (link.name==set.name)
            for (Octet slot:set.slots) {
                const auto rank=(U64(set.priority)<<32)+link.priority;
                if (rank>=weight[slot]) {
                    weight[slot]=rank;
                    out.channel[slot]=static_cast<Octet>(link.channel);
                }
            }
        return matched && out.count>0 && q(base+0xab83eb8);
    }
    int index(Addr store,U64 key) const {
        auto t=base+store;
        auto n=u(t+152);
        if (!key || !n || n>0x400000) return -1;
        auto i=u(q(t+144)+4*(key%n)),cap=u(t+136);
        auto list=q(t+128);
        for (int step=0;step<256 && i<cap;++step) {
            auto a=list+16ull*i;
            if (q(a)==key) return int(u(a+8)&0x3fffff);
            i=u(a+12);
        }
        return -1;
    }
    Addr loaded(Addr store,int id) const {
        auto t=base+store;
        auto stride=u(t+64);
        if (id<0 || U32(id)>=u(t+68) || stride<8 || stride>1024) return 0;
        return q(q(t+56)+size_t(id)*stride);
    }
    Addr drawable(U64 key) const {
        if (auto id=index(fragments,key);id>=0) return q(loaded(fragments,id)+24);
        return loaded(drawables,index(drawables,key));
    }
    Mount mount(Addr d,U32 hash) const {
        if (!hash || hash==0xd418625e) return {};
        auto sk=q(d+24),bones=q(sk+40),inv=q(sk+48);
        auto count=h(sk+28);
        if (!bones || !inv || count>4096) return {};
        for (Half i=0;i<count;++i) if (u(bones+80ull*i+28)==hash) {
            auto m=inv+64ull*i;
            const auto x=get<Vec>(m),y=get<Vec>(m+16),z=get<Vec>(m+32),t=get<Vec>(m+48);
            Mount r{{x.x,y.x,z.x},{x.y,y.y,z.y},{x.z,y.z,z.z},{}};
            r.origin=r.rotate(t)*-1;
            if (r.origin.ok(30) && x.ok(2) && y.ok(2) && z.ok(2)) return r;
        }
        return {};
    }
};
} // namespace vp::showroom
