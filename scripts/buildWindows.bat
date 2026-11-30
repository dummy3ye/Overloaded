@echo off
cd /d "%~dp0\.."

set "BUILD_DIR=build"
for %%I in (.) do set "ROOT_NAME=%%~nxI"
if exist "build\CMakeCache.txt" (
    findstr /i /c:"CMAKE_HOME_DIRECTORY:INTERNAL=%CD%" "build\CMakeCache.txt" >nul
    if errorlevel 1 set "BUILD_DIR=build-%ROOT_NAME%"
)

cmake -S . -B "%BUILD_DIR%" -DCMAKE_BUILD_TYPE=Release
if errorlevel 1 exit /b %errorlevel%
cmake --build "%BUILD_DIR%" --config Release
