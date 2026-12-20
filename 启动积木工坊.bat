@echo off
chcp 65001 >nul
cd /d "%~dp0code"
if not exist build\box_gui.exe call build.bat
if not exist build\box_gui.exe goto fail
build\box_gui.exe --open
:fail
pause
