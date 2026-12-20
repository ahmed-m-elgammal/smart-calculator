# Hardware: wiring, fit, assembly

Full bill of materials, Egyptian prices and the depth problem: `docs/plan.md`.
This page is the part you use with a soldering iron in front of you.

## Wiring

| Signal | ESP32 | ILI9341 module |
|---|---|---|
| SCK | GPIO18 | SCK |
| MOSI | GPIO23 | MOSI (SDI) |
| CS | GPIO5 | CS |
| D/C | GPIO2 | D/C |
| RST | — | tie to 3V3 (the driver uses a software reset) |
| LED | — | 3V3 |
| VCC | 3V3 | VCC |
| GND | GND | GND |

Keypad matrix (4x4 test rig; a scientific donor needs 6x8 — change
`kKeypadRows`/`kKeypadCols` and the pin arrays in `src/config.h`):

| | C1 | C2 | C3 | C4 |
|---|---|---|---|---|
| R1 | 1 | 2 | 3 | + |
| R2 | 4 | 5 | 6 | - |
| R3 | 7 | 8 | 9 | * |
| R4 | AC | 0 | = | / |

Rows on GPIO32, 33, 25, 26. Columns on GPIO27, 14, 12, 13. Extra buttons
(AI, DEL, UP, DOWN, MODE) on GPIO4, 16, 17, 21, 22 to ground.

## Finding the donor's real matrix

1. Open the calculator, lift the PCB, keep the rubber membrane.
2. Set `kKeypadRows`/`kKeypadCols` to whatever the membrane has (count the
   traces: a scientific is usually 6 rows by 8 columns).
3. Flash, then hold `MODE` to open Settings and press each key. The `Wiring`
   screen prints the row and column of the last press.
4. Fill `kKeymapFull` in `src/keypad.cpp` with what you measured.

This is the only step that cannot be done from a desk, and it is why the map
shipped in the repo is labelled a starting point.

## Power

TP4056 charges the cell; MT3608 lifts 3.7 V to 5 V into the dev board's VIN;
3V3 for the panel comes from the dev board. Battery sense is a 100k/100k divider
into GPIO34 (`CALC_PIN_VBAT`). Expect a 500 mAh cell to run the board for a few
hours with the WiFi associated; the panel backlight is the biggest drain.

## Fit

The window is about 61 x 20 mm. The 2.8" panel's active area is 57.6 mm across
once rotated, so the visible strip is 320 x 111 px and it fills 94% of the
window width. The panel is 42.7 mm tall, and the calculator is 11.1 mm thick, so
the panel body has to go *below* the window, into the space the top key rows
occupy. Read `docs/plan.md` section 4 before cutting anything: the three ways
out are a thicker donor, a 2.4" panel, or a 3D-printed back.

Mounting order that worked for other builds: display first (align it against the
window with the panel powered and showing a test pattern), then the dev board,
then the charger and boost, then the battery. Tape the panel with kapton; do not
glue the window until the alignment is right.
