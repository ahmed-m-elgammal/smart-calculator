# Rules for this repository

- The portable code in `firmware/ai_calculator/src/` must not include Arduino
  headers. Platform calls go through `platform.h`. This is what keeps the
  desktop simulator honest.
- No new external libraries without a reason written down here. The build
  currently needs only the ESP32 core.
- Every screen change must be checked as a rendered frame, not as code:
  `./tools/build.sh host && ./build/sim sim/scripts/gallery.txt && ./tools/frames.sh`.
- The four gates are the acceptance test: performance (bytes and wire time),
  accuracy (no clipped or garbled text), logic (every failure has a screen),
  UI (reads as a calculator).
- Never commit `firmware/ai_calculator/secrets.h` or `sim/devconfig.ini`; they
  hold the WiFi password and the API key.
