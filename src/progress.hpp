#pragma once
#include "panel.hpp"

namespace vp {
struct PhotoProgress {
    unsigned total{},completed{},saved{};
    const Model *current{},*last{};
    int picture=-1;
    bool complete{},failed{};

    // ViceHook 0.3.4 draws its HUD on a separate window. Keep this
    // surface fully opaque, even while the world camera is changing.
    template<class Canvas>
    void draw(const Canvas& canvas,float aspect,msg::Text tr,U64 now) const {
        if (!total) return;
        if (!(aspect>.5f && aspect<6)) aspect=16.f/9;
        const float k=std::min(1.f,aspect*1080.f/880.f),dy=k/1080.f,dx=dy/aspect;
        constexpr U32 white=0xf6f5f2ff,mint=0x5af2b8ff,muted=0xb9c0ccff,grey=0x343642ff;
        auto rect=[&](float x,float y,float w,float h,U32 c) {
            canvas.rect(.5f+x*dx,.5f+y*dy,w*dx,h*dy,c);
        };
        auto text=[&](float x,float y,const char* s,float size,U32 color,int align,float space) {
            canvas.text(s,.5f+x*dx,.5f+y*dy,fitText(s,size,space)*dy,color,align);
        };
        canvas.rect(0.f,0.f,1.f,1.f,0x101116ff);
        const auto title=tr(failed ? msg::Interrupted : complete ? msg::Complete : msg::Taking);
        text(0,-401,"SCOOTER BROS",19,mint,1,700);
        text(0,-361,title,43,white,1,808);

        rect(-354,-254,708,356,grey);
        if (picture>=0 && last) {
            canvas.image(picture,.5f-352*dx,.5f-252*dy,704*dx,352*dy,1.f);
            const auto description=tr.format(msg::LastSaved,{{"name",last->name}});
            text(0,116,description.c_str(),18,muted,1,696);
        } else {
            rect(-352,-252,704,352,0x1b1d26ff);
            // Viewfinder, lens and an animated shutter indicator.
            rect(-57,-138,114,76,white);
            rect(-52,-133,104,66,0x1b1d26ff);
            rect(-26,-150,52,15,white);
            rect(-20,-145,40,14,0x1b1d26ff);
            rect(33,-124,10,6,mint);
            for (int j=-22;j<=22;j+=2) {
                const auto outer=std::sqrt(529.f-j*j);
                rect(-outer,-99.f+j,2*outer,2.f,mint);
                if (std::abs(j)<17) {
                    const auto inner=std::sqrt(289.f-j*j);
                    rect(-inner,-99.f+j,2*inner,2.f,0x1b1d26ff);
                }
            }
            if (!complete && !failed) {
                for (int j=0;j<3;j++)
                    rect(-23.f+j*17.f,-26,12,4,now/260%3==U64(j)?mint:grey);
            } else text(0,-28,tr(msg::NoNew),18,muted,1,680);
        }
        for (int i:{-1,1}) for (int j:{-1,1}) {
            float x=i*336.f,y=-76.f+j*160.f;
            rect(x-(i>0?32.f:0.f),y-(j>0?3.f:0.f),32,3,mint);
            rect(x-(i>0?3.f:0.f),y-(j>0?32.f:0.f),3,32,mint);
        }
        char counter[48]{};
        const std::string label=complete || failed ?
            tr.format(msg::Saved,{{"saved",std::to_string(saved)},{"left",std::to_string(total-std::min(saved,total))}}) :
            (current ? current->name : tr(msg::Preparing));
        const unsigned n=std::min(total,completed+unsigned(!complete && !failed));
        std::snprintf(counter,sizeof(counter),"%02u / %02u",n,total);
        text(-352,193,label.c_str(),28,white,0,490);
        text(352,193,counter,26,mint,2,200);
        rect(-352,244,704,7,grey);
        if (completed) rect(-352,244,704.f*std::min(total,completed)/total,7,mint);
        if (complete || failed) {
            text(0,307,tr(saved==total ? msg::Returning : msg::Retry),19,muted,1,790);
        } else {
            text(0,302,tr(msg::Stay),19,muted,1,790);
            text(0,361,tr(msg::Cancel),19,white,1,700);
        }
    }
};
} // namespace vp
