# Architecture

## The shape of it

```
keys ──► Keypad (scan + debounce) ──► App (state machine) ──► Canvas (320x111 RGB565)
                                          │                        │
                                          └──► Model client ──►    │
                                               (provider shape)    ▼
                                                            dirty-row diff
                                                                   │
                                                        SPI ──► ILI9341 strip
```

The important decision: **all drawing happens in a plain C++ canvas with no
Arduino dependency.** The ESP32 and the desktop build compile the same
`canvas.cpp`, `app.cpp`, `textwrap.cpp` and `eval.cpp`. That is why the
screenshots in `build/frames/` are trustworthy, and why the UI can be iterated
in a second instead of a flash cycle.

## Modules

| File | Owns |
|---|---|
| `canvas.*` | framebuffer, primitives, per-row dirty tracking with a row hash |
| `geometry.h` | the strip: 320x111 px, status bar, body, hint bar |
| `theme.h` | the LCD-green palette |
| `font8x8.h` | public-domain 8x8 bitmap font (dhepper/font8x8) |
| `textwrap.*` | UTF-8 to ASCII, markdown stripping, greedy wrap, pagination |
| `eval.*` | recursive-descent expression evaluator, Casio-style formatting |
| `keys.h`, `keypad.*` | key vocabulary, matrix scan, debounce, long press, auto-repeat |
| `providers.*` | provider presets, request building for both wire shapes |
| `jsoncap.*` | path-addressed JSON string extraction, no document tree |
| `model.*` | retries, timeouts, error classification, answer extraction |
| `app.*` | screens, key handling, paging, the rules for every failure |
| `config_store.*` | NVS on the device, a key=value file on the host |
| `hal_esp32.cpp` | SPI panel driver, WiFi backoff, NTP, battery, HTTPS |
| `sim/hal_host.cpp` | the same interface on a desktop, plus fixtures |

## Memory

| Item | Bytes | Where |
|---|---|---|
| Framebuffer 320x111x2 | 71,040 | heap, allocated at first use |
| Answer line store (96 x 44) | 4,224 | .bss |
| Response body | 8,192 | heap, during a request only |
| JSON capture buffer | 4,096 | heap, first parse |
| SPI push buffer (8 rows) | 5,120 | .bss |

Build result: flash 1,150,637 B (87% of 1,310,720), static DRAM 73,144 B (22%),
254,536 B left for the heap. The framebuffer had to leave `.bss`: with it there,
the linker overflowed `dram0_0_seg` by 19 KB once the WiFi stack was linked in.

## Why the dirty tracking looks the way it does

Each screen is drawn whole, every frame. Drawing marks a row dirty when a pixel
value changes, but a fill erases text and the text is drawn back, so a "write"
is not a "change". After each render `syncDirtyRows()` hashes every written row
and clears the ones whose pixels are identical to what the panel already shows.

Result: an unchanged frame pushes 0 bytes; a keystroke pushes 2.7 KB; the
largest observed screen change (home to a long answer) pushes 49 KB.

## State machine

`Boot → Home → Ask → Thinking → Answer | Error`, plus `Settings` and `Wiring`
(a key-mapping screen for the donor). `AC` always means "leave"; `=` always
means "go" or "retry". WiFi loss and provider failures never leave the user on
a dead screen: every failure lands on `Error` with a readable cause and a retry.
