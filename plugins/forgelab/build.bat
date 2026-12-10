@echo off
setlocal
set "WC=%~dp0..\.."
set "FL=%~dp0..\..\..\ForgeLab\ForgeLab"
set "LIBDIR=%WC%\build\Release"
set "PELIB=%WC%\build\third_party\pe-parse\pe-parser-library\Release\pe-parse.lib"
if not exist "%FL%\plugin\flpluginsdk.h" (
  echo ERROR: ForgeLab SDK missing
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
cl /nologo /LD /MD /O2 /W3 /utf-8 /DWC_STATIC /I "%WC%\include" /I "%FL%\plugin" ^
  wc_pe_plugin.c ^
  /link /DEF:wc_pe_plugin.def user32.lib ucrt.lib msvcrt.lib ^
  "%LIBDIR%\WindowCommon_static.lib" "%PELIB%" ^
  /OUT:WindowCommonPe.dp64
if errorlevel 1 exit /b 1
copy /Y WindowCommonPe.dp64 WindowCommonPe.dll >nul
set "FLBIN=%~dp0..\..\..\ForgeLab\ForgeLab\bin\plugins"
if exist "%~dp0..\..\..\ForgeLab\ForgeLab\bin" (
  if not exist "%FLBIN%" mkdir "%FLBIN%"
  copy /Y WindowCommonPe.dll "%FLBIN%\WindowCommonPe.dll" >nul
  echo Installed %FLBIN%\WindowCommonPe.dll
)
echo Built %cd%\WindowCommonPe.dll
