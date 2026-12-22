// Compile-time hardware configuration. Everything here has a sane default for
// the Wokwi simulator, and every pin is a plain GPIO you can move.
#pragma once

#include "keys.h"

// ---------------------------------------------------------------- display ---
// ILI9341 240x320 over SPI, rotated to landscape and cropped to the top 141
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
// Matrix size and pins. 6 rows x 8 columns is the shape of a scientific
// calculator's membrane, so the simulator rig and the donor use the same
// numbers and the same map (kKeymapFull). -1 means "not fitted".
#define kKeypadRows 6
#define kKeypadCols 8

static const int kKeypadRowPins[kKeypadRows] = {32, 33, 25, 26, 27, 14};
// Column 6 used to sit on GPIO19. On the ESP32-S3 that is USB D-, and the
// replacement board takes native USB straight off the module, so the column
// moved to GPIO4: free on both the classic WROOM and the S3, and not a
// strapping pin on either.
static const int kKeypadColPins[kKeypadCols] = {12, 13, 15, 16, 17, 4, 21, 22};

// Direct-wired buttons: none on the 6x8 rig, because every key it has is in
// the matrix. One slot is kept so the arrays exist.
#define kButtonCount 0
static const int kButtonPins[1] = {-1};
static const Key kButtonKeys[1] = {Key::kNone};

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
#define CALC_VERSION "1.1.0"

}  // namespace calc
