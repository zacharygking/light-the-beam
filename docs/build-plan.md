# Build plan

Status on 2026-12-25. Nothing is bought yet. Each gate must pass before moving on.

## 1. Before ordering

| Check | Status |
|---|---|
| Parts compared against alternatives | Done: board, WAGOs and filament stay; strip changes to white PCB |
| Board variant buyers actually receive | Done: expect dual USB (USB-C and micro-USB), needs display inversion |
| Plinth parts, board, plug and CN1 lead collide? | Done: `tools/check_fit.sh`, 10 of 10 clear with estimated sizes |
| Tube fits the slicer's 250 mm limit | Done: 248 mm |
| Filament enough | Done: 773 g for the arena and plinth, 16 g white for the beam, sliced (section 5). The two spools on hand cover it |
| Firmware fixes (section 2) | Done, not yet run on a real board |
| Build guide and overview rewritten for this design | **Not started** |
| Slice every part in Bambu Studio | Done 2026-12-25 with 02.09.02.65, P1S 0.4, Generic PLA. Three parts need supports: console test, plinth ring, arena base |

## 2. Firmware fixes, no hardware needed

1. ~~Live games and wins never show~~ **Fixed 2026-12-25.** ESPN's team feed drops a game at tipoff, so
   the board now remembers the next game and follows it by ID on ESPN's core API, from 15 minutes
   before tipoff until 16 hours after (`firmware/src/game_tracker.h`). It waits for ESPN's winner flag
   before calling a win, and the next game no longer ends a celebration early. Known limit: a board
   first switched on, or first set up, during a game shows the next game instead of that one.
2. ~~Replace the fixtures that hid this~~ **Done 2026-12-25.** `test/test_follow` replays the end of
   DEN @ GS, recorded from ESPN the way the board polls it, and simulates a full night and the next game.
3. ~~Screen and beam stall during polls~~ **Done.** Fetching runs on its own task on core 0.
4. ~~Nothing recovers a frozen board~~ **Done.** It restarts if the main loop stops for 60 s or a fetch
   hangs for 3 minutes. A TLS handshake gives up after 15 s and an LED update after 0.1 s.
5. ~~Strip cap too high~~ **Done.** 500 mA (`BEAM_MAX_MA`).
6. ~~Screen upside down in the USB-right mount~~ **Done**, to confirm on the board. `SCREEN_FLIP` in
   `config.h` turns it back.
7. ~~Inverted colors on dual-USB boards~~ **Done**, to confirm on the board. `platformio.ini` says what
   to change for a micro-USB-only board or an ST7789 panel.
8. ~~Setup portal closes too early or never~~ **Done** (`firmware/src/wifi_watch.h`). With no network
   saved it stays open until one is. With one saved it closes after 3 minutes, unless a phone is joined
   to it, and tries that network for 2 minutes before opening again.
9. ~~Unreachable light-sensor check~~ **Removed.**

Items 3 to 9 were done on 2026-12-25. None of this has run on a real board.

Gate: `tools/validate.sh` passes, then run against a real Kings game while it is being played.

## 3. On arrival, before printing or cutting

1. Check the box: board, USB cable, two 4-pin leads. Note which USB ports it has.
2. Flash `cyd_demo`. Confirm screen colors, orientation and touch.
3. Connect the **uncut** strip with temporary joints and run the beam test. Confirm the first LED,
   colors and steady power.
4. Measure: plug length, stack depth, lead lengths, `screen_ofs_x`, CN1 position.

Gate: any failure here is an Amazon return, with nothing cut or printed.

## 4. Test prints

1. `plinth_test.stl`, about 2 h 10 min and 51 g with tree supports: board, plug and CN1 lead all seat. If the plug doesn't fit,
   buy the right-angle cable listed in `docs/bom.md`.
2. `beam_test_ring_12.stl` and `beam_test_ring_16.stl` with their spines, about 55 min and 6 g, over
   three LEDs, in the white you will use (matte white may glow differently from regular): pick the
   tube that looks better. 16 mm is the default; a 12 mm tube is thinner but shows distinct dots.

## 5. Full print

Sliced 2026-12-25 with `0.20mm Standard @BBL X1C`, Generic PLA, 15% infill, Textured PEI. The same
method gave 7.26 h and 163.1 g for the cat skull mask, which was logged at 7 h 15 min and 163 g.

| Part | Color | Time | Grams | Watch for |
|---|---|---|---|---|
| Arena base, `base_220.stl` | arena | 7.0 h | 268 | Tree supports on: the maker says so and the slicer warns without them |
| Arena lid, `lid_220_nohole.stl` | arena | 3.3 h | 103 | No supports. Cut the 16.4 mm beam hole first |
| Socket | arena | 0.3 h | 4 | |
| Plinth ring, `plinth.stl` | plinth | 4.9 h | 150 | Tree supports on, brim off, centered: it is 249 mm deep on a 256 mm plate |
| Plinth top plate | plinth | 2.4 h | 97 | |
| Plinth bottom lid | plinth | 2.5 h | 100 | |
| Console test (section 4) | plinth | 2.1 h | 51 | Tree supports on |
| Beam tube | white | 1.0 h | 6 | Spiral vase, **0 bottom layers**, 5 mm outer brim: without a brim only about 30 mm2 holds a 248 mm tall tube |
| Spine | white | 0.3 h | 5 | The file stands on end. Use Lay on Face so it prints flat |
| Test rings and spines (section 4) | white | 0.9 h | 6 | Lay the spines flat |
| **Total** | | **24.5 h** | **789** | 391 g if arena and beam are white, 398 g for the plinth and its test |

- **Colors:** white arena on a black plinth uses only the spools on hand. All silver needs 773 g, which
  leaves about 230 g of a 1 kg spool: not enough to redo the base.
- **Holes:** in Bambu Studio, cut a hole in the lid (tube diameter + 0.4 mm) and a 20 mm hole through
  the centre of the arena base's floor.
- **Why the ring needs supports:** a 118 mm bar behind the board starts in mid-air about 8 mm up, and
  the pocket's roof spans about 120 mm. Supports come out through the open bottom.
- **PLA in the P1S:** open the front door or lift the lid, so heat does not build up and jam the nozzle.
- No AMS: load the spool on the external holder, one color per plate.

## 6. Assembly

1. Cut the strip to 14 LEDs, keeping the DIN end. Stick it to the spine and slide it into the tube.
2. Seat the lid on the base. Pass the tube through the lid and let it find its position; glue the
   socket to the arena floor around the hole there, using the tube as a jig.
3. Drop the wires through the socket, arena floor and plate.
4. Seat the board with USB and P1 leads attached, then plug CN1 in from below.
5. Make the three WAGO joints above the plate, tug-test, and tuck them down through the plate hole.
6. Power on, join WiFi, and watch one game before closing up with the bottom lid.

## Open risks only the real parts can settle

Exact board and plug fit, strip end wiring, lead lengths, 3.3 V data on this strip, thin wire in the
WAGOs, and long-term stability on the device. Every one has a fix under $10 without soldering.
