#include "exposure.hpp"
#include "dealership.hpp"
#include "surface.hpp"
#include <cassert>
#include <fstream>
using namespace vp;

static void focusTransitions() {
    surface::Session session;
    using E=surface::Session::Event;
    auto first=reinterpret_cast<HWND>(1);
    auto next=reinterpret_cast<HWND>(2);
    assert(session.poll(first,false,15)==E::steady);
    assert(session.poll(nullptr,false,30)==E::lost);
    assert(session.poll(nullptr,false,45)==E::steady);
    assert(session.poll(first,false,90)==E::restored);
    assert(session.poll(first,true,140)==E::lost);
    assert(session.poll(first,false,170)==E::restored);
    assert(session.poll(first,false,4200)==E::restored);
    assert(session.poll(next,false,4215)==E::restored);
    assert(session.poll(next,false,4230)==E::steady);
    puts("Focus loss, same or replaced window, paused and suspended ticks passed.");
}
static void pool() {
    alignas(16) std::array<unsigned char,336*2> slots{};
    U32 flags[]={0xffffffff,0x01ffffff};
    auto put=[&](size_t off,auto value){std::memcpy(slots.data()+336+off,&value,sizeof(value));};
    put(0x20,dealer::x);put(0x24,dealer::y);put(0x28,dealer::z);
    put(0x110,dealer::name);
    dealer::Directory dir{Addr(slots.data()),336,2,Addr(flags),0xffffff};
    const auto read=[](Addr src,void* out,size_t n){std::memcpy(out,reinterpret_cast<void*>(src),n);return true;};
    assert(dir.lookup(read)==257);
    flags[1]=0x55ffffff;
    assert(dir.lookup(read)==341);
    put(0x20,0.f);assert(!dir.lookup(read));
    put(0x20,dealer::x);put(0x110,U64{1});assert(!dir.lookup(read));
    put(0x110,dealer::name);flags[1]=0;assert(!dir.lookup(read));
    puts("Runtime showroom ID, generation change, wrong building and unloaded slot passed.");
}
static void frames() {
    ttpf::Picture frame{512,256,std::vector<U32>(512*256,0xff29384a)};
    photo::Exposure check{};
    assert(!check.ready(frame) && !check.ready(frame));
    for (int y=70;y<190;++y) for (int x=125;x<385;++x)
        if ((x/8+y/8)%2) frame.bgra[y*512+x]=0xffdaa234;
    assert(!check.ready(frame));
    assert(check.ready(frame));
    for (auto& pixel:frame.bgra) pixel^=0x00ffffff;
    assert(!check.ready(frame));
    assert(check.ready(frame));
    // Match the three lowest edge counts in the failed nightly series.
    for (auto [sharp,medium]:{std::pair{106,161},std::pair{123,177},std::pair{150,200}}) {
        std::fill(frame.bgra.begin(),frame.bgra.end(),0xff101010);
        for (int i=0;i<medium/3;++i)
            frame.bgra[(80+i%9*12)*512+130+i/9*23]=i<sharp/3 ? 0xff404040:0xff2e2e2e;
        photo::Exposure dark{};
        assert(!dark.ready(frame) && !dark.ready(frame) && dark.ready(frame));
        assert(dark.strong>=unsigned(sharp-2) && dark.edges>=unsigned(medium-2));
        auto original=frame.bgra;
        photo::Exposure::balance(frame);
        assert(frame.bgra[0]>original[0] && (frame.bgra[0]&255)<75);
    }
    std::fill(frame.bgra.begin(),frame.bgra.end(),0xff0a141e);
    frame.bgra[0]=0xffffffff; frame.bgra[1]=0xff000000;
    photo::Exposure::balance(frame);
    const auto v=frame.bgra.back();
    assert(frame.bgra[0]==0xffffffff && frame.bgra[1]==0xff000000 && (v&255)>30);
    assert(std::abs(int(v&255)-3*int((v>>16)&255))<3);
    std::fill(frame.bgra.begin(),frame.bgra.end(),0xff607490);
    photo::Exposure::balance(frame);
    assert(frame.bgra.front()==0xff607490);
    puts("Empty, steady, changing, dark and already lit exposures passed.");
}
int wmain(int argc,wchar_t** argv) {
    focusTransitions();pool();frames();
    if (argc<2) return 0;
    int seen=0,passed=0;
    for (auto& f:fs::recursive_directory_iterator(argv[1])) {
        if (f.path().filename()!=(argc>2 ? argv[2]:L"world181.bmp")) continue;
        ttpf::Picture pic{512,256,std::vector<U32>(512*256)};
        std::ifstream input(f.path(),std::ios::binary);
        input.seekg(54);input.read(reinterpret_cast<char*>(pic.bgra.data()),512*256*4);
        assert(input.good());
        photo::Exposure q;
        assert(!q.ready(pic));
        bool ok=q.ready(pic) || q.ready(pic);
        printf("%s %s detail %u/%u\n",f.path().parent_path().filename().string().substr(0,8).c_str(),
               ok?"pass":"reject",q.strong,q.edges);
        ++seen;passed+=ok;
    }
    printf("Previous captures %d/%d passed the stationary frame test.\n",passed,seen);
}
