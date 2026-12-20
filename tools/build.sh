#!/usr/bin/env bash
# Build everything, or one target. Usage: ./tools/build.sh [host|esp32|wokwi|all]
set -euo pipefail
cd "$(dirname "$0")/.."

SRC=firmware/ai_calculator/src
COMMON="$SRC/app.cpp $SRC/canvas.cpp $SRC/eval.cpp $SRC/textwrap.cpp \
        $SRC/keypad.cpp $SRC/keys.cpp $SRC/model.cpp $SRC/providers.cpp \
        $SRC/jsoncap.cpp $SRC/config_store.cpp $SRC/ota.cpp $SRC/arabic.cpp $SRC/arabic_draw.cpp $SRC/fraction.cpp"

# Two app slots, so an update writes the one that is not running. min_spiffs is
# the layout that leaves the most room for a 1.15 MB image on a 4 MB board:
# 1.875 MB per slot, 128 KB SPIFFS (unused), 64 KB coredump.
FQBN="esp32:esp32:esp32:PartitionScheme=min_spiffs"

host() {
  mkdir -p build/frames
  g++ -std=c++17 -O2 -Wall -Wextra -Wno-unused-parameter -o build/sim \
      sim/main.cpp sim/hal_host.cpp $COMMON
  g++ -std=c++17 -O2 -Wall -Wextra -Wno-unused-parameter -o build/test_core \
      tests/test_core.cpp $SRC/eval.cpp $SRC/textwrap.cpp $SRC/canvas.cpp $SRC/jsoncap.cpp \
      $SRC/fraction.cpp $SRC/arabic.cpp
  g++ -std=c++17 -O2 -Wall -Wextra -Wno-unused-parameter -o build/test_corpus \
      tests/test_corpus.cpp $SRC/eval.cpp
  g++ -std=c++17 -O2 -Wall -Wextra -Wno-unused-parameter -o build/test_arabic \
      tests/test_arabic.cpp $SRC/arabic.cpp
  echo "host build ok: build/sim, build/test_core, build/test_corpus, build/test_arabic"
}

fuzz() {
  # Random keys, sanitizers on. Catches the buffer bugs screenshots cannot.
  g++ -std=c++17 -O1 -g -fsanitize=address,undefined -fno-omit-frame-pointer \
      -I "$SRC" -I sim -o build/fuzz tests/test_app_fuzz.cpp sim/hal_host.cpp $COMMON
  ./build/fuzz 1 20000
  echo "fuzz ok"
}

esp32() {
  # arduino-cli is the only build dependency. Install: https://arduino.github.io/arduino-cli/
  # Pinned: 4.0.0 is the core this firmware was built against.
  arduino-cli core install esp32:esp32@4.0.0 \
      --additional-urls https://espressif.github.io/arduino-esp32/package_esp32_index.json
  mkdir -p build/esp32
  arduino-cli compile --fqbn "$FQBN" --output-dir build/esp32 firmware/ai_calculator
  echo "esp32 build ok: build/esp32/ai_calculator.ino.bin"
}

wokwi() {
  esp32
  cp build/esp32/ai_calculator.ino.bin wokwi/firmware.bin
  cp build/esp32/ai_calculator.ino.elf wokwi/firmware.elf
  echo "wokwi build ok: open wokwi/ in VS Code with the Wokwi extension"
}

case "${1:-all}" in
  host)  host ;;
  fuzz)  fuzz ;;
  esp32) esp32 ;;
  wokwi) wokwi ;;
  all)   host; esp32; cp build/esp32/ai_calculator.ino.bin wokwi/firmware.bin
         cp build/esp32/ai_calculator.ino.elf wokwi/firmware.elf ;;
  *) echo "usage: $0 [host|fuzz|esp32|wokwi|all]"; exit 1 ;;
esac
