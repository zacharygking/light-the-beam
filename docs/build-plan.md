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
| Firmware fixes (section 2) | **Not started** |
| Build guide and overview rewritten for this design | **Not started** |
| Slice every part in Bambu Studio | Done 2026-12-25 with 02.09.02.65, P1S 0.4, Generic PLA. Three parts need supports: console test, plinth ring, arena base |

## 2. Firmware fixes, no hardware needed

1. **Live games and wins never show.** The team feed drops a game once it starts. Confirmed on
   2026-12-25: with DEN @ GS in the third quarter, `/teams/gs` already listed the next game, and so
   did the feeds of teams whose games had just ended. Keep `/teams/sac` for the next game, save its
   event ID in flash before tipoff, then follow that game until it is final. Two ways to follow it:
   - `/scoreboard`, streamed through the event filter: 114 KB with five games, more on busy nights.
   - ESPN's core API, `sports.core.api.espn.com/v2/sports/basketball/leagues/nba/events/ID/competitions/ID`
     plus `/status` (339 bytes) and `/competitors/23/score` (230 bytes; 23 is Sacramento). Much
     smaller, so try it first.
   **Also fix `beamPolicy`:** a new upcoming game turns a lit beam off. The team feed is already on
   the next game when a win goes final, so the celebration would end at the next poll. Hold it for
   `BEAM_HOLD_HOURS`, and change `test_new_pre_event_turns_off`, which expects the wrong behavior.
2. Replace the fixtures that hid this with real scoreboard captures.
3. Move fetching to a task on core 0 so screen and beam don't stall during polls.
4. Add a 60 s watchdog, a FastLED wait timeout and a 15 s TLS handshake timeout.
5. Lower the strip cap to 500 mA.
6. Rotate the UI 180 degrees for the USB-right mount (`LV_DISPLAY_ROTATION_270`, confirm on the board).
7. Add display inversion for the dual-USB panel, and correct the ST7789 recipe.
8. Keep the setup portal open until WiFi is saved; close it if WiFi returns.
9. Remove the unreachable light-sensor check.

Gate: `tools/validate.sh` passes, then run against a real Kings game while it is being played.

## 3. On arrival, before printing or cutting

1. Check the box: board, USB cable, two 4-pin leads. Note which USB ports it has.
2. Flash `cyd_demo`. Confirm screen colors, orientation and touch.
3. Connect the **uncut** strip with temporary joints and run the beam test. Confirm the first LED,
   colors and steady power.
4. Measure: plug length, stack depth, lead lengths, `screen_ofs_x`, CN1 position, light sensor position.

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
