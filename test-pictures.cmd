@echo off
setlocal
cd /d "%~dp0"
if "%~1"=="" exit /b 2
call build.cmd "%~1"
exit /b %ERRORLEVEL%
