#pragma once
#include "catalog.hpp"
#include <cstring>
#include <emmintrin.h>

namespace vp {
struct Heap {
    Addr start{}, bytes{};
    bool good() const {
        return start >= 0x10000 && !(start & 7) && !(bytes & 7) &&
               bytes >= 4096 && bytes <= 64 * 1024 * 1024 && start < 0x800000000000ULL - bytes;
    }
    bool has(Addr p, size_t n) const {
        return p >= start && n <= bytes && p - start <= bytes - n;
    }
    bool object(Addr p, size_t n) const { return !(p & 7) && has(p, n); }
    template<class T> T get(Addr p) const {
        T result{};
        if (has(p, sizeof(T))) std::memcpy(&result, reinterpret_cast<const void*>(p), sizeof(T));
        return result;
    }
    bool operator==(const Heap&) const = default;
};

constexpr U32 phoneId = 0xc44a10d7, appId = 0xbb08193c;
constexpr U32 listPage = 0xb05c3242, servicePage = 0x3d4d7e7b;
constexpr U32 nameMenu = 0xe73ebaec, namePart = 0x9004aaed;
constexpr U32 storageId = 0x79ee712b, emptyRow = 0x187b491c;
constexpr U32 stockRecord = 0x2819df1c, activeRecord = 0x6ac7a21d;

struct Options {
    bool phone = true, service = true, rename = true, workshop = true;
    bool price = true, trace = false;
    bool compare = true, pages = true;
    int scale = 100;
    float phoneX = .045f, shopX = .955f, centerY = .49f;
};

// GameModes 270D06 composes the focus record from three lists. Their order
// can change. On the service and name screens the cursor points at an action.
inline bool readPhone(Heap h, Addr p, const Options& o, Focus& out) {
    auto active = [&](Addr q, U32 id) {
        return h.object(q,16) && h.get<uint8_t>(q+8) == 1 && h.get<U32>(q+12) == id;
    };
    if (!h.object(p,0x190) || !active(p,appId)) return false;
    const auto phone = h.get<Addr>(p+0x180), screen = h.get<Addr>(p+0x188);
    if (!active(phone,phoneId) || !active(screen,appId) || !h.object(screen,0x14) || screen==p) return false;
    const auto page = h.get<U32>(screen+0x10);
    const auto car = h.get<Vehicle>(p+0xd0);
    if (!car.valid()) return true;
    if (page == listPage && o.phone) {
        const Addr list = h.get<Addr>(p+0xc0);
        if (!h.object(list,0x14) || h.get<U32>(p+0x114)>2) return true;
        const U32 row = h.get<U32>(p+0x118), count = h.get<U32>(list+0x10);
        if (row < count && count <= 1024) out = {Page::phone,car,row,count};
    } else if (page == servicePage && o.service) {
        out = {Page::service,car};
    } else if ((page == nameMenu || page == namePart) && o.rename) {
        out = {Page::rename,car};
    }
    return true;
}

struct Shop {
    Addr menu{}, view{}, display{}, presenter{}, handler{}, title{};
    U32 id{}, row{}, count{}, price{};
    bool operator==(const Shop&) const = default;
};

// Shared 84329B, 600C66 and 973066. Match both directions of the object
// graph. A text constant, a previous selection or the player's current
// vehicle alone cannot identify a highlighted stored vehicle.
inline bool readShop(Heap h, Addr p, Shop& out) {
    if (!h.object(p,0x160) || h.get<U32>(p+0x150) != storageId ||
        (h.get<U32>(p+0x118) & (1024u | 4u))) return false;
    const auto view = h.get<Addr>(p+8), controller = h.get<Addr>(p+0x10);
    const auto dispatch = h.get<Addr>(p+0x128), pres = h.get<Addr>(p+0x158);
    if (!h.object(view,0x100) || !h.object(dispatch,0x28) || !h.object(pres,0xb8) ||
        !h.object(controller,8) || h.get<Addr>(pres+0x40)!=controller) return false;
    const auto handler = h.get<Addr>(dispatch+0x18), vehicles = h.get<Addr>(p+0x38);
    if (!h.object(handler,0x34) || !h.object(vehicles,8) ||
        h.get<Addr>(handler+8)!=pres || h.get<Addr>(handler+0x20)!=vehicles ||
        h.get<Addr>(handler+0x10)!=h.get<Addr>(p+0x40)) return false;
    const auto display = h.get<Addr>(view+0xf8);
    const auto count = h.get<U32>(view+0xf0);
    if (!h.object(display,0x50) || !count || count > 1024) return false;
    out = {p,view,display,pres,handler,h.get<Addr>(display+0x10)};
    // Shared 846456 -> 765F73 looks up a vehicle by the first 32 bits
    // of the shop item. The rest of the item belongs to the menu.
    const auto key = h.get<U32>(pres+0x60), row = h.get<U32>(pres+0x84);
    // Shared 9AC870 sets the actual detail title to Empty without going
    // through 7FD7B. The presenter's previous key can still be nonzero.
    if (!key || key==UINT32_MAX || key==emptyRow || key==0x86a25ff0 || key==0xdec44c14 ||
        row>=count || h.get<U32>(pres+0x94)!=6 ||
        h.get<U32>(display+8)==emptyRow) return true;
    out.id = key;
    out.row = row;
    out.count = count;
    const U32 price = h.get<U32>(display+0x3c);
    if (h.get<uint8_t>(display+0x38)==1 && price <= 99999999) out.price = price;
    return true;
}

// The focus callback captures the same 64 bytes as the phone. The wrapper
// has to belong to THIS menu's stored-vehicle handler and THIS row key.
inline bool readRecord(Heap h, const Shop& shop, Addr p, Vehicle& car) {
    if (!shop.id || !h.object(p,0x58) || h.get<Addr>(p+8)!=shop.handler) return false;
    const U32 kind = h.get<U32>(p+0x10);
    const auto value = h.get<Vehicle>(p+0x18);
    if (value.id!=shop.id || !value.valid() ||
        kind != ((value.flags[0] || value.flags[1]) ? activeRecord : stockRecord)) return false;
    car = value;
    return true;
}

struct Reader {
    Heap heap{};
    Addr phone{}, shop{}, callback{}, cursor{}, recordCursor{};
    U64 nextSearch{};
    bool wasPhoneUp{};
    Shop last{};
    Vehicle selected{};
    U32 price{};

    // Search aligned tag fields only, in bounded pieces. Once a screen is
    // bound, the normal frame reads a fixed number of fields and no heap scan.
    template<class Hit>
    bool scan(Addr& pos, size_t budget, U32 tag0, U32 tag1, Hit hit) const {
        const auto limit = (std::min)(heap.bytes,pos+budget);
        const auto a = _mm_set1_epi32(static_cast<int>(tag0));
        const auto b = _mm_set1_epi32(static_cast<int>(tag1));
        while (limit-pos>=16) {
            const Addr address = heap.start+pos;
            const auto v = _mm_loadu_si128(reinterpret_cast<const __m128i*>(address));
            const auto mask = _mm_or_si128(_mm_cmpeq_epi32(v,a),_mm_cmpeq_epi32(v,b));
            pos+=16;
            if (!_mm_movemask_epi8(mask)) continue;
            for (Addr q=address;q<address+16;q+=4) {
                const U32 k=heap.get<U32>(q);
                if ((k==tag0 || k==tag1) && hit(q,k)) return true;
            }
        }
        while (pos<limit) {
            const auto q=heap.start+pos;
            const U32 k=heap.get<U32>(q);
            pos+=4;
            if ((k==tag0 || k==tag1) && hit(q,k)) return true;
        }
        if (pos>=heap.bytes) pos=0;
        return false;
    }

    Focus poll(Heap h, const Options& options, U64 now, bool phoneUp) {
        if (heap!=h) { *this={}; heap=h; }
        price=0;
        if (!h.good()) return {};
        // Wake immediately on opening the phone. While another app is open,
        // leave a gap between full searches just as we do in free roam.
        if (phoneUp && !wasPhoneUp) nextSearch=0;
        wasPhoneUp=phoneUp;
        Focus result{};
        if (phone && readPhone(h,phone,options,result)) return result;
        if (phone) { phone=cursor=nextSearch=0; }
        Shop current{};
        if (shop && !readShop(h,shop,current)) {
            shop=callback=cursor=recordCursor=nextSearch=0;
            last={}; selected={};
        }
        if (!shop) {
            if (now<nextSearch) return {};
            scan(cursor,(phoneUp ? 6u : 2u)<<20,appId,storageId,[&](Addr q,U32 key) {
                if (key==appId && readPhone(h,q-12,options,result)) { phone=q-12; return true; }
                if (key==storageId && options.workshop && readShop(h,q-0x150,current)) {
                    shop=q-0x150;
                    return true;
                }
                return false;
            });
            if (phone || shop) cursor=0;
            else if (!cursor) nextSearch=now+(phoneUp ? 100 : 180);
            if (!shop) return result;
        }
        if (!current.id) { callback=recordCursor=0; last={}; selected={}; return {}; }
        if (last!=current) {
            // Callbacks are usually allocated in sequence. Recheck the
            // previous region first, then wrap to the start of the arena.
            recordCursor=callback ? ((callback-h.start)&~Addr(0xffff)) : 0;
            callback=0; selected={};
        }
        last=current;
        Vehicle car{};
        if (callback && readRecord(h,current,callback,car)) {
            selected=car;
        } else if (current.title && selected.id==current.id && h.object(current.title,8)) {
            // A GC can drop the temporary callback before the next focus
            // event. The complete live binding, including its title object,
            // is still identical. Never reuse a snapshot across a new row.
            car=selected;
        } else {
            callback=0;
            scan(recordCursor,8u<<20,stockRecord,activeRecord,[&](Addr q,U32) {
                if (!readRecord(h,current,q-0x10,car)) return false;
                callback=q-0x10;
                return true;
            });
            selected=car;
        }
        if (!car.valid()) return {};
        Shop verify{};
        if (!readShop(h,shop,verify) || verify!=current) return {};
        price=car.impounded ? 0 : current.price;
        return {Page::stored,car,current.row,current.count};
    }
};
} // namespace vp
