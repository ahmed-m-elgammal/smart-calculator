// Fractions, the S-D toggle way.
//
// The evaluator works in doubles, so a fraction is recovered from the result
// rather than carried through the arithmetic. That is what the real device
// shows in linear mode too: the decimal is exact enough to reconstruct the
// simple fraction behind it, and when it is not (sqrt(2), a long division) the
// decimal stays and the toggle does nothing.
#pragma once

namespace calc {

struct Fraction {
  long num;      // signed, the whole value over den when whole == 0
  long den;      // always positive
  long whole;    // mixed-number part, 0 when the fraction is proper
  bool exact;    // true when a fraction was found within tolerance
};

// Reconstruct a fraction from a decimal. Returns false when the value is not a
// simple fraction: den is capped, and the match has to be within 1e-9 relative.
bool toFraction(double v, Fraction* out);

// "22/7", "-3/4", "2 1/2". Returns the length written. mixed selects the
// mixed-number form (2 1/2) over the improper one (5/2), which is what the
// S-D key cycles through.
int formatFraction(const Fraction& f, char* out, int outSize, bool mixed = true);

}  // namespace calc
