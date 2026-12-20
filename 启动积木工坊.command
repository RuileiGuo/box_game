#!/bin/sh
set -eu
cd "$(dirname "$0")/code"
if [ ! -x build/box_gui ] || [ src/gui.cpp -nt build/box_gui ] || [ src/http.cpp -nt build/box_gui ]; then sh build.sh; fi
exec ./build/box_gui --open
