@echo off
setlocal
rem Sibling: <root>\NovusDbg  <root>\WindowCommon
set "WC=%~dp0..\.."
set "ROOT=%~dp0..\..\..\NovusDbg"
if not exist "%ROOT%\src\dbg\_plugins.h" (
  echo ERROR: NovusDbg not found at "%ROOT%"
  exit /b 1
)

call "C:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools\VC\Auxiliary\Build\vcvars64.bat" 2>nul
if errorlevel 1 call "C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars64.bat"
if errorlevel 1 (
  echo ERROR: vcvars64.bat not found
  exit /b 1
)

cd /d "%~dp0"
if not exist "%ROOT%\bin\x64\plugins" mkdir "%ROOT%\bin\x64\plugins"

cl /nologo /LD /EHsc /O2 /W3 /utf-8 /DWC_STATIC ^
  /I "%WC%\include" /I "%ROOT%\src\dbg" /I "%ROOT%\src\bridge" ^
  wc_pe_plugin.cpp "%WC%\src\wc_pe.c" ^
  /link /LIBPATH:"%ROOT%\bin\x64" novus64.lib novusbridge64.lib ^
  /OUT:"%ROOT%\bin\x64\plugins\WindowCommonPe.np64"
if errorlevel 1 exit /b 1
echo installed %ROOT%\bin\x64\plugins\WindowCommonPe.np64
