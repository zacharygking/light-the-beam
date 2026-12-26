# Light the Beam

A 3D-printed Golden 1 Center that lights its purple beam when the Sacramento Kings win, with a live scoreboard in the base.

[![CI](https://github.com/zacharygking/light-the-beam/actions/workflows/ci.yml/badge.svg)](https://github.com/zacharygking/light-the-beam/actions/workflows/ci.yml)

![The finished piece: the arena on its plinth, purple beam rising, live score on the screen](docs/render/hero.png)

The arena base is [Dave Lack's free Printables model](https://www.printables.com/model/338758-golden-1-center-light-the-beam), printed unmodified (the lid gets one hole). Everything else is this repo: a printed plinth with a sloped console that holds a 2.8" ESP32 touch display, a 14-LED beam in a single-wall diffuser tube, firmware that reads ESPN's public scores over WiFi, and the documents to build it without soldering.

## What it does

![The three screens: next game with logos and countdown, live score with clock, and the final screen that says Light the Beam](docs/render/screens.png)

| | |
|---|---|
| **Next game** | Opponent logo, home or away, tipoff in Pacific time, countdown. Polled every 10 minutes, every 30 seconds near tipoff. |
| **Live** | Score, quarter and clock every 20 seconds. Leader in white, trailer in grey. Halftime and overtime are labelled; scores animate when they change. |
| **Final** | If the Kings win, the beam rises from the base like the real one and holds purple for up to 12 hours. |
| **Touch** | Tap to light the beam yourself. Hold for a second to step brightness. |
| **Setup** | First boot opens a `KingsBeam-Setup` WiFi network; join it from a phone and pick your home WiFi. Nothing is typed into code. |
| **Night** | Screen dims 11 pm to 7 am. |

## How it's built

![Exploded view: beam tube with the strip on its spine, arena lid, arena base with the tube socket, plinth with the display board, bottom lid](docs/render/exploded.png)

- **Plinth** ([`models/plinth.scad`](models/plinth.scad)): a 64 mm stand that follows the arena's measured footprint, with a console on the front whose face leans back 20° so the screen points at you at a desk. Three parts: a wall ring with the console (tree supports inside it), a flat top plate whose recess is cut to the footprint (so the arena only fits one way) with a hole for the beam's wires, and a bottom lid. The board slides up into the console with its USB plug attached; the lid closes the pocket.
- **Beam** ([`models/beam_tube.scad`](models/beam_tube.scad), [`models/strip_holder.scad`](models/strip_holder.scad)): a 16 mm wide, 248 mm tall tube printed in vase mode from white PLA, with the WS2812B strip on a printed spine inside and a socket glued in the arena's well.
- **Board**: Freenove FNK0104B, an ESP32-S3 with 16 MB of storage and a 2.8" touch screen. One lead from its UART plug and three lever nuts run the strip: 5 V, ground, data on GPIO 44.
- **Firmware** ([`firmware/`](firmware/)): PlatformIO, Arduino framework. LVGL 9 UI with Barlow Condensed fonts and all 30 team logos baked in, FastLED for the beam, WiFiManager for the captive portal, ArduinoJson with a filter for the 21 KB ESPN response. A `beam_demo` build cycles the three screens without WiFi.

![Cutaway of the plinth: the display board leaning back in the console, lever nuts inside](docs/render/cutaway.png)

## Documents

| | |
|---|---|
| [**Build guide** (PDF)](docs/kings-beam-assembly.pdf) | 15 pages, 22 steps with diagrams: print, flash, beam, arena and plinth, WiFi setup, troubleshooting. |
| [**Overview** (PDF)](docs/kings-beam-overview.pdf) | What it is and how it works, in five pages. |
| [**Shopping list** (PDF)](docs/kings-beam-shopping-list.pdf) · [HTML](docs/shopping-list.html) | What to buy, what you may already own, filament by the gram, free downloads. |
| [**Bill of materials**](docs/bom.md) | Sourcing notes, alternatives, prices with tax, wiring table. |

Parts you probably need to buy come to about **$52 with tax**, or about $70 if you also need a charger and a USB-C adapter. Filament is separate.

> The build guide and overview still describe the previous design (another display board and its wiring, 12 mm tube, 56 mm plinth, no supports). Until they are rewritten, follow [docs/build-plan.md](docs/build-plan.md).

## Building it yourself

```sh
# Firmware (PlatformIO; `pip3 install --user platformio` if you don't have it)
cd firmware
pio test -e native                 # parser tests against captured ESPN responses
pio run -e beam_demo -t upload     # demo build first: cycles NEXT → LIVE → FINAL, no WiFi
pio run -e beam -t upload          # the real thing
pio device monitor -b 115200

# Models (OpenSCAD 2021.01 or newer)
python3 tools/measure_arena.py     # reads the downloaded arena STL, writes the footprint outline
cd models && make                  # exports plinth, lid, console test part, tube, spine, socket

# Everything at once
tools/validate.sh                  # tests, both firmware builds, exports, PDFs, link check
```

Print the console test part (`plinth_test.stl`, about 2 hours with tree supports) before the full plinth to confirm the board fit. The [build plan](docs/build-plan.md) has sliced times, grams and settings for every part.

## Repository

| Path | What |
|---|---|
| `firmware/` | PlatformIO project: `src/` (UI, beam, touch, network, parser), `include/lv_conf.h`, `test/` (native Unity tests + real ESPN fixtures) |
| `models/` | OpenSCAD sources, `exports/` STLs, `printables/` for the downloaded arena files, `arena_outline.scad` (measured footprint) |
| `tools/` | `espn_probe.py`, `make_fixtures.py`, `check_fixtures.py`, `make_fonts.py` (TTF → LVGL, no Node needed), `make_logos.py`, `measure_arena.py`, `render_views.sh`, `validate.sh` |
| `docs/` | Guides and BOM, `render/` (three.js scene that renders every view through headless Chrome) |
| `.github/workflows/ci.yml` | Native tests, both ESP32 builds, generator reproducibility, OpenSCAD export |

## Notes from building it

- **ESPN's edge returns 403 to browser-looking user agents from non-browser clients.** The stock `ESP32HTTPClient` and `python-urllib` user agents pass. The firmware never spoofs a browser.
- **ESPN's team endpoint only knows the next game.** It drops a game at tipoff, so the firmware remembers the game beforehand and follows it by ID on ESPN's core API, where the status and each score are a few hundred bytes. Those replies are cached separately, so a "Final" can arrive with an old score; the firmware waits for ESPN's winner flag before lighting the beam.
- ESPN's document nests 14 levels deep; ArduinoJson's default limit is 10. With a filter, ArduinoJson also reports success on non-JSON input, so the parser checks for the team object explicitly.
- The team endpoint omits opponent colours for upcoming games, so team colours ship with the logos.
- Fonts are converted from TTF to LVGL's bitmap format with a 150-line Python script, which keeps Node out of the toolchain.
- The renders are a three.js scene rasterised by headless Chrome's software WebGL. Once the Printables STL was downloaded, the scene loads the real mesh, and the same slicer measured the arena for the plinth.

## Status

Firmware builds and the parser is tested against real responses, but nothing has run on hardware yet. The three things most likely to need a tweak on first flash are display rotation, the touch pressure threshold, and the first LED's data level. Following a live game was tested by replaying a real one recorded from ESPN. What to check once the parts arrive is in the [build plan](docs/build-plan.md).

## Live win probability (v2, on the bench)

A four-coefficient logistic model of the home team's chance to win from the score, clock and period, the fields the firmware already polls, so it adds no requests. It was fitted on every play of the 2024-25 season and evaluated on every play of 2025-26, with ESPN's own in-game win probability recorded on the same plays as the benchmark:

| | Brier (lower is better) | log loss |
|---|---|---|
| this model | 0.162 | 0.476 |
| ESPN | 0.147 | 0.442 |
| home-court prior only | 0.247 | 0.687 |

The gap to ESPN is pregame information (team strength, possession): three Brier points in the first quarter, one thousandth by the fourth. Accuracy is 0.747 against ESPN's 0.778, but calibration is the number that matters for a probability pill, and league-wide it holds within three points in every bin. Restricted to Kings games it does not: the pill would have overstated a 22-win team's chances in toss-up situations, which is the case for adding a team-strength prior. Details, tables and open evaluation questions are in [docs/winprob.md](docs/winprob.md).

**The board trains itself.** The training plays are binned to 35,221 (margin, 5-second) cells with win/loss counts, a 247 KB table embedded in the firmware image. On boot the ESP32 refits the model from that table with `firmware/src/winprob_train.h`, a header-only Newton-Raphson trainer, and shows "TRAINED ON 623,853 PLAYS IN … MS" on the splash screen. It takes 23 ms on a laptop; the board's single-precision FPU should land well under a second.

**The bench is C++.** `firmware/src/winprob.h` is the exact function the ESP32 runs, and `pio test -e native` checks it against the Python trainer on 300 sampled plays, checks its shape (symmetry, monotonicity, end points), replays all 641,199 held-out plays through it asserting the Brier, fourth-quarter and calibration numbers above, and refits with the on-device trainer to confirm it reproduces the Python coefficients. It runs in CI. Data comes from `tools/fetch_pbp.py` (see [data/README.md](data/README.md)); `tools/train_winprob.py` refreshes the table, header, fixtures and report. Not wired to the live screen yet; that is a pill under the score once the hardware is up.

## Credits

Arena model by [Dave Lack](https://www.printables.com/@DaveLack_475585) on Printables. Scores from ESPN's public API. Team logos are NBA/ESPN property, embedded for personal use. Barlow Condensed by Jeremy Tribby, SIL Open Font License. Built with [PlatformIO](https://platformio.org), [LVGL](https://lvgl.io), [FastLED](https://fastled.io), [ArduinoJson](https://arduinojson.org), [WiFiManager](https://github.com/tzapu/WiFiManager), [OpenSCAD](https://openscad.org) and [three.js](https://threejs.org).
