@echo off
setlocal
cd /d "%~dp0"
if not defined WICKED_HOME set "WICKED_HOME=%USERPROFILE%\tools\WickedEngine"
call "%~dp0build.bat"
if errorlevel 1 exit /b 1
call "%~dp0tools\WithMSVC.bat" powershell.exe -NoProfile -ExecutionPolicy Bypass -File tools\Package.ps1 -WickedRoot "%WICKED_HOME%\source"
exit /b %ERRORLEVEL%
