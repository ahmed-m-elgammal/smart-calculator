// Random-key fuzz of the whole app, built with AddressSanitizer and UBSan.
// The screenshots prove the UI looks right; this proves no key sequence can
// write past a buffer, which is the failure that would show up as a crash in
// the calculator's hand a week after assembly.
#include <stdio.h>
#include <stdlib.h>

#include "app.h"
#include "canvas.h"
#include "platform.h"
#include "sim_api.h"

using namespace calc;

static const Key kKeys[] = {
    Key::k0, Key::k1, Key::k2, Key::k3, Key::k4, Key::k5, Key::k6, Key::k7, Key::k8, Key::k9,
    Key::kDot, Key::kAdd, Key::kSub, Key::kMul, Key::kDiv, Key::kPow, Key::kPercent, Key::kEq,
    Key::kAC, Key::kDel, Key::kLeft, Key::kRight, Key::kUp, Key::kDown, Key::kAI, Key::kMode,
    Key::kSin, Key::kSqrt, Key::kParenOpen, Key::kParenClose,
    Key::kSinh, Key::kCosh, Key::kTanh, Key::kPi, Key::kE, Key::kFact,
    Key::kSto, Key::kRcl, Key::kMPlus, Key::kMMinus,
};
static const int kKeyCount = (int)(sizeof(kKeys) / sizeof(kKeys[0]));

int main(int argc, char** argv) {
  unsigned seed = argc > 1 ? (unsigned)atoi(argv[1]) : 1234u;
  int steps = argc > 2 ? atoi(argv[2]) : 20000;
  srand(seed);

  static Canvas canvas;
  static App app;
  app.begin();
  app.setScreen(Screen::kHome);

  for (int i = 0; i < steps; ++i) {
    Key k = kKeys[rand() % kKeyCount];
    KeyEvent ev{k, (rand() % 20) == 0};
    app.onKey(ev);
    simAdvance(30);
    app.tick(simNow());
    if (app.needsRender()) {
      app.render(canvas);
      plat_display_flush(canvas);
    }
    // Every so often type the PIN, so the hidden screens are fuzzed too.
    if (i % 701 == 0) {
      app.setScreen(Screen::kHome);
      const Key pin[] = {Key::k1, Key::k2, Key::k3, Key::k4, Key::k5, Key::k6, Key::kEq};
      for (Key pk : pin) {
        app.onKey(KeyEvent{pk, false});
        app.tick(simNow());
        app.render(canvas);
      }
    }
    // Every so often flip the world around it: WiFi drops, the provider rate
    // limits, and the answer comes back truncated.
    if (i % 977 == 0) simSetWifi((rand() % 4) != 0);
    if (i % 1531 == 0) {
      int modes[] = {0, 1, 2, 3, 4, 5};
      simSetHttpMode(modes[rand() % 6]);
    }
    if (i % 2131 == 0) {
      const char* fixtures[] = {"short", "math", "long", "trunc", "unicode"};
      simSetFixture(fixtures[rand() % 5]);
    }
  }
  printf("fuzz ok: %d steps, seed %u\n", steps, seed);
  return 0;
}
