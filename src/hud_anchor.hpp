#pragma once
#include "catalog.hpp"
#include <cmath>

namespace vp::photo {
// Only measure the native icon pair if a photo session is already running.
// Keep just client size and the road icon position. No pixels or profiles
// persist beyond the running session. An unknown layout uses standard insets.
template<class Read> U64 findIcons(int width,int height,int x0,int y0,int bottom,Read pixel) {
    if (width<480 || height<360 || width>16384 || height>16384) return 0;
    const int minSize=std::max(9,height*25/1000),maxSize=height*35/1000;
    auto white=[&](int x,int y) {
        if (x<x0 || x>=width || y<y0 || y>=bottom) return false;
        U32 color=pixel(x-x0,y-y0);
        return (color&255)>185 && ((color>>8)&255)>185 && ((color>>16)&255)>185;
    };
    for (int y=bottom-minSize;y>=y0;--y) {
        int prev=0,last=0;
        for (int x=x0;x<width;) {
            if (!white(x,y)) {++x;continue;}
            int start=x++;
            while (x<width && white(x,y)) ++x;
            const int size=x-start,edge=std::max(1,size/24);
            if (size<minSize || size>maxSize || y+size-2*edge>=bottom) continue;
            int left=0,right=0,floor=0;
            for (int k=0;k<size;k++) {
                left+=white(start+edge,y+k);
                right+=white(x-edge-1,y+k);
                floor+=white(start+k,y+size-1-edge) || white(start+k,y+size-1-2*edge) ||
                       white(start+k,y+size-1);
            }
            if (std::min({left,right,floor})*5<size*4) continue;
            if (prev && std::abs(last-size)<=2*edge && start-prev>size && start-prev<7*size &&
                start>width/2 && start+size<=width) {
                // Pick the middle of the square even if the first row
                // tested happens to be the bottom of its top stroke.
                int top=y;
                while (top>y-edge*3 && white(start+size/2,top-1)) --top;
                return (U64(width)<<48)|(U64(height)<<32)|(U64(start)<<16)|U64(top+(size+1)/2);
            }
            prev=start;last=size;
        }
    }
    return 0;
}
} // namespace vp::photo
