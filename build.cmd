@echo off
setlocal
cd /d "%~dp0"
call toolchain.cmd || exit /b 1
set "MH=third_party\minhook\src"
cl /nologo /c /O2 /MT /guard:cf /Fobuild\ %MH%\buffer.c %MH%\hook.c %MH%\trampoline.c %MH%\hde\hde64.c || exit /b 1
set "MHLIB=build\buffer.obj build\hook.obj build\trampoline.obj build\hde64.obj"
python tools\locales.py || exit /b 1
rc.exe /nologo /fo build\version.res src\version.rc || exit /b 1
cl %CXX% /c src\car_photo.cpp || exit /b 1
lib /nologo /machine:x64 /def:src\vicehook.def /out:build\host_api.lib || exit /b 1
cl %CXX% /LD src\plugin.cpp build\host_api.lib build\car_photo.obj build\ttpf.obj %MHLIB% build\version.res user32.lib /link /IMPLIB:build\VehiclePreview.lib /OUT:build\VehiclePreview.asi %LFLAGS% || exit /b 1
cl %CXX% tests\check.cpp build\ttpf.obj /Fe:build\check.exe /link %LFLAGS% || exit /b 1
build\check.exe || exit /b 1
cl %CXX% tests\native.cpp %MHLIB% /Fe:build\native.exe /link %LFLAGS% || exit /b 1
build\native.exe || exit /b 1
cl %CXX% tests\showroom.cpp /Fe:build\showroom.exe /link %LFLAGS% || exit /b 1
build\showroom.exe || exit /b 1
cl %CXX% tests\album.cpp user32.lib /Fe:build\album.exe /link %LFLAGS% || exit /b 1
build\album.exe || exit /b 1
cl %CXX% tests\daylight.cpp user32.lib /Fe:build\daylight.exe /link %LFLAGS% || exit /b 1
build\daylight.exe || exit /b 1
cl %CXX% tests\scaling.cpp user32.lib /Fe:build\scaling.exe /link %LFLAGS% || exit /b 1
build\scaling.exe || exit /b 1
cl %CXX% tests\garage_review.cpp user32.lib /Fe:build\garage-review.exe /link %LFLAGS% || exit /b 1
build\garage-review.exe || exit /b 1
cl %CXX% tests\studio.cpp /Fe:build\studio.exe /link %LFLAGS% || exit /b 1
build\studio.exe || exit /b 1
cl %CXX% tests\progress_sample.cpp /Fe:build\progress-sample.exe /link %LFLAGS% || exit /b 1
build\progress-sample.exe || exit /b 1
if not exist build\sim mkdir build\sim
cl %CXX% /LD tests\mock.cpp user32.lib /link /IMPLIB:build\sim\mock.lib /OUT:build\sim\ViceHook.dll %LFLAGS% || exit /b 1
cl %CXX% tests\host.cpp /Fe:build\test-host.exe /link %LFLAGS% || exit /b 1
copy /Y build\VehiclePreview.asi build\sim\VehiclePreview.asi >nul || exit /b 1
build\test-host.exe || exit /b 1
if not exist dist\mods mkdir dist\mods
copy /Y build\VehiclePreview.asi dist\mods\VehiclePreview.asi >nul || exit /b 1
python tools\locales.py --stage || exit /b 1
copy /Y src\VehiclePreview.ini dist\mods\VehiclePreview.ini >nul || exit /b 1

if "%~1"=="" exit /b 0
cl %CXX% tests\pictures.cpp build\ttpf.obj /Fe:build\pictures.exe /link %LFLAGS% || exit /b 1
build\pictures.exe "%~1" || exit /b 1
build\test-host.exe "%~1" || exit /b 1

