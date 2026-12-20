# AI-991

A pocket scientific calculator whose LCD window is really a small computer. The
shell, the keys and the weight are a real calculator; behind the glass an ESP32
draws a chat terminal on a 320x111 strip of a 2.8" TFT and answers questions
through whichever model API you point it at.

## What it looks like

The target is a Casio fx-991EX-class shell with a 320x111 LCD window. Everything
below the first photo is the firmware's own framebuffer, captured by the desktop
build, not a mock-up.

| The device this copies | The firmware's splash |
|:--:|:--:|
| <img src="docs/images/reference-screen.jpg" width="300"> | <img src="docs/images/splash.png" width="480"> |

| Home | Ask |
|:--:|:--:|
| <img src="docs/images/home-calc.png"> | <img src="docs/images/ask.png"> |
| **Thinking** | **Answer, page 1 of 4** |
| <img src="docs/images/thinking.png"> | <img src="docs/images/answer.png"> |
| **Provider said no** | **Settings** |
| <img src="docs/images/error.png"> | <img src="docs/images/settings.png"> |

Two things make this build different from a demo:

- **The UI is a calculator, not a dev board.** Light LCD-green paper, dark dot
  matrix ink, a status bar, right-aligned results. It evaluates expressions
  locally, so it is a working calculator with the WiFi off.
- **The firmware runs before the hardware exists.** The same C++ renders on a
  desktop (pixel-exact frames, measured redraw cost) and in the Wokwi simulator
  (real ESP32, real display, real HTTPS call).

```
firmware/ai_calculator/   the sketch: .ino + src/ (portable) + hal_esp32.cpp
sim/                      desktop build of the same sources, plus screenshot scripts
tests/                    host unit tests (evaluator, wrapping, JSON, keypad)
wokwi/                    diagram.json, wokwi.toml, prebuilt firmware.bin
docs/                     plan, architecture, firmware, testing, hardware, status
tools/build.sh            build everything
```

## Run it without any hardware

**Desktop preview (seconds, no account):**

```bash
./tools/build.sh host
./build/test_core                       # 71 assertions
./build/sim sim/scripts/gallery.txt     # writes build/frames/*.ppm
./tools/frames.sh                       # converts them to PNG at 3x
```

`sim/` compiles the firmware's own UI code against a desktop platform layer, so
what you see is the panel's real framebuffer, not a mock-up.

**Wokwi (real ESP32, real screen, real network call):**

1. `./tools/build.sh wokwi` — builds `wokwi/firmware.bin` from `firmware/ai_calculator`.
2. Open `wokwi/` in VS Code with the Wokwi extension (or run `wokwi-cli`), press play.
3. The simulator has internet. WiFi defaults to `Wokwi-GUEST` when no SSID is
   configured, so the only thing missing is a model key: type `key=...` in the
   serial monitor, then press `AI` and `=` on the keypad.

## Run it on the board

1. Optional: copy `firmware/ai_calculator/secrets.example.h` to `secrets.h` and
   fill in WiFi. The build works without it - a fresh clone compiles, and you
   can set `ssid=` / `pass=` / `key=` over the serial console instead.
2. `./tools/build.sh esp32` then flash `build/esp32/ai_calculator.ino.bin`.
3. Wire it as `docs/hardware.md` says: ILI9341 on SPI, the calculator's own
   matrix into the ESP32, and the 320x111 strip aligned behind the window.

## Changing provider without reflashing

OpenRouter, NVIDIA NIM, xAI and OpenAI all speak the same chat-completions
shape, so they share one code path; Gemini is the one adapter behind the same
interface. The provider, model, key and base URL live in NVS, not in the build:

```
provider=openrouter      # gemini | openrouter | nvidia | xai | openai | custom
model=~openai/gpt-sol-latest
key=sk-or-...
show
```

`key=`, `model=`, `provider=` and `base=` take effect on the next question. The
UI does not change with the provider.

## The four gates

| Gate | How it is measured | Result |
|---|---|---|
| Performance | bytes pushed per frame, times SPI wire time at 40 MHz | keystroke frame **2,673 B / 0.53 ms**; largest screen change **49,082 B / 9.8 ms**; full frame 71,040 B / 14.2 ms |
| Accuracy | answer text is wrapped and paged, never clipped; `max_tokens` stops are labelled | 39-column wrap, 9 rows per page, `[stopped at max_tokens]` on the page and in red on the hint bar |
| Logic | keys, screens, WiFi loss, 401/429/5xx, empty and malformed replies | every path has a screen and a next action; see `docs/testing.md` |
| UI | rendered frames inspected at 3x | `build/frames/*.png` after `tools/frames.sh` |

Numbers marked "on this host" come from the desktop build; the firmware also
prints real `bytes/frame` over serial on the device.

## Honest limitations

- The answer font is 8x8 ASCII. Arabic, Hebrew or CJK answers render as `?`.
  Latin accents and smart punctuation are mapped. A Unicode font is the next
  real piece of work if you want Arabic answers.
- The 2.8" panel is 42.7 mm tall once rotated and the calculator is 11.1 mm
  thick, so the panel does not fit inside the shell as-is: `docs/plan.md`
  section 4 covers the depth problem and the three ways out.
- `setInsecure()` is used for TLS. Fine for a toy on your own WiFi; pin the
  provider's root CA before you put an API key on a network you do not control.
- The measured frame numbers are wire-time arithmetic plus desktop render cost.
  The ESP32's own render time still needs a scope or a serial log on real
  hardware; the firmware reports both.
