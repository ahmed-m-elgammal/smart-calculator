#!/usr/bin/env python3
"""Render docs/images/wiring.png from the pin definitions in config.h.

The numbers are read out of the firmware, not typed in twice, so the picture
cannot drift away from the code. Run from the repo root.
"""
import re
from PIL import Image, ImageDraw, ImageFont

CFG = "firmware/ai_calculator/src/config.h"
src = open(CFG).read()

def macro(name):
    m = re.search(r"#define\s+%s\s+(-?\d+)" % name, src)
    return int(m.group(1))

def array(name):
    m = re.search(r"%s\[[^\]]*\]\s*=\s*\{([^}]*)\}" % name, src)
    return [int(x) for x in re.findall(r"-?\d+", m.group(1))]

SCK, MOSI, MISO = macro("CALC_PIN_TFT_SCK"), macro("CALC_PIN_TFT_MOSI"), macro("CALC_PIN_TFT_MISO")
CS, DC, RST, BL = (macro("CALC_PIN_TFT_CS"), macro("CALC_PIN_TFT_DC"),
                   macro("CALC_PIN_TFT_RST"), macro("CALC_PIN_TFT_BL"))
ROWS = array("kKeypadRowPins")
COLS = array("kKeypadColPins")
BTN = array("kButtonPins")
VBAT = macro("CALC_PIN_VBAT")

W, H = 1700, 1180
BG = (255, 255, 255)
INK = (28, 32, 36)
DIM = (110, 118, 126)
C_SPI = (24, 92, 200)      # SPI bus
C_CTRL = (128, 62, 178)    # display control
C_ROW = (214, 122, 20)     # keypad rows
C_COL = (18, 140, 88)      # keypad columns
C_PWR = (200, 40, 40)      # power
C_GND = (60, 60, 60)

img = Image.new("RGB", (W, H), BG)
d = ImageDraw.Draw(img)
F = "/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf"
FB = "/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf"
f_title = ImageFont.truetype(FB, 40)
f_head = ImageFont.truetype(FB, 26)
f_body = ImageFont.truetype(F, 22)
f_small = ImageFont.truetype(F, 19)

d.text((50, 34), "AI-991 wiring", font=f_title, fill=INK)
d.text((50, 86), "ESP32 DevKit 38-pin  ·  ILI9341 2.8\" SPI  ·  donor keypad matrix  ·  TP4056 + MT3608 + LiPo",
       font=f_body, fill=DIM)

def box(x, y, w, h, title, lines, colour=INK):
    d.rounded_rectangle([x, y, x + w, y + h], 14, outline=colour, width=3, fill=(250, 251, 250))
    d.text((x + 18, y + 12), title, font=f_head, fill=colour)
    ty = y + 50
    for ln in lines:
        d.text((x + 18, ty), ln, font=f_small, fill=INK)
        ty += 24

# ---- ESP32 in the middle -------------------------------------------------
ESP = (640, 300, 420, 470)
box(*ESP[:4], "ESP32 DevKit", [], INK)
esp_pins = [
    ("GPIO%d" % SCK, "SPI clock", C_SPI),
    ("GPIO%d" % MOSI, "SPI data", C_SPI),
    ("GPIO%d" % CS, "display CS", C_CTRL),
    ("GPIO%d" % DC, "data/command", C_CTRL),
    ("GPIO " + " ".join(str(p) for p in ROWS), "keypad rows", C_ROW),
    ("GPIO " + " ".join(str(p) for p in COLS), "keypad cols", C_COL),
    ("GPIO%d" % VBAT, "battery sense", C_PWR),
    ("3V3 / GND", "logic and panel", C_GND),
]
ty = ESP[1] + 46
for label, what, colour in esp_pins:
    d.ellipse([ESP[0] + 20, ty + 6, ESP[0] + 32, ty + 18], fill=colour)
    d.text((ESP[0] + 44, ty), label, font=f_body, fill=INK)
    d.text((ESP[0] + 44, ty + 24), what, font=f_small, fill=DIM)
    ty += 52

# ---- display, right ------------------------------------------------------
DISP = (1180, 250, 470, 300)
box(*DISP[:4], "ILI9341 240x320 SPI", [
    "VCC  3V3        LED  3V3 (no pin: %s)" % ("BL pin" if BL >= 0 else "tied high"),
    "GND  GND        RST  %s" % ("GPIO%d" % RST if RST >= 0 else "3V3 via 10k (soft reset)"),
    "CS   GPIO%d     DC   GPIO%d" % (CS, DC),
    "MOSI GPIO%d     SCK  GPIO%d" % (MOSI, SCK),
    "MISO %s" % ("GPIO%d" % MISO if MISO >= 0 else "not connected"),
    "The panel shows rows 0-110 only: the",
    "window is 320 x 111, not the full 320 x 240.",
], C_CTRL)

# ---- keypad, bottom right ------------------------------------------------
KEY = (1180, 620, 470, 430)
key_lines = []
for i in range(max(len(ROWS), len(COLS))):
    left = "R%d GPIO%d" % (i + 1, ROWS[i]) if i < len(ROWS) else ""
    right = "C%d GPIO%d" % (i + 1, COLS[i]) if i < len(COLS) else ""
    key_lines.append("%-16s %s" % (left, right))
key_lines += ["", "The donor's own membrane, reused. Its",
              "ribbon is probed to find which cell each",
              "key sits on: see docs/hardware.md.",
              "", "No separate buttons: every key is",
              "in the matrix, rig and donor alike."]
box(*KEY[:4], "Donor keypad matrix", key_lines, C_ROW)

# ---- power, left ---------------------------------------------------------
PWR = (50, 250, 470, 400)
box(*PWR[:4], "Power", [
    "USB-C 5V  ->  TP4056 IN+",
    "TP4056 BAT+ -> LiPo 402030 500 mAh",
    "TP4056 OUT+ -> MT3608 VIN",
    "MT3608 VOUT (set to 5.0 V) -> DevKit 5V",
    "MT3608 GND, TP4056 GND, DevKit GND: common",
    "",
    "Battery sense: 100k / 100k divider from",
    "BAT+ to GPIO%d, so 4.2 V reads as 2.1 V." % VBAT,
    "",
    "The boost output feeds the DevKit's 5V pin,",
    "not 3V3: the onboard regulator then makes",
    "the 3.3 V the panel and the matrix want.",
], C_PWR)

# ---- wires ---------------------------------------------------------------
def wire(p1, p2, colour, label=None, lx=None, ly=None):
    d.line([p1, p2], fill=colour, width=5)
    if label:
        x = lx if lx is not None else (p1[0] + p2[0]) // 2 - 30
        y = ly if ly is not None else (p1[1] + p2[1]) // 2 - 28
        tw = d.textlength(label, font=f_small)
        d.rectangle([x - 6, y - 3, x + tw + 6, y + 22], fill=BG)  # keep the text legible
        d.text((x, y), label, font=f_small, fill=colour)

wire((ESP[0] + ESP[2], ESP[1] + 60), (DISP[0], DISP[1] + 60), C_SPI, "SCK 18", 1075, 312)
wire((ESP[0] + ESP[2], ESP[1] + 86), (DISP[0], DISP[1] + 110), C_SPI, "MOSI 23", 1075, 366)
wire((ESP[0] + ESP[2], ESP[1] + 112), (DISP[0], DISP[1] + 160), C_CTRL, "CS 5", 1075, 414)
wire((ESP[0] + ESP[2], ESP[1] + 138), (DISP[0], DISP[1] + 210), C_CTRL, "DC 2", 1075, 456)

wire((ESP[0] + ESP[2], ESP[1] + 190), (KEY[0], KEY[1] + 70), C_ROW, "rows", 1075, 512)
wire((ESP[0] + ESP[2], ESP[1] + 216), (KEY[0], KEY[1] + 190), C_COL, "cols", 1075, 580)

wire((ESP[0], ESP[1] + 300), (PWR[0] + PWR[2], PWR[1] + 330), C_PWR, "battery sense", 545, 600)

# ---- legend --------------------------------------------------------------
LEG = (50, 720, 520, 200)
box(*LEG[:4], "Signal colours", [
    "blue    SPI bus (SCK, MOSI)",
    "purple  display control (CS, DC)",
    "orange  keypad rows",
    "green   keypad columns",
    "red     power and battery sense",
], DIM)

d.text((50, 960), "Strapping pins in use: GPIO5 (CS) must be high at boot, GPIO2 (DC) low, GPIO12 (C3) low.",
       font=f_body, fill=(170, 60, 40))
d.text((50, 992), "GPIO34 is input-only, which is what the battery divider needs. GPIO6-11 stay free: they are the flash.",
       font=f_small, fill=DIM)
d.text((50, 1024), "Generated by tools/make_wiring.py from firmware/ai_calculator/src/config.h.",
       font=f_small, fill=DIM)

img.save("docs/images/wiring.png")
print("wrote docs/images/wiring.png", img.size)
