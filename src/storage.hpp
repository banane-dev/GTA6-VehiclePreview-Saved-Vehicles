#pragma once
#include "garage_key.hpp"
#include <map>

namespace vp::storage {
// VI_GET_ALL_STORED_VEHICLES uses the same table as Data::saved. Bit 32
// of the first word separates temporary setups from persistent saves on
// 1794606036. Reading the table avoids passing an engine array to the VM.
inline bool eligible(U32 key) {return key && key!=UINT32_MAX;}
inline bool sameBuild(const Vehicle& a,const Vehicle& b) {
    return eligible(a.saveKey) && a.saveKey==b.saveKey && a.model==b.model;
}

// When the workshop positively identifies a parked car its menu record
// takes precedence over any script association. Keep values, never VM
// addresses. They cannot create a job unless the saved setup still exists.
struct Slots {
    std::array<Vehicle,128> known{};
    size_t cursor{};
    void remember(const Vehicle& car) {
        if (!car.valid() || !eligible(car.saveKey) || car.id==emptyRow || !car.resolve()) return;
        for (auto& row:known) if (row.id==car.id || row.saveKey==car.saveKey) {
            row=car;return;
        }
        known[cursor++%known.size()]=car;
    }
    const Vehicle* find(const Vehicle& car) const {
        for (const auto& row:known) if (sameBuild(row,car)) return &row;
        return nullptr;
    }
};

// The script also keeps a separate list of scenario setups. A populated
// reference there contains both the saved key and the full 64-bit model.
// Only exclude a matching pair in a typed list, never a model on its own.
inline void excludeScriptCars(Heap h,Addr arrayType,std::map<U32,Vehicle>& candidates) {
    if (!h.good() || candidates.empty()) return;
    Reader scan{};
    scan.heap=h;
    const auto tag=static_cast<U32>(arrayType);
    scan.scan(scan.cursor,h.bytes,tag,tag,[&](Addr a,U32){
        if (!h.object(a,40) || (h.get<Addr>(a)&0xffffffffffffffULL)!=arrayType ||
            h.get<U32>(a+16)!=24 || h.get<U32>(a+24)!=0xc1 || !h.get<Addr>(a+32)) return false;
        const auto n=h.get<U32>(a+8);
        if (!n || n>1024 || h.get<U32>(a+12)!=n || !h.has(a+40,24ull*n)) return false;
        for (auto i=0u;i<n;++i) {
            const auto row=a+40+24ull*i;
            if (!eligible(h.get<U32>(row))) continue;
            const auto item=candidates.find(h.get<U32>(row+4));
            if (item!=candidates.end() && h.get<U64>(row+8)==item->second.model) candidates.erase(item);
        }
        return candidates.empty();
    });
}

template<class Read>
size_t append(const showroom::Data<Read>& data,Heap heap,std::vector<Vehicle>& rows,const Slots* slots=nullptr) {
    const auto table=data.q(data.base+0xa4b9c30);
    const auto count=data.u(data.base+0xa4b9c2c);
    if (!table || !count || count>1024) return 0;
    // The setup table uses the model's 32-bit name. Resolve it through the
    // loaded game model index. Reject ambiguous names and unknown models.
    std::map<U32,U64> modelsByName;
    for (const auto& model:models) {
        if (model.special()) continue;
        const auto info=data.info(model.key);
        if (!info) continue;
        const U32 name=data.u(info+104);
        if (!eligible(name)) continue;
        const auto [it,inserted]=modelsByName.emplace(name,model.key);
        if (!inserted && it->second!=model.key) it->second=0;
    }
    std::map<U32,Vehicle> candidates;
    for (U32 i=0;i<count;++i) {
        const auto p=data.q(table+8ull*i);
        if (!p || (data.u(p+4)&1)) continue;
        const auto key=data.u(p+16);
        const auto n=data.u(p+36);
        if (!eligible(key) || !n || n>1024 || !data.q(p+40)) continue;
        const auto model=modelsByName.find(data.u(p+28));
        if (model==modelsByName.end() || !model->second) continue;
        if (std::any_of(rows.begin(),rows.end(),[&](const Vehicle& car){return car.saveKey==key;})) continue;
        Vehicle car{};
        // A stored-only item has no Scooter Bros ID. Use the actual save
        // key as its local photo ID. Only the save key is sent to GTA.
        car.id=car.saveKey=key;
        car.model=model->second;
        car.variant=data.u(p+24);
        auto [it,unique]=candidates.emplace(key,car);
        if (!unique) it->second={};
    }
    const auto before=rows.size();
    if (slots) for (auto i=candidates.begin();i!=candidates.end();) {
        if (const auto* known=slots->find(i->second)) {
            i->second.variant=known->variant;
            rows.push_back(i->second);
            i=candidates.erase(i);
        } else ++i;
    }
    excludeScriptCars(heap,data.base+0xabc4750,candidates);
    if (data.q(data.base+0xa4b9c30)!=table || data.u(data.base+0xa4b9c2c)!=count) {
        rows.resize(before);return 0;
    }
    for (const auto& [key,car]:candidates)
        if (car.valid() && car.resolve()) rows.push_back(car);
    return rows.size()-before;
}
} // namespace vp::storage
