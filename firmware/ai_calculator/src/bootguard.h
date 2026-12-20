// The rule that decides whether a freshly updated image gets to stay.
//
// Plain C++ with no Arduino headers, so the desktop tests can cover every
// branch. The device increments a counter in NVS before it touches anything
// else; a boot that reaches "healthy" clears it. Too many starts without ever
// reaching healthy means the update is bad, and the device goes back.
#pragma once

namespace calc {

enum class BootAction {
  kContinue,  // let this image run
  kRollback,  // boot the other slot instead
};

// Consecutive starts allowed before an update is treated as broken. Three is
// enough for a slow WiFi connect and short enough that a boot loop is minutes,
// not hours.
constexpr int kBootLimit = 3;

inline BootAction bootGuardDecide(int bootCount, bool updatePending, int limit = kBootLimit) {
  if (!updatePending) return BootAction::kContinue;
  if (bootCount > limit) return BootAction::kRollback;
  return BootAction::kContinue;
}

}  // namespace calc
