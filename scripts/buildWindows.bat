@echo off
cd /d "%~dp0\.."

set "BUILD_DIR=build"
set "GENERATOR="
set "OPEN_VS=0"

:parse
if "%~1"=="" goto done
if /I "%~1"=="--vs" (
    set "OPEN_VS=1"
    shift
    goto parse
)
if /I "%~1"=="--generator" (
    set "GENERATOR=%~2"
    shift
    shift
    goto parse
)
shift
goto parse

:done

if "%GENERATOR%"=="" set "GENERATOR=Visual Studio 17 2022"

if exist "build\CMakeCache.txt" (
    findstr /i /c:"CMAKE_HOME_DIRECTORY:INTERNAL=%CD%" "build\CMakeCache.txt" >nul
    if errorlevel 1 set "BUILD_DIR=build-%cd:~-12%"
)

cmake -S . -B "%BUILD_DIR%" -G "%GENERATOR%" -DCMAKE_BUILD_TYPE=Release
if errorlevel 1 exit /b %errorlevel%

if "%OPEN_VS%"=="1" (
    start "" "%BUILD_DIR%\Overloaded.sln"
    exit /b 0
)

cmake --build "%BUILD_DIR%" --config Release
