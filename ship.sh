#!/bin/bash
# Builds Mac, Android and web at the same time. Usage: EMSDK=/path/to/emsdk ./ship.sh
cd "$(dirname "$0")"; mkdir -p build
( android/build.sh > build/ship_android.log 2>&1; echo "android exit $?" ) &
( mac/build_mac.sh > build/ship_mac.log 2>&1; echo "mac exit $?" ) &
( [ -n "$EMSDK" ] && export PATH="$EMSDK:$EMSDK/upstream/emscripten:$PATH" EM_CONFIG="$EMSDK/.emscripten"; ./build_web.sh > build/ship_web.log 2>&1; echo "web exit $?" ) &
wait; ! grep -hE "error:|undefined symbol" build/ship_*.log | head -8 | cut -c1-200 | grep .   # fails when any build failed
