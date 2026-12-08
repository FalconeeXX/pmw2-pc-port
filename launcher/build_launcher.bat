@echo off
setlocal
set "TOOLCHAIN=E:\DevTools\llvm-mingw\llvm-mingw-20261117-ucrt-x86_64\bin"
set "PATH=%TOOLCHAIN%;%PATH%"
set "ROOT=E:\Games\PS2\PC-Ports\pmw2-pc"
set "SRC=%ROOT%\launcher"

echo [1/2] Compiling manifest resource...
llvm-windres "%SRC%\pmw2_launcher.rc" -O coff -o "%SRC%\pmw2_launcher.res"
if errorlevel 1 exit /b 1

echo [2/2] Building PMW2_Launcher.exe...
clang++ -std=c++20 -O2 -Wall -Wextra -mwindows -municode ^
    "%SRC%\pmw2_launcher.cpp" "%SRC%\pmw2_launcher.res" ^
    -o "%ROOT%\PMW2_Launcher.exe" ^
    -static -lcomctl32 -lcomdlg32 -lshell32 -lole32 -lgdi32 -luser32 -luxtheme
if errorlevel 1 exit /b 1

echo Built: %ROOT%\PMW2_Launcher.exe
endlocal
