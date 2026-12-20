// The vocabulary of keys, independent of which physical matrix they come from.
#pragma once

namespace calc {

enum class Key : unsigned char {
  kNone = 0,
  k0, k1, k2, k3, k4, k5, k6, k7, k8, k9,
  kDot,
  kAdd, kSub, kMul, kDiv, kPow, kPercent,
  kEq, kAC, kDel,
  kLeft, kRight, kUp, kDown,
  kAI,      // open the ask prompt
  kMode,    // settings / angle toggle
  kSin, kCos, kTan, kLog, kLn, kSqrt, kParenOpen, kParenClose,
  kSinh, kCosh, kTanh,     // hyperbolic, second page of the trig keys
  kPi, kE,                 // constants, as numbers
  kFact,                   // x!
  kSto, kRcl, kMPlus, kMMinus,  // memory
  kSD,                     // S-D: decimal -> fraction -> mixed
  kCount
};

inline bool isDigit(Key k) {
  int v = (int)k - (int)Key::k0;
  return v >= 0 && v <= 9;
}

inline char keyDigit(Key k) {
  return isDigit(k) ? (char)('0' + ((int)k - (int)Key::k0)) : 0;
}

const char* keyName(Key k);

}  // namespace calc
