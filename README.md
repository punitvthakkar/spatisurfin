# Späti Surfin

Skate, cycle, kite and fly through a living Berlin, from Tempelhofer Feld to Brandenburger Tor and on foot to Alexanderplatz.

**Play in the browser: https://punitvthakkar.github.io/spatisurfin/** (phone, held sideways, or computer)
**Mac app: see [Releases](https://github.com/punitvthakkar/spatisurfin/releases)** (Apple silicon, macOS 14 or newer)
**Android app: [SpaetiSurfin.apk](SpaetiSurfin.apk)** (Android 12 or newer)

**New in 3.0:** the look of an adventure film: cartoon shapes, real surfaces, warm light, damp streets at night. Museum Island, the Schloss, Schlossbrücke, Brandenburger Tor and the Reichstag rebuilt from photos. 40 kinds of statue and 32 street characters, all sculpted by code. 35 things to do, benches to sit and lie on, ducks and swans, and far fewer parked cars. Your progress carries over.

One C++20 program with no engine and no libraries. No accounts, no tracking, no network use after loading.

## Look

Cartoon shapes, real surfaces, dramatic light.

| What | Where |
|---|---|
| Real stone, plaster and brick with relief, soot and rain streaks | `rdFS` in `src/20_render.inc` |
| Carved ornament (capitals, friezes, eagles, railings), drawn by code at start-up | `src/16_relief.inc`, material `M_RELIEF` |
| Statues, sculpted by code from simple solids and shared wherever they stand; no model files | `src/17_sculpt.inc` (method), `18_figures.inc`, `19_groups.inc`, `19_myth.inc` |
| People: 16 sculpted heads, 32 characters with their own clothes and belongings, winter clothes when it is cold | `src/50_player.inc`, `src/51_look.inc` |
| Light bouncing between surfaces, light in the air, camera lens (Mac) | `rdBounceFS`, `rdAirFS`, `rdFinalFS` |
| Night: pools of lamplight, floodlit landmarks, damp streets, furnished rooms behind windows | `lamps`, `room` in `rdFS` |
| Film colours: warm light, muted greens and blues, lifted blacks | `grade` |
| Small glow on phones and in the browser | `rdGlowFS` |

## Places

| Place | File |
|---|---|
| Berliner Schloss with the Schlüterhof you can walk into | `src/52_schloss.inc` |
| Berliner Dom, Altes Museum, Lustgarten | `src/53_dom.inc` |
| Alte Nationalgalerie, Neues Museum, James-Simon-Galerie, colonnades | `src/54_museen.inc` |
| Bode-Museum, Pergamonmuseum, Schlossbrücke | `src/55_bode.inc` |
| Brandenburger Tor, Reichstag | `src/86_regierung.inc` |
| Neptunbrunnen | `src/42_landmarks.inc`, figures in `src/19_myth.inc` |
| Spree terraces | `src/48_ufer.inc` |
| U-Bahn entrances with stairs you can walk down | `src/41_street.inc` |

## Things to do

- Sit almost anywhere: benches, steps, quays, fountain rims, lawns. Use again on a lawn or a bench to lie down. Lean on railings.
- 35 activities all over the city, from skimming stones, feeding ducks and petting dogs to street pianos, table tennis and rescuing kites (`src/67_play.inc`).
- Ducks and swans on every river, canal and lake (`src/68_waterbirds.inc`). They come over when you stand at the bank and scatter when you rush by.
- 12 hidden brass ships on each map. Each one hints at the next.

## Controls

| | Touch | Computer |
|---|---|---|
| Move | Left thumb, anywhere | WASD |
| Look | Right thumb, drag | Mouse |
| Jump or ollie | Jump object, bottom right | Space |
| Use, sit, play, talk | Tap the prompt | E |
| Skateboard on or off | Little deck, bottom right | F |
| Menu | Pause button, top right | Esc |

## Build

| Target | Command | Result |
|---|---|---|
| All three | `EMSDK=/path/to/emsdk ./ship.sh` | see below |
| Mac | `mac/build_mac.sh` | `mac/Späti Surfin.app` |
| Android | `android/build.sh` | `SpaetiSurfin.apk` |
| Web | `./build_web.sh` (needs `em++`) | `index.html`, `game.js`, `game.wasm`, `game.data` |

Tests: `android/build.sh mac`, then `tools/test.sh` and `tools/test.sh sittest stairtest playtest` (gameplay), `tools/shot.sh 16:45,12-26,cloudy@skate` (pictures) `build/spati wbtest` (water birds), `build/spati benches` (every bench faces something sensible), `build/spati overlap,0,0,1,0` (two surfaces in one place, which would flicker), `tools/shot.sh blink,...` (live flicker), `tools/webtest.sh` (browser), `tools/androidtest.sh` (connected phone or emulator) and `tools/mem.sh "mac/Späti Surfin.app"` (real memory, graphics included).

Edit the parts in `src/`; the build joins them into one file.

## Credits

Map data © OpenStreetMap contributors (ODbL). Aerial photos: Geoportal Berlin, Digitale farbige TrueOrthophotos 2024 (dl-de/zero-2-0). Textures and leaves: Poly Haven and ambientCG (CC0), listed in `CREDITS-textures.md`. Menu font: Barlow (SIL Open Font License).

Characters and designs are original. A fan project, not affiliated with BVG, Lime, Bolt, ESMT Berlin or any other brand or place shown, nor with Hergé, Moulinsart or any film.
