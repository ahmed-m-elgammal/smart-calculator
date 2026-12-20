// Matrix scanning and debouncing. The donor calculator's own keypad is a
// passive matrix, so the ESP32 drives the columns and reads the rows (or the
// other way round, which is why the scan direction is configurable).
#pragma once
#include "keys.h"

namespace calc {

struct KeyEvent {
  Key key;
  bool longPress;  // held for kLongPressMs
};

class Keypad {
 public:
  void begin();
  // Returns true and fills *ev when a key event is ready.
  bool poll(unsigned long nowMs, KeyEvent* ev);
  // For the wiring screen: the raw matrix position of the last press.
  int lastRow() const { return lastRow_; }
  int lastCol() const { return lastCol_; }
  bool lastPressValid() const { return lastRow_ >= 0; }

 private:
  Key stable_ = Key::kNone;
  Key candidate_ = Key::kNone;
  unsigned long candidateSince_ = 0;
  unsigned long pressedAt_ = 0;
  bool longSent_ = false;
  unsigned long lastRepeat_ = 0;
  int lastRow_ = -1;
  int lastCol_ = -1;
  Key scanRaw(int* row, int* col);
};

extern const Key kKeymapSmall[4][4];   // 4x4 membrane, Wokwi and test rigs
extern const Key kKeymapFull[6][8];    // a scientific keypad, 6 rows x 8 cols

}  // namespace calc
