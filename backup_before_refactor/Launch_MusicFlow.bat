@echo off
title Launching MusicFlow...

REM Temporarily add Qt 6.12.1 and MinGW 15.1.0 runtime folders for this launch only
REM (Does not change any Windows system-wide settings)
set "PATH=C:\Qt\6.12.1\mingw_64\bin;C:\Qt\Tools\mingw1510_64\bin;%PATH%"

set "APP_EXE=%~dp0build\MusicFlow.exe"

if not exist "%APP_EXE%" (
    echo MusicFlow.exe was not found at:
    echo %APP_EXE%
    echo Please build the project first.
    pause
    exit /b 1
)

REM Launch MusicFlow without keeping a black command prompt window open
start "" "%APP_EXE%"
exit /b 0
