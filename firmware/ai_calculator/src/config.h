// Compile-time hardware configuration. Everything here has a sane default for
// the Wokwi simulator, and every pin is a plain GPIO you can move.
#pragma once

#include "keys.h"

// ---------------------------------------------------------------- display ---
// ILI9341 240x320 over SPI, rotated to landscape and cropped to the top 111
// rows, which is what fits behind the calculator window.
#define CALC_PIN_TFT_SCK 18
#define CALC_PIN_TFT_MOSI 23
#define CALC_PIN_TFT_MISO -1
#define CALC_PIN_TFT_CS 5
#define CALC_PIN_TFT_DC 2
#define CALC_PIN_TFT_RST -1   // not modelled in Wokwi; software reset is used
#define CALC_PIN_TFT_BL -1    // tie the panel's LED pin to 3V3
#define CALC_SPI_HZ 40000000L

// 0 = strip at the panel's row 0 with MADCTL 0x68 (rotation 1)
// 1 = the same strip mirrored, MADCTL 0xA8 (rotation 3). Pick whichever edge
//     faces the window once the panel is physically in place.
#define CALC_DISPLAY_ROTATION 0

namespace calc {

// ----------------------------------------------------------------- keypad ---
// Matrix size and pins. The 4x4 layout is what the simulator rig uses; a
// scientific calculator needs 6 rows x 8 columns, so change these when the
// donor is open. -1 means "not fitted".
#define kKeypadRows 4
#define kKeypadCols 4

static const int kKeypadRowPins[kKeypadRows] = {32, 33, 25, 26};
static const int kKeypadColPins[kKeypadCols] = {27, 14, 12, 13};

// Extra direct-wired buttons: the simulator rig has these, a donor calculator
// does not (its own matrix carries every key).
#define kButtonCount 5
static const int kButtonPins[kButtonCount] = {4, 16, 17, 21, 22};
static const Key kButtonKeys[kButtonCount] = {Key::kAI, Key::kDel, Key::kUp, Key::kDown, Key::kMode};

// ------------------------------------------------------------------ input ---
#define kDebounceMs 18
#define kLongPressMs 550
#define kRepeatMs 90
#define kMultiTapMs 800   // window for cycling letters on one digit key

// ----------------------------------------------------------------- battery ---
// ADC pin on the divider across the LiPo, or -1 to show a fixed estimate.
#define CALC_PIN_VBAT 34
#define CALC_VBAT_RATIO 2.0f   // 100k/100k divider

// -------------------------------------------------------------------- time ---
#define CALC_TZ "EET-2"
#define CALC_NTP_1 "pool.ntp.org"
#define CALC_NTP_2 "time.google.com"

// ---------------------------------------------------------------- firmware ---
#define CALC_VERSION "1.0.0"

}  // namespace calc
