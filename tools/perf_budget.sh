#!/usr/bin/env bash
# Run the benchmark and fail if any measured number is over budget.
# The budget lives in perf/budget.txt so a deliberate change is a visible diff.
set -euo pipefail
cd "$(dirname "$0")/.."

BUDGET=perf/budget.txt
[ -f "$BUDGET" ] || { echo "missing $BUDGET"; exit 1; }

./tools/build.sh host >/dev/null
rm -rf build/frames && mkdir -p build/frames
OUT=$(./build/sim sim/scripts/gallery.txt)

KEY_BYTES=$(sed -n 's/.*bench type: [0-9]* frames, \([0-9]*\) bytes.*/\1/p' <<<"$OUT")
KEY_MS=$(sed -n 's/.*bench type:.*, \([0-9.]*\) ms SPI wire.*/\1/p' <<<"$OUT")
FULL_BYTES=$(sed -n 's/.*bench full:.* \([0-9]*\) bytes\/frame.*/\1/p' <<<"$OUT")
FULL_MS=$(sed -n 's/.*bench full:.* \([0-9.]*\) ms SPI wire.*/\1/p' <<<"$OUT")
RENDER_US=$(sed -n 's/.*bench full: \([0-9]*\) us\/render.*/\1/p' <<<"$OUT")

limit() { sed -n "s/^$1=\([0-9.]*\):.*/\1/p" "$BUDGET"; }

fail=0
check() {  # name measured limit unit
  local name=$1 measured=$2 lim=$3 unit=$4
  if [ -z "$measured" ]; then echo "  $name: NOT MEASURED"; fail=1; return; fi
  if awk -v m="$measured" -v l="$lim" 'BEGIN{exit !(m>l)}'; then
    printf '  %-18s %s %s  OVER BUDGET %s\n' "$name" "$measured" "$unit" "$lim"
    fail=1
  else
    printf '  %-18s %s %s  (budget %s)\n' "$name" "$measured" "$unit" "$lim"
  fi
}

echo "performance budget"
check keystroke_bytes  "$KEY_BYTES"  "$(limit keystroke_bytes)"  B
check keystroke_spi_ms "$KEY_MS"     "$(limit keystroke_spi_ms)" ms
check full_frame_bytes "$FULL_BYTES" "$(limit full_frame_bytes)" B
check full_frame_spi_ms "$FULL_MS"   "$(limit full_frame_spi_ms)" ms
check render_us        "$RENDER_US"  "$(limit render_us)"        us

if [ -f build/esp32/ai_calculator.ino.bin ]; then
  SIZE=$(stat -c %s build/esp32/ai_calculator.ino.bin)
  check flash_bytes "$SIZE" "$(limit flash_bytes)" B
else
  echo "  flash_bytes        skipped (no esp32 build in build/esp32)"
fi

if [ "$fail" -ne 0 ]; then echo "FAILED: over budget"; exit 1; fi
echo "ok: every measured number is inside the budget"
