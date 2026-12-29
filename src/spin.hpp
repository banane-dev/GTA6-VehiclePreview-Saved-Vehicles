#pragma once
#include "geometry.hpp"

namespace vp::showroom {
inline U32 rgb(Vec c) {
    auto byte=[](float f){return U32(std::clamp(f,0.f,255.f)+.5f);};
    return 0xff000000u|(byte(c.x)<<16)|(byte(c.y)<<8)|byte(c.z);
}
inline float sat(float x) {return std::clamp(x,0.f,1.f);}
inline float square(float x) {return x*x;}
struct Studio {
    struct Point {float x,y,z;Vec color;};
    std::vector<Point> screen;
    std::vector<float> depth;
    std::vector<U32> pixels;
    int w{},h{};
    Vec eye{},side{},up{};
    Vec shade(const Mesh& m,const Vertex& v) const {
        const auto n=v.n;
        const float sky=.5f+.5f*n.z,view=std::abs(n.dot(eye));
        const float key=sat(.63f*n.z+.58f*n.dot(eye)-.5f*n.dot(side));
        const float edge=square(1-view);
        const auto reflection=n*(2*n.dot(eye))-eye;
        const float line=reflection.z;
        const float softbox=sat(1-std::abs(line-.52f)*6.f)*sat(.95f-.65f*reflection.dot(side));
        const float ribbon=sat(1-std::abs(line-.05f)*13.f);
        const Vec cool{.91f,.95f,1.f};
        if (v.kind==7) return Vec{12,19,29}+cool*(60*sky*sky+55*edge+75*softbox+20*ribbon);
        if (v.kind==5) return Vec{13,14,16}+cool*(12*sky+15*key+10*edge);
        if (v.kind==8) return Vec{33,34,36}+cool*(45*key+27*sky+19*softbox+12*ribbon);
        if (v.kind==6) return Vec{40,42,45}+cool*(96*key+46*sky+95*softbox+90*ribbon);
        if (v.kind>=1 && v.kind<=4) {
            Vec paint=m.paint[v.kind-1];
            if (paint.dot(paint)==0 && v.kind!=1) paint=m.paint[0];
            float gloss=55*softbox+27*ribbon+35*edge+20*sky*sky;
            return paint*(.34f+.38f*sky+.44f*key)+cool*gloss;
        }
        const bool bright=v.slot==9 || v.slot==13 || v.slot==60 || v.slot==122 || v.slot==123 ||
                          (v.slot>235 && v.slot<247);
        const float metal=bright ? 1.f:.24f;
        return Vec{14,15,17}+cool*(metal*(58*sky+76*key+92*softbox+55*ribbon)+13*edge);
    }
    void triangle(const Point& a,const Point& b,const Point& c) {
        float ux=b.x-a.x,uy=b.y-a.y,vx=c.x-a.x,vy=c.y-a.y;
        float area=ux*vy-uy*vx;
        if (std::abs(area)<.008f) return;
        int x0=std::max(0,int(std::min({a.x,b.x,c.x}))),x1=std::min(w-1,int(std::max({a.x,b.x,c.x})));
        int y0=std::max(0,int(std::min({a.y,b.y,c.y}))),y1=std::min(h-1,int(std::max({a.y,b.y,c.y})));
        ux/=area; uy/=area; vx/=area; vy/=area;
        for (int y=y0;y<=y1;++y) {
            const float dx=x0+.5f-a.x,dy=y+.5f-a.y;
            float s=dx*vy-dy*vx,t=dy*ux-dx*uy;
            for (int x=x0;x<=x1;++x,s+=vy,t-=uy) {
                if (s<0 || t<0 || s+t>1) continue;
                float r=1-s-t;
                float z=a.z*r+b.z*s+c.z*t;
                size_t id=y*w+x;
                if (z<depth[id]) continue;
                depth[id]=z;
                pixels[id]=rgb(a.color*r+b.color*s+c.color*t);
            }
        }
    }
    void draw(const Mesh& m,float angle,int width,int height,U32* dest) {
        w=width*2; h=height*2;
        if (width<1 || height<1 || width>1536 || height>768 || !dest || !m.valid()) return;
        screen.resize(m.vertices.size());
        depth.assign(size_t(w)*h,-1e6f);
        pixels.resize(depth.size());
        constexpr float elev=.235f;
        float cs=std::cos(angle),sn=std::sin(angle),ce=std::cos(elev),se=std::sin(elev);
        eye={sn*ce,cs*ce,se}; side={-cs,sn,0}; up={-sn*se,-cs*se,ce};
        const auto half=(m.high-m.low)*.5f,mid=(m.high+m.low)*.5f;
        float span=std::sqrt(half.dot(half)),distance=span*5.2f;
        float scale=std::min(.43f*w/span,.389f*h/(half.z+se*span));
        // Studio floor and two soft contact shadows anchored in vehicle space.
        const float floor=half.z*ce*1.025f;
        for (int y=0;y<h;++y) {
            float t=float(y)/h;
            float level=164.f+46.f*t-38.f*sat(1-std::abs(t-.43f)*2.65f);
            float fy=((y-h*.49f)/scale-floor)/se;
            for (int x=0;x<w;++x) {
                float fx=(x-w*.5f)/scale;
                float r=square((fx*cs-fy*sn)/(.035f+half.x))+square((fx*sn+fy*cs)/(.035f+half.y));
                float glow=15.f*(1-square(2.f*x/w-1));
                float shadow=82*square(sat(1-r*.34f))+46*sat(1-r*.61f);
                float c=level+glow-shadow;
                pixels[y*w+x]=rgb({c-3,c,c+13});
            }
        }
        for (size_t j=0;j<m.vertices.size();++j) {
            const Vertex& v=m.vertices[j];
            auto p=v.p-mid;
            float z=p.dot(eye),s=scale*distance/(distance-z);
            screen[j]={w*.5f+p.dot(side)*s,h*.49f-p.dot(up)*s,z,shade(m,v)};
        }
        for (size_t i=0;i+2<m.indices.size();i+=3)
            triangle(screen[m.indices[i]],screen[m.indices[i+1]],screen[m.indices[i+2]]);
        constexpr U32 mask=0x00ff00ff;
        auto blend=[](U32 a,U32 b,U32 c,U32 d) {
            return (((a&mask)+(b&mask)+(c&mask)+(d&mask))>>2)&mask;
        };
        for (int y=0;y<height;++y) for (int x=0;x<width;++x) {
            size_t i=(2*y)*w+x*2;
            auto a=pixels[i],b=pixels[i+1],c=pixels[i+w],d=pixels[i+w+1];
            dest[y*width+x]=0xff000000|blend(a,b,c,d)|(blend(a>>8,b>>8,c>>8,d>>8)<<8);
        }
    }
};
} // namespace vp::showroom
