#pragma once
#include "showroom.hpp"
#include "vice.hpp"

namespace vp::showroom {
inline bool local(Addr p,void* dest,size_t n) {
    if (p<65536 || p>=0x800000000000ull || n>16000000) return false;
    __try {std::memcpy(dest,reinterpret_cast<const void*>(p),n); return true;}
    __except(EXCEPTION_EXECUTE_HANDLER) {return false;}
}
struct Identity {
    Addr found{};
    Heap previous{};
    // Active owned-vehicle records contain id + model and the corresponding
    // save table key. Never infer identity from a model or menu position.
    U32 resolve(Addr image,Heap h,Vehicle& car) {
        if (!image || !h.good() || !car.valid()) return 0;
        Data data{image,&local};
        std::vector<U32> ids;
        U32 code{};
        auto verify=[&](Addr a,U32) {
            if (a<0x88 || !h.has(a-0x88,0x9c) || h.get<U32>(a)!=car.id ||
                h.get<U64>(a+12)!=car.model) return false;
            auto key=h.get<U32>(a-0x88);
            auto copy=car;
            copy.saveKey=key;
            auto p=data.saved(copy);
            if (!p || data.u(p+24)!=h.get<U32>(a-0x84) || !data.codes(copy,ids,code)) return false;
            found=a;
            car.saveKey=key;
            return true;
        };
        if (previous!=h) {previous=h;found=0;}
        if (found && verify(found,0)) return code;
        found=0;
        Reader search{};
        search.heap=h;
        if (search.scan(search.cursor,h.bytes,car.id,car.id,verify)) return code;
        if (car.saveKey && data.codes(car,ids,code)) return code;
        return 0;
    }
};
} // namespace vp::showroom
