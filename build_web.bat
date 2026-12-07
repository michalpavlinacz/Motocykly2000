@echo off
setlocal

if not defined EMSDK_PATH set "EMSDK_PATH=C:\raylib\emsdk"
if not defined RAYLIB_SRC set "RAYLIB_SRC=C:\raylib\raylib\src"
set "OUT_DIR=dist\web"

if not exist "%EMSDK_PATH%\emsdk_env.bat" (
    echo [CHYBA] Nenalezen emsdk_env.bat v "%EMSDK_PATH%". Nastavte EMSDK_PATH.
    exit /b 1
)

if not exist "%RAYLIB_SRC%\libraylib.web.a" (
    echo [CHYBA] Nenalezen "%RAYLIB_SRC%\libraylib.web.a". Nastavte RAYLIB_SRC.
    exit /b 1
)

call "%EMSDK_PATH%\emsdk_env.bat" >nul
if errorlevel 1 exit /b 1

if not exist "%OUT_DIR%" mkdir "%OUT_DIR%"

echo Kompiluji Motocykly 2000 pro WebAssembly...
call em++ src\main.cpp src\assets.cpp src\audio.cpp src\moto.cpp src\ui.cpp src\race.cpp src\screens.cpp ^
    -o "%OUT_DIR%\index.html" ^
    -std=c++17 -O2 -Wall ^
    -DPLATFORM_WEB ^
    -I"%RAYLIB_SRC%" ^
    "%RAYLIB_SRC%\libraylib.web.a" ^
    -s USE_GLFW=3 ^
    -s ALLOW_MEMORY_GROWTH=1 ^
    --preload-file data@data ^
    --shell-file web\shell.html

if errorlevel 1 (
    echo [CHYBA] Kompilace selhala.
    exit /b 1
)

echo.
echo Hotovo! Soubory byly vygenerovany do "%OUT_DIR%".
echo Pro lokalni spusteni pouzijte napriklad:
echo   python -m http.server 8000 -d "%OUT_DIR%"
echo a otevrete http://localhost:8000
