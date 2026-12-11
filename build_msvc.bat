
@echo off
setlocal EnableExtensions
pushd "%~dp0"
if errorlevel 1 exit /b 1

rem ============================================================
rem Check MSVC build tools
rem ============================================================

where cl >nul 2>&1
if errorlevel 1 goto :no_cl

where rc >nul 2>&1
if errorlevel 1 goto :no_rc

where link >nul 2>&1
if errorlevel 1 goto :no_link

rem ============================================================
rem Check local Zlib
rem ============================================================

set "ZLIB_INCLUDE=%~dp0zlib\include"
set "ZLIB_LIB=%~dp0zlib\lib\libzs.lib"

if not exist "%ZLIB_INCLUDE%\zlib.h" goto :no_zlib_include
if not exist "%ZLIB_LIB%" goto :no_zlib_lib

rem ============================================================
rem Compile resource and embed manifest
rem ============================================================

echo.
echo [1/3] Embedding application manifest...

rc /nologo /fo OpenOSCLogoTool.res OpenOSCLogoTool.rc
if errorlevel 1 goto :rc_failed

rem ============================================================
rem Compile application
rem ============================================================

echo.
echo [2/3] Compiling OpenOSCLogoTool.cpp...

cl /nologo /c /std:c++17 /O2 /EHsc /MT /utf-8 ^
   /DUNICODE /D_UNICODE ^
   /I"%ZLIB_INCLUDE%" ^
   /Fo:OpenOSCLogoTool.obj OpenOSCLogoTool.cpp

if errorlevel 1 goto :build_failed

rem ============================================================
rem Link executable
rem ============================================================

echo.
echo [3/3] Linking OpenOSCLogoTool.exe...

link /nologo /SUBSYSTEM:WINDOWS /MANIFEST:NO ^
   OpenOSCLogoTool.obj OpenOSCLogoTool.res ^
   "%ZLIB_LIB%" ^
   ole32.lib windowscodecs.lib d2d1.lib comdlg32.lib user32.lib shell32.lib gdi32.lib ^
   /OUT:OpenOSCLogoTool.exe

if errorlevel 1 goto :build_failed

rem ============================================================
rem Build successful
rem ============================================================

echo.
echo ========================================
echo BUILD SUCCESSFUL
echo ========================================
echo Output: "%~dp0OpenOSCLogoTool.exe"
echo.

popd
exit /b 0

rem ============================================================
rem Error handlers
rem ============================================================

:no_cl
echo [ERROR] cl.exe not found.
echo Use x64 Native Tools Command Prompt for Visual Studio.
goto :fail

:no_rc
echo [ERROR] rc.exe not found.
echo Install Windows SDK.
goto :fail

:no_link
echo [ERROR] link.exe not found.
echo Use x64 Native Tools Command Prompt for Visual Studio.
goto :fail

:no_zlib_include
echo [ERROR] zlib.h not found:
echo "%ZLIB_INCLUDE%\zlib.h"
goto :fail

:no_zlib_lib
echo [ERROR] Zlib library not found:
echo "%ZLIB_LIB%"
goto :fail

:rc_failed
echo [ERROR] Resource compiler failed.
goto :fail

:build_failed
echo [ERROR] Compilation or linking failed.
goto :fail

:fail
echo.
popd
exit /b 1
