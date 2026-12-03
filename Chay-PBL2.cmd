@echo off
setlocal
for %%I in ("%~dp0.") do set "APP_ROOT=%%~fI"
set "BUILD_DIR=%APP_ROOT%\build\qt-app"
set "APP_EXE=%BUILD_DIR%\pbl2_gui.exe"
if not defined PBL2_DATA_DIR set "PBL2_DATA_DIR=%APP_ROOT%\data"
if not exist "%PBL2_DATA_DIR%\" (
    echo Khong tim thay thu muc du lieu: %PBL2_DATA_DIR%
    exit /b 1
)
if not defined QTDIR set "QTDIR=C:\Qt\6.11.2\mingw_64"
if not defined PBL2_CMAKE set "PBL2_CMAKE=C:\Qt\Tools\CMake_64\bin\cmake.exe"
if not defined PBL2_NINJA set "PBL2_NINJA=C:\Qt\Tools\Ninja\ninja.exe"
if not defined PBL2_MINGW set "PBL2_MINGW=C:\Qt\Tools\mingw1310_64"
if not exist "%QTDIR%\bin\Qt6Core.dll" (
    echo Khong tim thay Qt runtime tai %QTDIR%\bin
    exit /b 1
)
if not exist "%PBL2_CMAKE%" (
    echo Khong tim thay CMake: %PBL2_CMAKE%
    exit /b 1
)
if not exist "%PBL2_NINJA%" (
    echo Khong tim thay Ninja: %PBL2_NINJA%
    exit /b 1
)
if not exist "%PBL2_MINGW%\bin\g++.exe" (
    echo Khong tim thay trinh bien dich C++: %PBL2_MINGW%\bin\g++.exe
    exit /b 1
)
set "PATH=%QTDIR%\bin;%PBL2_MINGW%\bin;%PATH%"
cd /d "%APP_ROOT%"
"%PBL2_CMAKE%" -S "%APP_ROOT%" -B "%BUILD_DIR%" -G Ninja -DCMAKE_PREFIX_PATH="%QTDIR%" -DCMAKE_CXX_COMPILER="%PBL2_MINGW%\bin\g++.exe" -DCMAKE_MAKE_PROGRAM="%PBL2_NINJA%" -DBUILD_TESTING=ON
if errorlevel 1 (
    echo Cau hinh build that bai. Chua chay ung dung.
    exit /b 1
)
"%PBL2_CMAKE%" --build "%BUILD_DIR%" --target pbl2_gui
if errorlevel 1 (
    echo Build that bai. Chua chay executable cu.
    exit /b 1
)
if not exist "%APP_EXE%" (
    echo Build khong tao duoc %APP_EXE%.
    exit /b 1
)
echo Executable: %APP_EXE%
echo Du lieu: %PBL2_DATA_DIR%
if "%PBL2_BUILD_ONLY%"=="1" exit /b 0
"%APP_EXE%"
exit /b %ERRORLEVEL%
