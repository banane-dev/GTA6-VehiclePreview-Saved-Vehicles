#include "bitmap.hpp"
#include "catalog.hpp"
#include "settings.hpp"
#include <map>
#include <string>
using namespace vp;

int wmain(int argc, wchar_t** argv) {
    std::string err;
    if (argc != 2 || !ttpf::open(argv[1], &err)) {
        fprintf(stderr, "Expected the original ttdb_ui.ttpf: %s\n", err.c_str());
        return 2;
    }
    Settings settings;
    settings.read(fs::absolute(L"dist/mods"));
    std::error_code ec;
    if (fs::equivalent(settings.store,argv[1],ec))
        puts("VODKA gameDir auto-detection matched the tested UI store.");
    else puts("VODKA auto-detection differs. Set GameFolder to use this store.");
    std::map<int,int> widths;
    size_t errors = 0, count = 0, rated = 0;
    for (const auto& m : models) {
        if (!m.picture) continue;
        ++count;
        if (m.rated()) ++rated;
        ttpf::Picture pic;
        if (!ttpf::decode(m.picture,&pic,1,&err) || pic.width != 2*pic.height || pic.width < 128 ||
            pic.bgra.size() != size_t(pic.width)*pic.height ||
            std::all_of(pic.bgra.begin(),pic.bgra.end(),[&](uint32_t p){return p==pic.bgra.front();})) {
            fprintf(stderr, "FAILED %s %dx%d %s\n",m.name,pic.width,pic.height,err.c_str());
            ++errors;
            continue;
        }
        widths[pic.width]++;
        if (m.key == 0x9132b1fa6b156c7cULL && !m.special()) {
            if (!savePicture(L"build\\sample.bmp",pic)) ++errors;
        }
    }
    ttpf::close();
    for (auto [w,n] : widths) printf("%d pictures %dx%d\n",n,w,w/2);
    printf("Catalog: %zu pictures (%zu rated), %zu errors\n",count,rated,errors);
    return count == 550 && rated == 426 && !errors ? 0 : 1;
}
