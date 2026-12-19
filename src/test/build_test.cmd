@echo off
rem Builds the stand-in vise_core.dll and fake_host.exe, which drives
rem PhoneWallpaper.asi the way VISE does. Then run, from this folder:
rem   fake_host.exe ..\..\PhoneWallpaper.asi <picture.png> <photo.jpg, 960x536> <empty scratch folder>
setlocal enabledelayedexpansion
cd /d "%~dp0"
set "VSWHERE=%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe"
for /f "usebackq delims=" %%i in (`call "!VSWHERE!" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath`) do set "VS_PATH=%%i"
call "%VS_PATH%\VC\Auxiliary\Build\vcvars64.bat" >nul 2>&1 || exit /b 1
set FLAGS=/nologo /std:c++17 /O2 /EHsc /MT /W4 /utf-8 /I ..\include
cl %FLAGS% /LD fake_core.cpp /Fe:vise_core.dll /link /DLL || exit /b 1
cl %FLAGS% fake_host.cpp /Fe:fake_host.exe || exit /b 1
del /q *.obj *.exp *.lib 2>nul
