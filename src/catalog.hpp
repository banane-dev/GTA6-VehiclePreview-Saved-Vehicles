#pragma once
#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <iterator>

namespace vp {
using Addr = uintptr_t;
using U32 = uint32_t;
using U64 = uint64_t;
static_assert(sizeof(Addr) == 8);

struct Model {
    U64 key, picture;
    std::array<U32, 3> variant; // preset, inventory item or title key
    const char* name;
    const char* group;
    std::array<uint8_t, 5> meters; // tenths, 0..100. No measurements: all fields zero.
    constexpr bool rated() const { return meters != std::array<uint8_t,5>{}; }
    constexpr bool special() const { return variant[0] != 0; }
    constexpr bool matches(U32 id) const {
        return id && (id == variant[0] || id == variant[1] || id == variant[2]);
    }
};
inline constexpr Model models[] = {
#include "catalog.inc"
};

// Same 64-byte value in the Scooter Bros selection and the stored vehicle
// callback. No entity is required. Neither the name chosen by the player nor
// the position in the list identifies the model.
struct Vehicle {
    U32 id{}, owner{};
    uint8_t flags[12]{};
    uint8_t impounded{}, pad[3]{};
    U64 model{};
    U32 data20{}, nameA{}, nameB{}, data2c{}, variant{}, saveKey{}, data38{}, data3c{};
    bool valid() const {
        return id && id != UINT32_MAX && model && model != UINT64_MAX && impounded <= 1;
    }
    const Model* resolve() const {
        const auto end = std::end(models);
        const auto base = std::lower_bound(std::begin(models), end, model,
            [](const Model& m, U64 key) { return m.key < key; });
        if (base == end || base->key != model || base->special()) return nullptr;
        const Model* picked = nullptr;
        for (auto it = base + 1; it != end && it->key == model; ++it) {
            if (!it->matches(id) && !it->matches(variant)) continue;
            if (picked) return base; // contradictory variant keys
            picked = it;
        }
        return picked ? picked : base;
    }
    bool operator==(const Vehicle&) const = default;
};
static_assert(sizeof(Vehicle) == 64 && offsetof(Vehicle,model)==0x18 &&
              offsetof(Vehicle,variant)==0x30 && offsetof(Vehicle,impounded)==0x14);

enum class Page { hidden, phone, service, rename, stored, scanner };
struct Focus {
    Page page{};
    Vehicle car{};
    U32 index{}, count{};
    explicit operator bool() const {
        return page==Page::scanner ? car.model && car.model!=UINT64_MAX : page!=Page::hidden && car.valid();
    }
    bool operator==(const Focus&) const = default;
};
} // namespace vp
