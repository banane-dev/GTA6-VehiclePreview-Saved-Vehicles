@echo off
for /f "tokens=*" %%I in ('"%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath') do set "DEV=%%I"
if not defined DEV exit /b 1
call "%DEV%\VC\Auxiliary\Build\vcvars64.bat" >nul || exit /b 1
set "CXX=/nologo /std:c++20 /utf-8 /permissive- /W4 /WX /O2 /MT /EHsc /guard:cf /Ithird_party\kerosene /Isrc /Ibuild /Fobuild\"
set "LFLAGS=/INCREMENTAL:NO /DYNAMICBASE /NXCOMPAT /GUARD:CF /OPT:REF /OPT:ICF /Brepro"
if not exist build mkdir build
cl %CXX% /c third_party\kerosene\ttpf.cpp || exit /b 1
