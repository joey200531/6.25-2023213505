@echo off
setlocal

set SCRIPT_DIR=%~dp0
set PATH=C:\Qt\Tools\mingw1310_64\bin;C:\Qt\Tools\Ninja;C:\Qt\Tools\CMake_64\bin;%PATH%
set CMAKE=cmake.exe
set BUILD_DIR=%SCRIPT_DIR%build

REM Default to Debug if no argument
set BUILD_TYPE=%1
if "%BUILD_TYPE%"=="" set BUILD_TYPE=Debug

echo =============================================
echo   Tree Manager Builder - %BUILD_TYPE%
echo =============================================
echo.

echo [1/2] Configuring CMake...
%CMAKE% -B "%BUILD_DIR%" -G Ninja ^
    -DCMAKE_PREFIX_PATH=C:\Qt\6.11.1\mingw_64 ^
    -DCMAKE_C_COMPILER=C:\Qt\Tools\mingw1310_64\bin\gcc.exe ^
    -DCMAKE_CXX_COMPILER=C:\Qt\Tools\mingw1310_64\bin\g++.exe ^
    -DCMAKE_MAKE_PROGRAM=ninja.exe ^
    -DCMAKE_BUILD_TYPE=%BUILD_TYPE% ^
    -DCMAKE_EXPORT_COMPILE_COMMANDS=ON
if %errorlevel% neq 0 (
    echo CMake configuration failed!
    exit /b %errorlevel%
)

echo.
echo [2/2] Building...
%CMAKE% --build "%BUILD_DIR%" --config %BUILD_TYPE% --parallel 8
if %errorlevel% neq 0 (
    echo Build failed!
    exit /b %errorlevel%
)

echo.
echo Build succeeded. Output: %BUILD_DIR%\tree-manager.exe
