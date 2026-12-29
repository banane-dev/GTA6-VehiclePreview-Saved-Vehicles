#pragma once
#include "picker.hpp"
namespace vp::ui {
struct Selection {
    Vehicle car{};
    Page page{};
    bool specs{},pages{};
    Ratings values{},ref{};
    Entity seat{};
    bool operator==(const Selection& o) const {
        auto same=[](const Ratings& a,const Ratings& b){
            return a.meters==b.meters && a.road==b.road && a.dirt==b.dirt;
        };
        return car==o.car && seat==o.seat && page==o.page && specs==o.specs && pages==o.pages &&
               same(values,o.values) && same(ref,o.ref);
    }
};
struct Workshop {
    Live live{};
    Display text{};
    Addr dash{};
    void clear(const Engine& e,Heap h) {
        live.reset(e,h); text={}; dash=0;
    }
    bool show(const Hook& api,const Engine& e,Heap h,Addr p,const Focus& f,const Details& d,bool changed) {
        const auto group=Binding::get(h,e.types,p);
        if (!group.panel) {clear(e,h); return false;}
        if (changed || live.binding!=group || live.heap!=h) {
            clear(e,h);
            live.binding=group; live.heap=h;
            text=labels(api,e,live.roots,f,d);
            dash=live.roots.keep(e,e.label(0x2244e4c5));
        }
        live.set(e,p,0x29,Byte(text.make || text.name));
        live.set(e,p,0x30,text.make);
        live.set(e,p,0x40,text.name);
        live.set(e,p,0x48,text.brand);
        // Keep vanilla's active page, list ownership and button handling.
        // Never show the workshop vehicle's condition or boost on a stored car.
        live.set(e,p,0x18,Byte(0));
        if (d.values.rated()) live.apply(e,h,p,d.base,d.values,true);
        for (auto row:group.rows) {
            if (Types::is(h,row,e.types.bar,sizeof(Bar))) {
                const U32 key=h.get<U32>(row+8);
                if (!d.values.rated() || std::find(std::begin(meters),std::end(meters),key)==std::end(meters))
                    live.set(e,row,0x24,Byte(0));
            }
            if (!Types::is(h,row,e.types.row,0x38)) continue;
            const auto key=h.get<U32>(row+8);
            const auto value=key==makeLabel?text.kind:key==eraLabel?text.era:key==seatsLabel?text.seats:0;
            live.set(e,row,0x20,value ? value : dash);
            live.set(e,row,0x30,Byte(value || dash));
        }
        if (group.race) {
            if (!live.road.value) live.set(e,group.race,0x18,text.road?text.road:dash);
            if (!live.off.value) live.set(e,group.race,0x40,text.off?text.off:dash);
            if (!text.road || !d.base || !d.base.values.scores()) {
                live.set(e,group.race,0x24,Byte(0));live.set(e,group.race,0x4c,Byte(0));
                live.set(e,group.race,0x28,0u);live.set(e,group.race,0x50,0u);
                live.set(e,group.race,0x30,Addr{});live.set(e,group.race,0x58,Addr{});
            }
        }
        return true;
    }
};
struct NativePreview {
    fit::Locator locator{};
    Engine engine{};
    Workshop shop{};
    Picker picker{};
    Selection selection{};
    bool announced{},reported{},warned{},pickerWarning{};
    void hide(Heap h,U64 now,bool stop=false) {
        if (engine.image) {
            shop.clear(engine,h);
            picker.hide(engine,now,stop);
        }
        selection={}; reported=false;Visibility::photographing=false;
    }
    void stop(Heap h) {
        hide(h,0,true);
        Visibility::stop();
        engine={}; locator={}; announced=false;
    }
    bool prepare(const Hook& api,Addr image,Heap h,U64 now) {
        fit::Pair story{};
        if (!h.good() || !locator.poll(image,now,story) || h.start!=locator.arena.start) return false;
        if (engine.image && engine.types.module!=fit::get<Addr>(fit::get<Addr>(story.program.object+0x148)+96)) {
            hide(h,now,true); engine={}; announced=false;
        }
        if (!engine.bind(image,story.program)) {
            if (!warned) api.log("VehiclePreview: native panel layout unavailable. No overlay fallback.");
            warned=true; return false;
        }
        if (!announced) api.log("VehiclePreview: native stat_info_panel ready.");
        announced=true;
        return true;
    }
    bool selected(const Focus& f) const {
        if (!f || f.page!=selection.page || f.car!=selection.car) return false;
        if (f.page==Page::stored) return shop.live.binding.panel!=0;
        return picker.visible && (Visibility::photographing.load() || Visibility::shown.load());
    }
    void show(const Hook& api,Heap h,const Reader& reader,const Focus& focus,Details d,U64 now) {
        if (!d.values.rated()) d.details=true;
        const Selection key{focus.car,focus.page,d.details,d.pageable,d.values,d.base.values,d.base.car};
        const bool changed=!(key==selection);
        if (focus.page==Page::stored) {
            picker.hide(engine,now);
            const auto p=h.get<Addr>(reader.last.view+0x108);
            if (shop.show(api,engine,h,p,focus,d,changed)) {
                if (selection.page!=Page::stored) api.log("VehiclePreview: native workshop stats bound.");
                selection=key;
            }
            return;
        }
        shop.clear(engine,h);
        if (!picker.attach(engine.image)) {
            if (!pickerWarning) api.log("VehiclePreview: incompatible picker visibility. No overlay fallback.");
            pickerWarning=true; return;
        }
        const bool missing=picker.visible && !Visibility::shown && !Visibility::photographing &&
                           !Visibility::pausedAt(engine.image) && now>=picker.last+750;
        if (changed || !picker.visible || missing) {
            if (picker.visible && key.seat==selection.seat && now<picker.last+16) return;
            picker.show(engine,api,focus,d,now);
            if (selection.seat!=key.seat || !selection.car.valid() || selection.specs!=key.specs || selection.page==Page::stored)
                api.log(d.details?"VehiclePreview: Scooter Bros native specs bound.":
                        d.base?"VehiclePreview: Scooter Bros native comparison bound.":
                               "VehiclePreview: Scooter Bros native ratings bound.");
            if (d.base && !d.details && d.values.scores() && d.base.values.scores()) {
                char msg[224]{};
                std::snprintf(msg,sizeof(msg),"VehiclePreview: native ratings vs %s. Dirt %d -> %d (%+d), road %d -> %d (%+d).",
                    d.base.item->name,d.base.values.dirt,d.values.dirt,d.values.dirt-d.base.values.dirt,
                    d.base.values.road,d.values.road,d.values.road-d.base.values.road);
                api.log(msg);
            }
            selection=key;
        }
        if (Visibility::shown && !reported) {
            api.log("VehiclePreview: native picker visible.");
            reported=true;
        }
    }
};
} // namespace vp::ui
