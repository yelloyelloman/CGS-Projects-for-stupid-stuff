@echo off
setlocal
cd /d "%~dp0"
if not defined ZIG set "ZIG=zig"
set "dir=..\..\staging\Phase10A"
if not exist "%dir%" mkdir "%dir%"
set "out=%dir%\CGSSquadMenu.asi"
if exist "%out%" exit /b 1
set "flags=-target x86-windows-gnu -march=pentium4 -std=c11 -O2 -Wall -Wextra -Werror -s"
set "tmp=%TEMP%\CGSMenu-%RANDOM%-%RANDOM%"
mkdir "%tmp%" || exit /b 1
"%ZIG%" cc %flags% test.c -ld3d9 -luser32 -lbcrypt -o "%tmp%\test.exe" || exit /b 1
pushd "%tmp%" || exit /b 1
test.exe || exit /b 1
popd
"%ZIG%" cc %flags% -shared menu.c -luser32 -lbcrypt -o "%out%" || exit /b 1
echo Built %out%
