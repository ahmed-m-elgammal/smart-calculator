# Testing, and the four gates

Everything here runs without hardware.

```bash
./tools/build.sh host
./build/test_core                      # unit tests
./build/sim sim/scripts/gallery.txt    # screenshot every screen
./tools/frames.sh                      # PPM -> PNG at 3x
./build/sim sim/scripts/showcase.txt   # a shorter walk with benchmarks
```

## Unit tests (71 assertions)

`tests/test_core.cpp` covers the parts that are easy to get quietly wrong:

- evaluator: precedence, right-associative `^`, unary minus, implicit
  multiplication, `%`, functions, DEG/RAD, divide-by-zero, syntax errors
- formatting: 10 significant digits, trailing-zero trimming, exponent form
- text: markdown stripping, smart quotes, accents, blank-line collapsing
- wrapping: 40-column wrap, long-word hard breaks, explicit newlines, no lost
  characters, overflow past the line store reported instead of written
- JSON: both provider response shapes, `\u` escapes, surrogate pairs, `null`
  content, provider error messages

## Gate 1: performance

Measured by `bench` in the simulator, which counts the bytes the driver would
push and converts them to SPI wire time at 40 MHz:

| Frame | Bytes | Wire time | Ceiling |
|---|---|---|---|
| Keystroke (one digit changes) | 2,673 | 0.53 ms | ~1,900 fps |
| Home → long answer (biggest change seen) | 49,082 | 9.8 ms | ~102 fps |
| Full 71,040-byte frame | 71,040 | 14.2 ms | ~70 fps |
| Unchanged screen | 0 | 0 ms | — |

The firmware also prints `bytes/frame` on the device. The honest caveat: the
desktop number is the renderer's CPU cost on a laptop, not the ESP32's. The
wire time is arithmetic and holds anywhere.

## Gate 2: accuracy

The answer is never clipped. `wrapText()` splits at 39 columns, pages hold 9
rows, and the page indicator shows `n/m`. If the provider stopped at the token
cap, the page ends with `[stopped at max_tokens]` and the hint bar turns red.
Frames `07`–`09` in the gallery are one four-page answer, and `13` is a
deliberately truncated one.

## Fuzzing (AddressSanitizer + UBSan)

`tests/test_app_fuzz.cpp` feeds random keys to the real state machine, flips
WiFi and provider failures underneath it, and renders as it goes:

```bash
./tools/build.sh fuzz
./build/fuzz 1 20000     # seed, steps
```

60,000 random key presses across three seeds run clean: no out-of-bounds write,
no undefined behaviour, no crash. That covers the buffer bugs a screenshot
cannot show - a long prompt, a 40-column wrap at the edge, a page index past the
end.

## Gate 3: logic

The gallery script drives the real keypad scanner and the real state machine
through: boot, empty home, a calculation, multi-tap typing, a held request,
paging, 429, WiFi loss, settings, truncation, and non-ASCII input. Each of those
is a frame in `build/frames/`.

## Gate 4: UI

Every frame is inspected at 3x. The layout constants live in
`firmware/ai_calculator/src/geometry.h`, so a change there is visible in one
rebuild.

## What is not tested yet

- Real ESP32 frame timing (needs the board; the firmware reports it).
- The panel's actual colour under a green filter film.
- The donor calculator's key matrix: `Wiring` screen exists for that, but the
  mapping in `keypad.cpp` is a starting point, not a measurement.
