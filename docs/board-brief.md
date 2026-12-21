# Board brief: the replacement PCB

The board that replaces the Casio PCB: ESP32-S3, the 2.8" panel, the keypad
contact pads under the donor's rubber membrane, charging and USB. This is a
brief, not a layout. It fixes the decisions and the numbers those decisions
rest on; the KiCad work comes after the donor is open and measured.

Prepared 22 December 2026. Prices in EGP at 54.0 EGP/USD (Central Bank of Egypt,
21 December 2026), from listings opened that day.

**This supersedes `docs/plan.md` section 4.** That section concluded the panel
body had to sit *below* the window and eat two key rows. It does not: the panel
goes *up*, into the space the solar cell leaves. The arithmetic is in section 1.

---

## 1. The depth budget: 11.1 mm, split into two zones

The case is 11.1 mm deep ([Casio spec](https://support.casio.com/global/en/calc/manual/fx-570ESPLUS_991ESPLUS_en/technical_informatoin/specifications.html)).
A 2.8" panel is 2.3 mm of glass and the ESP32-S3-WROOM-1 is 3.1 mm tall
([Espressif datasheet](https://documentation.espressif.com/esp32-s3-wroom-1_wroom-1u_datasheet_en.pdf)).
Put those in the same plane and it does not fit. So the interior is zoned along
the length of the case.

| Zone | Runs | Stack | Used | Free |
|---|---|---|---|---|
| A, display | case top to ~54 mm | front wall 1.2 + panel 2.3 | 3.5 mm | ~6.4 mm behind the panel |
| B, keypad | ~54 mm to the bottom | front wall 1.2 + key travel ~1.0 + membrane 0.8 + board 1.6 | 4.6 mm | ~4.0-4.5 mm behind the board |

Zone B's 4.0-4.5 mm is what sets the component height limit: the 3.1 mm ESP32
module fits on the back of the board with about a millimetre to spare. Zone A's
6.4 mm is where the battery goes, in the pocket the solar cell and the old LCD
leave behind.

### Why the panel goes up, not down

The window is 61 x 25.4 mm, measured by Ahmed on 22 December. Two independent
photo measurements of the same window gave 60.4-62.6 x 24.4-27.0 mm, so the
figure is agreed.

Rotated into landscape, the 2.8" glass is 69.2 mm across the case and 50.0 mm
along it; its active area is 57.6 x 43.2 mm, inset 3.4 mm at each end of the
50 mm side
([QD-TFT2803 spec](https://engineering.purdue.edu/477grp16/Files/refs/QD-TFT2803%20specification_v1.1.pdf)).
The window sits 22-48 mm down from the top of the case and the first key row
starts at about 55 mm.

Put the glass top edge 4 mm from the top of the case: the active area then runs
7.4-50.4 mm, which covers the whole 22-48 mm window, and the glass ends at
54 mm, just above the first key row. The 15 mm of dead glass above the window
hides behind the solar cell, which stays in place for looks and is opaque
anyway. Nothing is cut off the keypad and nothing is cut out of the front face.

The clearance that decides this is glass-bottom to first-key-row: 54 mm against
55 mm. It is a 1 mm margin on a photo measurement, so **confirm it before
ordering anything that depends on it** (section 8).

---

## 2. Board outline and mounting

Outline: copy the donor board, do not draw one from scratch. It is roughly
66 x 96 mm, from just under the panel's bottom edge to the bottom of the case,
with rounded corners.

The reliable way to capture it, and the pad positions with it: lay the original
board on a flatbed scanner next to a steel rule, scan at 600 dpi, import into
KiCad scaled by the rule, and trace. One scan gives the outline, the mounting
holes and the 50 pad centres to about 0.1 mm.

Mounting: reuse the original screw positions. The front shell has 4-6 bosses
with the screws entering from the back. Where the batch has moulded plastic pegs
instead of screws, drill them to 1.6 mm and use M2 x 4 self-tapping screws into
the same bosses.

Antenna: ESP32 module at the bottom end of the board, antenna pointing at the
bottom of the case, 10 mm keep-out with no copper, no battery and no panel
behind it. The plastic case is transparent to 2.4 GHz; the battery is not.

---

## 3. Panel: the bare panel, not the module as sold

| Option | Height in zone A | What it costs |
|---|---|---|
| 2.8" module as sold, on its 50 x 86 mm PCB | 4.40 mm, and 12.78 mm with the 2x13 header ([lcdwiki MSP2806/MSP2834](https://www.lcdwiki.com/res/MSP2807/MSP2806_Size.pdf)) | The header has to come off anyway, and the 86 mm PCB runs down into zone B, forcing two stacked boards |
| Bare 2.8" panel, 50 x 69.2 x 2.3 mm, 40-pin 0.5 mm FPC | 2.3 mm plus 0.3 mm of flex | Needs a 40-pin 0.5 mm FPC connector on the board |

Take the bare panel. It saves 1.8 mm in the tightest zone and leaves zone B
entirely for the main board. Two ways to get one: buy a bare panel, or buy the
cheap module and hot-air the panel's flex off its PCB. The second is cheaper and
is what the Egyptian stock makes practical, with the caveat that 40 fine pads is
a real desoldering job.

Check which edge the flex leaves on the panel actually bought. On the QD-TFT2803
drawing it comes off the 50 mm edge, which in landscape puts it at the side of
the case rather than the bottom. Both work; a side exit needs a few mm of width
for the fold.

The FPC connector sits on the board's top edge, at the panel's bottom edge, so
the flex folds once through 90 degrees and nothing else crosses the battery.

---

## 4. Keypad pads

**Geometry.** Interdigitated pair under each carbon pill: outer diameter 4.0 mm,
inner 2.0-2.5 mm, 0.25-0.3 mm gap between the two halves. Do not invent the
footprint: the KicadConductivePads library used by
[Absolut-CAS](https://github.com/AbuPaad/Absolut-CAS) is public domain and sized
for exactly this kind of rubber pad. Adjust the outer diameter to the pill
diameter measured off the donor's membrane.

**ENIG is mandatory.** Bare copper oxidises and the contact resistance climbs;
HASL is lumpy and wears the carbon pills. It is a paid upgrade on top of the $2
base price at JLCPCB, priced at checkout.

**Getting the spacing without the original board.** The membrane is the
template, not the PCB. Scan the rubber mat at 600 dpi with a rule in frame, the
50 carbon pills show up as dark discs, measure their centres. That is the pad
array. The board only supplies the pad-plane height and the hole positions, and
both come off the same scan of the board.

**Check before ordering:** print the pad layer at 1:1 on paper and lay the
membrane on it. Ten minutes, and it catches every mirror and offset error.

**The map.** The firmware already runs a 6 x 8 matrix (`kKeymapFull` in
`src/keypad.cpp`), 14 lines. The board must serve that map, not a new one, or
the firmware changes with it. The 6 x 8 shape fits the TCA9555 with two lines
spare (section 5).

**One conflict to fix.** `docs/hardware.md` puts keypad column 6 on GPIO19. On
the S3, GPIO19 and GPIO20 are the native USB pair. If the board takes USB
straight off the module, that column moves: GPIO4, 8 or 9 are free, and none of
them is a strapping pin.

---

## 5. The expander, and why it is optional

TCA9555 or PCA9555, TSSOP-24 or SOP-24, 2.3-5.5 V, I2C plus one interrupt line.
Fourteen of sixteen lines are used: port 0 as six row outputs (two spare), port 1
as eight column inputs.

Scanning: drive one row low, read the port, repeat. Add 10 k pull-ups on the
eight inputs rather than trusting the expander's weak internal ones, a 0.1 uF
decoupler, and wire INT to a GPIO if interrupt-driven scanning beats polling.

Then the arithmetic that argues against it. The ESP32-S3 has 36 GPIO. This build
needs 5 for SPI, 2 for USB, 2 for EN/BOOT, 1 for backlight and 14 for the
keypad: 24. The expander saves pins that do not need saving. Absolut-CAS used one
because they wanted an SD card and a camera; this build has neither.

**Decision: put the TCA9555 footprint on the board and mark it DNP.** Scan the
keypad straight off the ESP32 in v1 and populate the expander only if a later
version adds storage. It saves an IC, an I2C transaction per scan, and a failure
mode. If the expander is populated, the firmware needs a second keypad backend
behind the same `Keypad` interface; that is the only software cost.

The PCA9555D is 239.4 EGP at
[UGE](https://uge-one.com/product/pca9555d-16bit-gpio-expander-logic-chip-ic-smd-sop24)
and out of stock, the module is $2.90, so the part is not free in Egypt either.

---

## 6. Battery and charging

The 14500 cell the shops push is 14 mm across and cannot go in an 11.1 mm case.
It has to be a pouch, and it lives in zone A behind the panel.

| Part | Size | Price | Source |
|---|---|---|---|
| LiPo 3.7 V 1000 mAh | 5.2 x 34 x 50 mm | 120 EGP | [free-electronic](https://free-electronic.com/product/polymer-li-ion-single-cell-battery-3-7v-1000mah) |
| LiPo 603040, 1000 mAh | 6.0 x 30 x 40 mm | 150 EGP | [Makers](https://makerselectronics.com/product/603040-lipo-battery-cell-3-7v-1000mah) |
| LiPo 603035PT, listed 1000, 600 mAh actual | 6.0 x 30 x 35 mm | 75 EGP | [ElectronicsEgypt](https://electronicsegypt.com/p/lipo-battery-cell-603035pt-3-7v-1000mah-with-bms-and-solder-wires) |
| TP4056 Type-C module with protection | 28 x 17 mm | 18 EGP | [Makers](https://makerselectronics.com/product/tp4056-type-c-lithium-charging-module) |

Take the 5.2 mm cell: 1.2 front wall + 2.3 panel + 5.2 cell = 8.7 mm, leaving
2.4 mm against the 11.1. The 6 mm cells fit on paper and leave 1.6 mm, which is
too little once the cell's own protection board and wires are counted.

**Charging.** The TP4056 module for v1, because it brings USB-C, DW01 protection
and the indicator LEDs for 18 EGP. Change its charge resistor from 1.2 k to
2.4 k to drop 1 A to 500 mA: 1 A into a 1000 mAh pouch is 1C, and it gets warm
in a sealed plastic case.

**Load sharing.** The TP4056 has none, so running the ESP32 while charging can
fool the charge termination. Live with it in v1; put the standard P-MOSFET power
path on the board in v2.

**3.3 V.** An AMS1117 will not do: its dropout is over 1 V and a LiPo gives 0.4 V
of headroom at best. Use a low-dropout regulator, ME6211C33 (500 mA, about
120 mV) or the TPS73733 that Absolut-CAS chose. The S3 peaks near 355 mA
transmitting, so 500 mA is the floor.

**USB-C slot.** One 9 x 3.5 mm slot in the bottom edge of the back shell for the
charger's connector. It is the only hole in the case, and it lands where a real
fx-991ES has nothing.

---

## 7. Flashing

The S3 has native USB on GPIO19/20, so the whole flashing circuit is a USB-C
socket with two 5.1 k CC pull-downs, plus EN and BOOT buttons. No USB-serial
chip. Add a pair of exposed pads for a pogo-clip recovery in case the buttons end
up behind the shell.

For the bench build, use the dev board's own USB and design none of this yet.

---

## 8. Buy list, in two parts

### 8a. Bench parts, safe to buy now

Nothing here goes inside the case, so no measurement can make it wrong.

| Part | Price | Link |
|---|---|---|
| ESP32-S3 N16R8 dev board | 525 EGP | <https://makerselectronics.com/product/esp32-s3-n16r8-development-board-wifi> |
| 2.8" ILI9341 SPI panel, no touch | $4.99 = 270 EGP plus shipping | <https://alitools.io/en/showcase/2-8-inch-tft-lcd-module-240-320-without-touch-panel-ili9341-drive-ic-240-rgb-320-spi-interface-9-io-32764300681> |
| Same panel, second seller | $4.55-6.16 | <https://yipdeal.com/p/1005006623369442> |
| TP4056 Type-C module | 18 EGP | <https://makerselectronics.com/product/tp4056-type-c-lithium-charging-module> |
| LiPo 3.7 V 1000 mAh, 5.2 x 34 x 50 | 120 EGP | <https://free-electronic.com/product/polymer-li-ion-single-cell-battery-3-7v-1000mah> |
| Perfboard 10 x 15 cm FR4 | 35-44 EGP | <https://electronicsegypt.com/p/single-sided-fr4-pcb-board-10x15-cm-1-5mm> |

About 1,000 EGP, and it proves the firmware, the panel driver and the keypad
mapping on the bench. It will not fit in the case and is not meant to.

### 8b. Case-fit parts, conditional

Each of these depends on a measurement that is still approximate.

| Part | Price | What it is waiting on |
|---|---|---|
| Bare 2.8" panel, 50 x 69.2 x 2.3, 40-pin FPC | $4-8, or harvested from the 620 EGP module | The flex exit edge, and the 54 mm glass-bottom clearance in section 1 |
| Custom PCB, 5 pcs 2-layer 100 x 100 | $2 plus shipping, $8.06 Global Direct (27 days) or $19.04 DHL (6 days) = 540-1,135 EGP | Board outline and pad centres off the donor scan; internal depth and rib height |
| ENIG finish | paid upgrade, priced at checkout | Nothing; do it |
| ESP32-S3-WROOM-1-N16R8 module | $5.47 = 295 EGP ([LCSC](https://www.lcsc.com/product-detail/C2913202.html)) | Nothing, but only worth buying once the PCB is ordered |
| TCA9555 or PCA9555 | $2.90 module, or 239.4 EGP IC | Nothing; DNP in v1 |
| 2.8" module, 620 EGP, local | [ElectronicsEgypt](https://electronicsegypt.com/p/2-8-inch-spi-tft-touch-display-ili9341-240x320-with-touch-pen) | Its 50 x 86 mm PCB is the one thing that certainly will not go in zone A. Buy it only to harvest the panel |

Full first-article cost if everything is ordered: about 1,450-2,400 EGP, and it
yields five boards.

---

## 9. What is settled, and what is not

**Settled, sourced:** case 11.1 x 77 x 161.5 mm; panel 50 x 69.2 x 2.3 mm with a
43.2 x 57.6 mm active area; module PCB 50 x 86 mm, 4.40 mm thick without the
header; ESP32-S3-WROOM-1 18 x 25.5 x 3.1 mm; the zone arithmetic; every price in
section 8; the ESP32 having enough pins to skip the expander.

**Needs the donor open, or a caliper:**

1. The window aperture to the millimetre. 61 x 25.4 is his tape-measure figure
   and my photo agrees, but neither is a caliper.
2. The internal depth and the height of the ribs inside the back shell, which
   decide whether the module needs 3.1 mm or less.
3. The screw boss positions, diameters and thread.
4. The board outline and the 50 pad centres, from the scan in section 2.
5. The rubber pill diameter, which sets the pad outer diameter.
6. The flex exit edge on the panel actually bought.
7. Whether the back shell is clear where the battery sits, behind the solar
   cell.
8. The glass-bottom to first-key-row clearance, the 1 mm margin in section 1.

Items 1, 3, 4, 5 and 8 all come out of the same hour with the donor open and a
scanner. Nothing should be ordered from 8b before then.

---

## 10. Sources

| Claim | Source |
|---|---|
| Case 11.1 x 77 x 161.5 mm | <https://support.casio.com/global/en/calc/manual/fx-570ESPLUS_991ESPLUS_en/technical_informatoin/specifications.html> |
| Case 11.1 x 80 x 162 mm (the older, rounded figure Casio also publishes) | <https://www.casio.com/content/dam/casio/global/support/manuals/calculators/pdf/004-en/f/fx-570_991ES_PLUS_EN.pdf> |
| 96 x 31 dot LCD, zebra-bonded | <https://www.casio.com/content/dam/casio/global/support/manuals/calculators/pdf/004-en/f/fx-570_991ES_PLUS_EN.pdf> ; <https://www.ifixit.com/Answers/View/529303/Replacing+LCD+Screen+that+got+cracked> |
| Panel outline 50 x 69.2, active 43.2 x 57.6, ILI9341V | <https://engineering.purdue.edu/477grp16/Files/refs/QD-TFT2803%20specification_v1.1.pdf> |
| 2.8" module PCB 50 x 86, 4.40 mm without header, 12.78 mm with | <https://www.lcdwiki.com/res/MSP2807/MSP2806_Size.pdf> ; <https://www.lcdwiki.com/res/MSP2833_MSP2834/2.8inch_SPI_Module_MSP2834_Size.pdf> |
| ESP32-S3-WROOM-1 18 x 25.5 x 3.1 mm | <https://documentation.espressif.com/esp32-s3-wroom-1_wroom-1u_datasheet_en.pdf> |
| Keypad pad footprints, board architecture, what a working build used | <https://github.com/AbuPaad/Absolut-CAS> |
| Shell hollowing, ENIG requirement, keeping the membrane | <https://github.com/Omgisawsome/stealth-calculator> |
| 5 pcs 2-layer 100 x 100 from $2, shipping $8.06 / $19.04 | <https://pcbshopper.com/> ; <https://jlcpcb.com/help/article/how-do-i-place-an-order> |
| USD/EGP 54.0 | <https://banklive.net/en/exchange-rate-usd-to-egp-today> |
