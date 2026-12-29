#pragma once
#include "focus.hpp"
#include <cstdio>
#include <cstdlib>
#include <vector>

using namespace vp;

inline int checks{};
#define CHECK(expression) do { ++checks; if (!(expression)) { \
    fprintf(stderr,"%s(%d) failed: %s\n",__FILE__,__LINE__,#expression); std::exit(1); } } while (0)

constexpr U64 emerus=0x9132b1fa6b156c7cULL, sanchez=0x10d323d555ac74dbULL;
constexpr U32 purple=0x6ee4bce0, road=0x2da4f125, rider=0x8c4de01e;
constexpr U32 jason=0x072b3ff4, lucia=0xd058819f;
inline Vehicle vehicle(U64 model, U32 id, U32 owner=jason) {
    Vehicle v{};
    v.id=id; v.model=model; v.owner=owner; v.saveKey=456;
    return v;
}

struct World {
    std::vector<uint8_t> bytes;
    Heap heap;
    Addr app, phone, page, list, shop, view, pres, dispatch, handler, controller, display, callback;
    explicit World(Addr size=4*1024*1024) : bytes(size),heap{reinterpret_cast<Addr>(bytes.data()),size} {
        const Addr p=heap.start;
        app=p+0x1ffff8; phone=p+0x800; page=p+0x900; list=p+0xa00;
        shop=p+0x5000; view=p+0x6000; pres=p+0x7000; dispatch=p+0x8000;
        handler=p+0x9000; controller=p+0xa000; display=p+0xb000;
        callback=p+size-0x100;
    }
    template<class T> void put(Addr p,T t) {
        if (!heap.has(p,sizeof(T))) std::abort();
        std::memcpy(reinterpret_cast<void*>(p),&t,sizeof(T));
    }
    void handset(Vehicle v,U32 at=2) {
        put(app+8,0x101u); put(app+12,appId);
        put(phone+8,1u); put(phone+12,phoneId);
        put(page+8,1u); put(page+12,appId); put(page+16,listPage);
        put(app+0xc0,list); put(list+16,12u);
        put(app+0xd0,v); put(app+0x114,2u); put(app+0x118,at);
        put(app+0x180,phone);put(app+0x188,page);
    }
    void garage(Vehicle v,U32 at=6) {
        put(shop+0x150,storageId); put(shop+0x118,0u);
        put(shop+8,view); put(shop+0x10,controller); put(shop+0x128,dispatch); put(shop+0x158,pres);
        put(pres+0x40,controller); put(dispatch+0x18,handler);
        put(handler+8,pres); put(handler+0x20,heap.start+0xd000); put(shop+0x38,heap.start+0xd000);
        put(handler+0x10,heap.start+0xe000); put(shop+0x40,heap.start+0xe000);
        put(view+0xf8,display);put(view+0xf0,15u);
        put(pres+0x60,v.id); put(pres+0x64,0u); put(pres+0x84,at); put(pres+0x94,6u);
        put(display+8,0x8e000021u);put(display+0x38,1u);put(display+0x3c,11750u);
        put(callback+8,handler); put(callback+0x10,v.flags[0] || v.flags[1] ? activeRecord : stockRecord);
        put(callback+0x18,v);
    }
};
