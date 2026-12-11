@echo off
setlocal EnableExtensions
cd /d "%~dp0"

set "WC=%~dp0..\.."
for %%I in ("%WC%") do set "WC=%%~fI"

REM Sibling ForgeLab layout (try common variants)
set "FL="
if exist "%~dp0..\..\..\ForgeLab\ForgeLab\plugin\flpluginsdk.h" set "FL=%~dp0..\..\..\ForgeLab\ForgeLab"
if not defined FL if exist "%~dp0..\..\..\ForgeLab\plugin\flpluginsdk.h" set "FL=%~dp0..\..\..\ForgeLab"
if defined FL for %%I in ("%FL%") do set "FL=%%~fI"
if not defined FL (
  echo ERROR: ForgeLab SDK missing ^(expect sibling ..\..\..\ForgeLab[/ForgeLab]/plugin\flpluginsdk.h^)
  exit /b 1
)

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

cl /nologo /LD /MD /O2 /W3 /utf-8 /DWC_STATIC /I "%WC%\include" /I "%FL%\plugin" ^
  wc_pe_plugin.c ^
  /link /DEF:wc_pe_plugin.def user32.lib ucrt.lib msvcrt.lib ^
  "%LIBDIR%\WindowCommon_static.lib" "%PELIB%" ^
  /OUT:WindowCommonPe.dp64
if errorlevel 1 exit /b 1
copy /Y WindowCommonPe.dp64 WindowCommonPe.dll >nul

set "FLBIN=%FL%\bin\plugins"
if exist "%FL%\bin" (
  if not exist "%FLBIN%" mkdir "%FLBIN%"
  copy /Y WindowCommonPe.dll "%FLBIN%\WindowCommonPe.dll" >nul
  echo Installed %FLBIN%\WindowCommonPe.dll
)
echo Built %cd%\WindowCommonPe.dll
