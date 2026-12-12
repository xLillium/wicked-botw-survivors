@echo off
setlocal
rem Honor the user's installed SDK setup. Other builders can start in a
rem configured x64 MSVC Developer Prompt with CMake and Ninja on PATH.
if exist "%WICKED_HOME%\msvc_env.bat" goto sdk
for %%P in (cl.exe cmake.exe ninja.exe) do (
    where.exe %%P >nul 2>&1
    if errorlevel 1 (
        echo Missing %%P. See docs\BUILD.md for the x64 toolchain setup. 1>&2
        exit /b 1
    )
)
%*
exit /b %ERRORLEVEL%
:sdk
call "%WICKED_HOME%\msvc_env.bat" %*
exit /b %ERRORLEVEL%
