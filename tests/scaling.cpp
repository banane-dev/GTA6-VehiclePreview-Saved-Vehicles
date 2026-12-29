#include "vice.hpp"
// A hidden fixture represents the visible game. Only simulate which
// window receives input. Never bring a test window to the foreground.
static HWND fixture{};
static bool receivesInput{},onScreen{};
#define GetForegroundWindow() (receivesInput?fixture:nullptr)
#define IsWindowVisible(h) ((h)==fixture && onScreen)
#include "surface.hpp"
#undef GetForegroundWindow
#undef IsWindowVisible
#include "progress.hpp"
#include "car_photo.hpp"
#include "score_ink.hpp"
#include <fstream>
#include <cassert>
#include <cstdio>
using namespace vp;

struct Canvas {
    float aspect{};
    mutable int images{},titles{},fills{},texts{};
    void rect(float x,float y,float w,float h,U32) const {
        assert(x>=0 && y>=0 && w>0 && h>0 && x+w<1.0001f && y+h<1.0001f);
        if (!x && !y && w==1 && h==1) ++fills;
    }
    void text(const char* label,float x,float y,float size,U32,int align) const {
        assert(label && x>0 && x<1 && y>0 && y+size<1 && size>0 && align>=0 && align<=2);
        if (std::strstr(label,"Fahrzeugfotos") || std::strstr(label,"Taking vehicle")) ++titles;
        ++texts;
    }
    void image(int id,float x,float y,float w,float h,float alpha) const {
        assert(id>=0 && x>0 && y>0 && x+w<=1 && y+h<=1 && alpha==1);
        assert(std::abs(w*aspect/h-2)<.0001f);
        ++images;
    }
};
void colorPair() {
    // The arrows and totals are supplied by the game. Check the actual
    // foreground, background and padding of the two colored numbers.
    for (int delta:{314,-64,209,-289,551,-303,1,-1}) {
        auto file=fs::path("build")/("test-color-"+std::to_string(delta)+".bmp");
        assert(ink::typeset(delta,file));
        std::ifstream input(file,std::ios::binary);
        input.seekg(54);
        std::array<U32,192*96> pixels{};
        input.read(reinterpret_cast<char*>(pixels.data()),sizeof(pixels));
        assert(input.good());
        int strong=0;
        for (auto color:pixels) {
            const int r=(color>>16)&255,g=(color>>8)&255;
            strong+=delta>0 ? g-r>80:r-g>130;
            assert(delta>0 ? g+2>=r : r>=g);
        }
        assert(strong>550 && pixels.front()==0xff1f1e2b && pixels.back()==0xff1f1e2b);
    }
}
static void padWhileUnfocused() {
    fixture=CreateWindowExW(WS_EX_NOACTIVATE,L"STATIC",L"",WS_POPUP,0,0,2560,1440,nullptr,nullptr,nullptr,nullptr);
    assert(fixture);
    static int calls=0,images=0;
    Hook api;
    api.rect=[](float,float,float,float,U32){};
    api.text=[](const char* text,float,float,float,U32 color,int) {
        const bool dirt=calls%2==0;
        assert(std::string(text)==(dirt?"551":"303"));
        assert(color==(dirt?0x74da8fffu:0xdb2d37ffu));
        ++calls;
    };
    api.texture=[](const char*){assert(false);return -1;};
    api.image=[](int id,float,float,float,float,float) {
        assert(id==(images%2?7:4));++images;
    };
    ink::Accent draw{};
    draw.loaded={{551,4},{-303,7}};
    const auto buggy=ink::Match::from(493,672,796,121);
    onScreen=receivesInput=true;
    draw.tick(api,buggy,100);
    assert(calls==2 && images==2);
    receivesInput=false;
    assert(!surface::foreground() && surface::display()==fixture);
    draw.tick(api,buggy,120);
    assert(calls==4 && images==4);
    onScreen=false;
    draw.tick(api,buggy,140);
    assert(calls==4 && images==4);
    onScreen=receivesInput=true;
    api.texture=nullptr;
    draw.tick(api,buggy,2000);
    assert(calls==6 && images==4);
    draw.tick(api,{},2020);
    assert(calls==6 && images==4);
    DestroyWindow(fixture);fixture=nullptr;
    puts("Colored rating draws OK with keyboard focus, pad-only, hidden window, restored fallback and exit.");
}
void phoneAlignment() {
    // Measured glyph bounds in a 2560 x 1440 compact phone row.
    // Green 209 beside 330, red 289 beside 507. Cover every change
    // digit while leaving both native arrows and totals untouched.
    // Buggy vs. SFB 1000, actual phone crop offset 1879,623.
    const auto buggy=ink::Match::from(493,672,796,121);
    for (int side:{0,1}) {
        const auto box=ink::place(buggy,side,2560,1440);
        const float left=box.x*2560-1879,right=left+box.w*2560;
        assert(left>(side?449:262) && left<=(side?470:284));
        assert(right>(side?512:317) && right<=(side?524:331));
        assert(box.y*1440<=1207 && (box.y+box.h)*1440>1230);
    }
    const auto changes=ink::Match::from(507,330,796,121);
    for (int side:{0,1}) {
        const auto box=ink::place(changes,side,2560,1440);
        const float left=box.x*2560,right=left+box.w*2560;
        assert(left>(side ? 2330:2133) && left<=(side ? 2351:2154));
        assert(right>(side ? 2393:2197) && right<=(side ? 2406:2209));
        assert(box.y*1440<=1207 && (box.y+box.h)*1440>1230);
    }
}
int main() {
    colorPair();
    phoneAlignment();
    padWhileUnfocused();
    int views=0;
    for (auto s:{SIZE{640,480},SIZE{800,600},SIZE{1280,720},SIZE{1280,800},SIZE{1366,768},SIZE{1600,900},
        SIZE{1680,1050},SIZE{1920,1080},SIZE{1920,1200},SIZE{2560,1080},SIZE{2560,1440},SIZE{3440,1440},
        SIZE{3840,2160},SIZE{5120,1440},SIZE{5120,2160},SIZE{7680,4320}}) {
        const int w=s.cx,h=s.cy;
        const float aspect=float(w)/h;
        Canvas canvas{aspect};
        PictureWindow picture;
        picture.update(true,false,false);
        assert(picture.draw(canvas,Photo{ImageState::available,1,true},aspect) && canvas.images==1);
        for (int j=0;j<4;++j) for (bool de:{true,false}) {
            PhotoProgress screen{};
            screen.current=&models[0];screen.completed=j;screen.saved=j;screen.total=3;
            screen.last=j?&models[1]:nullptr;screen.picture=j?2:-1;
            screen.complete=j==3;screen.failed=j==2;
            auto before=canvas.titles;
            screen.draw(canvas,aspect,de,500);
            assert(canvas.titles==before+int(j<2));
        }
        assert(canvas.fills==8 && canvas.images==7 && canvas.texts>=40);
        const auto crop=photo::crop({.34f,.38f,.66f,.62f},w,h);
        assert(crop && crop.w==2*crop.h && crop.x>=0 && crop.y>=0 && crop.x+crop.w<=w && crop.y+crop.h<=h);
        for (auto change:{ink::Match::from(493,672,557,358),ink::Match::from(507,330,796,121),
                          ink::Match::from(493,672,493,358),ink::Match::from(493,672,557,672),
                          ink::Match::from(713,0,557,358),ink::Match::from(999,999,1,1)}) {
            auto a=ink::place(change,0,w,h),b=ink::place(change,1,w,h);
            assert(bool(a)==bool(change.delta[0]) && bool(b)==bool(change.delta[1]));
            if (a && b) assert(a.x+a.w<b.x);
            for (auto box:{a,b}) if (box) {
                assert(box.x>=0 && box.x+box.w<1 && box.y>.8f && box.y+box.h<.9f);
                assert(std::abs((box.y+box.h*.5f)*h-h*1218.5f/1440)<1);
            }
        }
        ++views;
    }
    printf("Layout OK: %d sizes, full-screen and 2:1, compact change labels, positive/negative digits and equal scores.\n",views);
}
