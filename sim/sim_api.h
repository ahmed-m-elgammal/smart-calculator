// Controls the desktop build exposes to its own driver program.
#pragma once
#include <stdint.h>

#include "../firmware/ai_calculator/src/keys.h"

namespace calc {
void simAdvance(uint32_t ms);
uint32_t simNow();
void simSetWifi(bool up);
void simSetBattery(int pct);
void simSetClock(bool valid, int hh, int mm);
void simSetFixture(const char* name);
void simSetWire(bool gemini);
void simSetHoldModel(bool hold);
void simSetHttpMode(int mode);
void simResetStats();
uint32_t simFlushCount();
void simPress(Key k);
void simReleaseAll();
}  // namespace calc
