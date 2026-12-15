@echo off
rem This code is written by DeepSeek of @ahahashiren.
rem Email: ahahashiren@outlook.com
rem SPDX-License-Identifier: Apache-2.0
setlocal
chcp 65001 >nul
cd /d "%~dp0"

if not exist build mkdir build
if not exist dist mkdir dist
set "SRC=src\main.c src\window.c src\ui.c src\draw.c src\engine.c src\hotkeys.c src\keys.c"

echo [1/2] Compiling resources...
windres -I src -I assets --codepage=65001 src\app.rc -O coff -o build\app.res
if errorlevel 1 goto :failed

echo [2/2] Compiling C source...
gcc -std=c11 -O2 -Wall -Wextra -municode -mwindows -finput-charset=UTF-8 -fexec-charset=UTF-8 -Isrc %SRC% build\app.res -o build\FlatClicker.exe -static -lcomctl32 -lwinmm -lgdi32 -luser32 -lshell32
if errorlevel 1 goto :failed

copy /Y build\FlatClicker.exe "dist\极速连点器.exe" >nul
if errorlevel 1 goto :failed

echo.
echo Build OK: dist\极速连点器.exe
endlocal
exit /b 0

:failed
echo.
echo Build failed.
endlocal
exit /b 1
