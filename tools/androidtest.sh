#!/bin/bash
# Installs the APK on a connected device or emulator, starts it, prints its log and saves shots/android.jpg.
cd "$(dirname "$0")/.."
A="adb ${SERIAL:+-s $SERIAL}"
$A install -r Spatisurfintin.apk 2>&1 | tail -1
$A logcat -c
$A shell am start -n app.spatisurfintin/android.app.NativeActivity >/dev/null 2>&1
perl -e 'select undef,undef,undef,shift' "${1:-14}"
$A logcat -d -s spati:* AndroidRuntime:E DEBUG:* libc:F | cut -c1-250 | tail -"${2:-16}"
mkdir -p shots
$A exec-out screencap -p > shots/android.png
sips -s format jpeg -Z 1400 shots/android.png --out shots/android.jpg >/dev/null && rm -f shots/android.png
