// Host tests for the portable layer. These run with plain g++, no hardware.
#include <math.h>
#include <stdio.h>
#include <string.h>

#include "../firmware/ai_calculator/src/bootguard.h"
#include "../firmware/ai_calculator/src/eval.h"
#include "../firmware/ai_calculator/src/fraction.h"
#include "../firmware/ai_calculator/src/jsoncap.h"
#include "../firmware/ai_calculator/src/textwrap.h"

using namespace calc;

static int g_fail = 0;
static int g_pass = 0;

#define CHECK(cond)                                                       \
  do {                                                                    \
    if (!(cond)) {                                                        \
      printf("FAIL %s:%d  %s\n", __FILE__, __LINE__, #cond);              \
      ++g_fail;                                                           \
    } else {                                                              \
      ++g_pass;                                                           \
    }                                                                     \
  } while (0)

static void checkNum(const char* expr, double want, AngleMode m = AngleMode::kDeg) {
  EvalResult r = evaluate(expr, m);
  if (!r.ok) {
    printf("FAIL eval(\"%s\") -> error %s\n", expr, r.errorText);
    ++g_fail;
    return;
  }
  if (fabs(r.value - want) > 1e-9 * (1.0 + fabs(want))) {
    printf("FAIL eval(\"%s\") = %.12g want %.12g\n", expr, r.value, want);
    ++g_fail;
    return;
  }
  ++g_pass;
}

static void checkErr(const char* expr, EvalError want) {
  EvalResult r = evaluate(expr, AngleMode::kDeg);
  if (r.ok || r.error != want) {
    printf("FAIL eval(\"%s\") expected error %d got ok=%d err=%d\n", expr, (int)want, (int)r.ok,
           (int)r.error);
    ++g_fail;
    return;
  }
  ++g_pass;
}

static void checkFormat(double v, const char* want) {
  char buf[40];
  formatNumber(v, buf, sizeof(buf));
  if (strcmp(buf, want) != 0) {
    printf("FAIL format(%g) = \"%s\" want \"%s\"\n", v, buf, want);
    ++g_fail;
    return;
  }
  ++g_pass;
}

static void checkSanitize(const char* in, const char* want) {
  char buf[512];
  sanitize(in, buf, sizeof(buf));
  if (strcmp(buf, want) != 0) {
    printf("FAIL sanitize(\"%s\") = \"%s\" want \"%s\"\n", in, buf, want);
    ++g_fail;
    return;
  }
  ++g_pass;
}

int main() {
  checkNum("2+3*4", 14);
  checkNum("(2+3)*4", 20);
  checkNum("2^3^2", 512);
  checkNum("-2^2", -4);
  checkNum("2(3+4)", 14);
  checkNum("3sin(30)", 1.5);
  checkNum("sin(30)", 0.5);
  checkNum("sin(pi/2)", 1.0, AngleMode::kRad);
  checkNum("cos(60)", 0.5);
  checkNum("sqrt(16)", 4);
  checkNum("sqrt(2)", 1.4142135623730951);
  checkNum("log(100)", 2);
  checkNum("ln(e)", 1);
  checkNum("50%", 0.5);
  checkNum("1e3", 1000);
  checkNum("1E-3", 0.001);
  checkNum("7/2", 3.5);
  checkNum("  12 + 8  ", 20);
  checkNum("pi", 3.14159265358979);
  checkNum("2*-3", -6);
  checkNum("((((5))))", 5);
  checkErr("1/0", EvalError::kDivideByZero);
  checkErr("2+", EvalError::kSyntax);
  checkErr("(2+3", EvalError::kSyntax);
  checkErr("sqrt(-1)", EvalError::kDomain);
  checkErr("", EvalError::kSyntax);
  checkErr("2 3 +", EvalError::kSyntax);
  checkErr("foo(3)", EvalError::kSyntax);

  checkFormat(7, "7");
  checkFormat(0, "0");
  checkFormat(-12.5, "-12.5");
  checkFormat(1.0 / 3.0, "0.3333333333");
  checkFormat(1e15, "1E+15");
  checkFormat(1.234e15, "1.234E+15");
  checkFormat(1e-10, "1E-10");
  checkFormat(1234567890.0, "1234567890");

  checkSanitize("**bold** and `code`", "bold and code");
  checkSanitize("### Heading\nbody", "Heading\nbody");
  checkSanitize("it\xE2\x80\x99s", "it's");
  checkSanitize("caf\xC3\xA9", "cafe");
  checkSanitize("a\r\nb", "a\nb");
  checkSanitize("line1\n\n\n\nline2", "line1\nline2");
  checkSanitize("  leading", "leading");
  checkSanitize("tab\there", "tab here");

  TextLines tl;
  wrapText("the quick brown fox jumps over the lazy dog and keeps running", 40, &tl);
  CHECK(tl.count >= 2);
  for (int i = 0; i < tl.count; ++i) CHECK((int)strlen(tl.line[i]) <= 40);

  {
    const char* src = "alpha beta gamma delta epsilon zeta eta theta iota kappa lambda mu nu";
    wrapText(src, 20, &tl);
    char joined[512];
    joined[0] = '\0';
    for (int i = 0; i < tl.count; ++i) {
      if (i) strcat(joined, " ");
      strcat(joined, tl.line[i]);
    }
    CHECK(strcmp(joined, src) == 0);
    for (int i = 0; i < tl.count; ++i) CHECK((int)strlen(tl.line[i]) <= 20);
  }

  {
    wrapText("0123456789012345678901234567890123456789012345678901234567890", 20, &tl);
    int total = 0;
    for (int i = 0; i < tl.count; ++i) {
      CHECK((int)strlen(tl.line[i]) <= 20);
      total += (int)strlen(tl.line[i]);
    }
    CHECK(total == 61);
  }

  {
    wrapText("one\ntwo\nthree", 40, &tl);
    CHECK(tl.count == 3);
    CHECK(strcmp(tl.line[0], "one") == 0);
    CHECK(strcmp(tl.line[2], "three") == 0);
  }

  {
    wrapText("", 40, &tl);
    CHECK(tl.count == 1);
    CHECK(strlen(tl.line[0]) == 0);
  }

  {
    static char big[8200];
    for (int i = 0; i < 8000; i += 8) memcpy(big + i, "abcdefg ", 8);
    big[8000] = '\0';
    int dropped = wrapText(big, 40, &tl);
    CHECK(tl.count <= kMaxLines);
    CHECK(dropped >= 0);
  }

  // --- JSON extraction, both provider shapes ---
  {
    const char* gem = "{\"candidates\":[{\"content\":{\"parts\":[{\"text\":\"hello \"},"
                      "{\"text\":\"world\"}],\"role\":\"model\"},"
                      "\"finishReason\":\"MAX_TOKENS\"}],\"usage\":{\"total\":9}}";
    char text[256], finish[32], err[64];
    JsonCap caps[] = {
        {"candidates/0/content/parts/*/text", text, sizeof(text), 0, 0, true, false, false},
        {"candidates/0/finishReason", finish, sizeof(finish), 0, 0, false, false, false},
        {"error/message", err, sizeof(err), 0, 0, false, false, false},
    };
    jsonCapture(gem, (int)strlen(gem), caps, 3);
    CHECK(strcmp(text, "hello world") == 0);
    CHECK(strcmp(finish, "MAX_TOKENS") == 0);
    CHECK(err[0] == 0);
  }
  {
    const char* oai = "{\"id\":\"x\",\"choices\":[{\"index\":0,\"message\":{\"role\":\"assistant\","
                      "\"content\":\"line1\\nline2 \\\"quoted\\\" \\u00e9\"},"
                      "\"finish_reason\":\"stop\"}]}";
    char text[256], finish[32], err[64];
    JsonCap caps[] = {
        {"choices/0/message/content", text, sizeof(text), 0, 0, false, false, false},
        {"choices/0/finish_reason", finish, sizeof(finish), 0, 0, false, false, false},
        {"error/message", err, sizeof(err), 0, 0, false, false, false},
    };
    jsonCapture(oai, (int)strlen(oai), caps, 3);
    CHECK(strcmp(text, "line1\nline2 \"quoted\" \xC3\xA9") == 0);
    CHECK(strcmp(finish, "stop") == 0);
  }
  {
    const char* bad = "{\"error\":{\"code\":401,\"message\":\"API key not valid\"}}";
    char err[64];
    JsonCap caps[] = {{"error/message", err, sizeof(err), 0, 0, false, false, false}};
    jsonCapture(bad, (int)strlen(bad), caps, 1);
    CHECK(strcmp(err, "API key not valid") == 0);
  }
  {
    // A content field that is null must not be mistaken for text.
    const char* nul = "{\"choices\":[{\"message\":{\"content\":null},\"finish_reason\":\"stop\"}]}";
    char text[32];
    JsonCap caps[] = {{"choices/0/message/content", text, sizeof(text), 0, 0, false, false, false}};
    jsonCapture(nul, (int)strlen(nul), caps, 1);
    CHECK(strlen(text) == 0);
  }


  // Boot guard: an update that never becomes healthy gets rolled back, and an
  // ordinary boot never does.
  CHECK(bootGuardDecide(1, false) == BootAction::kContinue);
  CHECK(bootGuardDecide(99, false) == BootAction::kContinue);
  CHECK(bootGuardDecide(1, true) == BootAction::kContinue);
  CHECK(bootGuardDecide(3, true) == BootAction::kContinue);
  CHECK(bootGuardDecide(4, true) == BootAction::kRollback);
  CHECK(bootGuardDecide(5, true, 10) == BootAction::kContinue);
  CHECK(bootGuardDecide(11, true, 10) == BootAction::kRollback);


  // Fractions: the S-D toggle only claims a fraction when one is really there.
  {
    struct { double v; const char* improper; const char* mixed; } cases[] = {
        {0.5, "1/2", "1/2"},
        {0.75, "3/4", "3/4"},
        {2.5, "5/2", "2 1/2"},
        {1.0 / 3.0, "1/3", "1/3"},
        {22.0 / 7.0, "22/7", "3 1/7"},
        {5.0 / 6.0, "5/6", "5/6"},
        {0.1, "1/10", "1/10"},
        {-0.75, "-3/4", "-3/4"},
        {-2.5, "-5/2", "-2 1/2"},
    };
    for (const auto& c : cases) {
      Fraction f;
      char a[32] = "", b[32] = "";
      bool ok = toFraction(c.v, &f);
      CHECK(ok);
      if (!ok) continue;
      formatFraction(f, a, sizeof(a), false);
      formatFraction(f, b, sizeof(b), true);
      if (strcmp(a, c.improper) != 0) printf("FAIL %g improper \"%s\" want \"%s\"\n", c.v, a, c.improper);
      CHECK(strcmp(a, c.improper) == 0);
      if (strcmp(b, c.mixed) != 0) printf("FAIL %g mixed \"%s\" want \"%s\"\n", c.v, b, c.mixed);
      CHECK(strcmp(b, c.mixed) == 0);
    }
    // Values with no simple fraction behind them must not be forced into one.
    Fraction f;
    CHECK(!toFraction(1.4142135623730951, &f));   // sqrt(2)
    CHECK(!toFraction(3.141592653589793, &f));    // pi
    CHECK(!toFraction(7.0, &f));                  // an integer
    CHECK(!toFraction(2.718281828459045, &f));    // e
  }

  printf("\n%d passed, %d failed\n", g_pass, g_fail);
  return g_fail == 0 ? 0 : 1;
}
