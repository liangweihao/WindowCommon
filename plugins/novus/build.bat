@echo off
setlocal
set "WC=%~dp0..\.."
set "ROOT=%~dp0..\..\..\NovusDbg"

REM Resolve MSVC env first (needed for Ninja+cl)
call "E:\VS\BuildTools\VC\Auxiliary\Build\vcvars64.bat" 2>nul
if errorlevel 1 call "C:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools\VC\Auxiliary\Build\vcvars64.bat" 2>nul
if errorlevel 1 call "C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars64.bat"
if errorlevel 1 (
  echo ERROR: vcvars64.bat not found
  exit /b 1
)

if not exist "%ROOT%\src\dbg\_plugins.h" (
  echo ERROR: NovusDbg missing at %ROOT%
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
  echo Building WindowCommon_static with Ninja...
  set "PATH=E:\VS\BuildTools\Common7\IDE\CommonExtensions\Microsoft\CMake\Ninja;E:\code\cmake\bin;%PATH%"
  cmake -S "%WC%" -B "%WC%\build" -G Ninja -DCMAKE_BUILD_TYPE=Release || exit /b 1
  cmake --build "%WC%\build" || exit /b 1
  set "LIBDIR=%WC%\build"
  set "PELIB=%WC%\build\third_party\pe-parse\pe-parser-library\pe-parse.lib"
)

if not exist "%LIBDIR%\WindowCommon_static.lib" (
  echo ERROR: WindowCommon_static.lib missing under %LIBDIR%
  exit /b 1
)
if not exist "%PELIB%" (
  echo ERROR: pe-parse.lib missing at %PELIB%
  exit /b 1
)

cd /d "%~dp0"
if not exist "%ROOT%\bin\x64\plugins" mkdir "%ROOT%\bin\x64\plugins"

cl /nologo /LD /MD /EHsc /O2 /W3 /utf-8 /DWC_STATIC ^
  /I "%WC%\include" /I "%ROOT%\src\dbg" /I "%ROOT%\src\bridge" ^
  wc_pe_plugin.cpp ^
  /link /LIBPATH:"%ROOT%\bin\x64" novus64.lib novusbridge64.lib ^
  "%LIBDIR%\WindowCommon_static.lib" "%PELIB%" ^
  /OUT:"%ROOT%\bin\x64\plugins\WindowCommonPe.np64"
if errorlevel 1 exit /b 1
echo installed %ROOT%\bin\x64\plugins\WindowCommonPe.np64
