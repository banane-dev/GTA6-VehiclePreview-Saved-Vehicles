#pragma once

#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <cstddef>
#include <cstdint>
#include <cstring>

namespace fit {
using Addr = uintptr_t;
using U32 = uint32_t;
using U64 = uint64_t;
using Byte = unsigned char;
static_assert(sizeof(Addr) == 8);

constexpr U32 buildStamp = 1794606036;
constexpr U32 imageSize = 0x0b06d000;
constexpr U32 character[] = {0x072b3ff4, 0xd058819f};
constexpr U32 scope[] = {0x25350e5c, 0xb3634b85};
constexpr int lastStrength(int who) { return who == 1 ? 4 : 3; }

// Only the mapped 1.0.2.1 story VM is accessed. No file edits, executable
// pages, memory protection changes, remote process handles or worker threads.
inline bool plausible(Addr a, size_t n) {
    return a >= 0x10000 && a < 0x800000000000ULL && n <= 0x800000000000ULL - a;
}
inline bool dataPages(Addr start, size_t bytes) {
    if (!plausible(start, bytes) || !bytes) return false;
    for (Addr cursor = start; cursor < start + bytes;) {
        MEMORY_BASIC_INFORMATION region{};
        if (!VirtualQuery(reinterpret_cast<void*>(cursor), &region, sizeof(region)) ||
            region.State != MEM_COMMIT || region.Protect != PAGE_READWRITE ||
            (region.Type != MEM_PRIVATE && region.Type != MEM_MAPPED)) return false;
        const Addr next = reinterpret_cast<Addr>(region.BaseAddress) + region.RegionSize;
        if (next <= cursor) return false;
        cursor = next;
    }
    return true;
}
inline bool readBytes(Addr from, void* dest, size_t n) {
    if (!plausible(from, n)) return false;
    __try {
        std::memcpy(dest, reinterpret_cast<const void*>(from), n);
        return true;
    } __except (EXCEPTION_EXECUTE_HANDLER) { return false; }
}
template<class T> T get(Addr from) {
    T value{};
    return readBytes(from, &value, sizeof(value)) ? value : T{};
}
inline bool exchange(Addr where, const void* before, const void* after, size_t n) {
    if (!dataPages(where, n)) return false;
    auto* dest = reinterpret_cast<void*>(where);
    __try {
        if (std::memcmp(dest, before, n)) return false;
        std::memcpy(dest, after, n);
        return std::memcmp(dest, after, n) == 0;
    } __except (EXCEPTION_EXECUTE_HANDLER) { return false; }
}
inline bool gameImage(Addr image) {
    if (!plausible(image, imageSize) || get<WORD>(image) != IMAGE_DOS_SIGNATURE) return false;
    const U32 offset = get<U32>(image + 0x3c);
    if (offset < 64 || offset > 4096) return false;
    const auto pe = get<IMAGE_NT_HEADERS64>(image + offset);
    return pe.Signature == IMAGE_NT_SIGNATURE && pe.FileHeader.Machine == IMAGE_FILE_MACHINE_AMD64 &&
           pe.FileHeader.TimeDateStamp == buildStamp && pe.OptionalHeader.Magic == IMAGE_NT_OPTIONAL_HDR64_MAGIC &&
           pe.OptionalHeader.SizeOfImage == imageSize;
}

struct Program {
    Addr object{}, code{}, data{};
    bool operator==(const Program&) const = default;
    Addr sharedCode() const {
        const Addr imports = get<Addr>(object+0x148);
        if (get<U32>(object+0x144) != 5 || !plausible(imports,120) ||
            get<U32>(imports+32) != 0x08d17348) return 0;
        const Addr mod = get<Addr>(imports+24);
        if (!plausible(mod,0x180) || get<U32>(mod+0x10) != 0x08d17348 ||
            get<U32>(mod+0x28) != 0x727c || get<U64>(mod+0x110) != 0x29fa07e5000001d2ULL ||
            get<U32>(mod+0xf8) != 0x9d2547 || get<Addr>(mod+0xe8) != mod+0x180) return 0;
        return mod+0x180;
    }
    bool valid() const {
        return plausible(object, 0x180) && get<U32>(object + 0x10) == 0x17ca1d94 &&
               get<U32>(object + 0x28) == 6234 && get<U64>(object + 0x110) == 0xa660eb6300000192ULL &&
               get<U32>(object + 0xf8) == 3071533 && get<U32>(object + 0xfc) == 0x99ea8 &&
               code == object + 0x180 && get<Addr>(object + 0xe8) == code &&
               plausible(data, 0x99ea8) && get<Addr>(object + 0xf0) == data &&
               (data >= code + 3071533 || data + 0x99ea8 <= object);
    }
};

// Read-only sanity check on both owners used to find the native UI program.
struct Record {
    U32 hash;
    int body, weight, weightStep;
    float calories;
    int strength, strengthPoints, strengthWorkouts;
    int cardio, cardioPoints, cardioWorkouts;
    int focus, focusPoints;
    bool ok(int who) const {
        return hash == character[who] && weight >= 0 && weight <= 3 &&
            body >= 0 && body <= (who ? 16 : 15) && strength >= 0 && strength <= lastStrength(who) &&
            cardio >= 0 && cardio <= 3 && focus >= 0 && focus <= 3 &&
            strengthPoints >= 0 && cardioPoints >= 0 && focusPoints >= 0 &&
            strengthWorkouts >= 0 && strengthWorkouts <= 3 && cardioWorkouts >= 0 && cardioWorkouts <= 3;
    }
};
static_assert(sizeof(Record) == 0x34 && offsetof(Record, strength) == 0x14 &&
              offsetof(Record, cardio) == 0x20 && offsetof(Record, focus) == 0x2c);

struct Arena {
    Addr start{}, size{}, tag{};
    bool operator==(const Arena&) const = default;
    static Arena current(Addr image) {
        const Addr start = get<Addr>(image + 0xabce178);
        const Addr size = get<Addr>(image + 0xabce1b0);
        if (!start || (start & 7) || size < 4096 || size > 64*1024*1024 ||
            !dataPages(start, size)) return {};
        return {start, size, image + 0xabc4750};
    }
    bool has(Addr a, size_t n) const {
        return !(a & 7) && n <= size && a >= start && a - start <= size - n;
    }
};
struct Map {
    Addr type;
    U32 count, capacity;
    Addr stride, flags, descriptor;
};
struct Slot { U64 bucket, key; Addr owner; };
static_assert(sizeof(Map) == 40 && sizeof(Slot) == 24);
struct Person {
    Addr owner{}, record{};
    Record values{};
};
struct Pair {
    Program program{};
    Person lead[2]{};
};

// Verify both the GC object type and its registration in this very program.
// In particular, copies of the serialized physique aren't owners.
inline Addr registered(Addr object, U32 index, U64 identity) {
    const Addr type = get<Addr>(object) & 0x00ffffffffffffffULL;
    if (!plausible(type, 0x88) || get<U32>(type + 0x1c) != index || get<U64>(type + 0x10) != identity) return 0;
    const Addr program = get<Addr>(type + 0x50);
    if (!plausible(program, 0x180) || get<Addr>(program + 0x30) != type - 0x88ULL * index) return 0;
    return program;
}
inline bool resolve(const Arena& vm, Addr map, Pair& out) {
    if (!vm.has(map, sizeof(Map))) return false;
    const auto header = get<Map>(map);
    if (header.type != vm.tag || header.stride != sizeof(Slot) || header.count < 2 ||
        header.count > header.capacity || header.capacity > 256 ||
        !vm.has(map, sizeof(Map) + sizeof(Slot) * header.capacity)) return false;
    Pair found{};
    Addr program = 0;
    for (U32 i = 0; i < header.capacity; ++i) {
        const Slot row = get<Slot>(map + sizeof(Map) + i*sizeof(Slot));
        if (row.key != character[0] && row.key != character[1]) continue;
        const int who = row.key == character[1] ? 1 : 0;
        auto& lead = found.lead[who];
        const Addr o = row.owner;
        if (lead.owner || !vm.has(o, 0x90) || get<U32>(o+12) != row.key ||
            get<U32>(o+16) != static_cast<U32>(who) || get<U32>(o+20) != scope[who]) return false;
        const Addr physique = get<Addr>(o+0x50);
        if (!vm.has(physique, 0x78)) return false;
        const Addr p = who ? registered(o, 2973, 0x7a68885ae5fd191aULL) :
                             registered(o, 4469, 0xb7b283ec17d6708bULL);
        const Addr pp = who ? registered(physique, 782, 0x212adff2c2ae31beULL) :
                              registered(physique, 3921, 0xa18d039024cd9591ULL);
        if (!p || p != pp || (program && program != p)) return false;
        program = p;
        lead.owner = o;
        lead.record = physique + 8;
        if (!readBytes(lead.record, &lead.values, sizeof(Record)) || !lead.values.ok(who)) return false;
    }
    if (!found.lead[0].owner || !found.lead[1].owner) return false;
    found.program = {program, get<Addr>(program + 0xe8), get<Addr>(program + 0xf0)};
    if (!found.program.valid()) return false;
    out = found;
    return true;
}

// Check the complete arena on the first script tick to exclude duplicate
// candidates. Subsequent searches are bounded until the records are available.
struct Locator {
    Arena arena{};
    Addr bound{}, candidate{}, offset{};
    U64 retry{};
    bool ambiguous{}, initial = true;
    bool poll(Addr image, U64 now, Pair& out) {
        const Arena current = Arena::current(image);
        if (current != arena) {
            *this = {};
            arena = current;
        }
        if (!arena.start) return false;
        if (bound && resolve(arena, bound, out)) return true;
        if (bound) initial = true;
        bound = 0;
        if (now < retry) return false;
        static Addr scratch[8192];
        const Addr budget = initial ? arena.size : 16*sizeof(scratch);
        const Addr stop = offset + budget;
        for (; offset < stop && offset < arena.size;) {
            const size_t remaining = arena.size - offset;
            const size_t n = remaining < sizeof(scratch) ? remaining : sizeof(scratch);
            const Addr block = arena.start + offset;
            if (!readBytes(block, scratch, n)) {
                candidate = bound = offset = 0;
                ambiguous = initial = false;
                retry = now + 1000;
                return false;
            }
            for (size_t j = 0; j < n / sizeof(Addr); ++j) {
                if (scratch[j] != arena.tag) continue;
                const Addr map = block + j*sizeof(Addr);
                Pair probe{};
                if (!resolve(arena, map, probe)) continue;
                if (candidate && candidate != map) ambiguous = true;
                candidate = map;
            }
            offset += n;
        }
        if (offset < arena.size) return false;
        if (!ambiguous && candidate && resolve(arena, candidate, out)) bound = candidate;
        candidate = offset = 0;
        ambiguous = false;
        if (!bound) retry = now + (initial ? 0 : 1500);
        initial = false;
        return bound != 0;
    }
};
} // namespace fit
