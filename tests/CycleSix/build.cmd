@echo off
setlocal
cd /d "%~dp0"
if not defined ZIG set "ZIG=zig"
if not exist "..\..\staging\Phase8B" mkdir "..\..\staging\Phase8B"
set "out=..\..\staging\Phase8B\CGSControlSix.asi"
if exist "%out%" exit /b 1
set "flags=-target x86-windows-gnu -march=pentium4 -std=c11 -O2 -Wall -Wextra -Werror -s"
set "test=%TEMP%\CGSControlSixTest-%RANDOM%-%RANDOM%.exe"
if exist "%test%" exit /b 1
"%ZIG%" cc %flags% test.c -lbcrypt -o "%test%" || exit /b 1
"%test%" || exit /b 1
"%ZIG%" cc %flags% -shared control.c -lbcrypt -luser32 -o "%out%" || exit /b 1
echo Built %out%
