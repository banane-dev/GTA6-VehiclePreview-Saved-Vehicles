#pragma once
#include "photos.hpp"
#include "garage_key.hpp"
#include "album.hpp"

namespace vp {
// The native garage list is a set of records. A garage record is not a
// drawable car. Only reuse pixels captured from the matching game entity.
struct LivePreview {
    showroom::Identity identity{};
    Album album{};
    storage::Slots storageSlots{};
    Vehicle selected{},resolved{};
    U32 stampCode{},paint{};
    U64 next{},hintAt{};
    Photo picture{};
    bool announced{};
    void close() {
        album={};selected={};resolved={};stampCode=paint=0;
        next=hintAt=0;picture={};announced=false;
    }
    static U32 swatch(const Hook& api,Addr image,const Vehicle& car) {
        constexpr U64 color=0xcc9674c536710c5c;
        if (!api.exists(color)) return 0;
        showroom::Data read{image,&showroom::local};
        showroom::Look look;
        if (!read.look(car,look) || !look.paint[0]) return 0;
        alignas(16) int r[4]{},g[4]{},b[4]{};
        if (!(api.read(color,look.paint[0],Addr(r),Addr(g),Addr(b))&255)) return 0;
        return (U32(std::clamp(*r,0,255))<<24)|(U32(std::clamp(*g,0,255))<<16)|
               (U32(std::clamp(*b,0,255))<<8)|255;
    }
    static void hint(const Hook& api,float aspect,msg::Text tr,U32 color,bool waiting) {
        if (!std::isfinite(aspect) || aspect<.5f || aspect>6.f) aspect=16.f/9.f;
        const float dx=1.f/(1080.f*aspect),dy=1.f/1080.f;
        const float width=std::min(418*dx,.355f),right=1-32*dx,left=right-width;
        const float top=.33f-65*dy;
        api.rect(left,top,width,65*dy,0x1e1e29ef);
        if (color) {
            api.rect(left+13*dx,top+14*dy,37*dx,37*dy,0xeeeeefee);
            api.rect(left+15*dx,top+16*dy,33*dx,33*dy,color);
        }
        const float x=left+(color?63:14)*dx;
        const float room=width/dx-(color?77.f:28.f);
        const auto title=tr(color ? msg::Paint : msg::Photo);
        const auto detail=tr(waiting ? msg::PreparingPreview : msg::NoPhoto);
        api.text(title,x,top+8*dy,fitText(title,17,room)*dy,0xf5f5f7ff,0);
        api.text(detail,x,top+34*dy,fitText(detail,15,room)*dy,0xcacbd2ff,0);
    }
    void tick(PreviewHook& api,Inspection& camera,Entity ped,bool inspect,Addr base,Heap heap,Addr phone,const Vehicle& car,Page page,U64 now,
              const Settings& settings,Photos& photos,const PictureWindow& frame,float aspect,msg::Text tr) {
        if (!settings.garagePhotos) {camera.close(api,ped);close();return;}
        if (car!=selected) {
            selected=car;resolved={};stampCode=paint=0;
            picture={};announced=false;next=now;hintAt=now+450;
        }
        if (now>=next || (stampCode && photos.exactPath.empty())) {
            auto check=car;
            U32 code{};
            if (stampCode) {
                std::vector<U32> ids;
                showroom::Data data{base,&showroom::local};
                if (data.codes(resolved,ids,code) && code==stampCode) check=resolved;
                else code=0;
            }
            if (!code) code=identity.resolve(base,heap,check);
            if (code!=stampCode || resolved!=check) {
                announced=false;paint=0;resolved=check;stampCode=code;
                if (code && page==Page::stored) storageSlots.remember(resolved);
                if (code) paint=swatch(api,base,resolved);
            }
            picture=code?photos.exact(settings,resolved,code,api):Photo{};
            next=now+(picture.personal?800:450);
        }
        const bool waiting=album.tick(api,camera,ped,base,heap,phone,settings,resolved,stampCode,now,aspect,inspect,tr,photos,storageSlots);
        if (waiting) return;
        if (picture.personal && frame.draw(api,picture,aspect)) {
            if (!announced) {
                char message[132]{};
                std::snprintf(message,sizeof(message),"VehiclePreview: verified GTA photo shown %08X-%016llX build %08X.",
                    car.id,car.model,stampCode);
                api.log(message);announced=true;
            }
        } else if (now>=hintAt) {
            if (camera.scene.camera<0) hint(api,aspect,tr,paint,waiting);
        }
    }
};
} // namespace vp
