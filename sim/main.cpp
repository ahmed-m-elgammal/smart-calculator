// Desktop driver for the firmware's UI: runs scripts of key presses, writes
// frames as PPM (the exact pixels the panel would receive), prints an ASCII
// preview, and measures the redraw cost of each screen.
#include <chrono>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "../firmware/ai_calculator/src/app.h"
#include "../firmware/ai_calculator/src/canvas.h"
#include "../firmware/ai_calculator/src/config.h"
#include "../firmware/ai_calculator/src/keypad.h"
#include "../firmware/ai_calculator/src/platform.h"
#include "../firmware/ai_calculator/src/providers.h"
#include "sim_api.h"

using namespace calc;

static Canvas g_canvas;
static App g_app;
static Keypad g_keypad;

static void pump(uint32_t ms) {
  uint32_t step = 10;
  while (ms > 0) {
    uint32_t d = ms < step ? ms : step;
    simAdvance(d);
    KeyEvent ev;
    while (g_keypad.poll(simNow(), &ev)) g_app.onKey(ev);
    g_app.tick(simNow());
    if (g_app.needsRender()) {
      g_app.render(g_canvas);
      plat_display_flush(g_canvas);
    }
    ms -= d;
  }
}

static void dumpPpm(const char* path) {
  FILE* f = fopen(path, "wb");
  if (!f) {
    printf("cannot write %s\n", path);
    return;
  }
  fprintf(f, "P6\n%d %d\n255\n", kWidth, kHeight);
  const uint16_t* p = g_canvas.pixels();
  for (int i = 0; i < kWidth * kHeight; ++i) {
    uint16_t v = p[i];
    uint8_t r = (uint8_t)(((v >> 11) & 0x1F) * 255 / 31);
    uint8_t g = (uint8_t)(((v >> 5) & 0x3F) * 255 / 63);
    uint8_t b = (uint8_t)((v & 0x1F) * 255 / 31);
    fputc(r, f);
    fputc(g, f);
    fputc(b, f);
  }
  fclose(f);
}

static void asciiPreview(const char* label) {
  printf("---- %s ----\n", label);
  const int bx = 3, by = 3;
  for (int y = 0; y < kHeight; y += by) {
    for (int x = 0; x < kWidth; x += bx) {
      int sum = 0, n = 0;
      for (int dy = 0; dy < by && y + dy < kHeight; ++dy) {
        for (int dx = 0; dx < bx && x + dx < kWidth; ++dx) {
          uint16_t v = g_canvas.at(x + dx, y + dy);
          int r = (v >> 11) & 0x1F, g = (v >> 5) & 0x3F, b = v & 0x1F;
          sum += (r * 2 + g * 4 + b) / 7;
          ++n;
        }
      }
      int lum = sum / (n ? n : 1);
      char ch = ' ';
      if (lum < 6) ch = '@';
      else if (lum < 14) ch = '#';
      else if (lum < 24) ch = '*';
      else if (lum < 34) ch = ':';
      else if (lum < 44) ch = '.';
      putchar(ch);
    }
    putchar('\n');
  }
}

static Key parseKey(const char* s) {
  struct M { const char* n; Key k; };
  static const M table[] = {
      {"0", Key::k0}, {"1", Key::k1}, {"2", Key::k2}, {"3", Key::k3}, {"4", Key::k4},
      {"5", Key::k5}, {"6", Key::k6}, {"7", Key::k7}, {"8", Key::k8}, {"9", Key::k9},
      {"dot", Key::kDot}, {"plus", Key::kAdd}, {"minus", Key::kSub}, {"mul", Key::kMul},
      {"div", Key::kDiv}, {"pow", Key::kPow}, {"pct", Key::kPercent}, {"eq", Key::kEq},
      {"ac", Key::kAC}, {"del", Key::kDel}, {"left", Key::kLeft}, {"right", Key::kRight},
      {"up", Key::kUp}, {"down", Key::kDown}, {"ai", Key::kAI}, {"mode", Key::kMode},
      {"sinh", Key::kSinh}, {"cosh", Key::kCosh}, {"tanh", Key::kTanh},
      {"pi", Key::kPi}, {"e", Key::kE}, {"fact", Key::kFact},
      {"sd", Key::kSD}, {"sto", Key::kSto}, {"rcl", Key::kRcl}, {"mplus", Key::kMPlus}, {"mminus", Key::kMMinus},
      {"sin", Key::kSin}, {"cos", Key::kCos}, {"tan", Key::kTan}, {"log", Key::kLog},
      {"ln", Key::kLn}, {"sqrt", Key::kSqrt}, {"lparen", Key::kParenOpen},
      {"rparen", Key::kParenClose},
  };
  for (const M& m : table) {
    if (!strcmp(m.n, s)) return m.k;
  }
  return Key::kNone;
}

static void press(Key k, uint32_t holdMs) {
  simPress(k);
  pump(40);
  if (holdMs > 40) pump(holdMs - 40);
  simReleaseAll();
  pump(60);
}

int main(int argc, char** argv) {
  g_keypad.begin();
  g_app.begin();
  g_app.setScreen(Screen::kHome);
  pump(20);

  const char* scriptPath = argc > 1 ? argv[1] : nullptr;
  FILE* in = scriptPath ? fopen(scriptPath, "r") : stdin;
  if (!in) {
    printf("cannot open %s\n", scriptPath);
    return 1;
  }

  char line[512];
  int shots = 0;
  while (fgets(line, sizeof(line), in)) {
    char* nl = strchr(line, '\n');
    if (nl) *nl = '\0';
    if (line[0] == '#' || line[0] == '\0') continue;

    char cmd[32] = "";
    char a1[128] = "";
    char a2[128] = "";
    sscanf(line, "%31s %127s %127s", cmd, a1, a2);

    if (!strcmp(cmd, "key")) {
      press(parseKey(a1), 40);
    } else if (!strcmp(cmd, "hold")) {
      press(parseKey(a1), (uint32_t)atoi(a2));
    } else if (!strcmp(cmd, "wait")) {
      pump((uint32_t)atoi(a1));
    } else if (!strcmp(cmd, "shot")) {
      char path[256];
      snprintf(path, sizeof(path), "build/frames/%s.ppm", a1);
      dumpPpm(path);
      ++shots;
    } else if (!strcmp(cmd, "ascii")) {
      asciiPreview(a1);
    } else if (!strcmp(cmd, "wifi")) {
      simSetWifi(strcmp(a1, "down") != 0);
      g_app.tick(simNow());
      g_app.render(g_canvas);
    } else if (!strcmp(cmd, "http")) {
      int mode = 0;
      if (!strcmp(a1, "429")) mode = 1;
      else if (!strcmp(a1, "503")) mode = 2;
      else if (!strcmp(a1, "net")) mode = 3;
      else if (!strcmp(a1, "empty")) mode = 4;
      else if (!strcmp(a1, "401")) mode = 5;
      simSetHttpMode(mode);
    } else if (!strcmp(cmd, "provider")) {
      // Same path the serial console takes: switch provider, keep the key.
      DeviceConfig cfg = g_app.config();
      snprintf(cfg.provider, sizeof(cfg.provider), "%s", a1);
      const ProviderPreset* p = providerById(a1);
      if (p) {
        snprintf(cfg.model, sizeof(cfg.model), "%s", p->defaultModel);
        simSetWire(p->wire == Wire::kGemini);
      }
      g_app.setConfig(cfg);
      g_app.saveConfig();
      g_app.tick(simNow());
      g_app.render(g_canvas);
      printf("provider: %s model=%s\n", cfg.provider, cfg.model);
    } else if (!strcmp(cmd, "fixture")) {
      simSetFixture(a1);
    } else if (!strcmp(cmd, "battery")) {
      simSetBattery(atoi(a1));
    } else if (!strcmp(cmd, "clock")) {
      if (!strcmp(a1, "off")) simSetClock(false, 0, 0);
      else simSetClock(true, atoi(a1), atoi(a2));
    } else if (!strcmp(cmd, "bench")) {
      if (!strcmp(a1, "type")) {
        // A keystroke frame: alternate two digits so every frame really does
        // change something, which is the common case in normal use.
        simResetStats();
        auto t0 = std::chrono::steady_clock::now();
        const int n = 60;
        for (int i = 0; i < n; ++i) {
          simPress(i % 2 ? Key::k8 : Key::k9);
          pump(30);
        }
        auto t1 = std::chrono::steady_clock::now();
        uint32_t flushes = simFlushCount();
        uint32_t bytes = flushes ? plat_display_bytes_pushed() / flushes : 0;
        double ms = std::chrono::duration<double, std::milli>(t1 - t0).count();
        double wireMs = (bytes * 8.0) / (CALC_SPI_HZ / 1000000.0) / 1000.0;
        printf("bench type: %u frames, %u bytes/frame, %.2f ms SPI wire, %.0f fps ceiling, "
               "%.2f ms wall per keypress\n",
               flushes, bytes, wireMs, wireMs > 0 ? 1000.0 / wireMs : 0.0, ms / n);
      } else {
        // Worst case: every row has to be pushed.
        const int reps = 200;
        simResetStats();
        auto t0 = std::chrono::steady_clock::now();
        for (int i = 0; i < reps; ++i) {
          g_canvas.resetDirty();
          g_canvas.invalidateHashes();
          g_app.render(g_canvas);
          plat_display_flush(g_canvas);
        }
        auto t1 = std::chrono::steady_clock::now();
        double us = std::chrono::duration<double, std::micro>(t1 - t0).count() / reps;
        uint32_t bytes = plat_display_bytes_pushed() / reps;
        double wireMs = (bytes * 8.0) / (CALC_SPI_HZ / 1000000.0) / 1000.0;
        printf("bench full: %.0f us/render on this host, %u bytes/frame, %.2f ms SPI wire, "
               "%.0f fps ceiling\n",
               us, bytes, wireMs, wireMs > 0 ? 1000.0 / wireMs : 0.0);
      }
    } else if (!strcmp(cmd, "modelhold")) {
      simSetHoldModel(strcmp(a1, "on") == 0);
    } else if (!strcmp(cmd, "screen")) {
      // Photograph a screen directly; used for states that a script cannot
      // stop on (the boot splash, or mid-request).
      if (!strcmp(a1, "boot")) g_app.setScreen(Screen::kBoot);
      else if (!strcmp(a1, "home")) g_app.setScreen(Screen::kHome);
      else if (!strcmp(a1, "ask")) g_app.setScreen(Screen::kAsk);
      else if (!strcmp(a1, "thinking")) g_app.setScreen(Screen::kThinking);
      else if (!strcmp(a1, "settings")) g_app.setScreen(Screen::kSettings);
      else if (!strcmp(a1, "wiring")) g_app.setScreen(Screen::kWiring);
      g_app.tick(simNow());
      g_app.render(g_canvas);
    } else if (!strcmp(cmd, "state")) {
      static const char* names[] = {"boot", "home", "ask", "thinking", "answer", "error",
                                    "settings", "wiring"};
      printf("state: screen=%s model=%d\n", names[(int)g_app.screen()],
             (int)modelState());
    } else if (!strcmp(cmd, "echo")) {
      printf("%s\n", a1);
    } else {
      printf("unknown command: %s\n", cmd);
    }
  }
  if (scriptPath) fclose(in);
  printf("frames written: %d\n", shots);
  return 0;
}
