@echo off
rem Builds Poolfessional.asi and runs the tests. Needs Visual Studio 2022 (or its Build Tools) with the C++ tools.
rem   build.bat        plugin and tests
rem   build.bat mod    plugin only
setlocal
cd /d "%~dp0"
if not defined VCToolsInstallDir (
  for /f "usebackq delims=" %%i in (`"%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath`) do call "%%i\VC\Auxiliary\Build\vcvars64.bat" >nul
)
if not exist obj mkdir obj
if not exist obj\test\plugins mkdir obj\test\plugins
set F=/nologo /std:c++17 /O2 /EHsc /MT /utf-8 /W3 /D_CRT_SECURE_NO_WARNINGS /Isdk /Isrc
rc /nologo /Isrc /fo obj\plugin.res src\plugin.rc || exit /b 1
cl %F% /LD src\plugin.cpp obj\plugin.res /Foobj\ /Fe:Poolfessional.asi /link /NOLOGO /IMPLIB:obj\plugin.lib user32.lib gdi32.lib || exit /b 1
if "%1"=="mod" exit /b 0
cl %F% /LD test\fake_input.cpp /Foobj\ /Fe:obj\test\xinput1_4.dll /link /NOLOGO /IMPLIB:obj\input.lib user32.lib || exit /b 1
cl %F% /LD test\fake_sdl.cpp /Foobj\ /Fe:obj\test\SDL3.dll /link /NOLOGO /IMPLIB:obj\sdl.lib || exit /b 1
cl %F% test\test.cpp /Foobj\ /Fe:obj\test\test.exe /link /NOLOGO user32.lib gdi32.lib || exit /b 1
copy /y Poolfessional.asi obj\test\plugins\ >nul
obj\test\test.exe
