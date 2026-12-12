@echo off
setlocal
cd /d "%~dp0"
if not defined WICKED_HOME set "WICKED_HOME=%USERPROFILE%\tools\WickedEngine"
set "ENV_BAT=%~dp0tools\WithMSVC.bat"
set "CONFIG=build"
set "DESKTOP=ON"
set "WILDSONG_OPTIONS="
set "STAGE=Release"
if /I "%1"=="playtest" set "STAGE=Playtest"
if /I "%1"=="sim" (
    set "CONFIG=build\simulation"
    set "DESKTOP=OFF"
)
if "%DESKTOP%"=="ON" (
    set WILDSONG_OPTIONS=-DWICKED_ROOT="%WICKED_HOME%\source" -DWILDSONG_STAGE="%STAGE%"
    powershell.exe -NoProfile -ExecutionPolicy Bypass -File tools\PrepareEngine.ps1 -WickedRoot "%WICKED_HOME%\source" -Destination "%CD%\%CONFIG%\%STAGE%"
    if errorlevel 1 exit /b 1
)
call "%ENV_BAT%" cmake -S . -B "%CONFIG%" -G Ninja -DCMAKE_BUILD_TYPE=Release -DCMAKE_CXX_COMPILER=cl -DWILDSONG_DESKTOP=%DESKTOP% %WILDSONG_OPTIONS%
if errorlevel 1 exit /b 1
call "%ENV_BAT%" cmake --build "%CONFIG%" --parallel 2
if errorlevel 1 exit /b 1
pushd "%CONFIG%"
call "%ENV_BAT%" ctest --output-on-failure
set "RESULT=%ERRORLEVEL%"
popd
exit /b %RESULT%
