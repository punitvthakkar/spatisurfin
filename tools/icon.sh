#!/bin/bash
# Makes the Mac, Android and web icons from one square picture. Usage: tools/icon.sh square.png
set -e
SRC="$PWD/$1"
cd "$(dirname "$0")/.."
I=build/icon.iconset
mkdir -p "$I" android/res/drawable-nodpi
for s in 16 32 128 256 512; do
  sips -z $s $s "$SRC" --out "$I/icon_${s}x${s}.png" >/dev/null
done
sips -z 32 32 "$SRC" --out "$I/icon_16x16@2x.png" >/dev/null
sips -z 256 256 "$SRC" --out "$I/icon_128x128@2x.png" >/dev/null
sips -z 512 512 "$SRC" --out "$I/icon_256x256@2x.png" >/dev/null
iconutil -c icns "$I" -o mac/AppIcon.icns
sips -s format jpeg -s formatOptions 82 -Z 432 "$SRC" --out android/res/drawable-nodpi/ic_launcher_art.jpg >/dev/null
sips -Z 384 "$SRC" --out icon.png >/dev/null
ls -la mac/AppIcon.icns android/res/drawable-nodpi icon.png
