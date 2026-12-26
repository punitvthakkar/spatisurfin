#!/bin/bash
# Real memory of a Mac build, graphics included. Usage: tools/mem.sh path/to/App.app [area]
A="$1/Contents/MacOS/$(ls "$1/Contents/MacOS" | head -1)"; SPATI_AREA=${2:-2} SPATI_END=11 SPATI_KEYS="2+36,2.2-36,3+13" "$A" > /tmp/memrun.$$ 2>&1 & p=$!; perl -e 'select undef,undef,undef,9'
footprint $p 2>/dev/null | grep -E "Footprint|graphics|IOSurface|Malloc Large|unmapped|Untagged" | sed 's/  */ /g' | cut -c1-90; wait $p 2>/dev/null; grep -oE "fps [0-9]+ gpu [0-9.]+ rh [0-9]+ draws [0-9]+ tris [0-9]+k" /tmp/memrun.$$ | tail -1; rm -f /tmp/memrun.$$
