#include "fixtures.hpp"
#include "drawing.hpp"
#include "photos.hpp"
#include "car_photo.hpp"
#include <string>
#include <set>
#include <fstream>
#include <iostream>

#define EXPORT_API extern "C" __declspec(dllexport)
static Frame frame{};
static DWORD workerId;
static U32 buildStamp=stamp, currentPlayer=jason;
static Addr base{};
static void (*plugin)();
static bool oKey{},l3{};
static void *runner, *mainFiber;
static DWORD waited;
static bool fading=false, mobile=false, noNatives=false;
static U32 languageCode=0x64cb58da;
static U64 lastNative, values[16]{};
static U64 arguments[16]{};
static int argcells{};
static bool cKey{},r3{},inCar=true, leaving=false;
static U64 driveKey=sanchez;
static U32 owned=rider;
static std::set<U64> permitted{photo::position,photo::speed,photo::dimensions,photo::cameraAt,photo::forward,
    photo::screen,photo::gameplay,photo::fadedIn,native::switching,native::black,native::fade,native::pedId,
    native::entityExists,native::playerIndex,native::playerHash,native::phoneTask,native::language,
    carNative::current,carNative::sitting,carNative::vehicle,carNative::model,
    carNative::baseRatings,carNative::seats,carNative::year,carNative::registered,carNative::hasId,carNative::getId};

// No second script, no vehicle generation and no scripted camera API.
EXPORT_API void scriptRegister(HMODULE,void(*fn)()) { CHECK(!plugin); plugin=fn; }
EXPORT_API void scriptUnregister(HMODULE) { plugin=nullptr; }
EXPORT_API void scriptWait(DWORD t) { if (GetCurrentFiber()==runner) waited=t; SwitchToFiber(mainFiber); }
EXPORT_API void logLine(const char* msg) { printf("%s\n",msg); }
EXPORT_API U32 getGameVersion() { return buildStamp; }
EXPORT_API void* getGameBase() { return reinterpret_cast<void*>(base); }
EXPORT_API BOOL nativeExists(U64 id) { return !noNatives && permitted.contains(id); }
EXPORT_API BOOL keyIsDown(int key) {return (key=='C' && cKey) || (key=='O' && oKey);}
EXPORT_API BOOL getPadState(XINPUT_GAMEPAD* p) {
    *p={}; p->wButtons=r3?XINPUT_GAMEPAD_RIGHT_THUMB:0;
    if (l3) p->wButtons|=XINPUT_GAMEPAD_LEFT_THUMB;
    return TRUE;
}
EXPORT_API void nativeInit(U64 id) {
    if (!permitted.contains(id) || GetCurrentThreadId()!=workerId) std::abort();
    lastNative=id; argcells=0;
}
EXPORT_API void nativePush64(U64 value) {if (argcells>=16) std::abort(); arguments[argcells++]=value;}
EXPORT_API U64* nativeCall() {
    std::memset(values,0,sizeof(values));
    if (lastNative==native::pedId || lastNative==native::entityExists) values[0]=1;
    if (lastNative==native::playerHash) values[0]=currentPlayer;
    if (lastNative==native::phoneTask) values[0]=mobile;
    if (lastNative==native::language) values[0]=languageCode;
    if (lastNative==native::fade) values[0]=fading;
    if (lastNative==carNative::current && (argcells!=3 || arguments[0]!=1 || arguments[1] || arguments[2])) std::abort();
    if (lastNative==carNative::sitting) {
        if (argcells!=4 || arguments[0]!=1 || arguments[1] || arguments[2]!=(driveKey^0x55) ||
            arguments[3]!=0x1234) std::abort();
        values[0]=inCar && !leaving;
    }
    if (lastNative==carNative::current && inCar && driveKey) {
        values[0]=driveKey^0x55; values[1]=0x1234;
    }
    if (lastNative==carNative::vehicle || lastNative==carNative::registered) values[0]=1;
    if (lastNative==carNative::hasId) values[0]=owned!=0;
    if (lastNative==carNative::getId) values[0]=owned;
    if (lastNative==carNative::model) {
        if (argcells!=2 || arguments[1]!=0x1234) std::abort();
        values[0]=driveKey;
    }
    if (lastNative==carNative::year) values[0]=arguments[0]==emerus?2021:2014;
    if (lastNative==carNative::seats) values[0]=2;
    if (lastNative==carNative::baseRatings) {
        if (argcells!=2 || arguments[1]>1) std::abort();
        const bool dirt=arguments[1]!=0;
        const Surface input=arguments[0]==emerus ?
            Surface{dirt?210.f:837.f,830,dirt?340.f:840.f,830,0,.3f} :
            Surface{dirt?715.f:524.f,390,dirt?770.f:520.f,590,0,.4f};
        std::memcpy(values,&input,sizeof(input));
    }
    return values;
}
EXPORT_API void drawText(const char* s,float x,float y,float size,U32 color,int align) {
    frame.calls.push_back({Draw::label,x,y,0,size,color,align,fromUtf8(s)});
}
EXPORT_API void drawRect(float x,float y,float w,float h,U32 color) {
    frame.calls.push_back({Draw::fill,x,y,w,h,color,0,{}});
}
EXPORT_API int createTexture(const char* file) {
    if (GetCurrentThreadId()!=workerId || !fs::exists(fromUtf8(file))) return -1;
    frame.files.push_back(fromUtf8(file));
    return static_cast<int>(frame.files.size()-1);
}
EXPORT_API void drawImage(int id,float x,float y,float w,float h,float) {
    if (id<0 || static_cast<size_t>(id)>=frame.files.size()) std::abort();
    frame.calls.push_back({Draw::picture,x,y,w,h,0,id,{}});
}
static void WINAPI run(LPVOID) { plugin(); }
static void tick() {
    frame.calls.clear();
    SwitchToFiber(runner);
}
static HMODULE start() {
    HMODULE asi=LoadLibraryW(fs::absolute(L"build/sim/VehiclePreview.asi").c_str());
    CHECK(asi && plugin);
    runner=CreateFiber(0,run,nullptr);
    CHECK(runner);
    tick();
    return asi;
}
static void stop(HMODULE asi) {
    DeleteFiber(runner);
    CHECK(FreeLibrary(asi));
    for (int i=0;i<100 && plugin;++i) Sleep(5);
    CHECK(plugin==nullptr);
}
static void settle(bool wantPicture) {
    for (int j=0;j<250;++j) {
        tick();
        if (!frame.calls.empty() && (!wantPicture || frame.image()>=0)) return;
        Sleep(5);
    }
    CHECK(false);
}
static void writeMemory(Addr p, const auto& v) {
    std::memcpy(reinterpret_cast<void*>(p),&v,sizeof(v));
}

EXPORT_API int simulate(int argc, const wchar_t* store) {
    const bool realImages=argc>1;
    const auto cache=fs::absolute(L"build/sim/local");
    CHECK(SetEnvironmentVariableW(L"LOCALAPPDATA",cache.c_str()));
    CHECK(SetEnvironmentVariableW(L"APPDATA",fs::absolute(L"build/sim/roaming").c_str()));
    const auto conf=fs::absolute(L"build/sim/VehiclePreview.ini");
    fs::copy_file(L"src/VehiclePreview.ini",conf,fs::copy_options::overwrite_existing);
    const auto folder=realImages ? fs::path(store).parent_path().parent_path().parent_path().parent_path()
                                 : fs::absolute(L"build/sim/absent");
    if (realImages) CHECK(fs::file_size(store)>800000000);
    CHECK(WritePrivateProfileStringW(L"VehiclePreview",L"GameFolder",folder.c_str(),conf.c_str()));
    if (!realImages) CHECK(SetEnvironmentVariableW(L"LOCALAPPDATA",fs::absolute(L"build/sim/no-data").c_str()));
    World w;
    const auto car=vehicle(emerus,road);
    auto bike=vehicle(sanchez,rider,lucia);
    bike.nameA=0xaf906e77; bike.nameB=0xb2f532b0;
    base=reinterpret_cast<Addr>(VirtualAlloc(nullptr,imageSize,MEM_RESERVE,PAGE_NOACCESS));
    CHECK(base && VirtualAlloc(reinterpret_cast<void*>(base),8192,MEM_COMMIT,PAGE_READWRITE));
    CHECK(VirtualAlloc(reinterpret_cast<void*>(base+0xabce000),4096,MEM_COMMIT,PAGE_READWRITE));
    writeMemory(base,static_cast<WORD>(IMAGE_DOS_SIGNATURE));
    writeMemory(base+0x3c,0x100u);
    IMAGE_NT_HEADERS64 pe{};
    pe.Signature=IMAGE_NT_SIGNATURE; pe.FileHeader.Machine=IMAGE_FILE_MACHINE_AMD64;
    pe.FileHeader.TimeDateStamp=stamp; pe.OptionalHeader.Magic=IMAGE_NT_OPTIONAL_HDR64_MAGIC;
    pe.OptionalHeader.SizeOfImage=imageSize;
    writeMemory(base+0x100,pe);
    writeMemory(base+0xabce178,w.heap.start);
    writeMemory(base+0xabce1b0,w.heap.bytes);
    mainFiber=ConvertThreadToFiber(nullptr);
    CHECK(mainFiber);
    workerId=GetCurrentThreadId();
    w.handset(car); mobile=true;
    buildStamp=10;
    auto asi=start();
    CHECK(waited==5000 && frame.calls.empty()); stop(asi);
    buildStamp=stamp;
    noNatives=true;
    asi=start();
    CHECK(waited==5000 && frame.calls.empty()); stop(asi);
    noNatives=false;
    // With no actual game type registry the default must stay native-only.
    asi=start();
    CHECK(frame.calls.empty());
    tick(); CHECK(frame.calls.empty());
    stop(asi);
    CHECK(WritePrivateProfileStringW(L"VehiclePreview",L"NativeUI",L"0",conf.c_str()));
    asi=start();
    CHECK(frame.contains(L"Progen Emerus") && frame.contains(L"8,3") && frame.contains(L"SCOOTER BROS"));
    if (!realImages) {
        for (int j=0;j<100 && !frame.contains(L"Kein Bild");++j) {Sleep(5);tick();}
        CHECK(frame.contains(L"Kein Bild") && frame.image()<0);
    }
    settle(realImages);
    CHECK(frame.contains(L"Tempo") && frame.contains(L"03 / 12"));
    CHECK(frame.contains(L"Aktuell") && frame.contains(L"Sanchez") && frame.contains(L"C / R3"));
    CHECK(frame.contains(L"+4,4") && frame.contains(L"-4,3") && frame.contains(L"+313") && frame.contains(L"-505"));
    const auto left=frame;
    CHECK(frame.calls.front().x<.1f);
    if (realImages) {
        CHECK(frame.image()==0); // zero is a valid ViceHook texture
        CHECK(frame.files.front().ends_with(L"BB19B32E7E3EE2F5.bmp"));
    }
    cKey=true; tick();
    CHECK(frame.contains(L"Sitzplätze") && frame.contains(L"2021") && frame.contains(L"2014") && !frame.contains(L"Tempo"));
    tick(); CHECK(frame.contains(L"Baujahr"));
    cKey=false; tick();
    const auto specsFrame=frame;
    r3=true; tick(); CHECK(frame.contains(L"Tempo") && !frame.contains(L"Sitzplätze"));
    r3=false; leaving=true; tick();
    CHECK(!frame.contains(L"Aktuell") && !frame.contains(L"+4,4") && !frame.contains(L"+313"));
    inCar=false; leaving=false; tick();
    CHECK(!frame.contains(L"Zuletzt") && !frame.contains(L"+4,4") && frame.contains(L"Tempo"));
    cKey=true; tick();
    CHECK(frame.contains(L"2021") && !frame.contains(L"2014"));
    cKey=false; tick(); cKey=true; tick(); cKey=false;
    inCar=true; owned=0; tick();
    CHECK(frame.contains(L"Aktuell") && frame.contains(L"+4,4") && frame.contains(L"+313"));
    auto standout=vehicle(emerus,purple);
    standout.nameA=0x001a61f6; standout.nameB=0xe92237df;
    w.handset(standout,4);
    tick();
    CHECK(frame.image()<0 && frame.contains(L"Purple Drank") && frame.contains(L"8,8") && frame.contains(L"Turbo Beast"));
    settle(realImages);
    if (realImages) CHECK(frame.files.at(frame.image()).ends_with(L"1ACC573C6FADCA85.bmp"));
    CHECK(!frame.contains(L"+313") && frame.contains(L"+4,6") && frame.contains(L"+3,6"));
    inCar=false; tick(); owned=rider; inCar=true;
    w.handset(bike); tick(); CHECK(!frame.contains(L"Aktuell"));
    w.handset(vehicle(sanchez,rider+1)); tick();
    CHECK(frame.contains(L"Aktuell") && frame.contains(L"="));
    for (int j=0;j<180;++j) {
        w.handset(j%2 ? car : bike);
        tick();
        CHECK(frame.contains(j%2 ? L"Emerus" : L"Sanchez"));
        if (realImages && frame.image()>=0) CHECK(frame.files.at(frame.image()).ends_with(j%2 ?
            L"BB19B32E7E3EE2F5.bmp" : L"D3BCC902CB930EAF.bmp"));
    }
    w.put(w.page+16,servicePage); tick(); CHECK(frame.contains(L"SERVICE"));
    w.put(w.page+16,namePart); cKey=true; tick();
    CHECK(frame.contains(L"UMBENENNEN") && !frame.contains(L"C / R3") && !frame.contains(L"Baujahr"));
    cKey=false;
    w.put(w.page+16,0x3dae7908u); tick(); CHECK(frame.calls.empty());
    w.put(w.app+8,0u); mobile=false; tick(); CHECK(frame.calls.empty());
    driveKey=emerus; owned=road;
    w.garage(bike);
    const auto untouched=w.bytes;
    settle(realImages);
    CHECK(w.bytes==untouched);
    CHECK(frame.contains(L"Sanchez") && frame.contains(L"Lucia") && frame.contains(L"11.750 $") && frame.contains(L"Street Racer"));
    CHECK(frame.calls.front().x>.6f);
    if (realImages) {
        CHECK(frame.files.at(frame.image()).ends_with(L"D3BCC902CB930EAF.bmp"));
        samples(left,specsFrame,frame);
    }
    CHECK(frame.contains(L"Aktuell") && frame.contains(L"-4,4") && frame.contains(L"+4,3"));
    r3=true; tick(); CHECK(frame.contains(L"Baujahr") && frame.contains(L"11.750 $")); r3=false;
    w.put(w.shop+0x140,bike.id); tick(); CHECK(frame.contains(L"Sanchez"));
    w.put(w.display+8,emptyRow); tick(); CHECK(frame.calls.empty());
    w.garage(car);
    tick(); CHECK(frame.contains(L"Progen Emerus") && !frame.contains(L"Aktuell") && frame.contains(L"Tempo"));
    w.put(w.pres+0x60,rider); tick(); CHECK(frame.calls.empty());
    w.garage(bike); w.put(w.callback+0x18+0x14,1u); tick();
    CHECK(frame.contains(L"Beschlagnahmt") && !frame.contains(L"11.750 $"));
    w.put(w.shop+0x118,1024u); tick(); CHECK(frame.calls.empty());
    mobile=true; currentPlayer=lucia; languageCode=0x08659ed8; driveKey=0;
    w.handset(car); tick(); CHECK(frame.contains(L"Speed") && frame.contains(L"8.3") && !frame.contains(L"Last"));
    inCar=false; driveKey=sanchez; owned=rider; tick();
    CHECK(!frame.contains(L"Last") && !frame.contains(L"+4.4"));
    inCar=true; tick(); CHECK(frame.contains(L"+4.4") && frame.contains(L"+313"));
    fading=true; tick(); CHECK(frame.calls.empty());
    fading=false; currentPlayer=39; tick(); CHECK(frame.calls.empty());
    currentPlayer=lucia; tick(); CHECK(frame.contains(L"Emerus"));
    buildStamp=0; tick(); CHECK(waited==5000 && frame.calls.empty());
    stop(asi);
    // Check an explicit language and a partial user file through the actual DLL.
    // Keep the host game language German and use only the isolated simulation path.
    const auto texts=conf.parent_path()/L"Localization"/L"VehiclePreview";
    fs::create_directories(texts);
    fs::copy_file(L"locales/ja.ini",texts/L"ja.ini",fs::copy_options::overwrite_existing);
    std::ofstream(texts/L"custom.ini",std::ios::binary)<<"[Text]\nSpeed=Snelheid\nAcceleration=~bad~\n";
    CHECK(WritePrivateProfileStringW(L"VehiclePreview",L"Picture",L"0",conf.c_str()));
    buildStamp=stamp; currentPlayer=jason; languageCode=0x64cb58da; driveKey=0; mobile=true;
    w.handset(car);
    CHECK(WritePrivateProfileStringW(L"VehiclePreview",L"Language",L"JA-jp",conf.c_str()));
    asi=start();
    CHECK(frame.contains(L"速度") && frame.contains(L"加速") && !frame.contains(L"Tempo"));
    stop(asi);
    CHECK(WritePrivateProfileStringW(L"VehiclePreview",L"Language",L"custom",conf.c_str()));
    asi=start();
    CHECK(frame.contains(L"Snelheid") && frame.contains(L"Acceleration") && !frame.contains(L"~bad~"));
    stop(asi);
    CHECK(WritePrivateProfileStringW(L"VehiclePreview",L"Language",L"Auto",conf.c_str()));
    CHECK(WritePrivateProfileStringW(L"VehiclePreview",L"Picture",L"1",conf.c_str()));
    puts("Release ASI: Japanese override, UTF-8, partial custom translation and invalid-line fallback passed.");
    // Even old configurations must use UI-only images when left open
    // longer than the old scene creation delay. Only read natives allowed.
    CHECK(WritePrivateProfileStringW(L"VehiclePreview",L"Preview3D",L"1",conf.c_str()));
    buildStamp=stamp; currentPlayer=jason; languageCode=0x64cb58da; driveKey=0; mobile=true;
    w.handset(car);
    asi=start();
    Sleep(590); tick(); settle(realImages);
    CHECK(frame.contains(L"Emerus") && !frame.contains(L"3D"));
    oKey=true; tick(); CHECK(frame.image()<0);
    tick(); CHECK(frame.image()<0);
    oKey=false; tick(); l3=true; tick(); l3=false; settle(realImages);
    CHECK(frame.contains(L"Emerus"));
    // Explicitly test the built plugin with the pixels from the separate
    // window capture harness, if that optional test ran on this machine.
    const auto chart=fs::absolute(L"build/garage-window.bmp");
    if (realImages && fs::is_regular_file(chart)) {
        const auto own=vehicle(emerus,0x1265faaa);
        Settings s{};
        s.cache=cache/L"VehiclePreview"/L"1.0.2.1";
        const auto saved=garagePath(s,own);
        fs::create_directories(saved.parent_path());
        fs::copy_file(chart,saved,fs::copy_options::overwrite_existing);
        w.handset(own); tick();
        CHECK(frame.image()>=0 && frame.files.at(frame.image())==saved.wstring());
        w.handset(car); settle(true);
        CHECK(frame.files.at(frame.image()).ends_with(L"BB19B32E7E3EE2F5.bmp"));
        w.handset(own); tick();
        CHECK(frame.image()>=0 && frame.files.at(frame.image())==saved.wstring());
        puts("ASI selected cached fixture only for matching garage ID and model.");
    }
    w.put(w.app+8,0u); mobile=false; tick(); CHECK(frame.calls.empty());
    stop(asi);
    puts("Isolated ASI tests passed, old Preview3D=1 ignored, UI-only, no scene loader.");
    CHECK(ConvertFiberToThread());
    CHECK(VirtualFree(reinterpret_cast<void*>(base),0,MEM_RELEASE));
    printf("Isolated ASI tests passed, %s\n", realImages ? "real game pictures" : "missing store");
    return 0;
}

