// Over-the-air updates, two ways in:
//   - local: ArduinoOTA on the same wifi, no cable, from the Arduino IDE or
//     `arduino-cli upload -p ai-991.local --protocol network`
//   - pull: the device fetches a manifest over HTTPS, compares versions, and
//     installs the binary it names. A GitHub Release asset is the intended
//     source because it is free and versioned.
//
// Both write to the slot that is not running, so a failed or interrupted
// update leaves the working image untouched.
#pragma once
#include <stdint.h>

namespace calc {

struct OtaOutcome {
  bool ok;
  bool upToDate;
  char detail[96];
};

// Local OTA. Call once from setup(); otaTick() from loop(). An empty password
// disables the local path entirely rather than running it unauthenticated.
void otaBegin(const char* hostname, const char* password);
void otaTick();
bool otaLocalBusy();
const char* otaLocalStatus();

// Pull OTA. Blocking: the caller renders progress from the callback, which
// fires with 0..100 and is called from this task.
using OtaProgress = void (*)(int pct, void* ctx);
OtaOutcome otaPull(const char* manifestUrl, OtaProgress progress, void* ctx);

// Which slot is running, and what the bootloader thinks of it.
const char* otaRunningPartition();
const char* otaBootState();

// Tell the bootloader this image is good (a no-op unless the bootloader was
// built with rollback enabled) and clear the pending flag in NVS.
void otaMarkHealthy();

// Boot guard, called from setup() before anything else and again once the
// device is healthy. See bootguard.h for the rule.
void otaGuardBoot();
void otaGuardHealthy();

// Point the bootloader at the other slot and restart. Returns false if there
// is no other slot to go back to.
bool otaRollbackToOther();

}  // namespace calc
