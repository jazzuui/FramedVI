@echo off
rem Builds FramedVI.asi (a VISE native plugin) and framedvi_test.exe
rem (a console test of the parts that need no game) beside this script.
rem framedvi.cpp is the plugin; imported_photos.cpp its Imported Photos album.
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
set LIBS=windowscodecs.lib ole32.lib shell32.lib shlwapi.lib user32.lib

cl %FLAGS% /c /Fo:imported_photos.obj imported_photos.cpp || exit /b 1
cl %FLAGS% /DFRAMEDVI_TEST /Fo:framedvi_test.obj framedvi.cpp imported_photos.obj /Fe:framedvi_test.exe /link %LIBS% gdi32.lib xinput.lib || exit /b 1
cl %FLAGS% /LD /Fo:framedvi.obj framedvi.cpp imported_photos.obj /Fe:FramedVI.asi /link /DLL %LIBS% || exit /b 1
del /q *.obj *.exp *.lib 2>nul
echo Built FramedVI.asi and framedvi_test.exe
