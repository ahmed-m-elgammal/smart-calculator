#include "eval.h"

#include <math.h>
#include <stdio.h>
#include <string.h>
#include <ctype.h>

namespace calc {
namespace {

constexpr double kPi = 3.14159265358979323846;
constexpr double kE = 2.71828182845904523536;

struct Ctx {
  const char* p;
  AngleMode mode;
  EvalError err;
  bool failed() const { return err != EvalError::kNone; }
  void fail(EvalError e) {
    if (!failed()) err = e;
  }
};

void skipSpace(Ctx& c) {
  while (*c.p == ' ' || *c.p == '\t') ++c.p;
}

bool match(Ctx& c, char ch) {
  skipSpace(c);
  if (*c.p == ch) {
    ++c.p;
    return true;
  }
  return false;
}

double parseExpr(Ctx& c);

double toRad(double v, AngleMode m) {
  if (m == AngleMode::kDeg) return v * kPi / 180.0;
  if (m == AngleMode::kGrad) return v * kPi / 200.0;
  return v;
}
double fromRad(double v, AngleMode m) {
  if (m == AngleMode::kDeg) return v * 180.0 / kPi;
  if (m == AngleMode::kGrad) return v * 200.0 / kPi;
  return v;
}

double applyFunc(const char* name, int nameLen, double x, Ctx& c) {
  char buf[12];
  if (nameLen >= (int)sizeof(buf)) nameLen = (int)sizeof(buf) - 1;
  memcpy(buf, name, (size_t)nameLen);
  buf[nameLen] = '\0';

  if (!strcmp(buf, "sin")) return sin(toRad(x, c.mode));
  if (!strcmp(buf, "cos")) return cos(toRad(x, c.mode));
  if (!strcmp(buf, "tan")) {
    double r = toRad(x, c.mode);
    double c2 = cos(r);
    if (fabs(c2) < 1e-12) {
      c.fail(EvalError::kDomain);
      return 0;
    }
    return sin(r) / c2;
  }
  if (!strcmp(buf, "asin")) {
    if (x < -1 || x > 1) { c.fail(EvalError::kDomain); return 0; }
    return fromRad(asin(x), c.mode);
  }
  if (!strcmp(buf, "acos")) {
    if (x < -1 || x > 1) { c.fail(EvalError::kDomain); return 0; }
    return fromRad(acos(x), c.mode);
  }
  if (!strcmp(buf, "atan")) return fromRad(atan(x), c.mode);
  if (!strcmp(buf, "sqrt")) {
    if (x < 0) { c.fail(EvalError::kDomain); return 0; }
    return sqrt(x);
  }
  if (!strcmp(buf, "cbrt")) return cbrt(x);
  if (!strcmp(buf, "log")) {
    if (x <= 0) { c.fail(EvalError::kDomain); return 0; }
    return log10(x);
  }
  if (!strcmp(buf, "ln")) {
    if (x <= 0) { c.fail(EvalError::kDomain); return 0; }
    return log(x);
  }
  if (!strcmp(buf, "sinh")) return sinh(x);
  if (!strcmp(buf, "cosh")) return cosh(x);
  if (!strcmp(buf, "tanh")) return tanh(x);
  if (!strcmp(buf, "asinh")) return asinh(x);
  if (!strcmp(buf, "acosh")) {
    if (x < 1) { c.fail(EvalError::kDomain); return 0; }
    return acosh(x);
  }
  if (!strcmp(buf, "atanh")) {
    if (x <= -1 || x >= 1) { c.fail(EvalError::kDomain); return 0; }
    return atanh(x);
  }
  if (!strcmp(buf, "abs")) return fabs(x);
  if (!strcmp(buf, "exp")) return exp(x);
  if (!strcmp(buf, "floor")) return floor(x);
  if (!strcmp(buf, "ceil")) return ceil(x);
  if (!strcmp(buf, "round")) return round(x);
  c.fail(EvalError::kSyntax);
  return 0;
}

double parsePrimary(Ctx& c) {
  skipSpace(c);
  if (*c.p == '(') {
    ++c.p;
    double v = parseExpr(c);
    if (!match(c, ')')) c.fail(EvalError::kSyntax);
    return v;
  }

  if (isdigit((unsigned char)*c.p) || *c.p == '.') {
    const char* start = c.p;
    while (isdigit((unsigned char)*c.p)) ++c.p;
    if (*c.p == '.') {
      ++c.p;
      while (isdigit((unsigned char)*c.p)) ++c.p;
    }
    if (*c.p == 'E' || *c.p == 'e') {
      const char* save = c.p;
      ++c.p;
      if (*c.p == '+' || *c.p == '-') ++c.p;
      if (isdigit((unsigned char)*c.p)) {
        while (isdigit((unsigned char)*c.p)) ++c.p;
      } else {
        c.p = save;  // 'E' was not part of the number
      }
    }
    char buf[32];
    int n = (int)(c.p - start);
    if (n >= (int)sizeof(buf)) n = (int)sizeof(buf) - 1;
    memcpy(buf, start, (size_t)n);
    buf[n] = '\0';
    return atof(buf);
  }

  if (isalpha((unsigned char)*c.p)) {
    const char* start = c.p;
    while (isalpha((unsigned char)*c.p)) ++c.p;
    int len = (int)(c.p - start);
    if (len == 2 && !strncmp(start, "pi", 2)) return kPi;
    if (len == 1 && (*start == 'e' || *start == 'E')) return kE;
    if (*c.p == '(') {
      ++c.p;
      double v = parseExpr(c);
      if (!match(c, ')')) c.fail(EvalError::kSyntax);
      return applyFunc(start, len, v, c);
    }
    c.fail(EvalError::kSyntax);
    return 0;
  }

  c.fail(EvalError::kSyntax);
  return 0;
}

double parseUnary(Ctx& c);

double parsePower(Ctx& c) {
  double base = parsePrimary(c);
  skipSpace(c);
  if (*c.p == '%') {
    ++c.p;
    base /= 100.0;
  }
  // x! binds tighter than ^, like the real key.
  skipSpace(c);
  while (*c.p == '!') {
    ++c.p;
    if (base < 0 || base > 170 || base != floor(base)) {
      c.fail(EvalError::kDomain);
      return 0;
    }
    double f = 1;
    for (int i = 2; i <= (int)base; ++i) f *= i;
    base = f;
    skipSpace(c);
  }
  skipSpace(c);
  if (*c.p == '^') {
    ++c.p;
    double exp = parseUnary(c);  // right associative
    double v = pow(base, exp);
    if (!isfinite(v)) c.fail(EvalError::kOverflow);
    return v;
  }
  return base;
}

double parseUnary(Ctx& c) {
  skipSpace(c);
  if (*c.p == '-') {
    ++c.p;
    return -parseUnary(c);
  }
  // No unary plus: the real device rejects "1++2" and "+5" with Syntax ERROR,
  // and a stray plus is almost always a double key press.
  return parsePower(c);
}

double parseTerm(Ctx& c) {
  double v = parseUnary(c);
  for (;;) {
    if (c.failed()) return v;
    skipSpace(c);
    char op = *c.p;
    if (op == '*' || op == '/') {
      ++c.p;
      double rhs = parseUnary(c);
      if (c.failed()) return v;
      if (op == '*') {
        v *= rhs;
      } else {
        if (rhs == 0.0) {
          c.fail(EvalError::kDivideByZero);
          return v;
        }
        v /= rhs;
      }
      if (!isfinite(v)) {
        c.fail(EvalError::kOverflow);
        return v;
      }
      continue;
    }
    // Implicit multiplication: 2(3+4), 2pi, 3sin(30)
    if (op == '(' || isdigit((unsigned char)op) || isalpha((unsigned char)op)) {
      double rhs = parseUnary(c);
      if (c.failed()) return v;
      v *= rhs;
      if (!isfinite(v)) {
        c.fail(EvalError::kOverflow);
        return v;
      }
      continue;
    }
    break;
  }
  return v;
}

double parseExpr(Ctx& c) {
  double v = parseTerm(c);
  for (;;) {
    if (c.failed()) return v;
    skipSpace(c);
    char op = *c.p;
    if (op == '+' || op == '-') {
      ++c.p;
      double rhs = parseTerm(c);
      if (c.failed()) return v;
      v = (op == '+') ? v + rhs : v - rhs;
      if (!isfinite(v)) {
        c.fail(EvalError::kOverflow);
        return v;
      }
      continue;
    }
    break;
  }
  return v;
}

}  // namespace

EvalResult evaluate(const char* expr, AngleMode mode) {
  EvalResult r{false, 0.0, EvalError::kNone, nullptr};
  if (!expr) {
    r.error = EvalError::kSyntax;
  } else {
    Ctx c{expr, mode, EvalError::kNone};
    skipSpace(c);
    if (*c.p == '\0') {
      r.error = EvalError::kSyntax;
    } else {
      double v = parseExpr(c);
      skipSpace(c);
      if (!c.failed() && *c.p != '\0') c.fail(EvalError::kSyntax);
      if (!c.failed() && !isfinite(v)) c.fail(EvalError::kOverflow);
      if (!c.failed()) {
        r.ok = true;
        r.value = v;
      } else {
        r.error = c.err;
      }
    }
  }
  switch (r.error) {
    case EvalError::kNone: r.errorText = ""; break;
    case EvalError::kDivideByZero: r.errorText = "Math ERROR"; break;
    case EvalError::kDomain: r.errorText = "Math ERROR"; break;
    case EvalError::kOverflow: r.errorText = "Math ERROR"; break;
    default: r.errorText = "Syntax ERROR"; break;
  }
  return r;
}

void formatNumber(double v, char* out, int outSize) {
  if (outSize <= 0) return;
  if (!isfinite(v)) {
    snprintf(out, (size_t)outSize, "Math ERROR");
    return;
  }
  if (v == 0.0) {
    snprintf(out, (size_t)outSize, "0");
    return;
  }
  double a = fabs(v);
  if (a >= 1e10 || a < 1e-9) {
    snprintf(out, (size_t)outSize, "%.9E", v);
    // Trim trailing zeros in the mantissa: 1.230000000E+15 -> 1.23E+15
    char* e = strchr(out, 'E');
    if (e) {
      char* d = e - 1;
      while (d > out && *d == '0') --d;
      if (*d == '.') --d;
      char tail[8];
      snprintf(tail, sizeof(tail), "%s", e);
      d[1] = '\0';
      strncat(out, tail, (size_t)outSize - strlen(out) - 1);
    }
    return;
  }
  // 10 significant digits, then drop trailing zeros.
  snprintf(out, (size_t)outSize, "%.10g", v);
  if (strchr(out, '.') && !strchr(out, 'e') && !strchr(out, 'E')) {
    int n = (int)strlen(out);
    while (n > 0 && out[n - 1] == '0') out[--n] = '\0';
    if (n > 0 && out[n - 1] == '.') out[--n] = '\0';
  }
}

}  // namespace calc
