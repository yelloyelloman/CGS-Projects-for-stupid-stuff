@echo off
setlocal
cd /d "%~dp0"
if not defined ZIG set "ZIG=zig"
if not exist "..\..\staging" mkdir "..\..\staging"
set "out=..\..\staging\CGSAdvanceFour.asi"
if exist "%out%" exit /b 1
set "flags=-target x86-windows-gnu -march=pentium4 -std=c11 -O2 -Wall -Wextra -Werror -s"
set "test=%TEMP%\CGSFourTest-%RANDOM%-%RANDOM%.exe"
if exist "%test%" exit /b 1
"%ZIG%" cc %flags% test_four.c -lbcrypt -o "%test%" || exit /b 1
"%test%" "D:\Games\CGSMPS\Conflict Global Terror\ConflictGlobal.exe" || exit /b 1
"%ZIG%" cc %flags% -shared advance_four.c -lbcrypt -o "%out%" || exit /b 1
echo Built %out%
