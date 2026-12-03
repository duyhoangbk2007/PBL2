@echo off
setlocal
set "PBL2_DATA_DIR=%~dp0data\manual"
for %%F in (users role_permissions movies rooms seats showtimes members pricing invoices tickets) do (
    if not exist "%PBL2_DATA_DIR%\%%F.txt" (
        echo Thieu du lieu thu: %PBL2_DATA_DIR%\%%F.txt
        exit /b 1
    )
)
call "%~dp0..\..\Chay-PBL2.cmd"
exit /b %ERRORLEVEL%
