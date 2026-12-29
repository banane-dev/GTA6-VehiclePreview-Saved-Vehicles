#pragma once
#include "score_ink.hpp"
namespace vp::ink {
struct Icon { int x,y,size; };
struct Mask {
    const ttpf::Picture& pic;
    int w,h;
    explicit Mask(const ttpf::Picture& p):pic(p),w(p.width),h(p.height) {}
    U32 pixel(int x,int y) const {
        return x<0 || y<0 || x>=w || y>=h ? 0u : pic.bgra[size_t(y)*w+x];
    }
    bool white(int x,int y) const {
        auto c=pixel(x,y);
        return (c&255)>185 && ((c>>8)&255)>185 && ((c>>16)&255)>185;
    }
    // Locate two white square frames. Outside the native rating row the
    // five coloured bar values must never be treated as candidate digits.
    bool icons(int height,Icon (&boxes)[2]) const {
        if (w<=0 || h<=0 || pic.bgra.size()!=size_t(w)*h) return false;
        int minSize=std::max(9,height*22/1000),maxSize=height*38/1000;
        for (int y=h-minSize;y>=0;--y) {
            Icon last{};
            for (int x=0;x<w;) {
                if (!white(x,y)) {++x;continue;}
                int first=x++;
                while (x<w && white(x,y)) ++x;
                const int size=x-first,edge=std::max(1,size/20);
                if (size<minSize || size>maxSize || y+size-2*edge>=h) continue;
                int left=0,right=0,bottom=0;
                for (int i=0;i<size;++i) {
                    left+=white(first+edge,y+i);
                    right+=white(x-1-edge,y+i);
                    bottom+=white(first+i,y+size-1-2*edge) || white(first+i,y+size-1-edge) ||
                            white(first+i,y+size-1) || white(first+i,y+size-1+edge);
                }
                if (std::min({left,right,bottom})*5<size*4) continue;
                Icon here{first,y+size/2-edge,size};
                if (last.size && std::abs(last.size-size)<=2*edge && first-last.x>size && first-last.x<size*7) {
                    boxes[0]=last;boxes[1]=here;return true;
                }
                last=here;
            }
        }
        return false;
    }
    bool glyphs(Icon icon,int delta,int value,int bound,std::vector<U32>& mask) const {
        const int n=digits(delta),s=icon.size,cy=icon.y;
        const int right=icon.x-int(.35f*s*digits(value));
        const int left=std::max(bound,right-int((1.7f+.38f*n)*s));
        int a=w,b=-1,count=0;
        for (int y=cy-s/4;y<=cy+s/4;++y) for (int x=left;x<right;++x) {
            const auto v=pixel(x,y);
            int r=(v>>16)&255,g=(v>>8)&255,blue=v&255;
            const bool hit=delta>0 ? (g>=120 && g-r>44 && g-blue>28) : (r>=136 && r-g>72 && r-blue>64);
            if (hit) {a=std::min(a,x);b=std::max(b,x);++count;}
        }
        if (b-a<s/12 || b-a>s*4/10 || count<s*s/110) return false;
        const int cx=(a+b+1)/2;
        // White numerals are spaced at 0.36 icon widths. End before the
        // next number even when the new value starts with a narrow '1'.
        const int x0=std::max(0,cx+int(.44f*s));
        const int x1=std::min(right,cx+int((.58f+.372f*n)*s+.5f));
        int ink=0;
        for (int y=std::max(0,cy-s*37/100);y<=std::min(h-1,cy+s*37/100);++y)
            for (int x=x0;x<x1;++x) {
                const auto v=pixel(x,y);
                int r=(v>>16)&255,g=(v>>8)&255,blue=v&255;
                if (r<49 || std::abs(r-g)>26 || std::abs(blue-g)>36) continue;
                const int cov=std::clamp((r-31)*255/205,0,255);
                if (cov>145) ++ink;
                auto channel=[&](int low,int high){return U32(low+(high-low)*cov/255);};
                mask[y*w+x]=0xff000000u|(channel(31,delta>0?116:219)<<16)|
                    (channel(30,delta>0?218:45)<<8)|channel(43,delta>0?143:55);
            }
        return ink>=s*s*n/37 && ink<=s*s*n/4;
    }
    bool make(int height,const Match& match,std::vector<U32>& result) const {
        Icon boxes[2]{};
        if (!match || !icons(height,boxes)) return false;
        result.assign(pic.bgra.size(),0);
        for (int i=0;i<2;++i) if (match.delta[i] &&
            !glyphs(boxes[i],match.delta[i],match.value[i],i?boxes[0].x+boxes[0].size:0,result)) return false;
        return true;
    }
};
inline photo::Rect trim(const std::vector<U32>& pixels,int w,int h,ttpf::Picture& glyphs) {
    if (w<=0 || h<=0 || pixels.size()!=size_t(w)*h) return {};
    int left=w,right=-1,top=h,bottom=-1;
    for (int y=0;y<h;++y) for (int x=0;x<w;++x) if (pixels[y*w+x]) {
        left=std::min(left,x);right=std::max(right,x);
        top=std::min(top,y);bottom=std::max(bottom,y);
    }
    if (right<left || bottom<top) return {};
    left=std::max(0,left-1);top=std::max(0,top-1);
    right=std::min(w-1,right+1);bottom=std::min(h-1,bottom+1);
    const int dx=right-left+1,dy=bottom-top+1;
    glyphs={dx,dy,std::vector<U32>(dx*dy)};
    for (int i=0;i<dy;++i)
        std::copy_n(pixels.data()+(top+i)*w+left,dx,glyphs.bgra.data()+i*dx);
    return {left,top,dx,dy};
}
}
