@echo off
setlocal
cd /d "%~dp0"
call build.cmd "%~1" || exit /b 1
call toolchain.cmd || exit /b 1
cl %CXX% tests\capture.cpp user32.lib gdi32.lib /Fe:build\capture-test.exe /link %LFLAGS% || exit /b 1
build\capture-test.exe || exit /b 1

