#pragma once
#include "catalog.hpp"
#include <cmath>

namespace vp::dealer {
// 1.0.2.1, the nm11_csr_1_bespoke room in Status Auto Imports. The map
// label "Car Showroom" at z=-78 has no entry in this build's room list.
// The pool layout follows the ViceHook interior browser. Resolve the live
// generation on each visit. Never call a room native with a guessed ID.
constexpr U64 name=0x8f9962089a9965f6;
constexpr float x=-559.782f,y=1466.364f,z=2.048f;
struct Directory {
    Addr entries{};
    U32 stride{},count{};
    Addr words{};
    U32 mask{};
    template<class Read> U32 lookup(const Read& read) const {
        if (!entries || !words || !mask || stride<0x118 || stride>4096 || !count || count>65536) return 0;
        for (U32 i=0;i<count;++i) {
            U32 word{};
            if (!read(words+4ull*i,&word,sizeof(word)) || (~word&mask)) continue;
            const auto entry=entries+U64(stride)*i;
            U64 hash{};
            if (!read(entry+0x110,&hash,sizeof(hash)) || hash!=name) continue;
            float p[3]{};
            if (!read(entry+0x20,p,sizeof(p)) || !(std::abs(p[0]-x)<.5f &&
                std::abs(p[1]-y)<.5f && std::abs(p[2]-z)<.5f)) continue;
            U32 generation{};
            if (read(words+4ull*i,&generation,4) && word==generation)
                return (i<<8)|((word>>24)&127);
        }
        return 0;
    }
};
template<class Read> U32 find(Addr image,const Read& read) {
    // Verified against the installed game's interior lookup. Read only.
    Addr pool{};
    Directory d{};
    if (!image || !read(image+0x9e576c8,&pool,8) || !pool ||
        !read(pool,&d.entries,8) || !read(pool+8,&d.stride,4) || !read(pool+12,&d.count,4) ||
        !read(pool+0x28,&d.words,8) || !read(pool+0x30,&d.mask,4)) return 0;
    return d.lookup(read);
}
} // namespace vp::dealer
