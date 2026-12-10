@echo off
setlocal
set "WC=%~dp0..\.."
set "ROOT=%~dp0..\..\..\NovusDbg"
set "LIBDIR=%WC%\build\Release"
set "PELIB=%WC%\build\third_party\pe-parse\pe-parser-library\Release\pe-parse.lib"
if not exist "%ROOT%\src\dbg\_plugins.h" (
  echo ERROR: NovusDbg missing
  exit /b 1
)
if not exist "%LIBDIR%\WindowCommon_static.lib" (
  echo Building WindowCommon_static first...
  cmake -S "%WC%" -B "%WC%\build" -G "Visual Studio 17 2022" -A x64 || exit /b 1
  cmake --build "%WC%\build" --config Release || exit /b 1
)
if not exist "%PELIB%" (
  echo ERROR: pe-parse.lib missing at %PELIB%
  exit /b 1
)

call "C:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools\VC\Auxiliary\Build\vcvars64.bat" 2>nul
if errorlevel 1 call "C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars64.bat"
if errorlevel 1 exit /b 1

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
