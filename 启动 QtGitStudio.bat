@echo off
rem ============================================================
rem  QtGitStudio launcher
rem  Adds the Qt 6.11.1 / MinGW 13.1 runtime to PATH, then starts
rem  the freshly built binary from build-win-local.
rem ============================================================
setlocal

set "QTDIR=C:\Qt\6.11.1\mingw_64"
set "MINGWDIR=C:\Qt\Tools\mingw1310_64"
set "EXE=%~dp0build-win-local\QtGitStudio.exe"

if not exist "%EXE%" (
    echo [ERROR] Build not found:
    echo         %EXE%
    echo.
    echo Build it first with:
    echo         cmake --build build-win-local --parallel
    echo.
    pause
    exit /b 1
)

if not exist "%QTDIR%\bin\Qt6Core.dll" (
    echo [ERROR] Qt runtime not found at %QTDIR%
    echo         Install Qt 6.11.1 MinGW 64-bit or edit QTDIR in this file.
    echo.
    pause
    exit /b 1
)

set "PATH=%MINGWDIR%\bin;%QTDIR%\bin;%PATH%"
start "" "%EXE%"
exit /b 0
