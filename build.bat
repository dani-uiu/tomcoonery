@echo off
rem Builds Tomcoonery.exe with MinGW-w64 gcc (https://winlibs.com or MSYS2).
setlocal
if not exist build mkdir build
windres src\win\tomcoonery.rc -O coff -o build\res.o || exit /b 1
gcc %DEVFLAG% -std=c11 -Os -D_WIN32_WINNT=0x0A00 -DWINVER=0x0A00 -Wno-missing-field-initializers -flto=auto -fno-asynchronous-unwind-tables -fno-ident -Wall -Wextra -mwindows -municode -s ^
    src\win\main.c src\win\den_win.c src\win\menu_win.c src\win\save_win.c src\win\sound.c ^
    src\den.c src\menu.c src\pet.c src\acts.c src\sky.c src\rig.c src\art.c src\gfx.c src\font.c src\words.c src\save.c src\synth.c build\res.o ^
    -o Tomcoonery.exe -ldwmapi -lshcore -lwinmm -lole32 -lshell32 -luuid || exit /b 1
echo Built Tomcoonery.exe
