// The calculator half of the device: a real expression evaluator, so it still
// behaves like a calculator with the WiFi off.
#pragma once

namespace calc {

enum class EvalError {
  kNone,
  kSyntax,
  kDivideByZero,
  kDomain,
  kOverflow,
};

struct EvalResult {
  bool ok;
  double value;
  EvalError error;
  const char* errorText;  // "Syntax ERROR" / "Math ERROR"
};

// Angle mode affects sin/cos/tan and their inverses.
enum class AngleMode { kDeg, kRad, kGrad };

EvalResult evaluate(const char* expr, AngleMode mode);

// Casio-ish display formatting: 10 significant digits, no trailing zeros,
// exponent form when the magnitude needs it.
void formatNumber(double v, char* out, int outSize);

}  // namespace calc
