@echo off
setlocal
set PATH=C:\Qt\6.11.1\mingw_64\bin;C:\Qt\Tools\mingw1310_64\bin;%PATH%
cd /d "%~dp0"
echo Tree Manager App
echo.
start "" /B "%~dp0build\tree-manager.exe"
goto :EOF
