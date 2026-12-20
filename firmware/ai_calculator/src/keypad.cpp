#include "keypad.h"

#include "config.h"
#include "platform.h"

namespace calc {

// 4x4 membrane: the layout the Wokwi project uses, and the one to test with
// before touching the donor calculator.
const Key kKeymapSmall[4][4] = {
    {Key::k1, Key::k2, Key::k3, Key::kAdd},
    {Key::k4, Key::k5, Key::k6, Key::kSub},
    {Key::k7, Key::k8, Key::k9, Key::kMul},
    {Key::kAC, Key::k0, Key::kEq, Key::kDiv},
};

// A scientific keypad in the shape of an fx-991EX: function row above the
// digits. This is a starting point, not a promise: the real mapping is
// measured on the donor with the wiring screen.
const Key kKeymapFull[6][8] = {
    {Key::kAI, Key::kMode, Key::kLeft, Key::kUp, Key::kDown, Key::kRight, Key::kAC, Key::kDel},
    {Key::kSin, Key::kCos, Key::kTan, Key::kLog, Key::kLn, Key::kSqrt, Key::kParenOpen, Key::kParenClose},
    {Key::k7, Key::k8, Key::k9, Key::kDel, Key::kAC, Key::kNone, Key::kNone, Key::kNone},
    {Key::k4, Key::k5, Key::k6, Key::kMul, Key::kDiv, Key::kNone, Key::kNone, Key::kNone},
    {Key::k1, Key::k2, Key::k3, Key::kAdd, Key::kSub, Key::kNone, Key::kNone, Key::kNone},
    {Key::k0, Key::kDot, Key::kPercent, Key::kPow, Key::kEq, Key::kNone, Key::kNone, Key::kNone},
};

void Keypad::begin() {
  for (int i = 0; i < kKeypadRows; ++i) {
    if (kKeypadRowPins[i] < 0) continue;
    plat_pin_mode_input_pullup(kKeypadRowPins[i]);
  }
  for (int i = 0; i < kKeypadCols; ++i) {
    if (kKeypadColPins[i] < 0) continue;
    plat_pin_mode_output(kKeypadColPins[i]);
    plat_pin_write(kKeypadColPins[i], 1);
  }
  for (int i = 0; i < kButtonCount; ++i) {
    if (kButtonPins[i] >= 0) plat_pin_mode_input_pullup(kButtonPins[i]);
  }
}

Key Keypad::scanRaw(int* row, int* col) {
  *row = -1;
  *col = -1;

  // Direct buttons first (the simulator rig, and any extra keys the donor
  // does not have).
  for (int i = 0; i < kButtonCount; ++i) {
    if (kButtonPins[i] < 0) continue;
    if (plat_pin_read(kButtonPins[i]) == 0) {
      *row = 100 + i;
      *col = 0;
      return kButtonKeys[i];
    }
  }

  for (int c = 0; c < kKeypadCols; ++c) {
    if (kKeypadColPins[c] < 0) continue;
    plat_pin_write(kKeypadColPins[c], 0);
    for (int r = 0; r < kKeypadRows; ++r) {
      if (kKeypadRowPins[r] < 0) continue;
      if (plat_pin_read(kKeypadRowPins[r]) == 0) {
        plat_pin_write(kKeypadColPins[c], 1);
        *row = r;
        *col = c;
        if (kKeypadRows == 4 && kKeypadCols == 4) return kKeymapSmall[r][c];
        return kKeymapFull[r][c];
      }
    }
    plat_pin_write(kKeypadColPins[c], 1);
  }
  return Key::kNone;
}

bool Keypad::poll(unsigned long nowMs, KeyEvent* ev) {
  int r = -1, c = -1;
  Key raw = scanRaw(&r, &c);

  if (raw != candidate_) {
    candidate_ = raw;
    candidateSince_ = nowMs;
  }

  if (candidate_ != stable_ && (nowMs - candidateSince_) >= kDebounceMs) {
    stable_ = candidate_;
    if (stable_ != Key::kNone) {
      pressedAt_ = nowMs;
      longSent_ = false;
      lastRepeat_ = nowMs;
      lastRow_ = r;
      lastCol_ = c;
      ev->key = stable_;
      ev->longPress = false;
      return true;
    }
  }

  // Held keys: long press once, then auto-repeat for the arrows and DEL.
  if (stable_ != Key::kNone) {
    bool repeatable = (stable_ == Key::kUp || stable_ == Key::kDown ||
                       stable_ == Key::kLeft || stable_ == Key::kRight || stable_ == Key::kDel);
    if (!longSent_ && (nowMs - pressedAt_) >= kLongPressMs) {
      longSent_ = true;
      ev->key = stable_;
      ev->longPress = true;
      return true;
    }
    if (repeatable && (nowMs - pressedAt_) >= kLongPressMs) {
      if (nowMs - lastRepeat_ >= kRepeatMs) {
        lastRepeat_ = nowMs;
        ev->key = stable_;
        ev->longPress = false;
        return true;
      }
    }
  }
  return false;
}

}  // namespace calc
