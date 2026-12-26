# Build plan

Status on 2026-10-30. Nothing is bought yet. Each gate must pass before moving on.

## 1. Before ordering

| Check | Status |
|---|---|
| Parts compared against alternatives | Done: board, WAGOs and filament stay; strip changes to white PCB |
| Board variant buyers actually receive | Done: expect dual USB (USB-C and micro-USB), needs display inversion |
| Plinth parts, board, plug and CN1 lead collide? | Done: `tools/check_fit.sh`, 10 of 10 clear with estimated sizes |
| Tube fits the slicer's 250 mm limit | Done: 248 mm |
| Filament enough | Done: ~750 g silver, ~40 g white, estimated without a slicer |
| Firmware fixes (section 2) | **Not started** |
| Build guide and overview rewritten for this design | **Not started** |
| Slice every part in Bambu Studio | **Not started**: needs Bambu Studio installed |

## 2. Firmware fixes, no hardware needed

1. Live games: during a game window, stream `/scoreboard` through the event filter; keep
   `/teams/sac` for the next game. The team feed omits the game in progress.
2. Replace the fixtures that hid this with real scoreboard captures.
3. Move fetching to a task on core 0 so screen and beam don't stall during polls.
4. Add a 60 s watchdog, a FastLED wait timeout and a 15 s TLS handshake timeout.
5. Lower the strip cap to 500 mA.
6. Rotate the UI 180 degrees for the USB-right mount (`LV_DISPLAY_ROTATION_270`, confirm on the board).
7. Add display inversion for the dual-USB panel, and correct the ST7789 recipe.
8. Keep the setup portal open until WiFi is saved; close it if WiFi returns.
9. Remove the unreachable light-sensor check.

Gate: `tools/validate.sh` passes, then replay against a real Kings game.

## 3. On arrival, before printing or cutting

1. Check the box: board, USB cable, two 4-pin leads. Note which USB ports it has.
2. Flash `cyd_demo`. Confirm screen colors, orientation and touch.
3. Connect the **uncut** strip with temporary joints and run the beam test. Confirm the first LED,
   colors and steady power.
4. Measure: plug length, stack depth, lead lengths, `screen_ofs_x`, CN1 position, light sensor position.

Gate: any failure here is an Amazon return, with nothing cut or printed.

## 4. Test prints

1. `plinth_test.stl`, about 40 minutes: board, plug and CN1 lead all seat. If the plug doesn't fit,
   buy the right-angle cable listed in `docs/bom.md`.
2. `beam_test_ring_12.stl` and `beam_test_ring_16.stl` with their spines, over three LEDs: pick the
   tube that looks better. 16 mm is the default; a 12 mm tube is thinner but shows distinct dots.

## 5. Full print

Silver, about 22 hours: arena base, arena lid, plinth ring, plate, bottom lid, socket. White: tube and
spine. In Bambu Studio, cut a hole in the lid (tube diameter + 0.4 mm) and a 20 mm hole through the
centre of the arena base's floor. Use Generic PLA for eSUN and the external spool holder.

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
