
@echo off
setlocal

for %%I in ("%~dp0.") do set "APP_ROOT=%%~fI"

if not defined PBL2_DATA_DIR set "PBL2_DATA_DIR=%APP_ROOT%\data"
if not defined QTDIR set "QTDIR=C:\Qt\6.11.2\mingw_64"
if not defined PBL2_MINGW set "PBL2_MINGW=C:\Qt\Tools\mingw1310_64"

if not exist "%PBL2_DATA_DIR%\" (
    echo Khong tim thay thu muc du lieu: %PBL2_DATA_DIR%
    exit /b 1
)

for %%F in (users role_permissions movies rooms seats showtimes members pricing invoices tickets) do (
    if not exist "%PBL2_DATA_DIR%\%%F.txt" (
        echo Thieu du lieu ung dung: %PBL2_DATA_DIR%\%%F.txt
        exit /b 1
    )
)

if not exist "%QTDIR%\bin\Qt6Core.dll" (
    echo Khong tim thay Qt runtime tai %QTDIR%\bin
    exit /b 1
)

if not exist "%PBL2_MINGW%\bin\g++.exe" (
    echo Khong tim thay trinh bien dich C++.
    exit /b 1
)

set "PATH=%QTDIR%\bin;%PBL2_MINGW%\bin;%PATH%"

rem Tim CMake
if not defined PBL2_CMAKE set "PBL2_CMAKE=C:\Qt\Tools\CMake_64\bin\cmake.exe"

if not exist "%PBL2_CMAKE%" (
    set "PBL2_CMAKE="
    for /f "delims=" %%I in ('where.exe cmake.exe 2^>nul') do (
        if not defined PBL2_CMAKE set "PBL2_CMAKE=%%I"
    )
)

if not defined PBL2_CMAKE (
    echo Khong tim thay CMake.
    exit /b 1
)

rem Tim Ninja
if not defined PBL2_NINJA set "PBL2_NINJA=C:\Qt\Tools\Ninja\ninja.exe"

if not exist "%PBL2_NINJA%" (
    set "PBL2_NINJA="
    for /f "delims=" %%I in ('where.exe ninja.exe 2^>nul') do (
        if not defined PBL2_NINJA set "PBL2_NINJA=%%I"
    )
)

rem Chon build generator
if defined PBL2_NINJA (
    set "GENERATOR=Ninja"
    set "MAKE_PROGRAM=%PBL2_NINJA%"
    set "BUILD_DIR=%APP_ROOT%\build\qt-app"
) else (
    set "GENERATOR=MinGW Makefiles"
    set "MAKE_PROGRAM=%PBL2_MINGW%\bin\mingw32-make.exe"
    set "BUILD_DIR=%APP_ROOT%\build\qt-app-mingw"
)

if not exist "%MAKE_PROGRAM%" (
    echo Khong tim thay cong cu build: %MAKE_PROGRAM%
    exit /b 1
)

set "APP_EXE=%BUILD_DIR%\pbl2_gui.exe"

echo CMake: %PBL2_CMAKE%
echo Generator: %GENERATOR%
echo Qt: %QTDIR%
echo MinGW: %PBL2_MINGW%

cd /d "%APP_ROOT%"

"%PBL2_CMAKE%" -S "%APP_ROOT%" -B "%BUILD_DIR%" ^
    -G "%GENERATOR%" ^
    -DCMAKE_PREFIX_PATH="%QTDIR%" ^
    -DCMAKE_CXX_COMPILER="%PBL2_MINGW%\bin\g++.exe" ^
    -DCMAKE_MAKE_PROGRAM="%MAKE_PROGRAM%" ^
    -DBUILD_TESTING=ON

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
