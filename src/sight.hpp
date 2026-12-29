#pragma once
#include "car_photo.hpp"
#include "garage_key.hpp"

namespace vp::photo {
// Native GET_PED_NEARBY_VEHICLES returns a managed array. Copy its references
// before issuing another native, bound the count and check every handle.
constexpr U64 nearby=0x05def27d30079634,visible=0x805bfb3500369134,onScreen=0x272487e09ec3ea2a;
struct LocalCars {
    std::array<Entity,64> cars{};
    size_t count{};
    void add(Entity car) {
        if (!car || count>=cars.size()) return;
        for (size_t j=0;j<count;++j) if (cars[j]==car) return;
        cars[count++]=car;
    }
    void append(Heap heap,Addr list) {
        if (!heap.good() || !heap.object(list,40)) return;
        const auto n=heap.get<U64>(list+16);
        if (!n || n>512 || !heap.has(list+40,n*sizeof(Entity))) return;
        for (size_t i=0;i<n && count<cars.size();++i)
            add(heap.get<Entity>(list+40+i*sizeof(Entity)));
    }
    template<class Api>
    void collect(const Api& api,Heap heap,Entity ped) {
        if (api.exists(carNative::previous)) add(api.template read<Entity>(carNative::previous));
        if (api.exists(nearby)) {
            alignas(16) Addr out[8]{};
            api.read(nearby,ped.a,ped.b,Addr(out));
            append(heap,out[0]);
        }
    }
};
inline bool seen(Box b) {
    return b.x0>.01f && b.y0>.035f && b.x1<.99f && b.y1<.97f &&
        b.x1-b.x0>=.065f && b.y1-b.y0>=.082f;
}
inline float rating(Box b) {
    const float x=(b.x0+b.x1)*.5f,y=(b.y0+b.y1)*.5f;
    return (b.x1-b.x0)+(b.y1-b.y0)-1.4f*std::abs(x-.5f)-.8f*std::abs(y-.5f);
}
template<class Api> bool clearView(const Api& api,Entity ped,Entity car,Box box) {
    if (!seen(box)) return false;
    const auto at=api.template read<Vec>(position,ped.a,ped.b,0);
    const auto target=api.template read<Vec>(position,car.a,car.b,0);
    const auto eye=api.template read<Vec>(cameraAt);
    auto range=[&](Vec p){return std::hypot(p.x-eye.x,p.y-eye.y,p.z-eye.z);};
    if (!at.sane() || !target.sane() || !eye.sane() || range(target)>25.f) return false;
    if (range(at)>range(target)+.5f || range(at)<1.1f) return true;
    // Do not save an over-the-shoulder shot with the player across the car.
    for (float dz : {0.f,.55f,.9f}) {
        const auto cells=std::bit_cast<std::array<U64,2>>(Vec{at.x,at.y,at.z+dz});
        alignas(16) float sx[4]{},sy[4]{};
        if (!api.read(screen,cells[0],cells[1],Addr(sx),Addr(sy))) continue;
        if (*sx>=box.x0-.024f && *sx<=box.x1+.024f &&
            *sy>=box.y0-.05f && *sy<=box.y1+.05f) return false;
    }
    return true;
}
template<class Api> bool goodAngle(const Api& api,Entity car) {
    auto front=api.template read<Vec>(forward,car.a,car.b);
    auto pos=api.template read<Vec>(position,car.a,car.b,0);
    auto eye=api.template read<Vec>(cameraAt);
    const auto dx=eye.x-pos.x,dy=eye.y-pos.y;
    const float distance=std::hypot(dx,dy);
    if (distance<2.f || distance>19.f) return false;
    const float dot=(dx*front.x+dy*front.y)/distance;
    return dot>-.68f && dot<.90f && std::abs(eye.z-pos.z)<distance*.56f;
}
template<class Api>
Entity parkedInView(const Api& api,Heap heap,Entity ped,bool manual) {
    if (!ped || !api.read(gameplay) || !api.read(fadedIn) ||
        (api.exists(cutscene) && api.read(cutscene))) return {};
    LocalCars nearbyCars{};
    nearbyCars.collect(api,heap,ped);
    Entity best{};
    float score=-10.f;
    for (size_t i=0;i<nearbyCars.count;++i) {
        const Entity car=nearbyCars.cars[i];
        if (!validCar(api,car) || (api.exists(onScreen) && !api.read(onScreen,car.a,car.b)) ||
            (api.exists(visible) && !api.read(visible,car.a,car.b))) continue;
        const auto id=carId(api,car);
        if (!id || id==UINT32_MAX) continue;
        const auto model=api.template read<U64>(carNative::model,car.a,car.b);
        const auto b=bounds(api,car,model);
        if (!seen(b) || (!manual && !clearView(api,ped,car,b))) continue;
        const auto value=rating(b);
        if (value>score) {best=car;score=value;}
    }
    return best;
}
} // namespace vp::photo
