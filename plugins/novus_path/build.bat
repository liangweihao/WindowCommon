@echo off
setlocal EnableExtensions
cd /d "%~dp0"

set "WC=%~dp0..\.."
for %%I in ("%WC%") do set "WC=%%~fI"
set "ROOT=%~dp0..\..\..\NovusDbg"
for %%I in ("%ROOT%") do set "ROOT=%%~fI"

set "ARCH=%~1"
if "%ARCH%"=="" set "ARCH=both"

if /I "%ARCH%"=="both" (
  call "%~f0" x64 || exit /b 1
  call "%~f0" x32 || exit /b 1
  goto :eof
)
if /I not "%ARCH%"=="x64" if /I not "%ARCH%"=="x32" (
  echo usage: build.bat [both^|x64^|x32]
  exit /b 1
)

if /I "%ARCH%"=="x64" (
  set "BITS=64"
  set "CMAKE_A=x64"
  set "BDIR=%WC%\build"
  set "BIN=%ROOT%\bin\x64"
  set "LIBN=novus64.lib"
  set "LIBB=novusbridge64.lib"
  set "OUT=%ROOT%\bin\x64\plugins\WindowCommonPath.np64"
  set "VCVAR_NAME=vcvars64.bat"
) else (
  set "BITS=32"
  set "CMAKE_A=Win32"
  set "BDIR=%WC%\build32"
  set "BIN=%ROOT%\bin\x32"
  set "LIBN=novus32.lib"
  set "LIBB=novusbridge32.lib"
  set "OUT=%ROOT%\bin\x32\plugins\WindowCommonPath.np32"
  set "VCVAR_NAME=vcvars32.bat"
)

set "VCVARS="
if /I "%BITS%"=="64" if defined VCVARS64 if exist "%VCVARS64%" set "VCVARS=%VCVARS64%"
if /I "%BITS%"=="32" if defined VCVARS32 if exist "%VCVARS32%" set "VCVARS=%VCVARS32%"
if not defined VCVARS if exist "%ProgramFiles(x86)%\Microsoft Visual Studio\2022\BuildTools\VC\Auxiliary\Build\%VCVAR_NAME%" set "VCVARS=%ProgramFiles(x86)%\Microsoft Visual Studio\2022\BuildTools\VC\Auxiliary\Build\%VCVAR_NAME%"
if not defined VCVARS if exist "%ProgramFiles%\Microsoft Visual Studio\2022\BuildTools\VC\Auxiliary\Build\%VCVAR_NAME%" set "VCVARS=%ProgramFiles%\Microsoft Visual Studio\2022\BuildTools\VC\Auxiliary\Build\%VCVAR_NAME%"
if not defined VCVARS if exist "%ProgramFiles(x86)%\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\%VCVAR_NAME%" set "VCVARS=%ProgramFiles(x86)%\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\%VCVAR_NAME%"
if not defined VCVARS if exist "%ProgramFiles%\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\%VCVAR_NAME%" set "VCVARS=%ProgramFiles%\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\%VCVAR_NAME%"
if not defined VCVARS if exist "E:\VS\BuildTools\VC\Auxiliary\Build\%VCVAR_NAME%" set "VCVARS=E:\VS\BuildTools\VC\Auxiliary\Build\%VCVAR_NAME%"
set "VCVARSALL="
if not defined VCVARS if /I "%BITS%"=="32" (
  if exist "%ProgramFiles(x86)%\Microsoft Visual Studio\2022\BuildTools\VC\Auxiliary\Build\vcvarsall.bat" set "VCVARSALL=%ProgramFiles(x86)%\Microsoft Visual Studio\2022\BuildTools\VC\Auxiliary\Build\vcvarsall.bat"
  if not defined VCVARSALL if exist "E:\VS\BuildTools\VC\Auxiliary\Build\vcvarsall.bat" set "VCVARSALL=E:\VS\BuildTools\VC\Auxiliary\Build\vcvarsall.bat"
)
if not defined VCVARS if not defined VCVARSALL (
  echo ERROR: vcvars for %ARCH% not found
  exit /b 1
)
if defined VCVARS (call "%VCVARS%" || exit /b 1) else (call "%VCVARSALL%" x86 || exit /b 1)

if not exist "%ROOT%\src\dbg\_plugins.h" (
  echo ERROR: NovusDbg missing at %ROOT%
  exit /b 1
)
if not exist "%BIN%\%LIBN%" (
  echo ERROR: "%BIN%\%LIBN%" missing
  exit /b 1
)

echo === WindowCommon static %ARCH% ^(dir %BDIR%^) ===
set "PATH=E:\VS\BuildTools\Common7\IDE\CommonExtensions\Microsoft\CMake\Ninja;E:\code\cmake\bin;%PATH%"
where ninja >nul 2>&1
if not errorlevel 1 (
  if exist "%BDIR%\CMakeCache.txt" findstr /i /c:"Visual Studio" "%BDIR%\CMakeCache.txt" >nul 2>&1 && (
    echo clearing VS-configured %BDIR% for Ninja...
    rmdir /s /q "%BDIR%"
  )
  if not exist "%BDIR%\build.ninja" (
    cmake -S "%WC%" -B "%BDIR%" -G Ninja -DCMAKE_BUILD_TYPE=Release || exit /b 1
  )
  cmake --build "%BDIR%" --target WindowCommon_static || exit /b 1
  set "LIBDIR=%BDIR%"
  set "PELIB=%BDIR%\third_party\pe-parse\pe-parser-library\pe-parse.lib"
) else (
  if not exist "%BDIR%\CMakeCache.txt" (
    cmake -S "%WC%" -B "%BDIR%" -G "Visual Studio 17 2022" -A %CMAKE_A% || exit /b 1
  )
  cmake --build "%BDIR%" --config Release --target WindowCommon_static || exit /b 1
  set "LIBDIR=%BDIR%\Release"
  set "PELIB=%BDIR%\third_party\pe-parse\pe-parser-library\Release\pe-parse.lib"
)
if not exist "%LIBDIR%\WindowCommon_static.lib" if exist "%BDIR%\Release\WindowCommon_static.lib" set "LIBDIR=%BDIR%\Release"
if not exist "%PELIB%" if exist "%BDIR%\third_party\pe-parse\pe-parser-library\Release\pe-parse.lib" set "PELIB=%BDIR%\third_party\pe-parse\pe-parser-library\Release\pe-parse.lib"
if not exist "%LIBDIR%\WindowCommon_static.lib" (
  echo ERROR: WindowCommon_static.lib missing under %LIBDIR%
  exit /b 1
)
if not exist "%PELIB%" (
  echo ERROR: pe-parse.lib missing at %PELIB%
  exit /b 1
)

if not exist "%BIN%\plugins" mkdir "%BIN%\plugins"
echo === WindowCommonPath %ARCH% ===
cl /nologo /LD /MD /EHsc /O2 /W3 /utf-8 /DWC_STATIC ^
  /I "%WC%\include" /I "%ROOT%\src\dbg" /I "%ROOT%\src\bridge" ^
  wc_path_plugin.cpp ^
  /link /LIBPATH:"%BIN%" %LIBN% %LIBB% user32.lib shell32.lib ^
  "%LIBDIR%\WindowCommon_static.lib" "%PELIB%" ^
  /OUT:"%OUT%"
if errorlevel 1 exit /b 1
echo installed %OUT%
