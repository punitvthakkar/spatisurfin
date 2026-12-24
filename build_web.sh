#!/bin/bash
# Browser build: needs em++ (Emscripten) on PATH. Same single spatistories.cpp, run in this folder; needs assets/ (512 px web textures, packed in game.data)
set -e; cd "$(dirname "$0")"
em++ ${OPT:--O3} -std=c++20 -fno-exceptions -fno-rtti -ffast-math -msimd128 spatistories.cpp -o game.js -sMIN_WEBGL_VERSION=2 -sMAX_WEBGL_VERSION=2 -sALLOW_MEMORY_GROWTH=1 -sINITIAL_MEMORY=268435456 -sSTACK_SIZE=2097152 \
  -sENVIRONMENT=web -sEXPORTED_RUNTIME_METHODS=HEAPF32 -sGL_ENABLE_GET_PROC_ADDRESS=0 -lidbfs.js --preload-file assets@assets

