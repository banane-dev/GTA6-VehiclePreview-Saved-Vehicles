@echo off
setlocal
cd /d "%~dp0"
call build.cmd || exit /b 1
python -B tools\package.py || exit /b 1
