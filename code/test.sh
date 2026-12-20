#!/bin/sh
set -eu
cd "$(dirname "$0")"
mkdir -p build
CXX=${CXX:-c++}
"$CXX" -std=c++11 -O1 -g -Wall -Wextra -pedantic -fsanitize=address,undefined -fno-omit-frame-pointer tests/test_core.cpp -o build/test_core
"$CXX" -std=c++11 -O1 -g -Wall -Wextra -pedantic -fsanitize=address,undefined -fno-omit-frame-pointer tests/test_app.cpp -o build/test_app
./build/test_core
BOX_GAME_PROGRESS=build/test-progress.txt ./build/test_app
"$CXX" -std=c++11 -O1 -g -Wall -Wextra -pedantic -fsanitize=address,undefined tests/test_http.cpp -o build/test_http
BOX_GAME_PROGRESS=build/http-progress.txt ./build/test_http
cmp src/core.cpp main.cpp
printf 'PASS OJ source equals core.cpp\n'
