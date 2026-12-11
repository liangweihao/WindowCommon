@echo off
setlocal EnableExtensions
cd /d "%~dp0"

set "WC=%~dp0..\.."
for %%I in ("%WC%") do set "WC=%%~fI"
set "ROOT=%~dp0..\..\..\NovusDbg"
for %%I in ("%ROOT%") do set "ROOT=%%~fI"

REM Multi-machine: discover vcvars64 (override with VCVARS64)
set "VCVARS="
if defined VCVARS64 if exist "%VCVARS64%" set "VCVARS=%VCVARS64%"
if not defined VCVARS if exist "%ProgramFiles(x86)%\Microsoft Visual Studio\2022\BuildTools\VC\Auxiliary\Build\vcvars64.bat" set "VCVARS=%ProgramFiles(x86)%\Microsoft Visual Studio\2022\BuildTools\VC\Auxiliary\Build\vcvars64.bat"
if not defined VCVARS if exist "%ProgramFiles%\Microsoft Visual Studio\2022\BuildTools\VC\Auxiliary\Build\vcvars64.bat" set "VCVARS=%ProgramFiles%\Microsoft Visual Studio\2022\BuildTools\VC\Auxiliary\Build\vcvars64.bat"
if not defined VCVARS if exist "%ProgramFiles(x86)%\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars64.bat" set "VCVARS=%ProgramFiles(x86)%\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars64.bat"
if not defined VCVARS if exist "%ProgramFiles%\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars64.bat" set "VCVARS=%ProgramFiles%\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars64.bat"
if not defined VCVARS if exist "%ProgramFiles(x86)%\Microsoft Visual Studio\2022\Professional\VC\Auxiliary\Build\vcvars64.bat" set "VCVARS=%ProgramFiles(x86)%\Microsoft Visual Studio\2022\Professional\VC\Auxiliary\Build\vcvars64.bat"
if not defined VCVARS if exist "E:\VS\BuildTools\VC\Auxiliary\Build\vcvars64.bat" set "VCVARS=E:\VS\BuildTools\VC\Auxiliary\Build\vcvars64.bat"
if not defined VCVARS (
  echo ERROR: vcvars64.bat not found. Install VS 2022 C++ workload, or set VCVARS64=full\path\vcvars64.bat
  exit /b 1
)
call "%VCVARS%" || exit /b 1

if not exist "%ROOT%\src\dbg\_plugins.h" (
  echo ERROR: NovusDbg missing at %ROOT% ^(expect sibling ..\..\..\NovusDbg^)
  exit /b 1
)

REM Prefer Ninja single-config; fall back to VS multi-config paths
set "LIBDIR="
set "PELIB="
if exist "%WC%\build\WindowCommon_static.lib" set "LIBDIR=%WC%\build"
if exist "%WC%\build\Release\WindowCommon_static.lib" set "LIBDIR=%WC%\build\Release"
if exist "%WC%\build\third_party\pe-parse\pe-parser-library\pe-parse.lib" set "PELIB=%WC%\build\third_party\pe-parse\pe-parser-library\pe-parse.lib"
if exist "%WC%\build\third_party\pe-parse\pe-parser-library\Release\pe-parse.lib" set "PELIB=%WC%\build\third_party\pe-parse\pe-parser-library\Release\pe-parse.lib"

if not defined LIBDIR (
  echo Building WindowCommon_static...
  where ninja >nul 2>&1
  if errorlevel 1 (
    REM Optional machine-specific Ninja locations — never require only one drive
    if exist "%ProgramFiles%\Microsoft Visual Studio\2022\BuildTools\Common7\IDE\CommonExtensions\Microsoft\CMake\Ninja\ninja.exe" set "PATH=%ProgramFiles%\Microsoft Visual Studio\2022\BuildTools\Common7\IDE\CommonExtensions\Microsoft\CMake\Ninja;%PATH%"
    if exist "%ProgramFiles(x86)%\Microsoft Visual Studio\2022\BuildTools\Common7\IDE\CommonExtensions\Microsoft\CMake\Ninja\ninja.exe" set "PATH=%ProgramFiles(x86)%\Microsoft Visual Studio\2022\BuildTools\Common7\IDE\CommonExtensions\Microsoft\CMake\Ninja;%PATH%"
    if exist "E:\VS\BuildTools\Common7\IDE\CommonExtensions\Microsoft\CMake\Ninja\ninja.exe" set "PATH=E:\VS\BuildTools\Common7\IDE\CommonExtensions\Microsoft\CMake\Ninja;%PATH%"
  )
  where ninja >nul 2>&1
  if not errorlevel 1 (
    cmake -S "%WC%" -B "%WC%\build" -G Ninja -DCMAKE_BUILD_TYPE=Release || exit /b 1
    cmake --build "%WC%\build" || exit /b 1
    set "LIBDIR=%WC%\build"
    set "PELIB=%WC%\build\third_party\pe-parse\pe-parser-library\pe-parse.lib"
  ) else (
    cmake -S "%WC%" -B "%WC%\build" -G "Visual Studio 17 2022" -A x64 || exit /b 1
    cmake --build "%WC%\build" --config Release || exit /b 1
    set "LIBDIR=%WC%\build\Release"
    set "PELIB=%WC%\build\third_party\pe-parse\pe-parser-library\Release\pe-parse.lib"
  )
)

if not exist "%LIBDIR%\WindowCommon_static.lib" (
  echo ERROR: WindowCommon_static.lib missing under %LIBDIR%
  exit /b 1
)
if not exist "%PELIB%" (
  echo ERROR: pe-parse.lib missing at %PELIB%
  exit /b 1
)

if not exist "%ROOT%\bin\x64\plugins" mkdir "%ROOT%\bin\x64\plugins"

cl /nologo /LD /MD /EHsc /O2 /W3 /utf-8 /DWC_STATIC ^
  /I "%WC%\include" /I "%ROOT%\src\dbg" /I "%ROOT%\src\bridge" ^
  wc_pe_plugin.cpp ^
  /link /LIBPATH:"%ROOT%\bin\x64" novus64.lib novusbridge64.lib ^
  "%LIBDIR%\WindowCommon_static.lib" "%PELIB%" ^
  /OUT:"%ROOT%\bin\x64\plugins\WindowCommonPe.np64"
if errorlevel 1 exit /b 1
echo installed %ROOT%\bin\x64\plugins\WindowCommonPe.np64
