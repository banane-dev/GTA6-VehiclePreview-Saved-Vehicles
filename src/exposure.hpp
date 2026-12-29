#pragma once
#include "bitmap.hpp"
#include <array>
#include <algorithm>
#include <cmath>

namespace vp::photo {
// Inspect only the middle of the vehicle. An opaque entity handle can still
// render as a streaming proxy or a translucent temporal history for a while.
// Compare visible frames and keep one complete exposure. Never subtract.
struct Exposure {
    static constexpr int cols=35,rows=16;
    using Sample=std::array<int,cols*rows>;
    Sample previous{};
    bool prior{};
    unsigned strong{},edges{},changed{},mid{},stablePairs{};
    static int light(unsigned v) {
        return int(((v&255)+2*((v>>8)&255)+((v>>16)&255))/4);
    }
    using Histogram=std::array<unsigned,256>;
    static unsigned percentile(const Histogram& histogram) {
        unsigned sum=0;
        for (unsigned i=0;i<histogram.size();++i) {
            sum+=histogram[i];
            if (sum>=cols*rows*64*3/5) return i;
        }
        return 255;
    }
    // Meter the car, not the windows of the showroom. Apply one bounded
    // gain per pixel to all three channels. Roll off highlights and keep
    // neutral blacks, paint hue and the entire scene. Runs on the writer.
    static void balance(ttpf::Picture& pic) {
        if (pic.width!=512 || pic.height!=256 || pic.bgra.size()!=512*256) return;
        Histogram histogram{};
        for (int y=70;y<70+rows*8;y++) for (int x=115;x<115+cols*8;x++)
            ++histogram[light(pic.bgra[y*512+x])];
        const unsigned level=percentile(histogram);
        constexpr unsigned target=70;
        if (!level || level>=target) return;
        const double gain=std::min(4.5,double(target)*(255-level)/(level*(255-target)));
        std::array<unsigned,256> factor{};
        for (unsigned i=0;i<factor.size();++i)
            factor[i]=unsigned(std::round(4096*gain/(1+(gain-1)*i/255)));
        for (auto& pixel:pic.bgra) {
            const unsigned r=(pixel>>16)&255,g=(pixel>>8)&255,b=pixel&255;
            const auto scale=factor[std::max({r,g,b})];
            auto channel=[&](unsigned c){return std::min(255u,(c*scale+2048)>>12);};
            pixel=(pixel&0xff000000u)|(channel(r)<<16)|(channel(g)<<8)|channel(b);
        }
    }
    bool ready(const ttpf::Picture& pic) {
        strong=edges=changed=mid=0;
        Histogram histogram{};
        if (pic.width!=512 || pic.height!=256 || pic.bgra.size()!=512*256) {
            prior=false;stablePairs=0;return false;
        }
        Sample current{};
        for (int y=0;y<rows*8;++y) for (int x=0;x<cols*8;++x) {
            const auto k=(y+70)*512+x+115;
            const auto lum=light(pic.bgra[k]);
            ++histogram[lum];
            const auto edge=std::max(std::abs(lum-light(pic.bgra[k+1])),std::abs(lum-light(pic.bgra[k+512])));
            edges+=edge>=24;strong+=edge>=36;
            current[(y/8)*cols+x/8]+=lum;
        }
        mid=percentile(histogram);
        // Dark paint can give very few medium edges despite many sharp
        // details. Require an extra matching frame for these cars, not
        // a fixed daytime edge count. Never accept a timeout by itself.
        const bool detailed=strong>=96 && edges>=395;
        if (!detailed && !(strong>=80 && edges>=125) &&
            !(mid<30 && strong>=40 && edges>=80)) {
            prior=false;stablePairs=0;return false;
        }
        unsigned diff=0;
        for (size_t i=0;i<current.size();++i) {
            int delta=std::abs(current[i]-previous[i])/64;
            changed+=delta>16;diff+=delta;
        }
        const bool ok=prior && changed<current.size()/12 && diff<current.size()*6;
        stablePairs=ok?stablePairs+1:0;
        previous=current;prior=true;return stablePairs>=(detailed?1u:2u);
    }
};
} // namespace vp::photo
