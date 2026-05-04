@echo off
REM Build script for PoolSDL on Windows
REM Requires: SDL2 development library and g++ (MinGW/MSYS2)

set SDL2_DIR=%SDL2_DIR%
if not defined SDL2_DIR set SDL2_DIR=C:\Program Files\SDL\SDL2-devel-2.32.8-mingw\SDL2-2.32.8\x86_64-w64-mingw32
set SDL2_TTF_DIR=%SDL2_TTF_DIR%
if not defined SDL2_TTF_DIR set SDL2_TTF_DIR=C:\Program Files\SDL\SDL2_ttf-devel-2.24.0-mingw\SDL2_ttf-2.24.0\x86_64-w64-mingw32

REM If using vcpkg:
REM set SDL2_DIR=C:\vcpkg\installed\x64-windows
REM set SDL2_TTF_DIR=C:\vcpkg\installed\x64-windows

g++ -std=c++17 -O2 -I"%SDL2_DIR%\include" -I"%SDL2_DIR%\include\SDL2" -I"%SDL2_TTF_DIR%\include" -I"%SDL2_TTF_DIR%\include\SDL2" main.cpp -L"%SDL2_DIR%\lib" -L"%SDL2_TTF_DIR%\lib" -lSDL2 -lSDL2_ttf -o pool_sdl.exe

if %ERRORLEVEL% EQU 0 (
    echo Build successful! Run pool_sdl.exe
) else (
    echo Build failed! Make sure SDL2 and SDL2_ttf are installed.
    echo Download SDL2 from: https://github.com/libsdl-org/SDL/releases
    echo Download SDL2_ttf from: https://github.com/libsdl-org/SDL_ttf/releases
)
pause
