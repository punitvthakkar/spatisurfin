#!/bin/bash
# Build the Mac test harness and render shots in parallel. Usage: tools/shot.sh [-n] [hh:mm,m-d,weather@]shot...   (-n: do not rebuild)
cd "$(dirname "$0")/.."; mkdir -p build shots
if [ "$1" = -n ]; then shift; else rm -f build/spati; cat src/*.inc > build/shot.cpp && clang++ -O1 -std=c++20 -fno-exceptions -fno-rtti -Wno-deprecated-declarations build/shot.cpp -o build/spati -framework OpenGL 2>&1 | grep -E "error" | head -20; fi
k=0; for a in "$@"; do k=$((k+1)); ( s="${a#*@}"; [ "$s" != "$a" ] && export W="${a%%@*}"; ./build/spati "$s" >"build/log_$k" 2>&1; f="shots/$s.png"; [ -f "$f" ] && sips -s format jpeg -s formatOptions 80 -Z 1600 "$f" --out "shots/$s.jpg" >/dev/null 2>&1 && rm -f "$f" && echo "shots/$s.jpg" ) & done; wait
grep -hE "^shader|^link|error" build/log_* | sort -u | head -5
