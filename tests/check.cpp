#include "fixtures.hpp"
#include "panel.hpp"
#include "photos.hpp"
#include "garage.hpp"
#include <set>
#include <string>

void verifyCatalog() {
    U64 previous=0;
    int bases=0,rated=0,special=0;
    std::set<U64> images;
    for (const auto& m:models) {
        CHECK(m.key>=previous);
        CHECK(m.special()==(previous==m.key));
        previous=m.key;
        CHECK(*m.name && *m.group);
        if (m.picture) CHECK(images.insert(m.picture).second);
        if (m.rated()) {
            ++rated;
            for (auto v:m.meters) CHECK(v>0 && v<=100);
        }
        Vehicle v=vehicle(m.key,road);
        CHECK(v.resolve() && !v.resolve()->special());
        if (!m.special()) { ++bases; CHECK(v.resolve()==&m); continue; }
        ++special;
        for (auto id:m.variant) {
            v.id=id; v.variant=0; CHECK(v.resolve()==&m);
            v.id=road; v.variant=id; CHECK(v.resolve()==&m);
        }
    }
    CHECK(bases==327 && rated==426 && special==272 && images.size()==550);
    CHECK(vehicle(1234,road).resolve()==nullptr);
    auto v=vehicle(emerus,purple);
    CHECK(std::string_view(v.resolve()->name)=="Purple Drank Emerus");
    CHECK(v.resolve()->meters[2]==88);
    v.variant=0x12bee238;
    CHECK(!v.resolve()->special());
    v.model=sanchez;
    CHECK(std::string_view(v.resolve()->name)=="Maibatsu Sanchez");
}
void verifyPhone() {
    Reader reader{};
    World world;
    auto& w=world;
    const auto car=vehicle(emerus,road);
    Options options{};
    U64 now=100;
    auto poll=[&]{return reader.poll(w.heap,options,now+=110,true);};
    CHECK(!reader.poll(w.heap,options,now,true));
    w.handset(car);
    CHECK(!reader.poll(w.heap,options,now+1,true));
    CHECK(!reader.poll(w.heap,options,now+2,false));
    CHECK(reader.poll(w.heap,options,now+3,true).car==car);
    CHECK(poll().car==car);
    const auto before=w.bytes;
    CHECK(poll().page==Page::phone);
    CHECK(w.bytes==before);
    for (U32 j=0;j<6000;++j) {
        auto v=vehicle(j%2?sanchez:emerus,road+j);
        w.handset(v,j%12);
        const auto f=poll();
        CHECK(f.car==v && f.index==j%12 && f.count==12);
    }
    w.handset(car,12); CHECK(!poll());
    w.put(w.page+16,servicePage); CHECK(poll().page==Page::service);
    options.service=false; CHECK(!poll()); options.service=true;
    w.put(w.page+16,namePart); CHECK(poll().page==Page::rename);
    w.put(w.page+16,nameMenu); CHECK(poll().page==Page::rename);
    options.rename=false; CHECK(!poll());
    w.put(w.page+16,0x3dae7908u); CHECK(!poll()); // premium
    w.handset(car); w.put(w.app+0x114,3u); CHECK(!poll());
    w.handset(car); w.put(w.app+0xd0,UINT32_MAX); CHECK(!poll());
    w.handset(car); w.put(w.app+0xe8,0ULL); CHECK(!poll());
    w.handset(car); w.put(w.list+16,1025u); CHECK(!poll());
    w.handset(car); w.put(w.phone+8,0u); CHECK(!poll());
    w.handset(car); w.put(w.app+0x188,~Addr{}); CHECK(!poll());
    w.handset(car); CHECK(poll());
    World second;
    CHECK(!reader.poll(second.heap,options,now,true));
    CHECK(!reader.poll({},options,now,true));
    CHECK(!reader.poll({0x10000,65u<<20},options,now,true));
}
void verifyShop() {
    Reader reader{};
    World w(12u<<20);
    const auto car=vehicle(emerus,road);
    auto bike=vehicle(sanchez,rider,lucia);
    bike.flags[0]=1;
    Options options{};
    U64 t=0;
    auto poll=[&]{return reader.poll(w.heap,options,t+=30,false);};
    auto settle=[&]{
        Focus f{};
        for (int j=0;j<25 && !f;++j) f=poll();
        return f;
    };
    w.garage(car);
    const auto before=w.bytes;
    CHECK(!poll());
    const auto one=settle();
    CHECK(one.page==Page::stored && one.car==car && one.index==6 && one.count==15);
    CHECK(reader.price==11750);
    CHECK(w.bytes==before);
    w.put(w.pres+0x64,0x513a4130u);
    CHECK(poll().car==car); // adjacent item metadata is not part of the ID
    w.put(w.pres+0x60,rider); CHECK(!poll()); // old callback
    w.garage(bike,3); CHECK(settle().car==bike);
    w.put(w.shop+0x140,rider); CHECK(poll().car==bike);
    w.put(w.display+0x10,w.heap.start+0x10000);
    CHECK(settle().car==bike);
    w.put(w.callback+8,Addr{});
    CHECK(poll().car==bike); // the temporary callback was collected
    w.put(w.display+0x10,w.heap.start+0x11000);
    CHECK(!poll()); // new UI binding without a verified callback
    w.put(w.display+0x10,Addr{});
    w.garage(bike,3); CHECK(settle().car==bike);
    w.put(w.display+8,emptyRow); CHECK(!poll());
    CHECK(reader.price==0);
    for (U32 id : {0u,emptyRow,0x86a25ff0u,0xdec44c14u,UINT32_MAX}) {
        w.garage(vehicle(emerus,id));
        CHECK(!poll());
    }
    w.garage(car,15); CHECK(!poll());
    w.garage(car); w.put(w.callback+8,w.controller); CHECK(!settle());
    w.garage(car); w.put(w.pres+0x94,3u); CHECK(!settle());
    w.garage(car); w.put(w.handler+8,w.controller); CHECK(!settle());
    bike.impounded=1;
    w.garage(bike); CHECK(settle().car==bike && !reader.price);
    w.put(w.shop+0x118,1024u); CHECK(!poll());
    w.garage(car); w.put(w.shop+0x150,0u); CHECK(!settle());
    options.workshop=false;
    w.garage(car); CHECK(!settle());
}
void verifyLabels() {
    char line[128]{};
    Vehicle v=vehicle(sanchez,rider,lucia);
    identity(v,line); CHECK(std::string_view(line)=="Lucia   #8C4DE01E");
    for (const auto& pair:words) {
        v.nameA=pair.hash;
        identity(v,line);
        CHECK(std::string_view(line).ends_with(pair.text));
    }
    v.nameA=0x67b49d67; v.nameB=0xd744fb4f;
    identity(v,line); CHECK(std::string_view(line)=="Lucia  ·  Big Papi");
    v.nameB=0xdeadbeef;
    identity(v,line); CHECK(std::string_view(line)=="Lucia   #8C4DE01E");
    offer(1000000,true,line); CHECK(std::string_view(line)=="Verkauf  1.000.000 $");
    offer(2975,false,line); CHECK(std::string_view(line)=="Sale  $2,975");
}
void verifyLayout() {
    struct Window {
        int draws{};
        float ratio{};
        void rect(float x,float y,float w,float h,U32) {
            CHECK(x>.55f && x+w<1 && y>.1f && y+h<.34f && w<=.356f);
        }
        void image(int id,float x,float y,float w,float h,float alpha) {
            CHECK(id==0 && alpha==1 && x>.55f && y>.1f && x+w<1 && y+h<.34f);
            CHECK(std::abs(w*ratio/h-2.f)<.001f);
            ++draws;
        }
    } canvas{};
    PictureWindow thumb{};
    CHECK(thumb.update(true,false,false));
    CHECK(!thumb.draw(canvas,{ImageState::waiting},16.f/9));
    CHECK(!thumb.draw(canvas,{ImageState::missing},16.f/9));
    for (float aspect:{1.f,4.f/3,16.f/9,16.f/10,21.f/9,32.f/9}) {
        canvas.ratio=aspect;
        CHECK(thumb.draw(canvas,{ImageState::available,0},aspect));
    }
    CHECK(canvas.draws==6);
    CHECK(!thumb.update(true,true,false) && !thumb.update(true,true,false));
    CHECK(!thumb.update(true,false,false));
    CHECK(!thumb.update(true,true,true));
    thumb.close(); CHECK(thumb.update(true,true,false));

    Options opt{};
    for (auto r:{4.f/3,16.f/9,16.f/10,21.f/9,32.f/9}) for (int scale:{75,100,135})
        for (bool right:{false,true}) for (bool rated:{false,true}) for (bool pic:{false,true}) {
            opt.scale=scale;
            const auto b=Layout::make(r,opt,right,rated,pic);
            CHECK(b.x>=0 && b.y>=0 && b.x+b.width*b.dx<=1 && b.y+b.height*b.dy<=1);
            CHECK(std::abs(b.width*b.dx*r/(217*b.dy)-2)<.00001f);
            const auto full=Layout::make(r,opt,right,rated,pic,74.f);
            CHECK(full.x>=0 && full.y>=0 && full.x+full.width*full.dx<=1 && full.y+full.height*full.dy<=1);
        }
}
void verifyReadings() {
    int extra=0;
    U64 prior=0;
    for (const auto& entry:scores) {
        CHECK(entry.key>prior && entry.stats.scores() && entry.stats.rated());
        prior=entry.key;
        const auto m=vehicle(entry.key,0).resolve();
        CHECK(m && !m->special());
        if (!m->rated()) ++extra;
    }
    CHECK(extra==40);
    CHECK(!fallbackScores(0).rated() && fallbackScores(emerus).dirt==210);
    World w;
    constexpr Entity handle{1,2};
    const auto p=w.controller, a=p+0x100;
    w.put(p+8,w.view);
    w.put(p+0x18,a);
    w.put(p+0x80,handle);
    w.put(p+0x94,418);
    w.put(p+0x98,329);
    w.put(a+8,5u); w.put(a+0x10,4u);
    for (U32 j=0;j<5;++j) w.put(a+0x28+j*4,50+j);
    const auto sample=activeRatings(w.heap,p,handle);
    CHECK(sample.live && sample.scores() && sample.road==418 && sample.dirt==329);
    CHECK(sample.meters.front()==50 && sample.meters.back()==54);
    GarageReadings readings;
    const auto car=vehicle(emerus,road);
    readings.observe({handle,car.resolve(),road,sample,true});
    CHECK(readings.lookup(car).road==418);
    CHECK(!readings.lookup(vehicle(emerus,rider)).rated());
    CHECK(!readings.lookup(vehicle(sanchez,road)).rated());
    readings.observe({handle,car.resolve(),rider,fallbackScores(emerus),true});
    CHECK(!readings.lookup(vehicle(emerus,rider)).rated());
    readings={};
    CHECK(!readings.lookup(car).rated());
    CHECK(!activeRatings(w.heap,p,{1,3}).rated());
    CHECK(!activeRatings(w.heap,p+1,handle).rated());
    w.put(p+0x28,16);
    CHECK(!activeRatings(w.heap,p,handle).rated());
    w.put(p+0x28,0);
    w.put(a+0x30,101u); CHECK(!activeRatings(w.heap,p,handle).rated());
    w.put(a+0x30,70u);
    w.put(a+8,3u); CHECK(!activeRatings(w.heap,p,handle).rated());
    w.put(a+8,5u); w.put(p+0x98,0);
    CHECK(!activeRatings(w.heap,p,handle).rated());
    Surface on{789.5f,831,524,753,0,.4f}, off{312,305,359,573,0,.5f};
    const auto values=unpack(on,off,true);
    constexpr std::array<uint8_t,5> wanted{83,75,52,35,50};
    CHECK(values.meters==wanted && values.road==789 && values.dirt==312 && values.live);
    off.handling=NAN;
    CHECK(!unpack(on,off,false).rated());
    CHECK(!unpack({},on,false).rated());
    PageSwitch flip{};
    CHECK(!flip.poll(true,true) && !flip.poll(true,false));
    CHECK(flip.poll(true,true) && flip.poll(true,true));
    CHECK(!flip.poll(false,true) && !flip.poll(true,true));
}
void verifyConfig() {
    Settings cfg;
    cfg.read(fs::absolute(L"src"));
    CHECK(cfg.hud.scale==100 && cfg.hud.workshop && cfg.hud.rename && cfg.language.code.empty());
    CHECK(cfg.hud.compare && cfg.hud.pages && cfg.garagePhotos);
    fs::create_directories(L"build/test-ini");
    std::ofstream(L"build/test-ini/VehiclePreview.ini") <<
        "[VehiclePreview]\nStoredVehicles=0\nCompare=0\nGaragePhotos=0\nDetailsPage=0\nScale=-10\nCenterY=80\nRename=no\nLanguage=DE\nGameFolder=D:\\Example game\n";
    Settings second;
    second.read(fs::absolute(L"build/test-ini"));
    CHECK(second.hud.scale==100 && !second.hud.workshop && second.language.code=="de" && second.hud.rename);
    CHECK(!second.hud.compare && !second.hud.pages && !second.garagePhotos);
    CHECK(second.hud.centerY==.8f);
    CHECK(second.store==L"D:\\Example game\\data\\ttdb\\ui\\ttdb_ui.ttpf");
    std::ofstream(L"build/test-ini/config.json") << R"({"gameDir": "X:\\My Game\\game"})";
    CHECK(launcherDir(L"build/test-ini/config.json")==L"X:\\My Game\\game");
}
void verifyPersonalPhoto() {
    struct Hook {
        std::string source;
        int texture(const char* path) {
            source=path;
            return std::string_view(path).ends_with("2DA4F125-9132B1FA6B156C7C.png") ? 0 : -1;
        }
        void log(const char*) {}
    } stub;
    Settings s;
    s.photos=fs::absolute(L"build/test-ini/photos");
    fs::create_directories(s.photos);
    auto car=vehicle(emerus,road);
    const auto model=car.resolve();
    // The stub checks routing only. No PNG decoder runs in this test.
    std::ofstream(s.photos/photoName(car)) << "test fixture";
    Photos photos;
    auto p=photos.select(s,car,*model,20,stub);
    CHECK(p.personal && p.id==0 && p.state==ImageState::available);
    s.legacyPhotos=s.photos;
    s.photos=fs::absolute(L"build/test-ini/plugins/VehiclePreview/Photos");
    fs::create_directories(s.photos);
    fs::remove(s.photos/photoName(car));
    photos.hide();
    p=photos.select(s,car,*model,20,stub);
    CHECK(p.personal && stub.source==asUtf8(s.legacyPhotos/photoName(car)));
    std::ofstream(s.photos/photoName(car)) << "new fixture";
    photos.hide();
    p=photos.select(s,car,*model,20,stub);
    CHECK(p.personal && stub.source==asUtf8(s.photos/photoName(car)));
    car.id=rider;
    p=photos.select(s,car,*model,40,stub);
    CHECK(!p.personal && p.id<0);
    car.model=sanchez; car.id=road;
    p=photos.select(s,car,*car.resolve(),50,stub);
    CHECK(!p.personal && p.id<0);
}
int main() {
    verifyCatalog(); verifyPhone(); verifyShop(); verifyLayout(); verifyConfig(); verifyLabels();
    verifyPersonalPhoto(); verifyReadings(); garage_test::run();
    printf("Offline checks passed: %d\n",checks);
}
