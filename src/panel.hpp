#pragma once
#include "ratings.hpp"
#include "../build/locale_data.hpp"
#include <cmath>
#include <cstdio>
#include <string_view>

namespace vp {
inline const char* category(const Model& m,msg::Text tr) {
    // Includes both vehicle classes and named collections in catalog.inc.
    for (size_t i=msg::GroupSports;i<=msg::GroupLuxury;++i)
        if (std::string_view(m.group)==msg::entries[i].en) return tr(i);
    return m.group;
}
inline constexpr msg::Key meterNames[]={msg::Speed,msg::Acceleration,msg::Asphalt,msg::Handling,msg::Strength};
inline const char* sectionTitle(Page page,msg::Text tr) {
    switch (page) {
    case Page::phone: return "SCOOTER BROS";
    case Page::service: return tr(msg::Service);
    case Page::rename: return tr(msg::Rename);
    case Page::stored: return tr(msg::Stored);
    case Page::scanner: return tr(msg::Comparison);
    default: return "";
    }
}
struct Word { U32 hash; const char* text; };
inline constexpr Word words[] = {
#include "names.inc"
};
inline const char* namePartText(U32 hash) {
    if (!hash) return "";
    const auto it=std::lower_bound(std::begin(words),std::end(words),hash,
        [](const Word& word,U32 value) {return word.hash<value;});
    return it!=std::end(words) && it->hash==hash ? it->text : nullptr;
}
inline void identity(const Vehicle& car, char (&line)[128]) {
    const char* owner=car.owner==0x072b3ff4 ? "Jason" : car.owner==0xd058819f ? "Lucia" : "";
    const auto a=namePartText(car.nameA), b=namePartText(car.nameB);
    if (a && b && (*a || *b))
        std::snprintf(line,sizeof(line),"%s%s%s%s%s",owner,*owner ? "  ·  " : "",a,*a && *b ? " " : "",b);
    else
        std::snprintf(line,sizeof(line),"%s%s#%08X",owner,*owner ? "   " : "",car.id);
}
inline void offer(U32 value, msg::Text tr, char (&line)[128]) {
    char amount[20]{};
    auto i=std::size(amount)-1;
    for (unsigned j=0;value;++j) {
        if (j && j%3==0) amount[--i]=tr.thousands();
        amount[--i]=static_cast<char>('0'+value%10);
        value/=10;
    }
    const auto price=tr.format(msg::Sale,{{"amount",amount+i}});
    strcpy_s(line,price.c_str());
}
enum class ImageState { waiting, available, missing };
struct Photo {
    ImageState state{ImageState::missing};
    int id{-1};
    bool personal{};
};

// Keep the native rating panel and its page control unobstructed. The
// original 512 x 256 catalog tile is opaque. It needs no second text UI.
struct PictureWindow {
    bool open{},visible{},held{},reported{};
    void close() { *this={}; }
    bool update(bool enabled,bool toggle,bool rename) {
        if (!open) { open=true; visible=enabled; held=toggle; }
        if (!rename && toggle && !held) visible=!visible;
        held=toggle || rename;
        return visible;
    }
    template<class Canvas>
    bool draw(Canvas& canvas,Photo photo,float aspect) const {
        if (!visible || photo.state!=ImageState::available || photo.id<0) return false;
        if (!std::isfinite(aspect) || aspect<.5f || aspect>6.f) aspect=16.f/9.f;
        // Match the native panel's width (418 at 1080p) and safe-zone inset.
        // Limit the width on narrower screens to keep clear of the phone.
        const float width=(std::min)(418.f/(1080.f*aspect),.355f);
        const float height=width*aspect*.5f;
        const float right=1.f-32.f/(1080.f*aspect);
        const float x=right-width, y=.33f-height;
        constexpr float border=2.f/1080.f;
        canvas.rect(x,y,width,height,0x1e1e29ff);
        canvas.image(photo.id,x+2*border/aspect,y+border,width-4*border/aspect,height-2*border,1.f);
        return true;
    }
};

// Dimensions in a 1080-unit reference frame. All x distances, including
// the picture width, scale with height rather than stretching on ultrawide.
struct Layout {
    float x,y,dx,dy,height;
    static constexpr float width=434;
    static Layout make(float aspect, const Options& o, bool workshop, bool stats, bool photo, float extra=0) {
        if (!std::isfinite(aspect) || aspect<.5f || aspect>6.f) aspect=16.f/9.f;
        const float h=83.f+(photo ? 217.f : 0.f)+(stats ? 188.f : 46.f)+43.f+extra;
        const float sy=(std::min)({std::clamp(o.scale,75,135)/108000.f,.9f*aspect/width,.93f/h});
        const float sx=sy/aspect;
        const float anchor=workshop ? o.shopX-width*sx : o.phoneX;
        return {std::clamp(anchor,.018f,.982f-width*sx),
            std::clamp(o.centerY-h*sy*.5f,.03f,.97f-h*sy),sx,sy,h};
    }
};

inline float fitText(const char* label, float ideal, float width) {
    // Older ViceHook versions have no getTextWidth. Leave room for bold
    // DirectWrite and wide glyphs. Continuation bytes do not add a glyph.
    float em=0;
    for (const unsigned char* s=reinterpret_cast<const unsigned char*>(label); *s; ++s) {
        if ((*s & 0xc0)==0x80) continue;
        if (std::strchr("ilI .,'!:|",*s)) em+=.34f;
        else if (std::strchr("WwMm@%",*s)) em+=.94f;
        else if (*s>=0xe3) em+=1.05f; // CJK and full-width glyphs
        else em+=(*s>='a' && *s<='z') ? .59f : .72f;
    }
    return em>0 ? (std::min)(ideal,width/em) : ideal;
}

template<class Canvas>
void render(Canvas& canvas, const Focus& f, const Model& model, Photo photo,
            U32 price, msg::Text tr, const Options& o, float aspect, const Details& data) {
    if (!f || f.car.model!=model.key) return;
    const bool workshop=f.page==Page::stored;
    const bool scanner=f.page==Page::scanner;
    const bool pictured=photo.state!=ImageState::missing;
    const bool compare=data.base && data.values.rated();
    const bool points=data.values.scores();
    const bool showBody=data.values.rated() || data.details;
    const float extra=(compare ? 32.f : 0.f) + (points || data.details ? 42.f : 0.f)
                      - (scanner ? 36.f : 0.f);
    const auto box=Layout::make(aspect,o,workshop,showBody,pictured,extra);
    constexpr float w=Layout::width;
    constexpr U32 white=0xfafafaff, pale=0xd4d8dcff, muted=0xb9c0c7ff;
    const U32 accent=f.car.impounded ? 0xffc475ff : 0x94e2cdff;
    const auto rect=[&](float x,float y,float width,float height,U32 color){
        if (width>0) canvas.rect(box.x+x*box.dx,box.y+y*box.dy,width*box.dx,height*box.dy,color);
    };
    const auto text=[&](float x,float y,const char* s,float size,U32 color,int align,float maxWidth) {
        canvas.text(s,box.x+x*box.dx,box.y+y*box.dy,fitText(s,size,maxWidth)*box.dy,color,align);
    };
    rect(0,0,w,box.height,0x0b0e13ea);
    rect(0,0,w,3,accent);
    const auto context=sectionTitle(f.page,tr);
    text(18,12,context,14,accent,0,180);
    char line[128]{};
    if (data.pageable) {
        const char* next=tr(data.details ? msg::Performance : msg::Specs);
        const auto shortcut=std::string("C / R3   ")+next;
        text(267,12,shortcut.c_str(),14,pale,1,136);
    }
    if (f.count) {
        std::snprintf(line,sizeof(line),"%02u / %02u",f.index+1,f.count);
        text(w-18,12,line,15,white,2,100);
    }
    text(17,35,model.name,27,white,0,w-34);
    float y=83;
    if (pictured) {
        if (photo.state==ImageState::available && photo.id>=0)
            canvas.image(photo.id,box.x,box.y+y*box.dy,w*box.dx,217*box.dy,1.f);
        else {
            rect(0,y,w,217,0x191d23ff);
            text(w/2,y+97,tr(msg::Loading),16,muted,1,w-36);
        }
        y+=217;
    }
    rect(0,y,w,42,0x22272dc8);
    text(18,y+10,category(model,tr),16,white,0,219);
    const char* source=data.observed ? tr(msg::Recorded) :
                       data.values.live ? tr(msg::VehicleStats) :
                       model.special() ? tr(msg::EditionStats) :
                                         tr(msg::ModelStats);
    if (data.values.rated()) text(w-18,y+12,source,13,muted,2,155);
    else text(w-18,y+11,tr(msg::Unrated),14,muted,2,149);
    y+=46;
    const auto& base=data.base;
    const auto deltaColor=[&](int diff) {return diff>0 ? 0x72e3a9ffu : diff<0 ? 0xff9189ffu : muted;};
    if (compare) {
        const char* which=tr(msg::Current);
        const char* kind=base.values.live ? tr(msg::Vehicle) :
            base.item->special() ? tr(msg::Edition) : tr(msg::Model);
        const auto reference=std::string(which)+"  ·  "+kind;
        text(18,y+3,reference.c_str(),14,muted,0,142);
        text(w-18,y+2,base.item->name,16,pale,2,244);
        y+=32;
    }
    if (data.details) {
        const auto numeric=[](U32 v,char (&s)[24]) -> const char* {
            if (!v) return "–";
            std::snprintf(s,sizeof(s),"%u",v);
            return s;
        };
        char a[24]{},b[24]{};
        const auto row=[&](msg::Key label,const char* selected,const char* other,bool heading=false) {
            text(18,y+3,tr(label),15,muted,0,116);
            text(compare?271.f:w-18,y+3,selected,15,heading?accent:white,2,compare?128.f:253.f);
            if (compare) text(w-18,y+3,other,15,heading?muted:pale,2,131);
            y+=28;
        };
        row(msg::Specs,tr(msg::Selected),
            tr(msg::Current),true);
        row(msg::Class,category(model,tr),compare ? category(*base.item,tr) : "");
        row(msg::Year,numeric(data.info.year,a),numeric(data.referenceInfo.year,b));
        row(msg::Seats,numeric(data.info.seats,a),numeric(data.referenceInfo.seats,b));
        row(msg::Road,numeric(data.values.road,a),numeric(base.values.road,b));
        row(msg::Dirt,numeric(data.values.dirt,a),numeric(base.values.dirt,b));
        y+=16;
    } else if (data.values.rated()) {
        for (size_t j=0;j<data.values.meters.size();++j,y+=28) {
            const int v=data.values.meters[j];
            const int ref=compare ? base.values.meters[j] : v;
            const int diff=v-ref;
            text(18,y+3,tr(meterNames[j]),16,white,0,158);
            const float stride=compare?13.f:17.8f;
            for (int i=0;i<10;++i) {
                const float barX=(compare?182.f:194.f)+stride*i;
                const float lo=(stride-2)*std::clamp((std::min)(v,ref)-i*10,0,10)/10;
                const float hi=(stride-2)*std::clamp((std::max)(v,ref)-i*10,0,10)/10;
                rect(barX,y+10,stride-2,7,0x50565cdd);
                rect(barX,y+10,lo,7,white);
                rect(barX+lo,y+10,hi-lo,7,deltaColor(diff));
            }
            std::snprintf(line,sizeof(line),"%d%c%d",v/10,tr.decimal(),v%10);
            text(compare?355.f:w-18,y+2,line,17,white,2,40);
            if (compare) {
                std::snprintf(line,sizeof(line),"%c%d%c%d",diff>0?'+':'-',std::abs(diff)/10,tr.decimal(),std::abs(diff)%10);
                text(w-18,y+3,diff ? line : "=",16,deltaColor(diff),2,53);
            }
        }
        y+=2;
        if (points) {
            const auto score=[&](float x,const char* label,int value,int ref) {
                text(x,y+10,label,15,pale,0,75);
                std::snprintf(line,sizeof(line),"%d",value);
                text(x+124,y+8,line,18,white,2,45);
                if (!compare || !base.values.scores()) return;
                std::snprintf(line,sizeof(line),"%+d",value-ref);
                text(x+189,y+10,value==ref?"=":line,15,deltaColor(value-ref),2,59);
            };
            score(18,tr(msg::Road),data.values.road,base.values.road);
            score(227,tr(msg::Dirt),data.values.dirt,base.values.dirt);
            y+=42;
        }
    }
    if (scanner) return;
    rect(18,y,w-36,1,0x777e856a);
    identity(f.car,line);
    text(18,y+11,line,15,pale,0,workshop && price ? 219.f : 249.f);
    const char* status=nullptr;
    if (f.car.impounded) status=tr(msg::Impounded);
    else if (workshop && o.price && price) {
        offer(price,tr,line);
        status=line;
    }
    else if (photo.personal) status=tr(msg::Personal);
    else if (!pictured) status=tr(msg::Missing);
    else status=tr(msg::Preview);
    text(w-18,y+11,status,15,accent,2,workshop && price ? 168.f : 139.f);
}
} // namespace vp
