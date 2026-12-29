#include <cassert>
#define CHECK(x) assert(x)
#include "drawing.hpp"
#include "settings.hpp"
#include "progress.hpp"

struct ProgressCanvas {
    mutable Frame screen;
    void image(int,float,float,float,float,float) const {assert(false);}
    void rect(float x,float y,float w,float h,vp::U32 tint) const {
        screen.calls.push_back({Draw::fill,x,y,w,h,tint,0,{}});
    }
    void text(const char* label,float x,float y,float size,vp::U32 tint,int align) const {
        screen.calls.push_back({Draw::label,x,y,0,size,tint,align,vp::fromUtf8(label)});
    }
};
int main(){
    using namespace Gdiplus;
    GdiplusStartupInput input;
    ULONG_PTR token{};
    CHECK(GdiplusStartup(&token,&input,nullptr)==Ok);
    {
        ProgressCanvas canvas;
        vp::Vehicle car{};
        car.model=0xfc18bb001eeeab2fULL;
        vp::PhotoProgress screen{};
        screen.current=car.resolve();screen.total=10;
        screen.draw(canvas,16.f/9,true,312);
        assert(canvas.screen.contains(L"Schafter S") && canvas.screen.contains(L"01 / 10"));
        Bitmap bmp(1280,720,PixelFormat32bppARGB);
        Graphics graphics(&bmp);
        graphics.SetTextRenderingHint(TextRenderingHintAntiAliasGridFit);
        graphics.SetSmoothingMode(SmoothingModeAntiAlias);
        canvas.screen.render(graphics,0,0,2.f/3);
        const CLSID png={0x557cf406,0x1a04,0x11d3,{0x9a,0x73,0x00,0x00,0xf8,0x1e,0xf3,0x2e}};
        CHECK(bmp.Save(L"build\\PhotoSession.png",&png,nullptr)==Ok);
    }
    GdiplusShutdown(token);
}
