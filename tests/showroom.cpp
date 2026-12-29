#include "spin.hpp"
#include "ink_reference.hpp"
#include "turntable.hpp"
#include "photos.hpp"
#include <cstdio>
#include <cstdlib>
using namespace vp;
using namespace vp::showroom;
static int checks{};
#define REQUIRE(x) do { ++checks; if (!(x)) {std::printf("Failure line %d: %s\n",__LINE__,#x); std::exit(1);} } while(0)

static void tint() {
    ttpf::Picture pic{600,180,std::vector<U32>(600*180,0xff1a1b29)};
    auto rect=[&](int x,int y,int w,int h,U32 color){
        for (int j=y;j<y+h;++j) for (int i=x;i<x+w;++i) pic.bgra[j*pic.width+i]=color;
    };
    for (int x:{295,500}) {
        rect(x,60,42,42,0xffffffff);
        rect(x+4,64,34,34,0xff111115);
        rect(x-151,73,4,16,x<400?0xff75dd92:0xffe02832);
        for (int k=0;k<3;++k) {
            rect(x-125+15*k,69,7,24,0xffe9e9eb);
            rect(x-53+15*k,69,7,24,0xffe9e9eb);
        }
    }
    auto change=ink::Match::from(507,330,796,121);
    REQUIRE(change.delta[0]==209 && change.delta[1]==-289);
    std::vector<U32> mask;
    REQUIRE(ink::Mask(pic).make(1440,change,mask));
    ttpf::Picture glyphs;
    auto bounds=ink::trim(mask,pic.width,pic.height,glyphs);
    REQUIRE(bounds && bounds.x==169 && bounds.y==68);
    REQUIRE(bounds.w==244 && bounds.h==26);
    for (int j=0;j<bounds.h;++j)
        REQUIRE(std::equal(glyphs.bgra.begin()+j*bounds.w,glyphs.bgra.begin()+(j+1)*bounds.w,
            mask.begin()+(bounds.y+j)*pic.width+bounds.x));
    REQUIRE(!ink::trim({},pic.width,pic.height,glyphs));
    REQUIRE(!ink::trim(std::vector<U32>(4),2,2,glyphs));
    for (int k=0;k<3;++k) {
        const auto up=mask[600*80+170+15*k],down=mask[600*80+375+15*k];
        REQUIRE(up && ((up>>8)&255)>((up>>16)&255));
        REQUIRE(down && ((down>>8)&255)<((down>>16)&255));
        REQUIRE(!mask[600*80+242+15*k] && !mask[600*80+447+15*k]);
    }
    REQUIRE(!ink::Mask(pic).make(1440,ink::Match::from(507,330,507,330),mask));
    REQUIRE(!ink::Mask(pic).make(1440,ink::Match::from(507,330,0,121),mask));
    REQUIRE(!ink::Mask(pic).make(1440,ink::Match::from(507,330,100,800),mask));
    rect(500,60,42,42,0);
    REQUIRE(!ink::Mask(pic).make(1440,change,mask));
}
static void geometry() {
    Look look{};
    look.channel[12]=1;
    std::vector<U32> vb(39);
    vb[0]=(24<<9)|0x63;
    vb[1]=(33<<9)|0x26;
    vb[2]=(36<<9)|0x21;
    const Vec pts[]={{0,0,0},{1,0,0},{0,1,1}};
    std::memcpy(&vb[24],pts,sizeof pts);
    for (int i=0;i<3;++i) {vb[33+i]=12<<24;vb[36+i]=0x8080;}
    std::vector<U32> ib{0x80000001,1,3,2,0,0,0,(1<<7)|(2<<14),0x10000,2};
    Mesh mesh;
    REQUIRE(unpack(ib,vb,{},0,look,mesh));
    REQUIRE(mesh.vertices.size()==3 && mesh.vertices[2].p.z==1 && mesh.vertices[0].kind==1);
    REQUIRE(mesh.indices.size()==3 && mesh.indices[2]==2);
    auto broken=ib;broken[7]=7;
    REQUIRE(!unpack(broken,vb,{},0,look,mesh));
    broken=ib;broken[2]=0xffffffffu;
    REQUIRE(!unpack(broken,vb,{},0,look,mesh));
    REQUIRE(mesh.indices.size()==3 && mesh.vertices.size()==3);
    Quantized q{{1,2,3},0,{1,1,1},0};
    auto p=q.position(2<<8|3,1<<16);
    REQUIRE(p.x==4 && p.y==5 && p.z==3);
    for (int i=0;i<42;++i) {
        Mount m;
        m.origin={i*.007f,0,0};
        REQUIRE(unpack(ib,vb,m,0,look,mesh));
    }
    REQUIRE(mesh.valid());
    mesh.paint[0]={170,13,16};
    Studio studio;
    std::vector<U32> a(320*160),b(a.size());
    studio.draw(mesh,.9f,320,160,a.data());
    studio.draw(mesh,2.4f,320,160,b.data());
    REQUIRE(a!=b);
    mesh.paint[0]={14,133,32};
    studio.draw(mesh,.9f,320,160,b.data());
    REQUIRE(a!=b);
    const auto old=vb[24];vb[24]=0x7fc00000;
    REQUIRE(!unpack(ib,vb,{},0,look,mesh));
    vb[24]=old;
}
static void photos() {
    Settings s;
    s.cache=L"cache";
    Vehicle v{};v.id=1;v.model=28;v.saveKey=48;
    auto first=buildPath(s,v,66);
    REQUIRE(!first.empty() && first!=buildPath(s,v,67));
    REQUIRE(buildPath(s,v,0).empty());
    v.saveKey=53;REQUIRE(first!=buildPath(s,v,66));
    v.saveKey=48;v.id=2;REQUIRE(first!=buildPath(s,v,66));
    v.id=1;v.model=33;REQUIRE(first!=buildPath(s,v,66));
    v.saveKey=0;REQUIRE(buildPath(s,v,66).empty());
}
static void studioImages() {
    Settings s;s.cache=L"cache";
    Vehicle v{};v.id=1;v.model=28;v.saveKey=48;
    Look look{};look.signature=50;
    auto p=studioPath(s,v,look,44);
    REQUIRE(!p.empty() && p!=buildPath(s,v,50));
    REQUIRE(p!=studioPath(s,v,look,45));
    look.signature=52;REQUIRE(p!=studioPath(s,v,look,44));
    look.signature=50;v.id=2;REQUIRE(p!=studioPath(s,v,look,44));
    v.id=1;v.saveKey=41;REQUIRE(p!=studioPath(s,v,look,44));
    v.saveKey=0;REQUIRE(studioPath(s,v,look,44).empty());
    v.saveKey=48;look.signature=0;REQUIRE(studioPath(s,v,look,44).empty());
    REQUIRE(buildPath(s,v,50).parent_path().parent_path().filename()==L"physical");
}
static void refresh() {
    struct ByPath {
        std::map<std::string,int> ids;
        int texture(const char* file) {
            return ids.try_emplace(file,static_cast<int>(ids.size())+1).first->second;
        }
    } hook;
    Settings s;
    s.cache=fs::absolute(L"build")/("test-photos-"+std::to_string(GetCurrentProcessId())+"-"+std::to_string(GetTickCount64()));
    Vehicle v{};v.id=1;v.model=28;v.saveKey=48;
    Photos cache;
    auto first=buildPath(s,v,66);
    REQUIRE(!cache.exact(s,v,66,hook).personal);
    fs::create_directories(first.parent_path());
    ttpf::Picture frame{512,256,std::vector<U32>(512*256,0xff1524e0)};
    REQUIRE(savePicture(first,frame));
    cache.updated(v);
    REQUIRE(cache.exact(s,v,66,hook).id==1);
    const auto side=sidePhoto(first);
    fs::create_directories(side.parent_path());
    REQUIRE(savePicture(side,frame));
    REQUIRE(latestPhoto(first)==side);
    auto second=newPhoto(first);
    REQUIRE(second!=first && second!=side && latestPhoto(first)==side);
    fs::create_directories(second.parent_path());
    std::fill(frame.bgra.begin(),frame.bgra.end(),0xffe51519);
    REQUIRE(savePicture(second,frame));
    REQUIRE(latestPhoto(first)==second);
    cache.updated(v);
    REQUIRE(cache.exact(s,v,66,hook).id==2);
    auto third=newPhoto(first);
    REQUIRE(third>second);
    {std::ofstream partial(third);partial<<"invalid";}
    REQUIRE(latestPhoto(first)==second);
    REQUIRE(!cache.exact(s,v,67,hook).personal);
    auto copy=v;copy.id=2;
    REQUIRE(!cache.exact(s,copy,66,hook).personal);
    REQUIRE(cache.exact(s,v,66,hook).id==2);
    REQUIRE(savePicture(third,frame));
    cache.updated(v);
    REQUIRE(cache.exact(s,v,66,hook).id==3);
    REQUIRE(latestPhoto(first)==third);
    REQUIRE(newPhoto({}).empty());
    for (const auto& file:{first,second,third,side}) fs::remove(file);
    for (fs::path d=third.parent_path();d!=s.cache.parent_path();d=d.parent_path()) fs::remove(d);
}
int main() {
    tint(); geometry(); photos(); studioImages(); refresh();
    std::printf("Preview and tint checks passed: %d\n",checks);
}
