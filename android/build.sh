#!/bin/bash
set -e
cd "$(dirname "$0")/.."
mkdir -p build/lib/arm64-v8a
cat $(ls src/*.inc | grep -v "${SKIP:-nothing}") > build/android.cpp
if [ "$1" = mac ]; then
  clang++ -O2 -std=c++20 -fno-exceptions -fno-rtti -Wno-deprecated-declarations build/android.cpp -o build/spati -framework OpenGL
  echo "build/spati"; exit 0
fi
SDK=$HOME/Library/Android/sdk; NDK=$SDK/ndk/30.0.16248370; BT=$SDK/build-tools/36.0.0
export JAVA_HOME=/opt/homebrew/opt/openjdk@26/libexec/openjdk.jdk/Contents/Home
OPT=${OPT:--O3 -flto}
$NDK/toolchains/llvm/prebuilt/darwin-x86_64/bin/aarch64-linux-android31-clang++ -std=c++20 $OPT -march=armv8.2-a \
  -fno-exceptions -fno-rtti -fvisibility=hidden -shared -fPIC -static-libstdc++ -Wl,--gc-sections -Wl,-z,max-page-size=16384 -s build/android.cpp \
  -o build/lib/arm64-v8a/libspati.so -landroid -lnativewindow -lEGL -lGLESv3 -laaudio -llog
rm -f build/u.apk build/a.apk
$BT/aapt2 compile --dir android/res -o build/res.zip
$BT/aapt2 link -o build/u.apk --manifest android/AndroidManifest.xml -A assets -I $SDK/platforms/android-36/android.jar build/res.zip
(cd build && zip -q u.apk lib/arm64-v8a/libspati.so)
$BT/zipalign -f -P 16 4 build/u.apk build/a.apk
$BT/apksigner sign --ks "$HOME/.android/debug.keystore" --ks-pass pass:android --v4-signing-enabled false --out Spatisurfintin.apk build/a.apk
ls -la Spatisurfintin.apk
