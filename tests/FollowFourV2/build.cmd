@echo off
setlocal
cd /d "%~dp0"
if not defined ZIG set "ZIG=zig"
if not exist "..\..\staging" mkdir "..\..\staging"
set "out=..\..\staging\CGSFollowFourV2.asi"
if exist "%out%" exit /b 1
set "flags=-target x86-windows-gnu -march=pentium4 -std=c11 -O2 -Wall -Wextra -Werror -s"
set "test=%TEMP%\CGSFollowTest-%RANDOM%-%RANDOM%.exe"
if exist "%test%" exit /b 1
"%ZIG%" cc %flags% test_v2.c -lbcrypt -o "%test%" || exit /b 1
"%test%" "D:\Games\CGSMPS\Conflict Global Terror\ConflictGlobal.exe" || exit /b 1
"%ZIG%" cc %flags% -shared follow_v2.c -lbcrypt -o "%out%" || exit /b 1
echo Built %out%
