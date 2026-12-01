@echo off
setlocal
set "APP_ROOT=%~dp0"
set "APP_EXE=%APP_ROOT%build\qt-phase1\pbl2_gui.exe"
if not exist "%APP_EXE%" (
    echo Chua tim thay %APP_EXE%. Hay build lai giao dien.
    exit /b 1
)
if not defined PBL2_DATA_DIR set "PBL2_DATA_DIR=%APP_ROOT%data"
if not exist "%PBL2_DATA_DIR%\" (
    echo Khong tim thay thu muc du lieu: %PBL2_DATA_DIR%
    exit /b 1
)
if not defined QTDIR set "QTDIR=C:\Qt\6.11.2\mingw_64"
if not exist "%QTDIR%\bin\Qt6Core.dll" (
    echo Khong tim thay Qt runtime tai %QTDIR%\bin
    exit /b 1
)
set "PATH=%QTDIR%\bin;C:\Qt\Tools\mingw1310_64\bin;%PATH%"
cd /d "%APP_ROOT%"
"%APP_EXE%"
exit /b %ERRORLEVEL%
