@echo off
call "C:\Program Files (x86)\Microsoft Visual Studio\2019\Community\VC\Auxiliary\Build\vcvarsall.bat" x64 >nul 2>&1

if not exist bin mkdir bin

cl /O2 /W3 /GS- /nologo ^
   /D_CRT_SECURE_NO_WARNINGS ^
   src\main.c src\sound.c ^
   /Fe:bin\game.exe ^
   /link /SUBSYSTEM:WINDOWS /ENTRY:WinMainCRTStartup ^
   user32.lib gdi32.lib kernel32.lib winmm.lib

if %errorlevel% == 0 (
    echo BUILD OK -- bin\game.exe
) else (
    echo BUILD FAILED
)
