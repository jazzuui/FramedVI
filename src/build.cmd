@echo off
rem Builds PhoneWallpaper.asi (a VISE native plugin) and phone_wallpaper_test.exe
rem (a console test of the parts that need no game) beside this script.
rem
rem VISE_INCLUDE: folders holding vise.h and vise\game_ui.hpp (default: the
rem copies in .\include). Needs Visual Studio 2022 (or its Build Tools) with C++.
setlocal enabledelayedexpansion
cd /d "%~dp0"
if "%VISE_INCLUDE%"=="" set "VISE_INCLUDE=/I include"

set "VSWHERE=%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe"
for /f "usebackq delims=" %%i in (`call "!VSWHERE!" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath`) do set "VS_PATH=%%i"
if not defined VS_PATH (
  echo Visual Studio with C++ was not found.
  exit /b 1
)
call "%VS_PATH%\VC\Auxiliary\Build\vcvars64.bat" >nul 2>&1 || exit /b 1

set FLAGS=/nologo /std:c++17 /O2 /EHsc /MT /W4 /permissive- /utf-8 /DUNICODE /D_UNICODE %VISE_INCLUDE%
set LIBS=windowscodecs.lib ole32.lib shlwapi.lib user32.lib

cl %FLAGS% /DPHONE_WALLPAPER_TEST /Fo:phone_wallpaper_test.obj phone_wallpaper.cpp /Fe:phone_wallpaper_test.exe /link %LIBS% gdi32.lib xinput.lib || exit /b 1
cl %FLAGS% /LD /Fo:phone_wallpaper.obj phone_wallpaper.cpp /Fe:PhoneWallpaper.asi /link /DLL %LIBS% || exit /b 1
del /q *.obj *.exp *.lib 2>nul
echo Built PhoneWallpaper.asi and phone_wallpaper_test.exe
