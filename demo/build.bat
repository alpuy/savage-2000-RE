@echo off
rem Build with Microsoft Visual C++ 6.0 (or a later 32-bit MSVC).
rem Run from this directory in a command prompt where cl.exe is in PATH.

cl /nologo /O2 /W3 /EHsc /D_CRT_SECURE_NO_WARNINGS /Fe:tl_test.exe ^
    src\main.cpp src\app.cpp src\hud.cpp src\render.cpp src\scene.cpp src\tl_sw.cpp ^
    opengl32.lib gdi32.lib user32.lib /link /SUBSYSTEM:WINDOWS

if errorlevel 1 pause
