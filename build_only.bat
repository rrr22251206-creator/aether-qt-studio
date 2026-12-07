@echo off
chcp 65001 >nul
set "PATH=C:\Qt\5.9.9\mingw53_32\bin;C:\Qt\Tools\mingw530_32\bin;C:\Windows\System32;C:\Windows"

if not exist "%~dp0build" mkdir "%~dp0build"
pushd "%~dp0build"

qmake.exe "..\AetherQtStudio.pro" "CONFIG+=release"
if errorlevel 1 goto :err

mingw32-make.exe -j8 -f Makefile.Release
if errorlevel 1 goto :err

if not exist "%~dp0dist" mkdir "%~dp0dist"
copy /Y "release\AetherQtStudio.exe" "%~dp0dist\AetherQtStudio.exe" >nul
if errorlevel 1 goto :err

windeployqt.exe --release --no-translations --no-angle --no-opengl-sw "%~dp0dist\AetherQtStudio.exe"
if errorlevel 1 goto :err

popd
echo Build succeeded!
exit /b 0

:err
popd
echo Build failed!
exit /b 1
