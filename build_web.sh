#!/bin/bash
set -e; cd "$(dirname "$0")"; mkdir -p build; cat $(ls src/*.inc | grep -v "${SKIP:-nothing}") > build/web.cpp; mkdir -p build/web
clang++ -std=c++20 -O2 tools/halve.cpp -o build/halve
rm -rf build/web/assets; mkdir -p build/web/assets; cp assets/map?.bin assets/tex.bin assets/texn.bin assets/leaf.bin build/web/assets/
for f in ortho2 ortho3; do build/halve assets/$f.bin build/web/assets/$f.bin; done
em++ ${OPT:--O3} -std=c++20 -fno-exceptions -fno-rtti -msimd128 build/web.cpp -o build/web/game.js -sMIN_WEBGL_VERSION=2 -sMAX_WEBGL_VERSION=2 -sALLOW_MEMORY_GROWTH=1 -sINITIAL_MEMORY=268435456 -sSTACK_SIZE=2097152 \
  -sENVIRONMENT=web -sEXPORTED_RUNTIME_METHODS=HEAPF32 -sGL_ENABLE_GET_PROC_ADDRESS=0 -lidbfs.js --preload-file build/web/assets@assets
cp web/index.html web/manifest.webmanifest icon.png build/web/
cp build/web/game.* build/web/index.html build/web/manifest.webmanifest .   # the published site is the repo root
