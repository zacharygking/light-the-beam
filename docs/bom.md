# Bill of materials

Refreshed 2026-12-25; the display board changed on 2026-12-26. **Amazon prices are still from
2026-10-30**: Amazon could not be opened for the refresh, so check them in the cart. BTF-LIGHTING, Home
Depot, Best Buy, Adafruit and Bambu pages were read on 2026-12-25, Freenove's on 2026-12-26. Local
store hours are from September 2026. Tax is San Francisco's 8.625 %.

The board comes from Freenove's own store; everything else physical is on Amazon. The arena STLs
(Printables) and this repo (GitHub) are free downloads.

## Hardware: about $52 to $70 with tax, everything new, solder-free

Items 1, 2, 4 and 5 are the ones you probably don't have. Check at home for 3 and 6 first.

| # | Part | Exact item | Price | Where |
|---|---|---|---|---|
| 1 | ESP32 + 2.8" touch display | **Freenove FNK0104B**: ESP32-S3, 16 MB storage, 8 MB extra memory, capacitive touch. Pick the option **"2.8 Inch IPS Touch"**; the page opens on the $21.99 version without touch. Box includes a USB-A → USB-C cable, two 4-pin leads that end in Dupont sockets (you need one), a 2-pin lead and a speaker | $23.99, free shipping | [Freenove store](https://store.freenove.com/products/fnk0104). It ships across a border, so check the delivery date at checkout. The page also has a "Buy on Amazon" button; price there not checked |
| 2 | LED strip | BTF-LIGHTING **WS2812B 5 V, 60 LEDs/m, 1 m, IP30**, white PCB, so it doesn't show through the unlit tube. How its ends are wired is unconfirmed: keep the input (DIN) end when cutting | $8.99 | [Amazon B01CDTE9UC](https://www.amazon.com/dp/B01CDTE9UC), or the same price and in stock at [BTF-LIGHTING](https://www.btf-lighting.com/products/ws2812b-rgb-addressable-led-strip-dc5v) plus shipping (pick 1M 60LEDs/M, White PCB, IP30) |
| 3 | 5 V / 2 A USB wall adapter | Amazon Basics 12 W one-port USB-A (2.4 A). **Skip it if you have any USB-A charger marked 5 V 2 A or more**, or a USB-C charger with a USB-C to USB-C cable; the board's included cable is USB-A → USB-C | $8.70 | [Amazon B0773J79KC](https://www.amazon.com/dp/B0773J79KC). Best Buy no longer sells the Insignia 12 W |
| 4 | Solder-free connectors | **WAGO 221-413** lever nuts (3-conductor, 24–12 AWG), pack of 10. Need 3 | $8.15 | [Amazon B0GLHLRZR4](https://www.amazon.com/dp/B0GLHLRZR4), Lowe's (~$10 in September), or [Home Depot 318072979](https://www.homedepot.com/p/318072979), $8.97 on 2026-12-25 |
| 5 | Wire stripper | DOWELL 22–30 AWG, for the board's thin lead | $6.99 | [Amazon B07D25N45F](https://www.amazon.com/dp/B07D25N45F) |
| 6 | USB-C to USB-A adapter | Syntech 2-pack. Needed once, to flash from a USB-C-only Mac with the board's USB-A cable. **Skip it if you have one, or a USB-C to USB-C cable that carries data** | $7.99 | [Amazon B07CVX3516](https://www.amazon.com/dp/B07CVX3516) |

| Scenario | Subtotal | Tax | Total |
|---|---|---|---|
| Items 1, 2, 4, 5 (charger and adapter at home, filament on hand) | $48.12 | $4.15 | **≈ $52** |
| Items 1–6, filament on hand | $64.81 | $5.59 | **≈ $70** |
| Items 1–6 plus a silver spool | $77.80 | $6.71 | **≈ $85** |

Add items from the product pages: an Amazon add-to-cart URL landed on an empty cart when tested
signed in on 2026-10-30.

Why this board: until 2026-12-26 the plan used the ESP32-2432S028R ("Cheap Yellow Display", $19.98).
The Freenove costs about $4 more and has four times the storage, which leaves room for updates over
WiFi and animations. It is the same size (50 x 86 mm), and one lead runs the strip instead of two. The
firmware here no longer runs on the old board.

### Optional

| Part | Exact item | Price | Where |
|---|---|---|---|
| USB-C panel-mount jack for the plinth back (cleaner than a cable slot) | AAOTOKK 1 ft USB-C M/F panel mount | $9.69 | [Amazon B08HS6X44P](https://www.amazon.com/dp/B08HS6X44P) |
| same, cheaper part, slower | Adafruit small round USB-C panel mount (12–18 mm hole) | $4.50 + ~$6 USPS | [Adafruit 6069](https://www.adafruit.com/product/6069) |
| Level shifter, only if the first LED flickers | Bridgold SN74AHCT125N, 10-pack, DIP-14 (needs a breadboard) | $7.99 | [Amazon B08R6BCSYC](https://www.amazon.com/dp/B08R6BCSYC) |
| same, single chip | Adafruit 74AHCT125, still out of stock on 2026-12-25 | $1.50 | [Adafruit 1787](https://www.adafruit.com/product/1787) |
| Right-angle USB-C cable, only if the straight plug fails the console test print | Any USB-A to right-angle USB-C data cable. Not sourced yet | not priced | |

Not expected: hookup wire (the beam's wires now drop straight down into the plinth, about 150 mm;
if the lead falls short, splice in the leads cut from the strip's far end). Not needed: soldering iron.

## Filament (separate; Bambu Lab P1S)

Grams are from slicing every part on 2026-12-25; see the table in [build-plan.md](build-plan.md).

| Color plan | Uses | Buy |
|---|---|---|
| **White arena and beam, black plinth** | 391 g white + 398 g black | **Nothing**, if you have most of a spool of each |
| Silver arena and plinth, white beam | 773 g silver + 16 g white | One 1 kg silver spool. About 230 g is left over, so a failed arena base means a second spool |
| Everything white | 789 g white | A full 1 kg spool |

| Part | Exact item | Price | Where |
|---|---|---|---|
| Silver PLA, 1 kg | eSUN PLA Basic Silver on a spool. No RFID: use Generic PLA in Bambu Studio | $12.99 (October) | [Amazon B0CS2ZSZ6F](https://www.amazon.com/dp/B0CS2ZSZ6F) |
| same, Bambu | Bambu PLA Basic, $17.99 on a spool or $14.99 as a refill. **Silver and purple were listed only as refills** on 2026-12-25: a refill is a bare coil, so add a Bambu Reusable Spool ($7.99) to use it on the rear holder. White, black and gray come on a spool. Holiday deal: 10% off 2 rolls, 15% off 4, 25% off 6, 35% off 10. Free shipping starts at $59 | $14.99–17.99 | [Bambu US store](https://us.store.bambulab.com/products/pla-basic-filament) |
| White PLA, 1 kg, only if you have none | eSUN PLA Basic White on a spool | $11.99 (October) | [Amazon B0CS2XHNKL](https://www.amazon.com/dp/B0CS2XHNKL) |

Any white PLA works for the beam. Matte white may let light through differently from regular white, so
judge it with the test rings before printing the tube.

No clear PETG: a single 0.45 mm white PLA wall diffuses the strip well.

## Local pickup near Bayview

| Store | Distance | What | Notes |
|---|---|---|---|
| **Lowe's**, 491 Bayshore Blvd, SF 94124 · Mon–Sat 6a–10p, Sun 7a–8p · (415) 486-8611 | in the neighborhood | WAGO 221 lever nuts, USB chargers | Ask for the **221-413** (24–12 AWG); the site lists the bigger 221-613 |
| **Home Depot Colma II**, 2 Colma Blvd · same hours · (650) 755-9600 | ~6 mi | WAGO 221-413 10-pack (item 60338741) | backup for Lowe's |
| **Best Buy**, 1717 Harrison St, SF | ~3 mi | Bambu PLA Basic (Jade White, Gray, Black) $22.99–24.99 | in-store pickup; the Insignia 12 W charger is discontinued |
| **Central Computers**, 837 Howard St | ~4 mi | nothing useful (no ESP32 boards; PC ARGB strips at $35+) | skip |
| **Jameco**, 1355 Shoreway Rd, Belmont · will-call ≥ $20, 2 h processing | ~18 mi | Adafruit NeoPixel strips, Adafruit USB-C panel jack 4218 ($9.95) | no suitable display board |
| **Micro Center**, 5201 Stevens Creek Blvd, Santa Clara | ~45 mi | Inland WS2812B 1 m strip, Inland PLA from $9.99, Bambu PLA, Inland ESP32 (no screen) | only if already down there |

**The display board is not stocked anywhere local.** Micro Center's WaveShare display boards
use a different driver and pinout. Order it from Freenove.

## Wiring (solder-free)

```
Board plug marked UART (5V, GND, TXD, RXD)
        5V  ──[WAGO]── strip 5V  (red)
        GND ──[WAGO]── strip GND (white/black)
        RXD ──[WAGO]── strip DIN (green)
```

- Use one of the two 4-pin leads that come with the board, in the plug marked **UART**. Cut the Dupont
  ends off the 5V, GND and RXD wires, strip about 11 mm, and fold each thin wire back on itself so
  the WAGO clamps it; the strip's 22 AWG lead goes in the other port. Tug-test every joint. Don't
  push Dupont pins into a WAGO: they stop short of the 11 mm strip length and can lose contact.
- Identify wires by the labels printed at the plug, not by color. Leave **TXD** unused and tape its
  end: it sends startup messages, which would flash the strip.
- Don't use the plugs marked I2C or IO2/IO3/IO14/IO21. Neither carries 5 V, and both sit on the board's
  top edge, where the plinth's top plate leaves about 2 mm.
- USB feeds the board's 5 V rail through a 1 A diode (D8) with no fuse, and the strip shares that
  rail, so the diode is the real limit. Keep the firmware's strip cap at 500 mA. Don't feed 5 V
  straight into the WAGOs: that bypasses D8, whose voltage drop helps the 3.3 V data signal.
- 3.3 V data into a strip on that rail should work (estimated failure under 10 %). If the first
  LED flickers, add a second 1N5819 diode in the strip's 5 V line through a spare WAGO.
