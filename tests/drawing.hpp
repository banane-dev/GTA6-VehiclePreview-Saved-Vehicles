#pragma once
#include "vice.hpp"
#include <objidl.h>
#include <gdiplus.h>
#include <vector>
#include <string>
#include <memory>
#include <utility>
#pragma comment(lib,"gdiplus.lib")

// This renderer replays ViceHook's actual commands at 1440p. It never
// captures the desktop. Font metrics in the game can differ slightly.
struct Draw {
    enum Kind { fill, label, picture } kind;
    float x,y,w,h;
    uint32_t rgba;
    int index;
    std::wstring s;
};
struct Frame {
    std::vector<Draw> calls;
    std::vector<std::wstring> files;
    bool contains(const wchar_t* value) const {
        for (auto& d:calls) if (d.kind==Draw::label && d.s.find(value)!=std::wstring::npos) return true;
        return false;
    }
    int image() const {
        for (auto& d:calls) if (d.kind==Draw::picture) return d.index;
        return -1;
    }
    void render(Gdiplus::Graphics& g, float x, float y, float scale) const {
        using namespace Gdiplus;
        const float ox=calls.front().x, oy=calls.front().y;
        for (const Draw& d:calls) {
            const float X=x+(d.x-ox)*1920*scale, Y=y+(d.y-oy)*1080*scale;
            const float W=d.w*1920*scale, H=d.h*1080*scale;
            const Color color((d.rgba<<24)|(d.rgba>>8));
            SolidBrush brush(color);
            if (d.kind==Draw::fill) g.FillRectangle(&brush,X,Y,W,H);
            else if (d.kind==Draw::picture) {
                Image pic(files.at(d.index).c_str());
                CHECK(pic.GetLastStatus()==Ok && pic.GetWidth()==512 && pic.GetHeight()==256);
                g.DrawImage(&pic,RectF(X,Y,W,H));
            } else {
                Font font(L"Segoe UI",H,FontStyleBold,UnitPixel);
                StringFormat fmt(StringFormat::GenericTypographic());
                fmt.SetAlignment(d.index==2?StringAlignmentFar:d.index==1?StringAlignmentCenter:StringAlignmentNear);
                g.DrawString(d.s.c_str(),-1,&font,PointF(X,Y),&fmt,&brush);
            }
        }
    }
};
inline void samples(const Frame& left, const Frame& middle, const Frame& right) {
    using namespace Gdiplus;
    GdiplusStartupInput input;
    ULONG_PTR token{};
    CHECK(GdiplusStartup(&token,&input,nullptr)==Ok);
    {
        Bitmap bmp(1896,926,PixelFormat32bppARGB);
        Graphics g(&bmp);
        g.SetTextRenderingHint(TextRenderingHintAntiAliasGridFit);
        g.SetSmoothingMode(SmoothingModeAntiAlias);
        g.SetInterpolationMode(InterpolationModeHighQualityBicubic);
        g.Clear(Color(255,43,49,56));
        left.render(g,42,45,4.f/3);
        middle.render(g,659,45,4.f/3);
        right.render(g,1276,45,4.f/3);
        SolidBrush gray(Color(255,210,217,225));
        Font font(L"Segoe UI",18,FontStyleRegular,UnitPixel);
        g.DrawString(L"VehiclePreview 1.1    /    Offline-Vorschau der ASI    ·    Beispieldaten",-1,&font,PointF(38,879),&gray);
        const CLSID png={0x557cf406,0x1a04,0x11d3,{0x9a,0x73,0x00,0x00,0xf8,0x1e,0xf3,0x2e}};
        CHECK(bmp.Save(L"build\\Preview.png",&png,nullptr)==Ok);
    }
    GdiplusShutdown(token);
}
