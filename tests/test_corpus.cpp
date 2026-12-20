// The accuracy corpus: known values, checked on every push.
//
// Every entry is a value a real scientific calculator gives. Numeric entries
// compare with a relative tolerance of 1e-9; display entries compare the exact
// string the LCD would show, because the 10-digit mantissa and the switch to
// scientific notation are part of behaving like the device.
#include <math.h>
#include <stdio.h>
#include <string.h>

#include "../firmware/ai_calculator/src/eval.h"

using namespace calc;

static int g_pass = 0;
static int g_fail = 0;

static void num(const char* expr, AngleMode m, double want) {
  EvalResult r = evaluate(expr, m);
  if (!r.ok) {
    printf("FAIL %-28s -> %s\n", expr, r.errorText);
    ++g_fail;
    return;
  }
  double d = fabs(r.value - want);
  double scale = fabs(want) > 1 ? fabs(want) : 1.0;
  if (d / scale > 1e-9) {
    printf("FAIL %-28s -> %.12g, want %.12g\n", expr, r.value, want);
    ++g_fail;
    return;
  }
  ++g_pass;
}

static void str(const char* expr, AngleMode m, const char* want) {
  EvalResult r = evaluate(expr, m);
  char out[48];
  if (!r.ok) {
    snprintf(out, sizeof(out), "%s", r.errorText);
  } else {
    formatNumber(r.value, out, sizeof(out));
  }
  if (strcmp(out, want) != 0) {
    printf("FAIL %-28s -> \"%s\", want \"%s\"\n", expr, out, want);
    ++g_fail;
    return;
  }
  ++g_pass;
}

static void err(const char* expr, EvalError want) {
  EvalResult r = evaluate(expr, AngleMode::kDeg);
  if (r.ok || r.error != want) {
    printf("FAIL %-28s -> %s, want error %d\n", expr, r.ok ? "a value" : r.errorText, (int)want);
    ++g_fail;
    return;
  }
  ++g_pass;
}

int main() {
  const AngleMode D = AngleMode::kDeg, R = AngleMode::kRad, G = AngleMode::kGrad;

  // ---- precedence and grouping -------------------------------------------
  num("2+3*4", D, 14);
  num("(2+3)*4", D, 20);
  num("2+3*4^2", D, 50);
  num("2^3^2", D, 512);          // right associative
  num("-2^2", D, -4);            // unary minus binds looser than ^
  num("10-2-3", D, 5);           // left associative
  num("100/10/2", D, 5);
  num("2*(3+4)*(5-1)", D, 56);
  num("1+2*3-4/2", D, 5);
  num("((((1))))", D, 1);

  // ---- the four operations, decimal input --------------------------------
  num("0.1+0.2", D, 0.3);
  num("7/2", D, 3.5);
  num("1.5*4", D, 6);
  num("9-12", D, -3);
  num("0*12345", D, 0);

  // ---- powers and roots ---------------------------------------------------
  num("2^10", D, 1024);
  num("2^0.5", D, 1.4142135623730951);
  num("9^0.5", D, 3);
  num("sqrt(2)", D, 1.4142135623730951);
  num("sqrt(144)", D, 12);
  num("sqrt(0)", D, 0);
  num("2^-1", D, 0.5);
  num("(1/2)^-2", D, 4);

  // ---- trigonometry, all three angle modes -------------------------------
  num("sin(0)", D, 0);
  num("sin(30)", D, 0.5);
  num("sin(90)", D, 1);
  num("cos(0)", D, 1);
  num("cos(60)", D, 0.5);
  num("cos(180)", D, -1);
  num("tan(45)", D, 1);
  num("tan(0)", D, 0);
  num("sin(0.5235987755982988)", R, 0.5);
  num("cos(3.141592653589793)", R, -1);
  num("sin(100)", G, 1);
  num("tan(50)", G, 1);

  // ---- inverse trigonometry ----------------------------------------------
  num("asin(0.5)", D, 30);
  num("asin(1)", D, 90);
  num("acos(0.5)", D, 60);
  num("acos(0)", D, 90);
  num("atan(1)", D, 45);
  num("atan(0)", D, 0);

  // ---- logarithms ---------------------------------------------------------
  num("log(1000)", D, 3);
  num("log(1)", D, 0);
  num("log(2)", D, 0.30102999566398120);
  num("ln(1)", D, 0);
  num("ln(2.718281828459045)", D, 1);
  num("ln(10)", D, 2.302585092994046);

  // ---- percentages --------------------------------------------------------
  num("50%", D, 0.5);
  num("200*10%", D, 20);
  num("100+10%", D, 100.1);   // percent is a value here, not a markup

  // ---- the display: 10 significant digits --------------------------------
  str("1/3", D, "0.3333333333");
  str("2/3", D, "0.6666666667");
  str("1/7", D, "0.1428571429");
  str("22/7", D, "3.142857143");
  str("sqrt(2)", D, "1.414213562");
  str("pi", D, "3.141592654");
  str("0.1+0.2", D, "0.3");
  str("1.500", D, "1.5");
  str("1000000000", D, "1000000000");

  // ---- the display: where it switches to scientific notation -------------
  str("9999999999+1", D, "1E+10");
  str("1e-10", D, "1E-10");
  str("123456789*1000", D, "1.23456789E+11");
  str("2^64", D, "1.844674407E+19");

  // ---- edge cases that must be errors, not silence ----------------------
  err("1/0", EvalError::kDivideByZero);
  err("0/0", EvalError::kDivideByZero);
  err("sqrt(-1)", EvalError::kDomain);
  err("ln(-1)", EvalError::kDomain);
  err("log(0)", EvalError::kDomain);
  err("asin(2)", EvalError::kDomain);
  err("acos(-2)", EvalError::kDomain);
  err("1e308*10", EvalError::kOverflow);
  err("2+", EvalError::kSyntax);
  err("(1+2", EvalError::kSyntax);
  err("", EvalError::kSyntax);
  err("1++2", EvalError::kSyntax);


  // ---- factorial ----------------------------------------------------------
  num("0!", D, 1);
  num("1!", D, 1);
  num("5!", D, 120);
  num("10!", D, 3628800);
  num("69!", D, 1.7112245242814131e98);
  num("3!^2", D, 36);        // ! binds tighter than ^
  num("2^3!", D, 64);        // 3! = 6, so 2^6
  num("(2+3)!", D, 120);
  err("171!", EvalError::kDomain);
  err("(-1)!", EvalError::kDomain);
  err("2.5!", EvalError::kDomain);

  // ---- hyperbolic ---------------------------------------------------------
  num("sinh(0)", D, 0);
  num("cosh(0)", D, 1);
  num("tanh(0)", D, 0);
  num("sinh(1)", D, 1.1752011936438014);
  num("cosh(1)", D, 1.5430806348152437);
  num("tanh(1)", D, 0.76159415595576485);
  num("asinh(1)", D, 0.88137358701954305);
  num("acosh(1)", D, 0);
  num("atanh(0.5)", D, 0.54930614433405485);
  err("acosh(0.5)", EvalError::kDomain);
  err("atanh(1)", EvalError::kDomain);

  // ---- constants behave as numbers, not as text --------------------------
  num("2*pi", D, 6.2831853071795865);
  num("pi/2", D, 1.5707963267948966);
  num("e", D, 2.7182818284590452);
  num("e^2", D, 7.3890560989306502);
  num("ln(e)", D, 1);
  num("sin(pi/2)", R, 1);          // in DEG the same expression is 0.0274, as on the device
  num("sin(pi/2)", D, 0.027412133592044295);
  num("pi-pi", D, 0);
  str("pi", D, "3.141592654");
  str("e", D, "2.718281828");

  printf("\n%d passed, %d failed\n", g_pass, g_fail);
  return g_fail == 0 ? 0 : 1;
}
