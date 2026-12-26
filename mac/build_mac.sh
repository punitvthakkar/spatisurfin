#!/bin/bash
# Builds "Späti Surfin.app" (Apple silicon, macOS 14+). OPT=-O1 for a quick test build.
set -e
cd "$(dirname "$0")"; APP="Späti Surfin.app"; W=build/stage; rm -rf "$W"; mkdir -p "$W/$APP/Contents/MacOS" "$W/$APP/Contents/Resources/assets"
cat $(ls ../src/*.inc | grep -v "${SKIP:-nothing}") > build/game.mm
clang++ -DSPATI_MACAPP -x objective-c++ -fobjc-arc ${OPT:--O2} -std=c++20 -fno-exceptions -fno-rtti -arch arm64 -mmacosx-version-min=14.0 -Wno-deprecated-declarations build/game.mm -o "$W/$APP/Contents/MacOS/SpatiSurfin" -framework Cocoa -framework OpenGL -framework QuartzCore -framework GameController -framework AudioToolbox -framework CoreAudio -framework IOKit
strip -x "$W/$APP/Contents/MacOS/SpatiSurfin"; cp assets/*.bin "$W/$APP/Contents/Resources/assets/"; [ -f AppIcon.icns ] && cp AppIcon.icns "$W/$APP/Contents/Resources/"
cat > "$W/$APP/Contents/Info.plist" <<'PLIST'
<?xml version="1.0" encoding="UTF-8"?>
<!DOCTYPE plist PUBLIC "-//Apple//DTD PLIST 1.0//EN" "http://www.apple.com/DTDs/PropertyList-1.0.dtd">
<plist version="1.0"><dict>
<key>CFBundleName</key><string>Späti Surfin</string>
<key>CFBundleDisplayName</key><string>Späti Surfin</string>
<key>CFBundleIdentifier</key><string>com.spatisurfin.mac</string>
<key>CFBundleVersion</key><string>8</string>
<key>CFBundleShortVersionString</key><string>2.0</string>
<key>CFBundleExecutable</key><string>SpatiSurfin</string>
<key>CFBundleIconFile</key><string>AppIcon</string>
<key>CFBundlePackageType</key><string>APPL</string>
<key>NSHighResolutionCapable</key><true/>
<key>LSMinimumSystemVersion</key><string>14.0</string>
<key>LSApplicationCategoryType</key><string>public.app-category.games</string>
<key>LSSupportsGameMode</key><true/>
<key>NSPrincipalClass</key><string>NSApplication</string>
<key>NSHumanReadableCopyright</key><string>Map data © OpenStreetMap contributors (ODbL). Textures: Poly Haven, ambientCG (CC0). Aerial photos: Geoportal Berlin, Digitale farbige TrueOrthophotos 2024 (dl-de/zero-2-0).</string>
</dict></plist>
PLIST
codesign --force --sign - "$W/$APP" 2>/dev/null
rm -rf "$APP"; mv "$W/$APP" "$APP"; rmdir "$W"; echo "Built $APP"
