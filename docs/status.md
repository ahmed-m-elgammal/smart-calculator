# Status

Built and verified on 20 December 2026.

## Done

- Firmware compiles for `esp32:esp32:esp32` (arduino-esp32 4.0.0): flash 87%,
  static DRAM 22%, 254 KB heap free.
- Wokwi project with the prebuilt `firmware.bin`, the ILI9341, a 4x4 keypad and
  five buttons.
- Desktop simulator: 14 screens photographed from the real framebuffer, 71 unit
  assertions passing, frame-cost benchmarks.
- Provider-agnostic model client: Gemini plus any OpenAI-compatible host, all
  switchable at runtime over serial and stored in NVS.
- Failure paths: no WiFi, no key, 401, 429, 5xx, empty body, timeout, cancel,
  `max_tokens` truncation.

## Not done

- **Not run on real hardware.** Everything below the SPI driver is exercised on
  a desktop and in the compiler; the panel init sequence and the real frame
  timing still need a board.
- **Not run inside Wokwi by me.** The project is assembled and the binary is
  built, but the simulator needs a browser session to confirm it boots. First
  thing to check when the repo is pushed.
- Key matrix mapping for a real donor: `Wiring` screen is there, the map is not
  measured.
- Arabic/CJK text: the 8x8 font is ASCII. Answers in those scripts render as `?`.
- Root CA pinning instead of `setInsecure()`.
- A battery gauge calibrated against a real cell (the curve is nominal).

## Next, in order

1. Run `wokwi/` once and fix whatever the simulator disagrees with.
2. Push to the repo, let the GitHub Action build the firmware on every commit.
3. Buy the dev board and the 2.8" panel (820 EGP) and get a real frame number.
4. Measure the donor's matrix, then buy the donor.

## UI restyle (20 Dec)

The screens now follow the reference photograph: paper sampled at rgb(198,204,190)
and ink at rgb(44,48,50), a status bar with the reference's left block (mode
marks, SCI, i) and right block (play mark, signal bars, percentage, battery),
and a ChatGPT splash (the knot, the wordmark, a dash and five dots) used for
both boot and thinking. The knot is a rasterised trace of the simple-icons path,
40x40, in `firmware/ai_calculator/src/assets.h`; regenerate it with
`tools/make_assets.py`.

The gallery script now pins `provider gemini` before it runs, because the
simulator's canned reply is Gemini-shaped and `sim/devconfig.ini` (git-ignored)
keeps whatever provider you last selected.
