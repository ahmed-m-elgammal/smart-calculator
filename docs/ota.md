# Updating over the air

Two ways in, one safety net.

| Path | What it needs | Use it when |
|---|---|---|
| Local (ArduinoOTA) | laptop on the same wifi, password set once | you are at the device |
| Pull (manifest URL) | the device on wifi, a manifest and a binary at a URL | the device is somewhere else |

Both write the slot that is **not** running, so an update that fails, stalls or
loses power leaves the working image exactly as it was.

## The partition table

`tools/build.sh esp32` compiles with `PartitionScheme=min_spiffs`. On the 4 MB
board that is:

| Partition | Offset | Size |
|---|---|---|
| nvs | 0x009000 | 20 KB |
| otadata | 0x00e000 | 8 KB |
| app0 | 0x010000 | 1,966,080 B (1.875 MB) |
| app1 | 0x01f000 | 1,966,080 B (1.875 MB) |
| spiffs | 0x3d0000 | 128 KB (unused, kept for a future font or log) |
| coredump | 0x3f0000 | 64 KB |

Current firmware: **1,216,464 B = 61% of one slot**, leaving 749,616 B (38%)
free. The `default` scheme would also fit (1.25 MB slots, 93% used) but leaves
almost no room for the next feature, which is why this build uses `min_spiffs`.

## Local: push from your laptop

1. Set a password once, over serial: `otapass=hunter2`. Without one the local
   path stays off rather than running unauthenticated.
2. The device advertises itself as `ai-991.local` on the network.
3. From the repo:

   ```bash
   ./tools/build.sh esp32
   arduino-cli upload -p ai-991.local --fqbn esp32:esp32:esp32:PartitionScheme=min_spiffs \
       --protocol network --input-dir build/esp32 firmware/ai_calculator
   ```

   Or open `firmware/ai_calculator/ai_calculator.ino` in the Arduino IDE, pick
   the `ai-991` network port, and press upload.
4. The screen keeps showing the splash while it receives. The device reboots
   into the new image by itself.

## Pull: the device fetches it

Set the manifest URL once: `otaurl=https://github.com/ahmed-m-elgammal/smart-calculator/releases/latest/download/manifest.json`

Then either type `otacheck` in the serial console, or call it from anywhere the
device can reach. `ota` prints the local path's state, the running slot and the
bootloader's opinion of it.

The manifest is one small JSON object:

```json
{
  "version": "1.1.0",
  "url": "https://github.com/ahmed-m-elgammal/smart-calculator/releases/download/v1.1.0/ai_calculator.ino.bin",
  "sha256": "…"
}
```

The device compares `version` with its own `CALC_VERSION` (`src/config.h`). Same
string means nothing to do. Otherwise it downloads `url` and installs it. The
splash doubles as the progress bar: the five dots fill as the bytes arrive, so
an update adds no new screen.

## Cutting a release

```bash
TAG=v1.1.0 GITHUB_TOKEN=<token> ./tools/release.sh
```

The script bumps nothing by itself: edit `CALC_VERSION` in
`firmware/ai_calculator/src/config.h` first, commit, then run it. It builds,
hashes the binary, writes `build/manifest.json`, creates the GitHub Release and
uploads both files. Without `GITHUB_TOKEN` it stops after writing the manifest
and prints the two `curl` commands to run yourself.

The URL above (`releases/latest/download/…`) always points at the newest
release, so the device only ever needs to be told once.

## Recovery

- **Update never reaches a healthy boot.** The device counts consecutive starts
  in NVS before it touches anything else. A start that gets WiFi up and stays
  alive for 20 seconds clears the count. Four starts without that, with an
  update pending, means the image is bad: the device points the bootloader at
  the other slot and reboots into the image that worked. The rule is
  `bootguard.h`, unit-tested on the host.
- **Update interrupted (power, wifi).** Nothing to do. The running slot was
  never written, so the device boots the same image it always did.
- **Both slots bad.** Flash over USB:
  `esptool.py --chip esp32 write_flash 0x10000 build/esp32/ai_calculator.ino.bin`
  (or the Arduino IDE with the board plugged in). The bootloader and partition
  table do not change during OTA, so USB flashing always works.
- **What rollback does not cover.** A crash so early that NVS is unreadable,
  and a corrupted partition table. Both need USB.

`esp_ota_mark_app_valid_cancel_rollback()` is called on a healthy boot as well,
so a bootloader built with `CONFIG_BOOTLOADER_APP_ROLLBACK_ENABLE` gets the
chip's own rollback on top of the NVS guard. The stock Arduino bootloader has
that option off, which is why the guard exists in the firmware rather than
being assumed.
