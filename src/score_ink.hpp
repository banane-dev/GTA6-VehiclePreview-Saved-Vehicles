#pragma once
#include "surface.hpp"
#include "car_photo.hpp"
#include "settings.hpp"
#include <map>
#pragma comment(lib,"gdi32.lib")

namespace vp::ink {
struct Match {
    int delta[2]{}; // mountain, road
    int value[2]{};
    bool operator==(const Match&) const = default;
    explicit operator bool() const {return delta[0] || delta[1];}
    static Match compact(const std::array<int,2>& changes,const Ratings& selection) {
        if (!selection.scores()) return {};
        return {{changes[0],changes[1]},{selection.dirt,selection.road}};
    }
    static Match from(int road,int dirt,int refRoad,int refDirt) {
        for (auto v:{road,dirt,refRoad,refDirt}) if (v<=0 || v>=5000) return {};
        return {{dirt-refDirt,road-refRoad},{dirt,road}};
    }
};
inline int digits(int n) {n=std::abs(n); return n>999?4:n>99?3:n>9?2:1;}
// Widths measured in the native 1440p rating row. The UI lays the two
// icons out from the right. Only the changed digits get a small overlay.
// Leave arrows, totals and the game's own score bindings as they are.
inline float advance(int n) {
    constexpr float width[]={16.2f,9.8f,15.2f,15.25f,16.3f,15.2f,15.6f,13.8f,15.8f,15.8f};
    n=std::abs(n);
    float v=0;
    do {v+=width[n%10];n/=10;} while (n);
    return v;
}
struct Range {float left{},right{};};
inline Range span(Match m,int side) {
    float icon=0.f;
    if (!side) icon-=advance(m.value[1])+(m.delta[1]?102.f+advance(m.delta[1]):55.f);
    float end=icon-17.5f-advance(m.value[side]);
    return {end-advance(m.delta[side]),end};
}
// Rasterize only the requested text on the CPU using a Windows font.
// ViceHook accepts a file path and keeps the resulting texture by name.
inline bool typeset(int change,const fs::path& path) {
    constexpr int width=464,height=160;
    BITMAPINFO info{};
    auto& desc=info.bmiHeader;
    desc.biSize=sizeof(desc);desc.biWidth=width;desc.biHeight=-height;
    desc.biPlanes=1;desc.biBitCount=32;
    void* bits{};
    auto dc=CreateCompatibleDC(nullptr);
    if (!dc) return false;
    auto bmp=CreateDIBSection(dc,&info,DIB_RGB_COLORS,&bits,nullptr,0);
    auto font=CreateFontW(-142,0,0,0,FW_BOLD,FALSE,FALSE,FALSE,DEFAULT_CHARSET,OUT_DEFAULT_PRECIS,
        CLIP_DEFAULT_PRECIS,ANTIALIASED_QUALITY,DEFAULT_PITCH,L"Bahnschrift SemiBold Condensed");
    int left=width,right=0,top=height,bottom=0;
    ttpf::Picture tile{192,96,std::vector<U32>(192*96,0xff1f1e2b)};
    if (bmp && bits && font) {
        auto oldBitmap=SelectObject(dc,bmp),oldFont=SelectObject(dc,font);
        SetTextColor(dc,RGB(255,255,255));SetBkColor(dc,0);
        std::memset(bits,0,width*height*4);
        const auto text=std::to_wstring(std::abs(change));
        RECT rect{0,0,width,height};
        DrawTextW(dc,text.c_str(),-1,&rect,DT_CENTER|DT_VCENTER|DT_SINGLELINE|DT_NOPREFIX);
        GdiFlush();
        const auto px=static_cast<U32*>(bits);
        for (int y=0;y<height;y++) for (int x=0;x<width;x++) if ((px[y*width+x]&255)>16) {
            left=std::min(left,x);right=std::max(right,x);top=std::min(top,y);bottom=std::max(bottom,y);
        }
        if (right>left && bottom>top) {
            const int pad=int(192.f*3.1f/(advance(change)+4.f));
            for (int y=7;y<89;++y) for (int x=pad;x<192-pad;++x) {
                int sx=left+(x-pad)*(right-left+1)/(192-2*pad);
                int sy=top+(y-7)*(bottom-top+1)/82;
                const auto a=px[sy*width+sx]&255;
                auto mix=[&](U32 lo,U32 hi){return lo+(hi-lo)*a/255;};
                tile.bgra[y*192+x]=0xff000000|(mix(31,change>0?116:219)<<16)|
                    (mix(30,change>0?218:45)<<8)|mix(43,change>0?143:55);
            }
        }
        SelectObject(dc,oldFont);SelectObject(dc,oldBitmap);
    }
    if (font) DeleteObject(font);
    if (bmp) DeleteObject(bmp);
    DeleteDC(dc);
    return right>left && bottom>top && savePicture(path,tile);
}
// All measurements refer to the current physical client, never to the
// desktop, DPI-virtualized window coordinates or a previously used monitor.
struct Placement {
    float x{},y{},w{},h{};
    explicit operator bool() const {
        return x>=0 && y>=0 && w>0 && h>0 && x+w<=1 && y+h<=1;
    }
};
inline Placement place(Match m,int side,int w,int h,bool scan=false,U64 anchor=0) {
    if (w<480 || h<360 || w<h || side<0 || side>1 || !m.delta[side]) return {};
    auto spanPx=span(m,side);
    float scale=h/1440.f,icon=w-102.f*scale;
    float cy=h-(scan?150.5f:221.5f)*scale;
    if (!scan && anchor && int(anchor>>48)==w && int((anchor>>32)&65535)==h) {
        const auto cx=int((anchor>>16)&65535),y=int(anchor&65535);
        if (cx>w/2 && cx<w && y>h*.71f && y<h*.95f) {
            icon=float(cx);cy=float(y);
        }
    }
    const auto left=std::round(icon+(spanPx.left-2)*scale);
    const auto right=std::round(icon+(spanPx.right+2)*scale);
    const auto top=std::round(cy-14.5f*scale),bottom=std::round(cy+14.5f*scale);
    return {left/w,top/h,(right-left)/w,(bottom-top)/h};
}
struct Accent {
    std::map<int,int> loaded;
    Match logged{};
    surface::Session focus{};
    void close() { loaded.clear();logged={}; }
    // Draw the actual colored number immediately, even when ViceHook is
    // decoding or rebuilding the condensed glyph texture after Alt+Tab.
    static void number(const Hook& api,Placement box,int change,int width,int height) {
        if (!api.rect || !api.text || !box || !change) return;
        char s[12]{};
        std::snprintf(s,sizeof(s),"%d",std::abs(change));
        const auto font=std::min(.89f*box.h,box.w*width/(height*(.65f*digits(change)+.14f)));
        api.rect(box.x,box.y,box.w,box.h,0x1f1e2bff);
        api.text(s,box.x+.5f*box.w,box.y+(box.h-font)*.38f,font,change>0?0x74da8fff:0xdb2d37ff,1);
    }
    int get(const Hook& api,int change) {
        if (auto i=loaded.find(change);i!=loaded.end()) return i->second;
        auto dir=environment(L"LOCALAPPDATA");
        if (!dir.is_absolute()) return -1;
        dir/=L"VehiclePreview/1.0.2.1/Numbers";
        std::error_code ec;
        fs::create_directories(dir,ec);
        auto file=dir/(L"rating171_"+std::to_wstring(change)+L".bmp");
        if (ec || (fs::file_size(file,ec)!=54+192*96*4 && !typeset(change,file))) return -1;
        const int id=api.texture(asUtf8(file).c_str());
        if (id>=0) loaded.emplace(change,id);
        return id;
    }
    void tick(const Hook& api,Match next,U64 now,bool scan=false,U64 anchor=0) noexcept {
        // Follow the same visible client as the photo. The foreground
        // window can be the ViceHook UI or Windows' snipping surface.
        // This is a draw-only path. The recorder still requires focus.
        const auto w=surface::display();
        if (focus.poll(w,false,now)==surface::Session::Event::restored) close();
        if (!next || !w) {logged={};return;}
        RECT rc{};
        if (!w || !surface::size(w,rc)) return;
        try {
            int images[2]={-1,-1};
            for(int side:{0,1}) if (auto delta=next.delta[side]) {
                const auto box=place(next,side,rc.right,rc.bottom,scan,anchor);
                if (!box) continue;
                number(api,box,delta,rc.right,rc.bottom);
                auto& id=images[side];
                id=api.texture && api.image?get(api,delta):-1;
                if (id>=0) api.image(id,box.x,box.y,box.w,box.h,1.f);
            }
            if (logged!=next && api.log) {
                char line[180]{};
                std::snprintf(line,sizeof(line),"Vehicle ratings: %s drew deltas %+d/%+d, client %ldx%ld, glyphs %d/%d.",
                    scan?"WAiNK":"garage",next.delta[0],next.delta[1],rc.right,rc.bottom,images[0],images[1]);
                api.log(line);logged=next;
            }
        } catch (...) {} // Native arrows and values remain visible.
    }
};
} // namespace vp::ink
