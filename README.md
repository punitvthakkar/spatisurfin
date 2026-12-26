# Späti Surfin

Skate, cycle, kite and fly through a living Berlin, from Tempelhofer Feld to the Brandenburger Tor.

**Play in the browser: https://punitvthakkar.github.io/spatisurfin/** (phone, held sideways, or computer)
**Mac app: see [Releases](https://github.com/punitvthakkar/spatisurfin/releases)** (Apple silicon, macOS 14 or newer)
**Android app: [SpaetiSurfin.apk](SpaetiSurfin.apk)** (Android 12 or newer; sharper and faster than the browser version)

**New in 2.0:** Tempelhofer Feld with kite landboarding, kites, paragliding, windskating, land yachts, skates, a loop run and frisbee; the Tiergarten with the Siegessäule, Brandenburger Tor and Reichstag; new light, clouds, trees and grass; your own character; one menu for everything.

Museum Island with ESMT Berlin and the Rotes Rathaus, the Inselbrücke with its harbour and restaurant boat, Alexanderplatz, Kottbusser Tor and Schönhauser Allee, built from OpenStreetMap data. It opens at Berlin's current time of day. Every parked bike and scooter can be ridden, all 103 Spätis can be entered, and the U1 can be boarded. No accounts, no tracking, no network use after loading.

## Controls

| | |
|---|---|
| Left thumb, anywhere | Move: point where you want to go |
| Right thumb, drag | Look |
| Jump object, bottom right | Press to charge, let go to pop. Works on the board, on foot and in every vehicle. Flick on the right side in the air for tricks |
| Tap a bike, car, door or train, or double-tap right | Use it |
| Pause button, top right | Places, your look, time and weather, settings, memories |
| Computer | Mouse to look and tap, WASD to move, Space to pop, E to use, Esc to pause |

## Source

The whole game is one C++ file, [`spatistories.cpp`](spatistories.cpp), for Android (OpenGL ES 3.2), the browser (WebGL 2) and a Mac test harness. No engine, no libraries.

- `index.html`, `game.js`, `game.wasm`, `game.data`: the browser version, built by `build_web.sh` with [Emscripten](https://emscripten.org)
- `SpaetiSurfin.apk`: the Android version, signed with a debug key

## Credits

Map data © OpenStreetMap contributors, [ODbL](https://www.openstreetmap.org/copyright). Textures: Poly Haven and ambientCG (CC0). Aerial photos: Geoportal Berlin, Digitale farbige TrueOrthophotos 2024 (dl-de/zero-2-0). Menu font: Barlow (SIL Open Font License).
A fan project. Not affiliated with BVG, Lime, Bolt, ESMT Berlin or any other brand or place shown.
