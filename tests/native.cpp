#include "native_preview.hpp"
#include "fixtures.hpp"
using namespace vp::ui;
namespace {
Addr watched[4]{};unsigned seen=0;
int pins=0,notifies=0,binds=0,unbindings=0,entries=0;
Addr makeLabelText(Addr* out,int,U32 hash,Addr args) {
    CHECK(hash!=0);
    if (args) {
        auto& a=*reinterpret_cast<Array*>(args);
        if (hash==0x84092ebc) {
            CHECK(a.count==2 && a.stride==8 && a.items[0] && a.items[1]);
            return *out=(a.items[0]<<32)|a.items[1];
        }
        CHECK(a.count==1 && a.stride==8 && a.items[0]);
        return *out=static_cast<U32>(reinterpret_cast<Number*>(a.items[0])->value)+10000;
    }
    return *out=hash;
}
int pin(Addr item) { CHECK(item); return pins++; }
void drop(int id) { CHECK(id>=0 && pins>0); --pins; }
void notify(Addr f) {
    CHECK(f); ++notifies;
    for (unsigned i=0;i<4;i++) if (watched[i]==f) seen|=1u<<i;
}
void bind(U32 key,const Addr* ptr) { CHECK(key==0x5aa04bb4 && *ptr); ++binds; }
void unbind(const Addr* ptr) { CHECK(*ptr); ++unbindings; }
void add(Addr a,int i) {CHECK(a && i>=0 && i<5); ++entries;}
BOOL exists(U64) {return FALSE;}
}
int main() {
    Engine e{};
    e.types={1,2,3,4,5,6,7,8,9,10};
    e.notify=notify; e.create=makeLabelText; e.pin=pin; e.drop=drop;
    World w;
    Data& data=*::new(w.bytes.data()+0x2000) Data{};
    Details d{};
    d.pageable=true;
    d.values={{80,60,55,49,20},632,485};
    d.base.item=vehicle(sanchez,rider).resolve();
    d.base.values={{50,60,75,35,45},418,534};
    d.base.seated=true;d.base.car={1,2};
    d.info={2022,4};
    Roots text{};
    Display out{123,456,789,632,485,101,102,103};
    data.fill(e,text,out,d);
    const auto p=reinterpret_cast<Addr>(data.panel);
    CHECK(data.panel[8] && data.panel[9] && data.list.count==5 && data.array.count==5);
    CHECK(data.panel[0xe8]==1 && data.race.direction==1 && data.race.direction2==2);
    CHECK(!data.race.potentialIcon && !data.race.potentialIcon2);
    CHECK(data.race.difference==10214 && data.race.difference2==10049);
    CHECK(data.race.primary==632 && data.race.secondary==485);
    CHECK(data.bars[0].base==5 && data.bars[0].value==8 && data.bars[0].delta==3);
    CHECK(data.bars[1].direction==-1 && data.bars[2].direction==1 && data.bars[0].direction==0);
    CHECK(Binding::get(w.heap,e.types,p).race==reinterpret_cast<Addr>(&data.race));
    CHECK(w.heap.get<Addr>(reinterpret_cast<Addr>(&data.array)+32)==e.types.wrapper);
    text.release(e); CHECK(!pins);
    d.details=true;
    data.fill(e,text,out,d);
    CHECK(data.panel[12]==1 && !data.panel[0xe8] && data.list.count==3);
    CHECK(data.rows[0].text==101 && data.rows[1].text==102 && data.rows[2].text==103);
    CHECK(data.wrappers[0].key==detailTemplate && data.rows[2].key==seatsLabel);
    CHECK(!Binding::get(w.heap,e.types,p).race);
    out.reference=789;
    data.fill(e,text,out,d);
    CHECK(data.panel[0xe8] && data.race.label==789 && data.race.primary==10418 && data.race.secondary==10534);
    CHECK(!data.race.direction && !data.race.direction2);
    text.release(e);
    out.reference=0;
    d.details=false;
    const auto ref=d.base; d.base={};
    data.fill(e,text,out,d);
    CHECK(!data.race.direction && !data.race.direction2 && data.bars[0].direction==-1);
    Live live{};
    const auto keep=data;
    CHECK(live.apply(e,w.heap,p,ref,d.values));
    CHECK(data.bars[0].direction==0 && data.bars[2].direction==1 && data.race.direction2==2);
    auto n=notifies;
    CHECK(n>0 && live.apply(e,w.heap,p,ref,d.values) && notifies==n);
    live.reset(e,w.heap);
    CHECK(!std::memcmp(&data,&keep,sizeof(Data)));
    CHECK(live.apply(e,w.heap,p,ref,d.values));
    data.bars[0].base=9.f;
    live.reset(e,w.heap);
    CHECK(data.bars[0].base==9 && pins==static_cast<int>(text.used));
    data.array.stride=4;
    CHECK(!live.apply(e,w.heap,p,ref,d.values));
    text.release(e);
    data=keep; data.panel[8]=0;
    CHECK(!live.apply(e,w.heap,p,ref,d.values));
    Hook api{};api.exists=exists;
    Picker picker{};
    picker.bind=bind; picker.unbind=unbind; picker.all=notify; picker.added=add;
    const Focus focus{Page::phone,vehicle(emerus,road)};
    auto& score=picker.data.race;
    watched[0]=Addr(&score.direction); watched[1]=Addr(&score.difference);
    watched[2]=Addr(&score.direction2); watched[3]=Addr(&score.difference2);
    d.base=ref;
    picker.show(e,api,focus,d,98);
    CHECK(seen==15 && !score.difference && !score.difference2);
    CHECK((score.primary>>32)==10214 && (score.secondary>>32)==10049);
    CHECK(picker.changes[0]==-49 && picker.changes[1]==214);
    CHECK(!score.potentialIcon && !score.potentialIcon2);
    seen=0; d.base={};
    for (U64 i=0;i<50;++i) {
        d.details=i%2==1;
        picker.show(e,api,focus,d,100+i*100);
        CHECK(Visibility::wanted && picker.visible);
        CHECK(picker.data.list.count==(d.details?2u:5u));
    }
    CHECK(seen==15 && !score.difference && !score.direction2 && !picker.changes[0] && !picker.changes[1]);
    CHECK(binds==51 && unbindings==50 && entries==180);
    picker.hide(e,5300); CHECK(!picker.visible && !Visibility::wanted && !pins && binds==52);
    picker.hide(e,5350); CHECK(unbindings==51);
    picker.hide(e,5400); CHECK(unbindings==52 && !picker.provider);
    CHECK(!pins);
    // Reproduce the two in-game panels, including the missing bus deltas.
    d.details=false;
    d.base=ref;
    d.base.item=vehicle(0x074c429dde950bc5,0x88a9ac95).resolve();
    d.base.values=fallbackScores(d.base.item->key);
    d.values={{77,80,76,36,30},767,239};
    out.road=10767; out.off=10239;
    data.fill(e,text,out,d);
    CHECK(data.race.direction==2 && data.race.primary==10767 && data.race.difference==10029 && !data.race.potentialIcon);
    CHECK(data.race.direction2==1 && data.race.secondary==10239 && data.race.difference2==10118 && !data.race.potentialIcon2);
    CHECK(data.bars[0].delta==.6f && data.bars[3].delta==1.3f && data.bars[4].delta==-1.f);
    text.release(e);
    const auto bike=d.base;
    d.base={}; d.values=fallbackScores(0x684a6b97b6b0ac27);
    out.road=10190; out.off=10118;
    data.fill(e,text,out,d);
    const auto bus=data;
    CHECK(live.apply(e,w.heap,p,bike,d.values));
    CHECK(data.race.direction==2 && data.race.primary==10190 && data.race.difference==10606 && !data.race.potentialIcon);
    CHECK(data.race.direction2==2 && data.race.secondary==10118 && data.race.difference2==10003 && !data.race.potentialIcon2);
    CHECK(data.bars[0].delta==-5.f && data.bars[3].delta==.1f && data.bars[1].delta==-6.7f);
    CHECK(live.apply(e,w.heap,p,ref,d.values));
    CHECK(data.race.direction2==2 && data.race.secondary==10118 && data.race.difference2==10416);
    live.reset(e,w.heap);
    CHECK(!std::memcmp(&data,&bus,sizeof(Data)));
    text.release(e);
    CHECK(!pins);
    // Full Kits reference: off-road -71 to 169, street +56 to 761.
    d.values.road=761;d.values.dirt=169;
    d.base=ref;d.base.values.road=705;d.base.values.dirt=240;
    out.road=10761;out.off=10169;
    data.fill(e,text,out,d);
    CHECK(data.race.primary==10761 && data.race.difference==10056 && data.race.direction==1 && !data.race.potentialIcon);
    CHECK(data.race.secondary==10169 && data.race.difference2==10071 && data.race.direction2==2 && !data.race.potentialIcon2);
    d.base.values.road=d.values.road;
    data.fill(e,text,out,d);
    CHECK(!data.race.potentialIcon && !data.race.difference && !data.race.direction && data.race.primary==10761);
    CHECK(!data.race.potentialIcon2 && data.race.difference2==10071);
    text.release(e);CHECK(!pins);
    // Actual 1967 Dominator Buggy against the unregistered Buffalo.
    d.values={{50,61,35,67,30},493,672};
    d.base=ref;d.base.id=0;d.base.values={{55,64,47,44,30},557,358};
    out.road=10493;out.off=10672;
    data.fill(e,text,out,d);
    auto changes=data.compact(e,text,d);
    CHECK(changes[0]==314 && changes[1]==-64);
    CHECK(data.race.secondary==((10314ULL<<32)|10672) && data.race.direction2==1);
    CHECK(data.race.primary==((10064ULL<<32)|10493) && data.race.direction==2);
    CHECK(!data.race.difference && !data.race.difference2);
    text.release(e);
    d.base.values.road=493;
    data.fill(e,text,out,d); changes=data.compact(e,text,d);
    CHECK(changes[0]==314 && changes[1]==0 && data.race.primary==10493 && !data.race.direction);
    text.release(e);
    d.base={};
    data.fill(e,text,out,d);changes=data.compact(e,text,d);
    CHECK(!changes[0] && !changes[1] && !data.race.direction && !data.race.direction2);
    CHECK(data.race.primary==10493 && data.race.secondary==10672);
    text.release(e);CHECK(!pins);
    printf("Native UI checks passed: %d. Restores, picker pages, labels, score signs and release.\n",checks);
}
