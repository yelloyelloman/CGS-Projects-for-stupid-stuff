@echo off
setlocal
cd /d "%~dp0"
if not defined ZIG set "ZIG=zig"
set "dir=..\..\staging\Phase9B\candidate2"
if not exist "%dir%" mkdir "%dir%"
set "out=%dir%\CGSAdvanceFour.asi"
if exist "%out%" exit /b 1
set "flags=-target x86-windows-gnu -march=pentium4 -std=c11 -O2 -Wall -Wextra -Werror -s"
set "test=%TEMP%\CGSAdvanceFour-%RANDOM%-%RANDOM%.exe"
if exist "%test%" exit /b 1
"%ZIG%" cc %flags% test.c -lbcrypt -o "%test%" || exit /b 1
"%test%" || exit /b 1
"%ZIG%" cc %flags% -shared orders.c -lbcrypt -o "%out%" || exit /b 1
echo Built %out%
