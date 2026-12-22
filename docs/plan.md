# AI calculator: build plan, chips, Egypt prices, and the zero-hardware path

Prepared 20 December 2026. All prices checked on Egyptian store listings that day unless a different date is shown. Prices are EGP as listed, nothing converted.

**Short version:** it is a small computer wearing a calculator as a coat. An ESP32 draws a chat UI on a display that sits where the calculator's LCD used to be, the calculator's own keys become the keyboard, and the model call happens over WiFi. It is buildable for about **1,200 to 1,500 EGP** in parts. The only genuinely hard part is depth: a pocket scientific calculator is 11 mm thick, and you are trying to hide a screen, a battery and a board in there.

You can build and use the entire thing **before any part arrives**, in a browser, with a real ESP32, a real display and a real API call. That is section 6 and it costs 0 EGP.

---

## 1. What the thing actually is

Three layers, nothing magic:

1. **A display** that replaces the calculator's LCD behind the same window.
2. **A microcontroller with WiFi** (ESP32) that draws the interface and talks to an API.
3. **The calculator's own keypad**, rewired to the ESP32 as a matrix keyboard.

What fools people: the shell, the keys and the weight are real. Only the glass changed. In the video you saw, the giveaway is the status bar (WiFi, battery, clock) and the greyscale-green look, which is either a monochrome panel or a colour panel under a green filter.

People have already built this, which is good news for you: their mistakes are documented.

- A Casio fx-991ES PLUS with an ESP32, an MCP23017 I/O expander and a 0.96" OLED hidden behind the solar panel, powered by a LiPo + TP4056 + boost + 3.3 V regulator, talking to Telegram and an AI API. Instructables guide and Hackster write-up: <https://www.instructables.com/Turning-a-Casio-Calculator-Into-an-AI-Device-Using/> and <https://www.hackster.io/news/the-scientific-calculator-that-doubles-as-a-secret-messenger-5c71eb69895c>. Open firmware: <https://github.com/akram4401/casio-ai-calculator-esp32>.
- Someone on r/diyelectronics test-fitted a 320x240 SPI TFT inside an FX-991ES and an FX-82AU: <https://www.reddit.com/r/diyelectronics/comments/1vath8e/esp32_powered_casio_calculator/>.

The difference between those builds and what you want: they put a tiny OLED in the solar window and kept the calculator's screen. You want the **main window** to become the screen. That is the harder version, and section 4 is where it gets decided.

---

## 2. The display decision

Two families. Real numbers for both.

| | Mono graphic LCD (ST7565, 128x64) | Colour TFT (240x320) |
|---|---|---|
| Resolution | 128 x 64, 1 bit | 240 x 320, 16 bit |
| Width you can show in a 61 mm window | 128 px | 240 to 320 px |
| Colour | none | full |
| Native look | exactly like a calculator LCD | needs a green filter film to pass |
| Price in Egypt | 275 EGP (UGE, in stock) | 490 EGP (2.4") / 600 to 620 EGP (2.8") |
| Soldering | 1x20 header | header on the 2.8" module, FPC on a bare 2.4" panel |

**Recommendation: colour TFT, cropped.** Two reasons that decide it:

- The calculator's own screen is 192x63 dots. A 128x64 mono panel is **narrower than the screen you are replacing**, so text would be coarser than the original. A 240x320 TFT rotated gives 320 px across, which is sharper than the Casio it replaces.
- The UI you saw has a status bar, a logo and multi-line text. That wants colour and a real font.

To keep the calculator look, put a green-tinted film or a green-tinted acrylic window over the TFT and use a light background with dark text. That is what makes it read as an LCD at a glance.

If you would rather have the most authentic screen and the lowest cost, the mono panel is a legitimate choice: 275 EGP, and the UI becomes a 128x64 terminal, about 21 characters by 8 lines. It will look more like a calculator and less like the video.

**2.4" or 2.8"?** Both are 240x320, so this is purely mechanical and it is settled by one measurement (section 4).

| Panel | Active area | Outline | Visible strip in a 20 mm window | Pixels visible | Fills the window |
|---|---|---|---|---|---|
| 2.4" 240x320 | 36.72 x 48.96 mm | 42.72 x 60.26 x 2.3 mm | 48.96 x 20 mm | 320 x 130 | 80% of width |
| 2.8" 240x320 | 43.2 x 57.6 mm | 50.0 x 69.2 x 2.3 mm | 57.6 x 20 mm | 320 x 111 | 94% of width |

Both rotated 90 degrees so the 320-pixel axis runs across the window. Pixel pitch is square in both orientations (0.18 mm on the 2.8", 0.153 mm on the 2.4"), so text is not stretched.

- 2.4" wins on vertical room (130 lines of pixels vs 111), thickness, price, and it needs 23 mm of space below the window instead of 30 mm.
- 2.8" wins on look (fills 94% of the window instead of 80%) and on wiring (it comes as a finished module with a 0.1" header, and it is exactly the part the simulator in section 6 simulates).

---

## 3. Bill of materials

| # | Part | What it does | Cheapest workable | Better | Where and when |
|---|---|---|---|---|---|
| 1 | Donor calculator, ClassWiz-style, 552 functions | The shell, the keys, the window | 531 EGP, Deli ED-991EX (pricelens, 20 Dec 2026) | 649 EGP, same model, Jumia, in stock | <https://pricelens.store/en/products/deli-ed-991-ex-scientific-calculator-552function-10-2-digits-black> , <https://www.jumia.com.eg/ar/deli-ed-991-ex-scientific-calculator-552function-102-digits-black-134032730.html> |
| 1b | Cheaper donor (thicker body) | Same job, but a two-zone window | 366 EGP, generic fx-991ES PLUS clone | 550 EGP | <https://www.jumia.com.eg/ar/generic-fx-991es-plus-scientific-calculator-chinese-for-school-students-417-functions-2nd-edition-with-hard-case-135259953.html> |
| 2 | ESP32 DevKit, 38-pin, CP2102 | The brain: WiFi, display, keypad scan | 180 EGP, Free-Electronic, in stock | 235 EGP Type-C, Free-Electronic; 340 EGP Ampere; 350 EGP Maamoon | <https://free-electronic.com/product/esp32-development-board-38-pin/> |
| 2b | ESP32-C3 SuperMini (small alternative) | Same brain, 22x18 mm, fewer pins | 275 EGP, Most Electronics | 275 EGP, Ekostra | <https://mostelectronic.com/shop/arduino-development-boards/esp32-c3-super-mini-development-module/> |
| 3 | 2.8" TFT, 240x320, ILI9341, SPI | The screen | 600 EGP, Ampere, in stock | 620 EGP, ElectronicsEgypt | <https://ampere-electronics.com/product/2-8-inch-tft-lcd-shield-touch-display-module-for-arduino> , <https://electronicsegypt.com/p/2-8-inch-spi-tft-touch-display-ili9341-240x320-with-touch-pen> |
| 3b | 2.4" TFT, 240x320, ST7789, SPI | Slimmer screen | 490 EGP, OP-Tronic via ElectronicsEgypt (list updated 14 Nov 2026) | 650 EGP, 2.4" ILI9341 with touch, Electra | <https://electronicsegypt.com/p/2-4-inch-tft-spi-display-240x320-with-st7789-driver> |
| 3c | Mono alternative, 128x64 ST7565, green backlight | The authentic LCD look | 275 EGP, UGE, in stock | 475 EGP, 128x64 graphic LCD via Lampatronics | <https://uge-one.com/product/graphic-st7565-positive-lcd-128x64-with-green-backlight-3-3v/> |
| 4 | TP4056 Type-C charger with protection | Charges the LiPo safely | 18 EGP, Makers Electronics | 22 EGP, Ampere | <https://makerselectronics.com/product/tp4056-type-c-lithium-charging-module/> |
| 5 | MT3608 boost converter | Lifts the 3.7 V cell to 5 V for the dev board's VIN | 25 EGP, lowest via ElectronicsEgypt | 30 EGP, Free-Electronic | <https://electronicsegypt.com/p/mt3608-adjustable-dc-dc-step-up-boost-converter-module> |
| 6 | LiPo 3.7 V 500 mAh, 402030 (4 x 20 x 30 mm) | Power | 86 EGP, Jumia | 90 EGP, Free-Electronic (but 9 mm thick, too thick for this) | <https://www.jumia.com.eg/generic-402030-li-polymer-rechargeable-battery-3.7v-500mah-4x20x30mm-with-protection-board-134785528.html> |
| 7 | Jumper wires, 65 pcs | Prototyping | 40 EGP, Makers | 40 EGP, ElectronicsEgypt | <https://makerselectronics.com/product/jumper-wires-for-breadboard-65/> |
| 8 | AMS1117 3.3 V module (optional) | Only if you feed 3.3 V parts from 5 V separately | 12 EGP, Most Electronics | 15 EGP, Lampatronics | <https://mostelectronic.com/shop/sensors/ams1117-3-3v-power-module-board-800ma/> |
| 9 | MCP23017 I/O expander (only for the C3 route) | 16 extra pins for the keypad | 144.90 EGP each, Aetronix, pack of 5 | 388.50 EGP, UGE, out of stock | <https://eg.aetronix.com/product/microchip/mcp23017-eso/ic-mcp23017-eso> |
| 10 | Consumables: slide switch, 2 x 100k resistors, 30 AWG wire, kapton tape, double-sided tape | Power switch, battery divider, wiring inside the shell | **estimate 60 to 100 EGP** at any of these stores | | not itemised, these are shelf items |

Notes on the list:

- **Skip the MCP23017 if you use the 38-pin DevKit.** It has about 25 usable GPIOs, which is enough for a key matrix directly. The expander only earns its place with a C3 SuperMini (11 GPIO). It is also expensive here (145 to 389 EGP), which is a bad trade.
- **Skip the AMS1117.** The dev board already has a 3.3 V regulator on it. Feed 5 V into VIN and take 3.3 V from the 3V3 pin for the display.
- The TP4056 has no load-sharing, so charging while running is not ideal. Acceptable for a toy; unplug the battery or add a load-sharing board later if it bothers you.

**Totals**

| Build | Parts | Cost |
|---|---|---|
| Bench build, no shell, no display yet | DevKit + wires | 220 EGP |
| Bench build with screen | DevKit + 2.8" + wires | 820 EGP |
| Full build, cheapest | DevKit 180 + 2.4" 490 + power 129 + donor 366 + wires 40 | 1,205 EGP |
| Full build, recommended | DevKit 180 + 2.8" 600 + power 129 + donor 531 + wires 40 | 1,480 EGP |

---

## 4. Fit: the only part that can actually stop the build

> **Superseded in part by [`board-brief.md`](board-brief.md).** The panel goes
> *above* the window, behind the solar cell, not below it into the key rows: the
> glass ends about 1 mm above the first key row, and the visible strip is
> 320 x 141 px, not 320 x 111. The numbers are in section 1 of that file.
> Everything else below still holds for the general fit argument.

### 4.1 The donor's dimensions (sourced)

Casio's own catalogue gives the ClassWiz EX family as **11.1 x 77 x 165.5 mm** for the fx-991EX and **13.8 x 77 x 165.5 mm** for the fx-82EX, fx-350EX and fx-570EX, all with a **192 x 63 dot** display (<https://www.casio.com/content/dam/casio/global/calculator/scientific-calculators/catalog/Classwiz_EX_Catalog.pdf>). The fx-991ES PLUS 2nd edition is 13.8 x 77 x 161.5 mm (<https://www.casio.com/content/dam/casio/global/calculator/scientific-calculators/catalog/fx-ES_PLUS_2.pdf>).

The fx-991EX is discontinued and replaced by the fx-991CW (<https://www.casio.com/us/scientific-calculators/product.FX-991EX/>), which is why clones and the 991ES PLUS are the practical donors.

Practical consequence: **prefer a 13.8 mm body over an 11.1 mm one.** Those 2.7 mm are the difference between "everything fits" and "the back cover will not close".

### 4.2 The window, and the one measurement that decides the build

The original window is about **61 x 20 mm** (192 dots at roughly 0.32 mm pitch). I could not find a published dimension for the window opening, so **treat 61 x 20 as an estimate and measure yours with calipers before cutting anything.** Measuring it takes two minutes and it decides which panel you buy.

Then measure one more thing, with the calculator open:

> **Measurement A: from the bottom edge of the window opening down to the first row of key contact pads on the PCB.**

Decision rule:

| Measurement A | What fits |
|---|---|
| 30 mm or more | 2.8" panel, no key lost, fills 94% of the window |
| 23 to 30 mm | 2.4" panel, no key lost, fills 80% of the window |
| less than 23 mm | only a small panel fits without surgery (1.3" 240x240, 290 EGP, 27 x 27 mm), and the UI becomes a small square in the middle of the window |

Why the numbers are what they are: both panels are 240x320. Rotated so the 320-pixel axis runs horizontally, the panel is 42.7 mm tall (2.4") or 50.0 mm tall (2.8"). The window already covers 20 mm of that, so the panel needs 22.7 mm or 30 mm of space *below* the window. If that space is occupied by keys, the keys whose contact pads fall inside the display cutout stop working. On a 165 mm calculator, 23 mm is about two key rows.

### 4.3 Depth budget

Measured parts: panel 2.3 mm bare (Winstar datasheet for the 2.8" panel: 50.0 x 69.2 x 2.3 mm, active 43.2 x 57.6 mm, <https://www.winstar.com.tw/products/tft-lcd/module/ili9341-tft.html>; the 2.4" panel is 42.72 x 60.26 x 2.3 mm per Ronbo, <https://www.ronboe.com/shop/rb024d18n01a2>). A module on a PCB with a pin header adds about 2.5 mm.

| Item | Thickness |
|---|---|
| Front shell + window bezel | ~2.0 mm |
| Key rubber + key travel | ~3.0 mm |
| Original keypad PCB | ~0.8 mm |
| Display, bare panel + FPC adapter | ~3.0 mm |
| Display, module with PCB and header | ~5.0 mm |
| LiPo 402030 | 4.0 mm |
| Back cover | ~1.2 mm |

Stacked flat, that is about 10 mm with a bare panel and 12 mm with a module. A 13.8 mm donor has roughly 10.5 mm of usable internal depth. An 11.1 mm donor has about 7.5 mm. So:

- **13.8 mm donor + bare panel:** comfortable, battery fits beside or below the display.
- **13.8 mm donor + module:** tight, the battery has to go in a zone with no keys (the old solar cell or LR44 bay area).
- **11.1 mm donor + module:** does not fit. Do not buy a slim donor for a module.

### 4.4 How the keys get wired

The original PCB is also the surface the rubber key pills press against, so you cannot simply throw it away.

**Method A, keep the original PCB (recommended for v1).** Open the calculator, lift out the LCD, then cut the PCB only where the new display has to pass through, using a Dremel or a fine saw. Solder 8 row wires and 8 column wires to the matrix traces, feed them to the ESP32, and scan the matrix in firmware. Add 10k pull-ups on the columns because the original chip is unpowered and its pins float. This keeps every key working and is reversible if you keep a second donor.

**Method B, custom keypad PCB (the clean version, v2).** Design a board with the same interdigitated pad pattern as the original, plus an ESP32 footprint and the display connector, and order it from a fab. The r/diyelectronics builder did exactly this. It removes all the hand wiring and lets you place the display exactly where you want.

**Finding the matrix.** With the calculator open and unpowered, put a multimeter in continuity mode on the pad pairs. Pads that share a row trace beep together. Write the map down as an 8x8 grid before you solder anything; you will need it in the firmware anyway.

**Thin alternative: a membrane keyboard.** The rubber sheet itself is fine, you are only replacing what is behind it. Do not try to glue tactile switches under the rubber pills; they are too thick and they feel wrong.

### 4.5 Mounting the panel

1. Remove the LCD and its metal frame.
2. Cut the PCB opening so the active area is exactly behind the window opening, no more. Mask the panel edges with black tape so no light leaks around the window.
3. Sit the panel on a bed of double-sided foam tape so it is flush with the inside of the faceplate.
4. Add the green filter film between the panel and the window if you want the LCD look.
5. Route the FPC or header away from the key travel, and tape it down. A flexing ribbon will fail within weeks.

If the panel does not fit inside the window opening and you do not want to cut the keypad, the honest alternatives are: a custom laser-cut acrylic faceplate (a 3 mm black front with a window cut to the panel's exact active area, bolted to the calculator's back shell, roughly 200 to 400 EGP at a Cairo laser shop), or a bigger donor such as a used graphing calculator, which is about 21 mm thick with a much taller window. Both change the look away from the pocket calculator in the video.

---

## 5. Firmware

### 5.1 Stack

| Layer | Choice | Why |
|---|---|---|
| Build | PlatformIO in VS Code, `platform = espressif32`, `framework = arduino` | One config file, no board-manager clicking, and the same code runs in the simulator |
| Display driver | **TFT_eSPI** (Bodmer) | Fast SPI, sprite buffers, DMA, supports ILI9341 and ST7789 with one `User_Setup.h` |
| UI | TFT_eSPI sprites plus your own layout code, 8-bit sprite (320 x 130 x 1 = 42 KB) | Fits in ESP32 RAM with WiFi on. LVGL 9 also works and gives scrolling lists and widgets, but it wants more RAM and a learning curve you do not need for a 5-line chat screen |
| WiFi setup | WiFiManager captive portal on first boot, credentials in NVS | You never reflash to change networks |
| HTTP | `HTTPClient` + `WiFiClientSecure` + **ArduinoJson 7** | Standard, small, well documented |
| OTA | `ArduinoOTA` | The case will be closed. Without OTA every firmware change means opening it again |
| Keys | FreeRTOS task, 5 ms matrix scan, 20 ms debounce, a small event queue | Keys must not block the display or the network |

### 5.2 The UI on a 320 x 130 strip

- 12 px status bar: WiFi icon, battery percent from the divider, clock from NTP.
- 12 px header: the model name, and a small logo bitmap if you want the ChatGPT mark.
- 96 px body: 6 lines of an 8x13 bitmap font, about 38 characters per line. That is enough for a short answer, and it is what makes it look like the video.
- Last 10 px: a hint line, for example `OK=ask  DEL=back`.

Input: the calculator's own keys. On the ClassWiz layout you have digits, operators, a 4-way replay pad and ALPHA letters. Use the replay pad to move a cursor over an on-screen 4x5 letter grid, `=` to select, `DEL` to backspace, and one dedicated key (for example `ALPHA`) to switch between "calculator mode" and "chat mode".

### 5.3 The API, and what a question actually costs

Two options, both fine on an ESP32 over HTTPS:

- **Gemini free tier.** The pricing page lists `gemini-3.8-flash`, `gemini-3.6-flash` and `gemini-3.5-flash-lite` with input and output **free of charge** on the Free tier, and paid rates of $0.75 / $3.75 and $0.30 / $2.50 per million tokens (<https://ai.google.dev/gemini-api/docs/pricing>, checked 20 Dec 2026). The exact requests-per-minute and per-day limits are no longer published as a table; Google now says to read your own limits in AI Studio (<https://ai.google.dev/gemini-api/docs/rate-limits>). Practical reading: free for a personal device at a few dozen questions a day, and you should check your project's numbers in AI Studio rather than trust a blog.
- **OpenAI.** The cheapest current model is `gpt-6-luna` at **$0.10 per million input tokens and $0.50 per million output tokens** for short-context requests (<https://developers.openai.com/api/docs/pricing>, checked 20 Dec 2026).

Cost per question, using the OpenAI numbers because they are the ones with a published rate:

- Input: system prompt ~150 tokens + 3 turns of history ~150 + your question ~20 = **~320 tokens** = $0.000032
- Output: ~120 characters is ~40 tokens, plus overhead = **~60 tokens** = $0.00003
- **Total ~$0.00006 per question.** A hundred questions a day is $0.006, or about **19 cents a month**.

So cost is not the constraint. Use the Gemini free tier for zero, and keep the OpenAI path as a fallback in the same code (both are a JSON POST; keep the request builder behind one function).

Two real cautions:

- **The key lives on the device.** Anyone who opens the calculator can read the API key out of flash. Use a key with a hard spend cap, and do not reuse your main key.
- **TLS needs a certificate.** Either pin the root CA for your provider or call `setInsecure()`. `setInsecure()` means anyone on the same WiFi can read your traffic and your key. Pin the CA; it is ten extra lines.

### 5.4 Power

Chain: LiPo → TP4056 (charge and protection) → MT3608 set to 5.0 V → dev board VIN → on-board 3.3 V for the display. A 100k/100k divider from the battery to an ADC pin gives the battery percent for the status bar.

Runtime is the honest weak point. An ESP32 with WiFi on draws tens to low hundreds of milliamps; a 500 mAh cell gives **hours of continuous use, not days**. Measure it, do not trust a number from me. Deep sleep between questions (wake on a key press through an EXT0 interrupt) is what makes it last weeks on standby. That is a firmware feature, not a battery feature.

---

## 6. Running it with no hardware at all

This is the part that means you can start today.

### 6.1 Wokwi: the whole device in a browser tab, free

Wokwi simulates an ESP32 and a 2.8" ILI9341 240x320 display, and it gives the simulated ESP32 **full internet access** through a virtual access point called `Wokwi-GUEST` (<https://docs.wokwi.com/guides/esp32-wifi>, part reference <https://docs.wokwi.com/parts/wokwi-ili9341>, supported parts <https://docs.wokwi.com/getting-started/supported-hardware>).

That means the simulator can run your actual firmware and make a real API call. Steps:

1. New project, board `ESP32 DevKit v1`, add the `wokwi-ili9341` part.
2. Wire it: SCK 18, MOSI 23, CS 5, DC 2, RST 4, BL 15, VCC 3V3, GND.
3. In `User_Setup.h` set `ILI9341_DRIVER`, those pins, and 40 MHz SPI.
4. WiFi: `WiFi.begin("Wokwi-GUEST", "", 6);` then your normal HTTPS call.
5. Add 4 or 5 `wokwi-pushbutton` parts as a stand-in for the calculator keys, wired to the GPIOs your matrix will use.
6. Draw the UI into a 320x130 sprite and push it to rows 0 to 129 of the panel. The rest of the simulated panel is your masking guide: whatever is outside the strip is what the calculator's bezel will hide.

You get: the real UI, the real font, the real latency, the real API response, on a screen that is exactly the panel you will buy. All of section 5 can be finished and debugged before a single part arrives.

### 6.2 Desktop pixel design

For iterating on layout at exactly 320x130, either run LVGL's PC simulator (`lv_port_pc_vscode`, <https://github.com/lvgl/lv_port_pc_vscode>) with a 320x130 display, or, faster, mock the layout in a 320x130 HTML canvas or a Python/PIL script. You are a developer; a 60-line mock that renders the status bar, six text lines and the keyboard grid will settle the design in an hour.

### 6.3 With only a dev board, no display

Flash the board and have it serve a page that streams the same sprite buffer over WebSocket, drawn into a 320x130 canvas in your browser. About 80 lines. Now the board is the device and your phone or laptop is the screen. This is also the fastest way to test the keypad scan and the API path without the panel.

### 6.4 With nothing at all

Write the firmware against the Wokwi project, keep the display code behind a `Display` interface with a `SerialDisplay` implementation that prints the sprite as ASCII to the monitor, and the UI logic becomes testable on any machine.

---

## 7. What can go wrong, and the order to buy in

| Risk | How likely | What to do |
|---|---|---|
| Depth: the shell will not close | High on an 11 mm donor | Buy a 13.8 mm-thick donor; use a bare panel, not a module |
| Window smaller than expected, or not 3:1 | Medium | Measure before ordering the display. This is why the donor is bought first |
| The top key rows are lost to the display cutout | Medium | Measurement A decides. If it fails, the UI moves the lost functions on-screen |
| Keypad matrix is odd (diodes, ghosting, shared lines) | Medium | Map it with a multimeter first. Fall back to a custom PCB (Method B) |
| Damaging the panel's FPC while fitting | High on a bare panel | Order two panels, or use the module version |
| Battery life disappointing | Certain | Deep sleep plus wake-on-key; accept hours of continuous use |
| Cracks the shell on the second opening | Medium | Buy two donors; the second is your measurement mule |
| API key extracted from the device | Certain if someone tries | Spend-capped key, pinned CA, treat the device as public |
| Sells it as a ChatGPT product | Legal risk | Keep it personal. Do not put someone else's logo on a device you sell |

### Buy order, cheapest first

| Step | Buy | Cost | What it unlocks |
|---|---|---|---|
| 0 | nothing | 0 EGP | Wokwi project, UI, firmware, real API call |
| 1 | ESP32 DevKit 38-pin | 180 EGP | Real board, WiFi, web mirror, keypad scan with 4 buttons |
| 2 | Donor calculator | 531 EGP | Open it, measure A and the depth, map the matrix. **Only now choose the panel** |
| 3 | Display (2.8" 600, or 2.4" 490, or 1.3" 290) | 290 to 620 EGP | Bench-test the real panel against the real UI |
| 4 | TP4056 + MT3608 + LiPo | 129 EGP | Untethered |
| 5 | Wires, switch, resistors, tape | ~100 EGP | Surgery |

Every step is useful on its own and nothing is wasted if you stop.

---

## 8. Sources

Prices, checked 20 December 2026 unless the listing shows an older update date:

- ESP32 DevKit 38-pin, 180 EGP: <https://free-electronic.com/product/esp32-development-board-38-pin/>
- ESP32 DevKit 38-pin Type-C, 235 EGP: <https://free-electronic.com/product/esp32-development-board-38-pin-type-c/>
- ESP32 DevKit, 340 EGP: <https://ampere-electronics.com/product/esp32-dip-30-cp2102-micro-usb-development-board-wifi-bluetooth/>
- ESP32-C3 SuperMini, 275 EGP: <https://mostelectronic.com/shop/arduino-development-boards/esp32-c3-super-mini-development-module/>
- 2.8" ILI9341 SPI, 600 EGP: <https://ampere-electronics.com/product/2-8-inch-tft-lcd-shield-touch-display-module-for-arduino>
- 2.8" ILI9341 SPI, 620 EGP: <https://electronicsegypt.com/p/2-8-inch-spi-tft-touch-display-ili9341-240x320-with-touch-pen>
- 2.4" ST7789 240x320, 490 EGP: <https://electronicsegypt.com/p/2-4-inch-tft-spi-display-240x320-with-st7789-driver>
- 2.4" ILI9341 with touch, 650 EGP: <https://www.electra.store/products/lcd-touch-module-24-inch-module-with-pin>
- ST7565 128x64 mono, 275 EGP: <https://uge-one.com/product/graphic-st7565-positive-lcd-128x64-with-green-backlight-3-3v/>
- TP4056 Type-C, 18 EGP: <https://makerselectronics.com/product/tp4056-type-c-lithium-charging-module/>
- MT3608, 25 EGP: <https://electronicsegypt.com/p/mt3608-adjustable-dc-dc-step-up-boost-converter-module>
- LiPo 500 mAh 402030, 86 EGP: <https://www.jumia.com.eg/generic-402030-li-polymer-rechargeable-battery-3.7v-500mah-4x20x30mm-with-protection-board-134785528.html>
- Jumper wires, 40 EGP: <https://makerselectronics.com/product/jumper-wires-for-breadboard-65/>
- AMS1117 3.3 V, 12 EGP: <https://mostelectronic.com/shop/sensors/ams1117-3-3v-power-module-board-800ma/>
- MCP23017, 144.90 EGP in a pack of 5: <https://eg.aetronix.com/product/microchip/mcp23017-eso/ic-mcp23017-eso>
- Deli ED-991EX, from 531 EGP: <https://pricelens.store/en/products/deli-ed-991-ex-scientific-calculator-552function-10-2-digits-black> and 649 EGP: <https://www.jumia.com.eg/ar/deli-ed-991-ex-scientific-calculator-552function-102-digits-black-134032730.html>
- Generic fx-991ES PLUS clone, 366 EGP: <https://www.jumia.com.eg/ar/generic-fx-991es-plus-scientific-calculator-chinese-for-school-students-417-functions-2nd-edition-with-hard-case-135259953.html>

Dimensions and specifications:

- Casio ClassWiz EX catalogue, 11.1 x 77 x 165.5 mm (fx-991EX), 13.8 x 77 x 165.5 mm (fx-82EX, fx-350EX, fx-570EX), 192x63 dots: <https://www.casio.com/content/dam/casio/global/calculator/scientific-calculators/catalog/Classwiz_EX_Catalog.pdf>
- Casio fx-ES PLUS catalogue, 13.8 x 77 x 161.5 mm (2nd edition): <https://www.casio.com/content/dam/casio/global/calculator/scientific-calculators/catalog/fx-ES_PLUS_2.pdf>
- fx-991EX discontinued, replaced by fx-991CW: <https://www.casio.com/us/scientific-calculators/product.FX-991EX/>
- 2.8" 240x320 panel, 50.0 x 69.2 x 2.3 mm, active 43.2 x 57.6 mm: <https://www.winstar.com.tw/products/tft-lcd/module/ili9341-tft.html>
- 2.4" 240x320 panel, 42.72 x 60.26 mm, active 36.72 x 48.96 mm: <https://www.ronboe.com/shop/rb024d18n01a2>

API and simulator:

- OpenAI API pricing, gpt-6-luna $0.10 / $0.50 per 1M tokens: <https://developers.openai.com/api/docs/pricing>
- Gemini API pricing, free tier for 3.8 Flash, 3.6 Flash and 3.5 Flash-Lite: <https://ai.google.dev/gemini-api/docs/pricing>
- Gemini rate limits, now shown per project in AI Studio: <https://ai.google.dev/gemini-api/docs/rate-limits>
- Wokwi ILI9341 part: <https://docs.wokwi.com/parts/wokwi-ili9341>
- Wokwi ESP32 WiFi with internet access: <https://docs.wokwi.com/guides/esp32-wifi>
- Wokwi supported hardware: <https://docs.wokwi.com/getting-started/supported-hardware>
- LVGL PC simulator: <https://github.com/lvgl/lv_port_pc_vscode>

Prior builds:

- Instructables guide (ESP32 + MCP23017 + SSD1306 in a fx-991ES PLUS): <https://www.instructables.com/Turning-a-Casio-Calculator-Into-an-AI-Device-Using/>
- Hackster write-up of the same build: <https://www.hackster.io/news/the-scientific-calculator-that-doubles-as-a-secret-messenger-5c71eb69895c>
- Open firmware, Gemini + Telegram: <https://github.com/akram4401/casio-ai-calculator-esp32>
- 320x240 TFT test-fitted in an FX-991ES: <https://www.reddit.com/r/diyelectronics/comments/1vath8e/esp32_powered_casio_calculator/>

## 9. What is still uncertain, said plainly

- **The window opening size.** No published dimension exists. 61 x 20 mm is my estimate from the 192x63 dot count. Measure it.
- **Measurement A** (window to first key row) is unknown until the calculator is open, and it decides 2.8" versus 2.4" versus small panel.
- **Whether the 490 EGP 2.4" listing is a bare panel or a module on a PCB.** The listing does not say. A bare panel needs a 6 or 8-pin FPC connection, which is fine soldering but not beginner soldering.
- **The exact thickness of the Deli ED-991EX.** Its Casio equivalent is 11.1 mm; clones vary. Measure before you commit to a 5 mm module.
- **Battery runtime.** Not measured. The numbers in section 5.4 are order-of-magnitude, not a spec.
- **Whether a 2.8" panel physically clears the top two key rows in your donor.** Only the calipers can answer that.
