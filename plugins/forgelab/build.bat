@echo off
setlocal
rem Sibling layout:  <root>\ForgeLab   <root>\WindowCommon
set "WC=%~dp0..\.."
set "FL=%~dp0..\..\..\ForgeLab\ForgeLab"
if not exist "%FL%\plugin\flpluginsdk.h" (
  echo ERROR: ForgeLab SDK not found at "%FL%\plugin\flpluginsdk.h"
  echo Expected relative path: ..\..\..\ForgeLab\ForgeLab from this bat.
  exit /b 1
)

call "C:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools\VC\Auxiliary\Build\vcvars64.bat" 2>nul
if errorlevel 1 call "C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars64.bat"
if errorlevel 1 (
  echo ERROR: vcvars64.bat not found
  exit /b 1
)

cd /d "%~dp0"
cl /nologo /LD /O2 /W3 /utf-8 /DWC_STATIC ^
  /I "%WC%\include" /I "%FL%\plugin" ^
  wc_pe_plugin.c "%WC%\src\wc_pe.c" ^
  /link /DEF:wc_pe_plugin.def user32.lib ^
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
echo Enable in ForgeLab Settings - Plugins if not auto-registered.
