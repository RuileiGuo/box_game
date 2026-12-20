#!/bin/sh
set -eu
cd "$(dirname "$0")"
mkdir -p build
CXX=${CXX:-c++}
cp src/core.cpp main.cpp
"$CXX" -std=c++11 -O2 -Wall -Wextra -pedantic main.cpp -o build/oj
"$CXX" -std=c++11 -O2 -Wall -Wextra -pedantic src/game.cpp -o build/game
"$CXX" -std=c++11 -O2 -Wall -Wextra -pedantic src/gui.cpp -o build/box_gui
printf '编译完成：build/oj, build/game, build/box_gui\n'
