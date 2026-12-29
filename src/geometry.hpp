#pragma once
#include "showroom.hpp"

namespace vp::showroom {
inline Vec decodeNormal(U32 packed,U32 fmt) {
    if (fmt==39) return Vec{float(packed&1023)-511.5f,float((packed>>10)&1023)-511.5f,
                            float((packed>>20)&1023)-511.5f}.unit();
    const int bits=packed>>31 ? 10 : 8;
    const U32 mask=(1u<<bits)-1;
    const float a=(packed&mask)*2.f/mask-1,b=((packed>>bits)&mask)*2.f/mask-1;
    const float z=1-std::abs(a)-std::abs(b);
    if (z>=0) return Vec{a,b,z}.unit();
    return Vec{std::copysign(1-std::abs(b),a),std::copysign(1-std::abs(a),b),z}.unit();
}
struct Quantized {
    Vec low;
    U32 order;
    Vec step;
    float pad;
    Vec position(U32 a,U32 b) const {
        auto p=low+Vec{float(a>>8)*step.x,float((b&65535)*256+(a&255))*step.y,float(b>>16)*step.z};
        return order==0 ? Vec{p.z,p.y,p.x} : order==1 ? Vec{p.y,p.z,p.x} : p;
    }
};
static_assert(sizeof(Quantized)==32);
inline bool unpack(const std::vector<U32>& ib,const std::vector<U32>& vb,const Mount& transform,
                   Octet kind,const Look& look,Mesh& mesh) {
    if (ib.size()<7 || vb.size()<24 || !(ib[0]>>31)) return false;
    const size_t groupsCount=ib[0]&65535,faces=ib[1],remaps=ib[2];
    const size_t triangles=3+groupsCount*4,map=triangles+faces;
    if (!groupsCount || !faces || faces>300000 || map+(remaps+1)/2>ib.size() ||
        mesh.indices.size()+faces*3>1500000) return false;
    const auto base=static_cast<U32>(mesh.vertices.size());
    std::vector<U32> indices;
    indices.reserve(faces*3);
    auto carry=[](size_t old,Half value) {return old+Half(value-Half(old));};
    size_t v=0,t=0,count=0;
    for (size_t j=0;j<groupsCount;++j) {
        const auto info=ib[3+4*j],offsets=ib[4+4*j];
        const size_t nv=1+(info&127),nt=1+((info>>7)&127);
        v=carry(v,Half(offsets)); t=carry(t,Half(offsets>>16));
        if (v+nv>remaps || t+nt>faces || indices.size()+nt*3>faces*3) return false;
        for (size_t k=0;k<nt;++k) {
            U32 face=ib[triangles+t+k];
            for (int c=0;c<3;++c,face>>=7) {
                if ((face&127)>=nv) return false;
                size_t id=v+(face&127);
                auto ix=Half(ib[map+id/2]>>((id&1)*16));
                count=std::max(count,size_t(ix)+1);
                indices.push_back(base+ix);
            }
        }
    }
    const size_t pos=vb[0]>>9,color=vb[1]>>9,normal=vb[2]>>9;
    const auto fmt=vb[0]&511,nfmt=vb[2]&511;
    if (!count || count+base>450000 || pos<24 || (fmt!=66 && fmt!=99) ||
        pos+(fmt==66?2:3)*count>vb.size() || normal+count>vb.size() ||
        (nfmt!=33 && nfmt!=39)) return false;
    Quantized header{};
    if (fmt==66) {
        std::memcpy(&header,vb.data()+pos-8,sizeof header);
        if (header.order>2) return false;
    }
    const auto hasSlot=(vb[1]&511)==38 && color && color+count<=vb.size();
    for (size_t i=0;i<count;++i) {
        Vec p{};
        if (fmt==66) p=header.position(vb[pos+i*2],vb[pos+i*2+1]);
        else std::memcpy(&p,vb.data()+pos+i*3,sizeof p);
        p=transform.point(p);
        if (!p.ok(80.f)) {mesh.vertices.resize(base); return false;}
        auto n=transform.rotate(decodeNormal(vb[normal+i],nfmt)).unit();
        auto slot=static_cast<Octet>(hasSlot ? vb[color+i]>>24 : 255u);
        auto channel=kind==0 ? look.channel[slot] : 0;
        mesh.vertices.push_back({p,n,slot,static_cast<Octet>(channel ? channel : kind)});
    }
    for (auto ix:indices) mesh.extend(mesh.vertices[ix].p);
    mesh.indices.insert(mesh.indices.end(),indices.begin(),indices.end());
    return true;
}
template<class R> bool append(const R& read,Addr model,const Mount& transform,Octet kind,
                              const Look& look,Mesh& mesh) {
    auto lod=read.q(model+80);
    auto pieces=read.q(lod);
    const auto n=read.h(lod+8);
    if (!pieces || !n || n>256) return false;
    auto first=mesh.indices.size();
    std::vector<U32> vertices,indices;
    for (int j=0;j<n;++j) {
        auto part=read.q(pieces+8ull*j);
        auto list=read.q(part+8);
        const auto count=read.h(part+16);
        if (!list || count>512) continue;
        for (int k=0;k<count;++k) {
            auto g=read.q(list+8ull*k);
            auto v=read.q(g+8),i=read.q(read.q(g+64));
            auto nv=read.u(v+8),ni=read.u(i+8);
            if (!nv || !ni || nv>4000000 || ni>2000000) continue;
            auto vp=read.q(v+24),ip=read.q(i+24);
            if (!vp || !ip) continue;
            vertices.resize(nv); indices.resize(ni);
            if (!read.copy(vp,vertices.data(),nv*4ull) || !read.copy(ip,indices.data(),ni*4ull)) continue;
            if (vp!=read.q(v+24) || ip!=read.q(i+24)) continue;
            const auto shader=read.h(read.q(part+32)+k*2ull);
            // Glass is a separate, unpainted stream. Detect the optical
            // material by its all-255 vertex mask, not a model-specific index.
            auto from=mesh.vertices.size();
            if (unpack(indices,vertices,transform,kind,look,mesh) && !kind && shader &&
                std::all_of(mesh.vertices.begin()+from,mesh.vertices.end(),[](const auto& vert){return vert.slot==255;})) {
                for (auto k0=from;k0<mesh.vertices.size();++k0) mesh.vertices[k0].kind=7;
            }
        }
    }
    return mesh.indices.size()!=first;
}
constexpr U32 nameKey(const char* s) {
    U32 v=0;
    for (;*s;++s) {v+=*s;v+=v<<10;v^=v>>6;}
    v+=v<<3;v^=v>>11;return v+(v<<15);
}
struct Assembly {
    Mesh mesh;
    U32 used{},missing{},wheels{};
    bool bike{};
    Vec anchors[4]{};
    float radius{};
    size_t stockIndices{};
    template<class R> bool chassis(const R& read,const Look& look,bool two) {
        auto d=read.drawable(look.model);
        if (!d || !append(read,d,{},0,look,mesh) || !mesh.valid()) return false;
        bike=two;
        constexpr const char* names[]={"wheel_lf","wheel_lr","wheel_rf","wheel_rr"};
        for (int i=0;i<4;++i) anchors[i]=read.mount(d,nameKey(names[i])).origin;
        auto half=(mesh.high-mesh.low)*.5f;
        radius=std::clamp(half.y*(bike?.306f:.151f),.135f,1.3f);
        if (anchors[0].dot(anchors[0])>.1f)
            radius=std::clamp(anchors[0].z-mesh.low.z,radius*.80f,radius*1.35f);
        stockIndices=mesh.indices.size();
        return d==read.drawable(look.model);
    }
    // The streamed distance model includes simplified wheels. Only replace
    // them after the saved tire AND rim are available on both axles.
    void finish() {
        if (wheels!=3 || !stockIndices || bike) return;
        for (auto anchor:anchors) if (anchor.dot(anchor)<.02f) return;
        size_t out=0;
        for (size_t i=0;i<mesh.indices.size();i+=3) {
            auto& v=mesh.vertices[mesh.indices[i]];
            bool remove=false;
            if (i<stockIndices && (v.slot==35 || v.slot==241 || v.slot==244 || v.slot==251)) {
                auto center=(v.p+mesh.vertices[mesh.indices[i+1]].p+mesh.vertices[mesh.indices[i+2]].p)*(1.f/3);
                for (auto p:anchors) {
                    const auto d=center-p;
                    if (std::abs(d.x)<radius*.65f && d.y*d.y+d.z*d.z<radius*radius*1.12f) remove=true;
                }
            }
            if (!remove) for (int j=0;j<3;++j) mesh.indices[out++]=mesh.indices[i+j];
        }
        mesh.indices.resize(out);
        stockIndices=0;
    }
    template<class R> void part(const R& read,const Look& look,Part p) {
        const auto d=read.drawable(p.key);
        const auto root=read.drawable(look.model);
        if (!d || !root) {++missing; return;}
        if (p.type==10) {
            // Wheels are normalized in rim space. Place each on the actual
            // bind pose, including the differing front/rear offset of bikes.
            auto lo=read.template get<Vec>(d+48),hi=read.template get<Vec>(d+64);
            const float size=(hi.z-lo.z)*.5f;
            if (!lo.ok(3) || !hi.ok(3) || !(size>.12f && size<1.6f)) return;
            const bool tire=p.slot==0x85be39be;
            const bool rim=p.slot==0x5fbd8e4d || p.slot==0xcd3c05e8;
            const bool disc=p.slot==0x814a6407 || p.slot==0xee557cc2;
            const bool brake=p.slot==0xe2f7859b || p.slot==0xc98dbea6;
            if (!tire && !rim && !brake && !disc) return;
            bool applied=false;
            for (int j=0;j<(bike?2:4);++j) {
                auto pos=anchors[j];
                if (pos.dot(pos)<.02f || (bike && rim && ((j==1)!=(p.slot==0xcd3c05e8)))) continue;
                if ((disc || brake) && (j%2==0)!=(p.slot==0x814a6407 || p.slot==0xe2f7859b)) continue;
                float scale=radius*(tire?1.f:rim?.72f:brake?.51f:.45f)/size;
                float thick=(bike ? (j==0?.23f:.30f) : .35f)*radius/std::max(.03f,(hi.x-lo.x)*.5f);
                if (brake || disc) thick*=.33f;
                Mount t{{j>=2 ? -thick : thick,0,0},{0,scale,0},{0,0,scale},pos};
                if (append(read,d,t,tire?5:rim?6:8,look,mesh)) {applied=true;wheels|=tire?1:rim?2:0;}
            }
            if (applied) ++used;
            return;
        }
        auto t=read.mount(root,p.bone);
        if (append(read,d,t,0,look,mesh)) ++used;
        else ++missing;
    }
};
} // namespace vp::showroom
