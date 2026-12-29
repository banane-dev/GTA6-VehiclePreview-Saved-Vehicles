#include "car_photo.hpp"
#include "surface.hpp"
#include <roapi.h>
#include <d3d11.h>
#include <dwmapi.h>
#include <windows.graphics.capture.interop.h>
#include <windows.graphics.directx.direct3d11.interop.h>
#include <winrt/Windows.Foundation.h>
#include <winrt/Windows.Graphics.Capture.h>
#include <winrt/Windows.Graphics.DirectX.Direct3D11.h>
#pragma comment(lib,"windowsapp.lib")
#pragma comment(lib,"d3d11.lib")
#pragma comment(lib,"dwmapi.lib")

// A worker-owned D3D11 device consumes frames of this application's
// window only. There are no callbacks on the game's presentation path.
namespace vp::photo {
using namespace winrt;
using namespace winrt::Windows::Graphics::Capture;
using namespace winrt::Windows::Graphics::DirectX;
using Direct3DDevice=winrt::Windows::Graphics::DirectX::Direct3D11::IDirect3DDevice;
using SurfaceAccess=::Windows::Graphics::DirectX::Direct3D11::IDirect3DDxgiInterfaceAccess;
static bool owned(HWND window) {
    DWORD pid=0;
    return window && GetWindowThreadProcessId(window,&pid) && pid==GetCurrentProcessId() &&
        IsWindowVisible(window) && !IsIconic(window);
}
static Rect clientCrop(HWND window,int width,int height,Box b) {
    RECT client{},frame{};
    POINT pt{};
    if (!GetClientRect(window,&client)) return {};
    auto r=crop(b,client.right,client.bottom);
    if (!r) return {};
    if (client.right==width && client.bottom==height) return r;
    if (FAILED(DwmGetWindowAttribute(window,DWMWA_EXTENDED_FRAME_BOUNDS,&frame,sizeof(frame))) ||
        !ClientToScreen(window,&pt) || std::abs(frame.right-frame.left-width)>2 ||
        std::abs(frame.bottom-frame.top-height)>2) return {};
    r.x+=pt.x-frame.left; r.y+=pt.y-frame.top;
    if (r.x<0 || r.y<0 || r.x+r.w>width || r.y+r.h>height) return {};
    return r;
}
struct Window {
    com_ptr<ID3D11Device> device;
    com_ptr<ID3D11DeviceContext> context;
    Direct3D11CaptureFramePool pool{nullptr};
    GraphicsCaptureSession session{nullptr};
    HWND window{};
    int w{},h{};
    ~Window() {
        try { if (session) session.Close(); } catch (...) {}
        try { if (pool) pool.Close(); } catch (...) {}
    }
    bool open(HWND owner) {
        if (!owned(owner) || !GraphicsCaptureSession::IsSupported()) return false;
        const auto factory=get_activation_factory<GraphicsCaptureItem,IGraphicsCaptureItemInterop>();
        // System callbacks may still run briefly after Close.
        HMODULE runtime{};
        if (!GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_PIN,L"GraphicsCapture.dll",&runtime)) return false;
        GraphicsCaptureItem item{nullptr};
        check_hresult(factory->CreateForWindow(owner,guid_of<GraphicsCaptureItem>(),put_abi(item)));
        const auto size=item.Size();
        if (size.Width<480 || size.Height<270 || size.Width>16384 || size.Height>16384) return false;
        window=owner;w=size.Width;h=size.Height;
        check_hresult(D3D11CreateDevice(nullptr,D3D_DRIVER_TYPE_HARDWARE,nullptr,D3D11_CREATE_DEVICE_BGRA_SUPPORT,
            nullptr,0,D3D11_SDK_VERSION,device.put(),nullptr,context.put()));
        auto dxgi=device.as<IDXGIDevice>();
        com_ptr<::IInspectable> inspectable;
        check_hresult(CreateDirect3D11DeviceFromDXGIDevice(dxgi.get(),inspectable.put()));
        pool=Direct3D11CaptureFramePool::CreateFreeThreaded(inspectable.as<Direct3DDevice>(),
            DirectXPixelFormat::B8G8R8A8UIntNormalized,2,size);
        session=pool.CreateCaptureSession(item);
        session.IsCursorCaptureEnabled(false);
        session.StartCapture();
        return true;
    }
    bool frame(Box box,ttpf::Picture& output,const std::atomic<bool>* stop=nullptr) {
        const auto r=clientCrop(window,w,h,box);
        if (!r) return false;
        // Buffered frames can show the previous car. Drain them and wait
        // for a new frame following the application's explicit request.
        LARGE_INTEGER freq{},start{};
        QueryPerformanceFrequency(&freq);QueryPerformanceCounter(&start);
        auto after=start.QuadPart/freq.QuadPart*10000000+(start.QuadPart%freq.QuadPart)*10000000/freq.QuadPart;
        auto deadline=GetTickCount64()+650;
        while (GetTickCount64()<deadline && owned(window) && !(stop && stop->load())) {
            auto shot=pool.TryGetNextFrame();
            if (!shot) {Sleep(5);continue;}
            if (shot.ContentSize().Width!=w || shot.ContentSize().Height!=h) return false;
            if (shot.SystemRelativeTime().count()<after) {shot.Close();continue;}
            auto access=shot.Surface().as<SurfaceAccess>();
            com_ptr<ID3D11Texture2D> texture;
            check_hresult(access->GetInterface(__uuidof(ID3D11Texture2D),texture.put_void()));
            D3D11_TEXTURE2D_DESC desc{};
            texture->GetDesc(&desc);
            if (r.x<0 || r.y<0 || r.x+r.w>int(desc.Width) || r.y+r.h>int(desc.Height) ||
                desc.Format!=DXGI_FORMAT_B8G8R8A8_UNORM) return false;
            desc.Width=r.w;desc.Height=r.h;desc.Usage=D3D11_USAGE_STAGING;desc.BindFlags=desc.MiscFlags=0;
            desc.CPUAccessFlags=D3D11_CPU_ACCESS_READ;
            com_ptr<ID3D11Texture2D> staging;
            check_hresult(device->CreateTexture2D(&desc,nullptr,staging.put()));
            const D3D11_BOX region{UINT(r.x),UINT(r.y),0,UINT(r.x+r.w),UINT(r.y+r.h),1};
            context->CopySubresourceRegion(staging.get(),0,0,0,0,texture.get(),0,&region);
            ttpf::Picture tile{512,256,std::vector<U32>(512*256)};
            D3D11_MAPPED_SUBRESOURCE map{};
            check_hresult(context->Map(staging.get(),0,D3D11_MAP_READ,0,&map));
            // Keep the entire scene, including the original contact shadows.
            // Average source pixels instead of sampling one point per output
            // pixel. Narrow details like wheel spokes survive 4K downsizing.
            int low=255,high=0;
            const auto first=static_cast<const unsigned char*>(map.pData);
            for (int y=0;y<256;++y) {
                const int y0=y*r.h/256,y1=std::max(y0+1,(y+1)*r.h/256);
                for (int x=0;x<512;++x) {
                    const int x0=x*r.w/512,x1=std::max(x0+1,(x+1)*r.w/512);
                    unsigned red{},green{},blue{};
                    for (int row=y0;row<y1;++row) {
                        auto pixels=reinterpret_cast<const U32*>(first+row*map.RowPitch);
                        for (int col=x0;col<x1;++col) {
                            const auto v=pixels[col];
                            red+=(v>>16)&255;green+=(v>>8)&255;blue+=v&255;
                        }
                    }
                    const unsigned count=(x1-x0)*(y1-y0);
                    red=(red+count/2)/count;green=(green+count/2)/count;blue=(blue+count/2)/count;
                    tile.bgra[y*512+x]=0xff000000u|(red<<16)|(green<<8)|blue;
                    const int lum=(red+green*2+blue)/4;
                    low=std::min(low,lum);high=std::max(lum,high);
                }
            }
            context->Unmap(staging.get(),0);
            shot.Close();
            if (high<12 || high-low<16) continue;
            output=std::move(tile);
            return true;
        }
        return false;
    }
};
template<class Visitor> static bool withWindow(HWND owner,Visitor visit) noexcept {
    if (!owned(owner) || FAILED(RoInitialize(RO_INIT_MULTITHREADED))) return false;
    const auto dpi=SetThreadDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);
    bool ok=false;
    try {
        Window source;
        ok=source.open(owner) && visit(source);
    } catch (...) {}
    if (dpi) SetThreadDpiAwarenessContext(dpi);
    clear_factory_cache();
    RoUninitialize();
    return ok;
}
bool capture(HWND window,Box b,ttpf::Picture& output) noexcept {
    if (window!=surface::foreground()) return false;
    return withWindow(window,[&](Window& input) {return input.frame(b,output);});
}
static void CALLBACK serve(PTP_CALLBACK_INSTANCE call,void* context) {
    auto& feed=*static_cast<Feed*>(context);
    FreeLibraryWhenCallbackReturns(call,feed.pin);
    bool opened=withWindow(feed.window,[&](Window& input) {
        if (feed.stop) return true;
        feed.state=Feed::State::idle;
        while (!feed.stop && GetTickCount64()<feed.until.load() && surface::foreground()==feed.window) {
            if (feed.state!=Feed::State::requested) {Sleep(5);continue;}
            feed.ok=input.frame(feed.area,feed.image,&feed.stop);
            feed.state=Feed::State::ready;
        }
        return true;
    });
    feed.state=opened || feed.stop?Feed::State::off:Feed::State::failed;
}
bool Feed::begin(HWND owner) {
    if (state!=State::off || owner!=surface::foreground() || !owned(owner)) return false;
    if (!GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS,reinterpret_cast<LPCWSTR>(&serve),&pin)) return false;
    window=owner;stop=false;until=GetTickCount64()+3000;state=State::opening;
    if (TrySubmitThreadpoolCallback(serve,this,nullptr)) return true;
    state=State::off;FreeLibrary(pin);return false;
}
} // namespace vp::photo
