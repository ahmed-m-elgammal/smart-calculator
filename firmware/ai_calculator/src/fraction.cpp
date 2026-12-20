#include "fraction.h"

#include <math.h>
#include <stdio.h>
#include <stdlib.h>

namespace calc {
namespace {

constexpr long kMaxDen = 10000;   // beyond this the "fraction" is noise
constexpr double kTol = 1e-9;     // relative

long gcd(long a, long b) {
  if (a < 0) a = -a;
  if (b < 0) b = -b;
  while (b) {
    long t = a % b;
    a = b;
    b = t;
  }
  return a ? a : 1;
}

}  // namespace

bool toFraction(double v, Fraction* out) {
  if (!out) return false;
  out->num = 0;
  out->den = 1;
  out->whole = 0;
  out->exact = false;
  if (!isfinite(v)) return false;

  // Continued fractions: the classic way to find the simplest rational that
  // agrees with a decimal to within tolerance.
  double x = fabs(v);
  long h0 = 0, h1 = 1, k0 = 1, k1 = 0;
  double b = x;
  for (int i = 0; i < 32; ++i) {
    long a = (long)floor(b);
    long h2 = a * h1 + h0;
    long k2 = a * k1 + k0;
    if (k2 > kMaxDen) break;
    h0 = h1;
    h1 = h2;
    k0 = k1;
    k1 = k2;
    double approx = (double)h1 / (double)k1;
    if (fabs(approx - x) <= kTol * (x > 1 ? x : 1)) {
      long g = gcd(h1, k1);
      long num = h1 / g;
      long den = k1 / g;
      if (den <= 1) return false;  // an integer: nothing to toggle to
      out->den = den;
      if (num >= den) {
        out->whole = num / den;
        out->num = num % den;
      } else {
        out->whole = 0;
        out->num = num;
      }
      if (v < 0) {
        out->whole = -out->whole;
        out->num = -out->num;
      }
      out->exact = true;
      return true;
    }
    double frac = b - (double)a;
    if (frac < 1e-12) break;
    b = 1.0 / frac;
  }
  return false;
}

int formatFraction(const Fraction& f, char* out, int outSize, bool mixed) {
  if (!out || outSize <= 0) return 0;
  int n;
  if (!mixed) {
    long num = f.num;
    if (f.whole != 0) num += labs(f.whole) * f.den * (f.whole < 0 ? -1 : 1);
    n = snprintf(out, (size_t)outSize, "%ld/%ld", num, f.den);
    return n < 0 ? 0 : n;
  }
  if (f.whole != 0 && f.num != 0) {
    n = snprintf(out, (size_t)outSize, "%ld %ld/%ld", f.whole, labs(f.num), f.den);
  } else if (f.whole != 0) {
    n = snprintf(out, (size_t)outSize, "%ld", f.whole);
  } else {
    n = snprintf(out, (size_t)outSize, "%ld/%ld", f.num, f.den);
  }
  return n < 0 ? 0 : n;
}

}  // namespace calc
