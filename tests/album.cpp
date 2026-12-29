#include "album.hpp"
#include <cassert>
#include <cstdio>
using namespace vp;
int main() {
    alignas(16) std::array<unsigned char,8192> space{};
    Heap heap{Addr(space.data()),space.size()};
    const auto phone=heap.start;
    const auto put=[](Addr at,auto val){std::memcpy(reinterpret_cast<void*>(at),&val,sizeof(val));};
    constexpr Addr type=0x5000000;
    for (int j=0;j<3;j++) {
        Addr list=phone+512+32*j,a=phone+1024+1600*j;
        put(phone+0xa8+j*8,list);put(list,Addr(21));put(list+8,a);put(list+16,j==0?2u:j==1?8u:0u);
        put(a,type);put(a+8,8u);put(a+16,64u);put(a+32,Addr(22));
        for (U32 k=0;k<8;++k) {
            Vehicle car{};car.id=1+8*j+k;car.model=models[0].key;car.saveKey=car.id*87;
            put(a+40+k*64,car);
        }
    }
    std::vector<Vehicle> rows;
    assert(garageRows(heap,phone,type,rows) && rows.size()==10 && rows[2].id==9 && rows.back().id==16);
    assert(!Album::Entry{rows[0]}.same(rows[1]));
    // Mock saved setup and paint IDs using the exact runtime layout.
    // Two entries share a model. Only the repainted car should be queued.
    const auto base=Addr(VirtualAlloc(nullptr,0xa500000,MEM_RESERVE,PAGE_NOACCESS));
    assert(base);
    for (auto off:{0x76d5000,0xa4b9000})
        assert(VirtualAlloc(reinterpret_cast<void*>(base+off),4096,MEM_COMMIT,PAGE_READWRITE));
    const auto tab=base+0x76d5cd0;
    Addr data=heap.start+6400;
    put(tab+4,1u);put(tab+12,1u);put(tab+16,data);put(data,rows.front().model);
    put(tab+32,data+16);put(base+0x76d5c98,data+32);put(data+32,data+80);
    put(data+80+96,rows.front().model);put(data+80+104,81u);
    put(base+0xa4b9c2c,2u);put(base+0xa4b9c30,data+240);
    put(phone+1024+16,64u);
    for (int i=0;i<2;++i) {
        auto record=data+320+160*i;
        put(data+240+8*i,record);put(record+16,rows[i].saveKey);
        put(record+24,94u);put(record+28,81u);
        put(record+36,2u);put(record+40,record+80);
        put(record+80,302u);put(record+84,303u);
    }
    for (int j=0;j<3;j++) put(phone+1024+1600*j,base+0xabc4750);
    showroom::Data reader{base,&showroom::local};
    U32 stamp1=0,stamp2=0;
    std::vector<U32> ids;
    assert(reader.codes(rows[0],ids,stamp1) && reader.codes(rows[1],ids,stamp2) && stamp1==stamp2);
    Settings settings{};
    settings.cache=fs::absolute(L"build/test-verified")/std::to_wstring(GetTickCount64());
    Album album;
    assert(album.rebuild(base,heap,phone,settings,rows[0],stamp1) && album.todo.size()==2);
    ttpf::Picture dummy{512,256,std::vector<U32>(512*256,0xff867240)};
    for (auto e:album.todo) {
        auto file=worldPhoto(buildPath(settings,e.car,e.code));
        fs::create_directories(file.parent_path());assert(savePicture(file,dummy));
    }
    assert(!album.rebuild(base,heap,phone,settings,rows[0],stamp1) && album.todo.empty());
    put(data+320+160+84,404u);
    assert(reader.codes(rows[1],ids,stamp2) && stamp1!=stamp2);
    assert(album.rebuild(base,heap,phone,settings,rows[0],stamp1) && album.todo.size()==1);
    assert(album.todo.front().same(rows[1]) && album.todo.front().code==stamp2);
    // The parking service keeps the complete setup even when a vehicle
    // has never appeared in any of the three Scooter Bros sections.
    // The two hotel vehicles share a model and identical parts. One
    // temporary setup and one script-only setup must stay out of the batch.
    put(data+320+160+84,303u);
    put(base+0xa4b9c2c,6u);
    for (U32 j=2;j<6;++j) {
        const Addr p=data+320+160*j;
        put(data+240+8*j,p);
        put(p+4,j==4?1u:0u);
        put(p+16,9000u+j);
        put(p+24,94u);put(p+28,81u);put(p+36,2u);
        put(p+40,p+80);put(p+80,302u);put(p+84,303u);
    }
    const Addr script=data+1320;
    put(script,base+0xabc4750);put(script+8,2u);put(script+12,2u);
    put(script+16,24u);put(script+24,0xc1u);put(script+32,Addr(48));
    put(script+40,123u);put(script+44,9005u);put(script+48,rows[0].model);
    put(script+64,124u);put(script+68,9002u);put(script+72,rows[0].model+1);
    assert(album.rebuild(base,heap,phone,settings,rows[0],stamp1));
    assert(album.todo.size()==2 && album.storedCount==2);
    const auto parked=album.todo[0],hotel=album.todo[1];
    assert(parked.car.saveKey==9002 && hotel.car.saveKey==9003);
    assert(parked.code==hotel.code && parked.code==stamp1);
    for (auto e:album.todo) {
        auto file=worldPhoto(buildPath(settings,e.car,e.code));
        fs::create_directories(file.parent_path());assert(savePicture(file,dummy));
    }
    assert(!album.rebuild(base,heap,phone,settings,rows[0],stamp1));
    auto shop=hotel.car;shop.id=7234;
    const auto hotelFile=worldPhoto(buildPath(settings,hotel.car,hotel.code));
    assert(verifiedPhoto(settings,shop,hotel.code)==hotelFile);
    assert(verifiedPhoto(settings,shop,hotel.code+1)!=hotelFile);
    auto wrong=shop;wrong.model=models[1].key;
    assert(verifiedPhoto(settings,wrong,hotel.code)!=hotelFile);
    wrong=shop;wrong.saveKey=9002;
    assert(verifiedPhoto(settings,wrong,hotel.code)==worldPhoto(buildPath(settings,parked.car,parked.code)));
    put(phone+1024+40+64,shop);
    assert(!album.rebuild(base,heap,phone,settings,rows[0],stamp1) && album.storedCount==2);
    put(data+320+160*3+84,304u);
    assert(album.rebuild(base,heap,phone,settings,rows[0],stamp1));
    assert(album.todo.size()==1 && album.todo.front().same(shop));
    put(phone+1024+40+64,rows[1]);
    assert(album.rebuild(base,heap,phone,settings,rows[0],stamp1));
    assert(album.todo.size()==1 && album.todo.front().same(hotel.car));
    const auto manualHotel=newPhoto(buildPath(settings,shop,hotel.code));
    fs::create_directories(manualHotel.parent_path());assert(savePicture(manualHotel,dummy));
    assert(verifiedPhoto(settings,shop,hotel.code)==manualHotel);
    put(data+320+160*3+16,0u);
    assert(!album.rebuild(base,heap,phone,settings,rows[0],stamp1));
    storage::Slots slots;
    auto specific=shop;specific.saveKey=9005;
    slots.remember(specific);
    assert(album.rebuild(base,heap,phone,settings,rows[0],stamp1,&slots));
    assert(album.todo.size()==1 && album.todo.front().car.saveKey==9005);
    put(data+320+160*5+16,0u);
    assert(!album.rebuild(base,heap,phone,settings,rows[0],stamp1,&slots));
    puts("Garage/hotel, no phone ID, identical siblings, script/temporary exclusions, registration, respray, sale and retakes passed.");
    assert(VirtualFree(reinterpret_cast<void*>(base),0,MEM_RELEASE));
    puts("Empty cache 2, unchanged 0, repaint 1, same-model sibling untouched.");
    put(phone+1024+16,8u);
    assert(!garageRows(heap,phone,type,rows));
    put(phone+1024+16,64u);put(phone+512+16,2048u);
    assert(!garageRows(heap,phone,type,rows));
    auto original=settings.cache/L"owned.bmp";
    assert(worldPhoto(original)!=sidePhoto(original));
    fs::create_directories(worldPhoto(original).parent_path());
    assert(savePicture(worldPhoto(original).parent_path()/L"booth17.bmp",dummy));
    assert(savePicture(worldPhoto(original).parent_path()/L"showroom182.bmp",dummy));
    assert(savePicture(worldPhoto(original).parent_path()/L"showroom183.bmp",dummy));
    assert(savePicture(worldPhoto(original).parent_path()/L"showroom184.bmp",dummy));
    assert(!completePhoto(latestPhoto(original)));
    assert(savePicture(sidePhoto(original),dummy));
    assert(latestPhoto(original)==sidePhoto(original));
    assert(savePicture(worldPhoto(original),dummy));
    assert(latestPhoto(original)==worldPhoto(original));
    auto manual=newPhoto(original);
    assert(savePicture(manual,dummy));
    assert(latestPhoto(original)==manual);
    // Reproduce the failed live batch. Seven misses queue once behind the
    // originals. The three successes must never be exposed a second time.
    Album session;
    session.progress.total=10;
    for (size_t i=0;i<rows.size();++i) {
        session.current={rows[i],1u};
        assert(session.record(i<3,false)==(i<3));
    }
    assert(session.todo.size()==7 && session.progress.completed==3 && session.progress.saved==3);
    for (auto e:session.todo) {
        assert(e.attempt==1 && e.car.id>=rows[3].id);
        session.current=e;
        assert(session.record(true,false));
    }
    assert(session.progress.completed==10 && session.progress.saved==10);
    Album unavailable;
    unavailable.current={rows.back(),1u};
    assert(!unavailable.record(false,false));
    assert(unavailable.record(false,false) && unavailable.todo.size()==1 && unavailable.progress.completed==1);
    assert(!unavailable.progress.saved);
    std::puts("Three lists, duplicate models, old mask ignored, manual priority, 3/10 + 7 retries = 10/10 passed.");
}
