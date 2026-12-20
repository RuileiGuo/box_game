@echo off
chcp 65001 >nul
cd /d "%~dp0"
if not exist build mkdir build
copy /y src\core.cpp main.cpp >nul
g++ -std=c++11 -O2 -Wall -Wextra -pedantic main.cpp -o build\oj.exe
if errorlevel 1 goto fail
g++ -std=c++11 -O2 -Wall -Wextra -pedantic src\game.cpp -o build\game.exe
if errorlevel 1 goto fail
g++ -std=c++11 -O2 -Wall -Wextra -pedantic src\gui.cpp -o build\box_gui.exe -lws2_32
if errorlevel 1 goto fail
echo Build complete.
exit /b 0
:fail
echo Build failed. Install MinGW-w64 and add g++ to PATH.
exit /b 1
