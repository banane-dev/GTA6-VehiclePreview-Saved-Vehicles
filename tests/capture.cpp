// Own near-transparent test window, independent of the desktop/game.
#include "../src/car_photo.cpp"
#include <cstdio>
#include <cassert>
#include <thread>
using namespace vp;
static bool blue;
static LRESULT CALLBACK paint(HWND h,UINT message,WPARAM wp,LPARAM lp) {
    if (message!=WM_PAINT) return DefWindowProcW(h,message,wp,lp);
    PAINTSTRUCT p{};
    RECT r{};GetClientRect(h,&r);
    auto dc=BeginPaint(h,&p);
    const auto fill=[&](RECT box,COLORREF color) {
        auto brush=CreateSolidBrush(color); FillRect(dc,&box,brush); DeleteObject(brush);
    };
    fill(r,RGB(28,112,171));
    {
        fill({r.right*35/100,r.bottom*43/100,r.right*65/100,r.bottom*57/100},blue?RGB(25,60,225):RGB(250,40,40));
        fill({r.right*43/100,r.bottom*40/100,r.right*57/100,r.bottom*51/100},blue?RGB(20,150,235):RGB(250,150,40));
    }
    const int size=int(std::round(r.bottom/34.f)),edge=std::max(2,size/10);
    const int origin=r.right-int(r.bottom*.085f),y=int(r.bottom*.83f);
    for (int x:{origin,origin-4*size}) {
        fill({x,y,x+size,y+size},RGB(250,250,250));
        fill({x+edge,y+edge,x+size-edge,y+size-edge},RGB(0,0,0));
    }
    EndPaint(h,&p);return 0;
}
int main() {
    setvbuf(stdout,nullptr,_IONBF,0);
    SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);
    WNDCLASSW c{}; c.lpfnWndProc=paint; c.hInstance=GetModuleHandleW(nullptr);c.lpszClassName=L"GaragePhotoTest";
    if (!RegisterClassW(&c)) return 1;
    auto h=CreateWindowExW(WS_EX_NOACTIVATE|WS_EX_TOOLWINDOW|WS_EX_LAYERED,c.lpszClassName,L"VP Isolated Photo Test",
        WS_POPUP,0,0,800,600,nullptr,nullptr,c.hInstance,nullptr);
    if (!h) return 2;
    SetLayeredWindowAttributes(h,0,1,LWA_ALPHA);
    for(auto res:{SIZE{800,600},SIZE{1920,1080},SIZE{2560,1440},SIZE{3440,1440},SIZE{3840,2160},SIZE{5120,1440}}) {
        SetWindowPos(h,HWND_BOTTOM,0,0,res.cx,res.cy,SWP_NOACTIVATE|SWP_SHOWWINDOW);
        // A resize need only invalidate newly exposed strips. Paint the
        // new fixture over the complete old client before measuring it.
        InvalidateRect(h,nullptr,FALSE);UpdateWindow(h);DwmFlush();
        auto old=SetThreadDpiAwarenessContext(DPI_AWARENESS_CONTEXT_UNAWARE);
        RECT client{};
        if (!surface::size(h,client) || client.right!=res.cx || client.bottom!=res.cy) return 3;
        printf("DPI physical size %ld x %ld\n",res.cx,res.cy);
        bool test=photo::withWindow(h,[&](photo::Window& source) {
            for(int j=0;j<2;++j) {
                ttpf::Picture car{};
                blue=j==1;
                InvalidateRect(h,nullptr,FALSE);UpdateWindow(h);DwmFlush();
                const auto box=photo::Box{.32f,.38f,.68f,.61f,true};
                // Like a running game, submit fresh frames *after* the
                // request. A static window may stop producing frames as
                // soon as DwmFlush returns. Animate outside the crop.
                std::jthread frames([h](std::stop_token stop) {
                    for (int i=0;!stop.stop_requested();++i) {
                        auto dc=GetDC(h);
                        if (dc) {
                            SetPixelV(dc,2,2,i%2 ? RGB(0,0,0) : RGB(255,255,255));
                            GdiFlush();ReleaseDC(h,dc);
                        }
                        Sleep(15);
                    }
                });
                if(!source.frame(box,car)) {printf("No exposure %d\n",j);return false;}
                const auto pixel=car.bgra[128*512+251];
                if (blue ? (pixel&255)<180 || ((pixel>>16)&255)>90 :
                           ((pixel>>16)&255)<180 || (pixel&255)>90) {printf("Stale color %08x\n",pixel);return false;}
                // The original scenery must stay unchanged, even in the corners.
                for (int i:{0,511,255*512,256*512-1})
                    if (car.bgra[i]!=0xff1c70ab) {printf("Lost background %08x\n",car.bgra[i]);return false;}
                if (!savePicture(fs::absolute(L"build/garage-window.bmp"),car)) return false;
            }
            return true;
        });
        if (!test || !AreDpiAwarenessContextsEqual(GetThreadDpiAwarenessContext(),DPI_AWARENESS_CONTEXT_UNAWARE)) return 4;
        SetThreadDpiAwarenessContext(old);
    }
    DestroyWindow(h);
    puts("Window-only capture, resizes, consecutive vehicles and intact scenery passed.");
}
