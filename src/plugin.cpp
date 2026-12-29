#include "native_preview.hpp"
#include "recorder.hpp"
#include "live_preview.hpp"
#include "score_ink.hpp"

namespace vp {
static PreviewHook api{};
static Inspection camera{};
static PictureWindow thumbnail{};
static LivePreview liveView{};
static ui::NativePreview nativePanel{};
static ink::Accent scoreColor{};
static Settings settings{};
static Reader reader{};
static Photos photos{};
static photo::Recorder recorder{};
static bool canRecord{};
static Addr game{};
static U32 character{};
static Focus lastFocus{};
static float aspect=16.f/9.f;
static LONG clientWidth{},clientHeight{};
static surface::Session session{};
static msg::Pack translations;
static msg::Text currentText;
static Comparison comparison{};
static GarageReadings readings{};
static Ratings selection{};
static PageSwitch pages{};
static Details details{};
static U64 nextReference{},shopUntil{};
static bool checkDaylight=true;

static bool compatible() {
    __try { return api.build()==stamp && gameImage(game); }
    __except(EXCEPTION_EXECUTE_HANDLER) { return false; }
}

static void hide() {
    camera.close(api);
    liveView.close();
    thumbnail.close();
    scoreColor.logged={};
    if (settings.nativeUI) nativePanel.hide(reader.heap,GetTickCount64());
    if (lastFocus && settings.hud.trace) api.log("VehiclePreview: hidden.");
    lastFocus={};
    pages={};
    details={};
    photos.hide();
}
static void resetStory() {
    if (settings.nativeUI) nativePanel.hide(storyHeap(game),GetTickCount64(),true);
    recorder.reset();
    liveView.storageSlots={};
    reader={};
    character=0;
    comparison={};
    readings={};
    nextReference=0;
    hide();
}
static DWORD frame(U64 now) {
    using namespace native;
    if (api.build()!=stamp || reinterpret_cast<Addr>(api.base())!=game) {
        api.log("VehiclePreview: build or game image changed. Stopping.");
        return INFINITE;
    }
    if (checkDaylight) {
        if (const auto client=surface::display()) {
            photo::Daylight::recover(api,client);
            checkDaylight=false;
        }
    }
    camera.collect(api,photos);
    if (api.read(switching) || api.read(black) || api.read(fade)) {
        resetStory(); return 120;
    }
    const auto ped=api.read<Entity>(pedId);
    if (!(ped.a|ped.b) || !api.read(entityExists,ped.a,ped.b)) {
        resetStory(); return 120;
    }
    const int player=api.read<int>(playerIndex);
    const U32 who=player<0 ? 0 : api.read(playerHash,player);
    if (character!=who) { resetStory(); character=who; }
    if (who!=0x072b3ff4 && who!=0xd058819f) return 150;
    const auto window=surface::foreground();
    const bool paused=settings.nativeUI && ui::Visibility::pausedAt(game);
    const auto transition=session.poll(window,paused,now);
    if (transition!=surface::Session::Event::steady) {
        scoreColor.close();
        // On some machines Alt+Tab suspends the script entirely. Treat a
        // long gap between ticks like a focus change and validate the heap.
        const bool restore=transition==surface::Session::Event::restored;
        camera.close(api,ped);
        liveView.close();
        ui::Visibility::photographing=false;
        if (restore) {
            const bool hadMenu=bool(lastFocus) || reader.phone || reader.shop;
            if (settings.nativeUI) nativePanel.hide(storyHeap(game),now,true);
            reader={};lastFocus={};selection={};details={};
            photos.exactPath.clear();photos.exactID=-1;photos.hide();
            nextReference=0;clientWidth=clientHeight=0;
            if (hadMenu) api.log("VehiclePreview: focus restored. Refreshing picker, ratings and photos.");
        }
    }
    const bool up=!reader.phone && !reader.shop && api.read(phoneTask,ped.a,ped.b,0)!=0;
    const Heap heap=storyHeap(game);
    const bool ready=settings.nativeUI && nativePanel.prepare(api,game,heap,now);
    const auto focus=reader.poll(heap,settings.hud,now,up);
    if (settings.hud.compare && (focus || now>=nextReference)) {
        if (comparison.search.heap!=heap) readings={};
        comparison.update(api,heap,seatedCar(api,ped),now);
        readings.observe(comparison.base);
        nextReference=now+100;
    }
    if (reader.shop || focus.page==Page::stored) shopUntil=now+2500;
    if (canRecord) {
        const bool allowed=now>=shopUntil && !up && !reader.phone && !reader.shop && !focus && !lastFocus &&
            heap.good() && !ui::Visibility::pausedAt(game);
        recorder.poll(api,settings,photos,ped,allowed,now,game,heap);
    }
    if (!focus) {
        hide();
        return reader.phone || reader.shop || up || reader.cursor ? 0 : 35;
    }
    const Model* item=focus.car.resolve();
    if (!item) { hide(); return 0; }
    RECT client{};
    const auto clientWindow=surface::display();
    if (clientWindow && surface::size(clientWindow,client) && (clientWidth!=client.right || clientHeight!=client.bottom)) {
        // Never mix two camera projections or two window extents. A newly
        // sized window gets a fresh worker and another settled-menu delay.
        if (lastFocus) {camera.close(api,ped);liveView.close();}
        clientWidth=client.right;clientHeight=client.bottom;
        aspect=float(clientWidth)/clientHeight;
    }
    if (!lastFocus) {
        if (!clientWindow) aspect=windowAspect();
        const U32 lang=api.read(language);
        currentText=translations.select(settings.language,lang);
    }
    if (settings.hud.trace && (lastFocus.page!=focus.page || lastFocus.car.id!=focus.car.id ||
        lastFocus.car.variant!=focus.car.variant || lastFocus.index!=focus.index || lastFocus.car.model!=focus.car.model)) {
        char msg[256]{};
        std::snprintf(msg,sizeof(msg),"VehiclePreview: %s %s, variant %08X, photo %s",
            sectionTitle(focus.page,msg::Text{}),item->name,focus.car.variant,photoName(focus.car).c_str());
        api.log(msg);
    }
    if (!lastFocus || lastFocus.car!=focus.car) {
        selection=stock(api,*item);
        details.info=specs(api,item->key);
    }
    const auto& base=comparison.base;
    details.values=readings.lookup(focus.car);
    details.observed=details.values.live && !(base.same(focus.car) && base.seated && base.values.live);
    if (!details.values.live) details.values=selection;
    if (!base || base.same(focus.car)) {
        details.base={}; details.referenceInfo={};
    } else {
        if (base.item!=details.base.item) details.referenceInfo=specs(api,base.item->key);
        details.base=base;
    }
    details.pageable=settings.hud.pages && focus.page!=Page::rename;
    const WORD buttons=focus.page==Page::rename ? 0 : api.buttons();
    const bool pressed=details.pageable && (api.key('C') || (buttons&XINPUT_GAMEPAD_RIGHT_THUMB));
    details.details=pages.poll(details.pageable,pressed);
    const bool toggle=focus.page!=Page::rename && (api.key('O') || (buttons&XINPUT_GAMEPAD_LEFT_THUMB));
    const bool wanted=thumbnail.update(settings.picture,toggle,focus.page==Page::rename);
    lastFocus=focus;
    if (settings.nativeUI) {
        if (ready) nativePanel.show(api,heap,reader,focus,details,now);
        else nativePanel.hide(heap,now,true);
        const bool active=ready && nativePanel.selected(focus) && !paused;
        if (!active || !wanted) {
            ui::Visibility::photographing=false;
            camera.close(api,ped);
            liveView.close();
            photos.hide();
        } else {
            liveView.tick(api,camera,ped,canRecord && !reader.shop && now>=shopUntil && focus.page==Page::phone,
                          game,heap,reader.phone,focus.car,focus.page,now,settings,photos,thumbnail,aspect,currentText);
        }
        const auto& album=liveView.album;
        ui::Visibility::photographing=album.started && !album.endAt && !album.paused &&
            (camera.scene.camera>=0 || ui::Visibility::photographing.load());
        // Draw after this frame's menu and photo operations. The on-screen
        // picker can remain visible with pad input even without focus.
        const auto& rendered=nativePanel.selection;
        const bool compact=active && focus.page!=Page::stored && !rendered.specs &&
            details.base && details.base.car==rendered.seat && !album.covered();
        scoreColor.tick(api,compact ? ink::Match::compact(nativePanel.picker.changes,rendered.values)
                                    : ink::Match{},now);
        return 0;
    }
    const auto picture=wanted ? photos.select(settings,focus.car,*item,now,api) : Photo{};
    if (!wanted) photos.hide();
    render(api,focus,*item,picture,reader.price,currentText,settings.hud,aspect,details);
    return 0;
}
static void guardedClose() {
    __try { camera.close(api); }
    __except(EXCEPTION_EXECUTE_HANDLER) { api.log("VehiclePreview: camera cleanup failed."); }
    __try { nativePanel.stop(storyHeap(game)); }
    __except(EXCEPTION_EXECUTE_HANDLER) { api.log("VehiclePreview: display cleanup failed."); }
}
// ViceHook spawnVehicle can yield. Both scripts run on the game thread.
static void loadDisplay() {
    for (;;) {
        if (camera.scene.pending && camera.scene.available && compatible()) {
            __try { camera.scene.load(api); }
            __except(GetExceptionCode()==EXCEPTION_ACCESS_VIOLATION ? EXCEPTION_EXECUTE_HANDLER : EXCEPTION_CONTINUE_SEARCH) {
                api.log("VehiclePreview: display creation unavailable, stopping inspections.");
                camera.scene.available=camera.scene.busy=false;
                camera.close(api);
            }
        }
        api.wait(camera.scene.available?20:240);
    }
}
static DWORD guardedFrame(U64 now) {
    __try { return frame(now); }
    __except(GetExceptionCode()==EXCEPTION_ACCESS_VIOLATION ? EXCEPTION_EXECUTE_HANDLER : EXCEPTION_CONTINUE_SEARCH) {
        api.log("VehiclePreview: unexpected Story Mode memory layout. Stopping.");
        return INFINITE;
    }
}
static void beforeUnload() {
    if (game && compatible()) guardedClose();
}
static void script() {
    bool active=false;
    game=reinterpret_cast<Addr>(api.base());
    try {
        if (!compatible()) api.log("VehiclePreview: requires GTA VI 1.0.2.1 (1794606036).");
        else if (!native::supported(api)) api.log("VehiclePreview: missing read-only game functions.");
        else {
            const fs::path directory=modhost::directory(L"VehiclePreview");
            if (!directory.is_absolute()) throw std::runtime_error("plugin directory unavailable");
            settings.read(directory);
            const auto& opt=settings.hud;
            active=opt.phone || opt.service || opt.rename || opt.workshop;
            api.log(active ? "VehiclePreview 1.0.1: active for Story Mode." : "VehiclePreview: disabled in INI.");
            if (active) camera.init(api,settings);
            canRecord=active && settings.picture && settings.garagePhotos && !settings.cache.empty() && photo::supports(api);
            if (canRecord) api.log("VehiclePreview: garage photo cache enabled. Ctrl+O for a manual retake.");
            else if (active && settings.picture && settings.garagePhotos) api.log("VehiclePreview: garage photos unsupported.");
            std::error_code ec;
            if (active && settings.picture && settings.nativeUI)
                api.log("VehiclePreview: compact phone ratings while seated. Full-screen showroom capture.");
            if (active && settings.picture && !settings.nativeUI && !fs::is_regular_file(settings.store,ec))
                api.log("VehiclePreview: UI store missing. Check GameFolder. Model data remains available.");
        }
    } catch (...) {
        active=false;
        api.log("VehiclePreview: configuration unavailable.");
    }
    for (;;) {
        DWORD delay=INFINITE;
        if (active) {
            try { delay=guardedFrame(GetTickCount64()); }
            catch (...) { api.log("VehiclePreview: unexpected card or file error. Stopping."); }
            if (delay==INFINITE) {
                if (compatible()) guardedClose();
                active=false;
            }
        }
        api.wait(active ? delay : 5000);
    }
}
} // namespace vp

BOOL APIENTRY DllMain(HMODULE module,DWORD reason,LPVOID terminating) {
    if (reason==DLL_PROCESS_ATTACH) {
        if (!vp::api.connect() || !modhost::sameProvider(vp::api.reg)) return FALSE;
        vp::api.reg(module,vp::script);
        decltype(vp::api.reg) onUnload{};
        if (vp::Hook::load(GetModuleHandleW(L"ViceHook.dll"),"unloadHandlerRegister",onUnload))
            onUnload(module,vp::beforeUnload);
        if (vp::api.spawn) vp::api.reg(module,vp::loadDisplay);
    } else if (reason==DLL_PROCESS_DETACH && !terminating && vp::api.unreg) {
        vp::api.unreg(module);
        if (vp::settings.nativeUI && vp::game) vp::nativePanel.stop(vp::storyHeap(vp::game));
        vp::camera.feed.close();
        ttpf::close();
    }
    return TRUE;
}
