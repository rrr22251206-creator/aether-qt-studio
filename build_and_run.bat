@echo off
chcp 65001 >nul
echo [1/3] Configuring Qt 5.9.9 + MinGW 5.3 environment...
set "PATH=C:\Qt\5.9.9\mingw53_32\bin;C:\Qt\Tools\mingw530_32\bin;C:\Windows\System32;C:\Windows"

if not exist "%~dp0build" mkdir "%~dp0build"
pushd "%~dp0build"

echo [2/3] Compiling AetherQtStudio (Release)...
qmake.exe "..\AetherQtStudio.pro" "CONFIG+=release"
if errorlevel 1 goto :err
mingw32-make.exe -j8 -f Makefile.Release
if errorlevel 1 goto :err

if not exist "%~dp0dist" mkdir "%~dp0dist"
copy /Y "release\AetherQtStudio.exe" "%~dp0dist\AetherQtStudio.exe" >nul
windeployqt.exe --release --no-translations --no-angle --no-opengl-sw "%~dp0dist\AetherQtStudio.exe" >nul

popd
echo [3/3] Launching AetherQtStudio.exe...
start "" "%~dp0dist\AetherQtStudio.exe"
exit /b 0

:err
popd
echo Build failed!
pause
exit /b 1
