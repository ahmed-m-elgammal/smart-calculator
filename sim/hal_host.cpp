// Desktop implementation of the platform layer, so the firmware's own UI code
// can run, be photographed and be measured without an ESP32 on the desk.
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "../firmware/ai_calculator/src/canvas.h"
#include "../firmware/ai_calculator/src/config.h"
#include "../firmware/ai_calculator/src/keypad.h"
#include "../firmware/ai_calculator/src/keys.h"
#include "../firmware/ai_calculator/src/platform.h"
#include "sim_api.h"

namespace calc {
namespace {

uint32_t g_now = 1000;
bool g_wifi = true;
int g_rssi = -57;
int g_battery = 87;
bool g_clockValid = true;
int g_hh = 14, g_mm = 5;

bool g_cells[kKeypadRows][kKeypadCols];
bool g_buttons[kButtonCount];
int g_activeCol = -1;

uint32_t g_bytesPushed = 0;
uint32_t g_bands = 0;
uint32_t g_flushCount = 0;

bool g_wireGemini = true;

char g_fixtureBuf[32] = "math";
const char* g_fixture = g_fixtureBuf;
bool g_holdModel = false;
int g_httpMode = 0;  // 0 ok, 1 429, 2 503, 3 network, 4 empty, 5 401

}  // namespace

uint32_t plat_millis() { return g_now; }
void plat_delay(uint32_t ms) { g_now += ms; }

void plat_pin_mode_input_pullup(int) {}
void plat_pin_mode_output(int) {}
void plat_pin_write(int pin, int value) {
  if (value != 0) {
    g_activeCol = -1;
    return;
  }
  for (int c = 0; c < kKeypadCols; ++c) {
    if (kKeypadColPins[c] == pin) g_activeCol = c;
  }
}
int plat_pin_read(int pin) {
  for (int r = 0; r < kKeypadRows; ++r) {
    if (kKeypadRowPins[r] == pin) {
      if (g_activeCol >= 0 && g_cells[r][g_activeCol]) return 0;
      return 1;
    }
  }
  for (int i = 0; i < kButtonCount; ++i) {
    if (kButtonPins[i] == pin) return g_buttons[i] ? 0 : 1;
  }
  return 1;
}

void plat_wifi_configure(const char* ssid, const char* pass) {
  (void)ssid;
  (void)pass;
}
void plat_wifi_begin() {}
void plat_wifi_tick(uint32_t) {}
bool plat_wifi_up() { return g_wifi; }
int plat_wifi_rssi() { return g_wifi ? g_rssi : 0; }
const char* plat_wifi_status() { return g_wifi ? "connected" : "no wifi"; }
void plat_wifi_off() { g_wifi = false; }

int plat_battery_percent() { return g_battery; }
bool plat_battery_charging() { return false; }

bool plat_clock_hm(int* hh, int* mm) {
  if (!g_clockValid) return false;
  *hh = g_hh;
  *mm = g_mm;
  return true;
}

bool plat_display_begin() { return true; }

void plat_display_flush(Canvas& c) {
  c.syncDirtyRows();
  if (!c.anyDirty()) return;
  ++g_flushCount;
  int y = c.dirtyTop();
  while (y <= c.dirtyBottom()) {
    if (!c.rowDirty(y)) {
      ++y;
      continue;
    }
    int top = y, bot = y;
    int x0 = c.rowMin(y), x1 = c.rowMax(y);
    while (bot + 1 <= c.dirtyBottom() && c.rowDirty(bot + 1)) {
      ++bot;
      if (c.rowMin(bot) < x0) x0 = c.rowMin(bot);
      if (c.rowMax(bot) > x1) x1 = c.rowMax(bot);
    }
    ++g_bands;
    g_bytesPushed += (uint32_t)(bot - top + 1) * (uint32_t)(x1 - x0 + 1) * 2u;
    y = bot + 1;
  }
  c.resetDirty();
}

uint32_t plat_display_bytes_pushed() { return g_bytesPushed; }
uint32_t plat_display_band_count() { return g_bands; }

void plat_log(const char* msg) { printf("[dev] %s\n", msg); }

bool plat_sim_hold_model() { return g_holdModel; }

const char* simFixtureText(const char* name) {
  if (!strcmp(name, "short")) return "42";
  if (!strcmp(name, "unicode"))
    return "It\xE2\x80\x99s 12.5" "\xC2\xB0" "C \xE2\x80\x94 about caf\xC3\xA9 "
           "weather \xE2\x80\x94 " "**bold** and `code`.";
  if (!strcmp(name, "long"))
    return "Compound interest is the interest you earn on interest. Start with a principal P, an "
           "annual rate r, and n compounding periods a year. After t years the balance is P times "
           "the quantity one plus r over n, all raised to the power n times t.\n"
           "Worked example: 1000 at 5 percent compounded monthly for 10 years. The monthly rate "
           "is 0.05 over 12, which is 0.004167. The exponent is 12 times 10, which is 120. The "
           "balance comes out at 1647.01, so you earned 647.01 in interest.\n"
           "Two things surprise people. First, doubling the rate more than doubles the final "
           "balance over long horizons, because the exponent compounds. Second, the compounding "
           "frequency matters far less than the rate and the time: going from yearly to monthly "
           "adds only a few percent over a decade.\n"
           "The rule of 72 is the quick estimate: divide 72 by the annual percentage rate to get "
           "the doubling time in years. At 6 percent that is about 12 years, and the exact answer "
           "is 11.9 years.\n"
           "If you want the reverse, solving for the time, take the logarithm of the final over "
           "the initial balance, divide by n times the logarithm of one plus r over n.";
  if (!strcmp(name, "arabic"))
    return "\xD8\xA7\xD9\x84\xD9\x81\xD8\xA7\xD8\xA6\xD8\xAF\xD8\xA9 \xD8\xA7\xD9\x84\xD9\x85\xD8\xB1\xD9\x83\xD8\xA8\xD8\xA9 \xD9\x87\xD9\x8A \xD8\xA7\xD9\x84\xD9\x81\xD8\xA7\xD8\xA6\xD8\xAF\xD8\xA9 \xD8\xB9\xD9\x84\xD9\x89 \xD8\xA7\xD9\x84\xD9\x85\xD8\xA8\xD9\x84\xD8\xBA.";
  if (!strcmp(name, "arabic-brackets"))
    return
           "\xD8\xA7\xD9\x84\xD9\x85\xD8\xAC\xD9\x85\xD9\x88\xD8\xB9\x20\x28\x32\x2B\x33\x29\x20\xD9\x8A\xD8"
           "\xB3\xD8\xA7\xD9\x88\xD9\x8A\x20\x35\xD8\x8C\x20\xD9\x88\xD8\xA8\xD8\xB9\xD8\xAF\x20\xD8\xA5\xD8"
           "\xB6\xD8\xA7\xD9\x81\xD8\xA9\x20\x34\x20\xD9\x8A\xD8\xB5\xD8\xA8\xD8\xAD\x20\x39\x2E";
  if (!strcmp(name, "arabic-one"))
    return
           "\xD9\x85\xD8\xB3\xD8\xA7\xD8\xAD\xD8\xA9\x20\xD8\xA7\xD9\x84\xD8\xAF\xD8\xA7\xD8\xA6\xD8\xB1\xD8"
           "\xA9\x20\xD8\xAA\xD8\xB3\xD8\xA7\xD9\x88\xD9\x8A\x20\xD8\xA8\xD8\xA7\xD9\x8A\x20\xD9\x85\xD8\xB6"
           "\xD8\xB1\xD9\x88\xD8\xA8\xD8\xA9\x20\xD9\x81\xD9\x8A\x20\xD9\x85\xD8\xB1\xD8\xA8\xD8\xB9\x20\xD9"
           "\x86\xD8\xB5\xD9\x81\x20\xD8\xA7\xD9\x84\xD9\x82\xD8\xB7\xD8\xB1\x2E";
  if (!strcmp(name, "arabic-long"))
    return
           "\xD9\x84\xD8\xAD\xD9\x84\x20\xD9\x87\xD8\xB0\xD9\x87\x20\xD8\xA7\xD9\x84\xD9\x85\xD8\xB9\xD8\xA7"
           "\xD8\xAF\xD9\x84\xD8\xA9\x20\xD9\x86\xD9\x82\xD8\xB3\xD9\x85\x20\xD8\xA7\xD9\x84\xD8\xB7\xD8\xB1"
           "\xD9\x81\xD9\x8A\xD9\x86\x20\xD8\xB9\xD9\x84\xD9\x89\x20\xD8\xA7\xD9\x84\xD9\x85\xD8\xB9\xD8\xA7"
           "\xD9\x85\xD9\x84\x20\xD8\xAB\xD9\x85\x20\xD9\x86\xD8\xB7\xD8\xB1\xD8\xAD\x20\xD8\xA7\xD9\x84\xD8"
           "\xAD\xD8\xAF\x20\xD8\xA7\xD9\x84\xD9\x85\xD8\xB9\xD9\x84\xD9\x88\xD9\x85\x2E\x20\xD8\xA7\xD9\x84"
           "\xD9\x86\xD8\xAA\xD9\x8A\xD8\xAC\xD8\xA9\x20\xD8\xAA\xD9\x83\xD9\x88\xD9\x86\x20\xD8\xAF\xD9\x82"
           "\xD9\x8A\xD9\x82\xD8\xA9\x20\xD8\xA5\xD8\xB0\xD8\xA7\x20\xD8\xA7\xD8\xB3\xD8\xAA\xD8\xAE\xD8\xAF"
           "\xD9\x85\xD9\x86\xD8\xA7\x20\xD8\xA7\xD9\x84\xD9\x83\xD8\xB3\xD9\x88\xD8\xB1\x20\xD8\xA8\xD8\xAF"
           "\xD9\x84\x20\xD8\xA7\xD9\x84\xD8\xA3\xD8\xB9\xD8\xAF\xD8\xA7\xD8\xAF\x20\xD8\xA7\xD9\x84\xD8\xB9"
           "\xD8\xB4\xD8\xB1\xD9\x8A\xD8\xA9\xD8\x8C\x20\xD9\x84\xD8\xA3\xD9\x86\x20\xD8\xA7\xD9\x84\xD8\xAA"
           "\xD9\x82\xD8\xB1\xD9\x8A\xD8\xA8\x20\xD9\x81\xD9\x8A\x20\xD9\x83\xD9\x84\x20\xD8\xAE\xD8\xB7\xD9"
           "\x88\xD8\xA9\x20\xD9\x8A\xD8\xB6\xD9\x8A\xD9\x81\x20\xD8\xAE\xD8\xB7\xD8\xA3\x20\xD8\xB5\xD8\xBA"
           "\xD9\x8A\xD8\xB1\xD8\xA7\x20\xD9\x8A\xD8\xAA\xD8\xB1\xD8\xA7\xD9\x83\xD9\x85\x20\xD9\x81\xD9\x8A"
           "\x20\xD8\xA7\xD9\x84\xD9\x86\xD9\x87\xD8\xA7\xD9\x8A\xD8\xA9\x2E\x20\xD8\xAA\xD8\xAD\xD9\x82\xD9"
           "\x82\x20\xD9\x85\xD9\x86\x20\xD8\xA7\xD9\x84\xD8\xAD\xD9\x84\x20\xD8\xA8\xD8\xAA\xD8\xB9\xD9\x88"
           "\xD9\x8A\xD8\xB6\xD9\x87\x20\xD9\x81\xD9\x8A\x20\xD8\xA7\xD9\x84\xD9\x85\xD8\xB9\xD8\xA7\xD8\xAF"
           "\xD9\x84\xD8\xA9\x20\xD8\xA7\xD9\x84\xD8\xA3\xD8\xB5\xD9\x84\xD9\x8A\xD8\xA9\xD8\x8C\x20\xD9\x81"
           "\xD8\xA5\xD9\x86\x20\xD9\x84\xD9\x85\x20\xD9\x8A\xD8\xAA\xD8\xAD\xD9\x82\xD9\x82\x20\xD9\x81\xD8"
           "\xA7\xD8\xB1\xD8\xAC\xD8\xB9\x20\xD8\xA5\xD9\x84\xD9\x89\x20\xD8\xA7\xD9\x84\xD8\xAE\xD8\xB7\xD9"
           "\x88\xD8\xA9\x20\xD8\xA7\xD9\x84\xD8\xAA\xD9\x8A\x20\xD8\xA3\xD8\xAF\xD8\xAE\xD9\x84\xD8\xAA\x20"
           "\xD9\x81\xD9\x8A\xD9\x87\xD8\xA7\x20\xD8\xA7\xD9\x84\xD9\x83\xD8\xB3\xD8\xB1\x2E";
  if (!strcmp(name, "trunc"))
    return "The first three digits of pi are 3.14, and the next are 159, which gives 3.14159. "
           "Memorising more than that is rarely useful outside a maths exam, but the digits do "
           "keep going without any pattern, which is what makes pi irrational.";
  return "2 + 3 times 4 is 14, because multiplication binds tighter than addition. If you want "
         "20, write the brackets: (2 + 3) times 4.";
}

namespace {
void fillBody(char* buf, int size, const char* text) {
  char esc[4200];
  int o = 0;
  for (const char* p = text; *p && o < (int)sizeof(esc) - 8; ++p) {
    if (*p == '"' || *p == '\\') {
      esc[o++] = '\\';
      esc[o++] = *p;
    } else if (*p == '\n') {
      esc[o++] = '\\';
      esc[o++] = 'n';
    } else {
      esc[o++] = *p;
    }
  }
  esc[o] = '\0';
  bool gemini = g_wireGemini;
  const char* env = getenv("CALC_SIM_WIRE");
  if (env && !strcmp(env, "openai")) gemini = false;
  if (env && !strcmp(env, "gemini")) gemini = true;
  if (gemini) {
    snprintf(buf, (size_t)size,
             "{\"candidates\":[{\"content\":{\"parts\":[{\"text\":\"%s\"}],\"role\":\"model\"},"
             "\"finishReason\":\"%s\"}],\"usageMetadata\":{\"totalTokenCount\":42}}",
             esc, !strcmp(g_fixture, "trunc") ? "MAX_TOKENS" : "STOP");
  } else {
    snprintf(buf, (size_t)size,
             "{\"id\":\"gen-1\",\"choices\":[{\"index\":0,\"message\":{\"role\":\"assistant\","
             "\"content\":\"%s\"},\"finish_reason\":\"%s\"}],\"usage\":{\"total_tokens\":42}}",
             esc, !strcmp(g_fixture, "trunc") ? "length" : "stop");
  }
}
}  // namespace

bool plat_http_post(const char* host, uint16_t port, const char* path, const char* headerName,
                    const char* headerValue, const char* body, char* respBuf, int respSize,
                    int* respLen, int* statusOut, int timeoutMs) {
  (void)host; (void)port; (void)path; (void)headerName; (void)headerValue; (void)timeoutMs;
  (void)body;
  g_now += 900;  // pretend the round trip took most of a second
  switch (g_httpMode) {
    case 1:
      *statusOut = 429;
      snprintf(respBuf, (size_t)respSize, "{\"error\":{\"message\":\"Rate limit exceeded\"}}");
      *respLen = (int)strlen(respBuf);
      return true;
    case 2:
      *statusOut = 503;
      snprintf(respBuf, (size_t)respSize, "{\"error\":{\"message\":\"Service unavailable\"}}");
      *respLen = (int)strlen(respBuf);
      return true;
    case 3:
      *statusOut = 0;
      *respLen = 0;
      return false;
    case 5:
      *statusOut = 401;
      snprintf(respBuf, (size_t)respSize,
               "{\"error\":{\"message\":\"API key not valid. Please pass a valid API key.\"}}");
      *respLen = (int)strlen(respBuf);
      return true;
    case 4:
      *statusOut = 200;
      snprintf(respBuf, (size_t)respSize, "{\"candidates\":[{\"content\":{\"parts\":[]}}]}");
      *respLen = (int)strlen(respBuf);
      return true;
    default: break;
  }
  *statusOut = 200;
  fillBody(respBuf, respSize, simFixtureText(g_fixture));
  *respLen = (int)strlen(respBuf);
  return true;
}

void simAdvance(uint32_t ms) { g_now += ms; }
uint32_t simNow() { return g_now; }
void simSetWifi(bool up) { g_wifi = up; }
void simSetBattery(int pct) { g_battery = pct; }
void simSetClock(bool valid, int hh, int mm) {
  g_clockValid = valid;
  g_hh = hh;
  g_mm = mm;
}
void simSetWire(bool gemini) { g_wireGemini = gemini; }

void simSetFixture(const char* name) {
  snprintf(g_fixtureBuf, sizeof(g_fixtureBuf), "%s", name ? name : "math");
  g_fixture = g_fixtureBuf;
}
void simSetHoldModel(bool hold) { g_holdModel = hold; }
void simSetHttpMode(int mode) { g_httpMode = mode; }
void simResetStats() {
  g_bytesPushed = 0;
  g_bands = 0;
  g_flushCount = 0;
}
uint32_t simFlushCount() { return g_flushCount; }

void simReleaseAll() {
  memset(g_cells, 0, sizeof(g_cells));
  memset(g_buttons, 0, sizeof(g_buttons));
  g_activeCol = -1;
}

void simPress(Key k) {
  simReleaseAll();
  for (int r = 0; r < kKeypadRows; ++r) {
    for (int c = 0; c < kKeypadCols; ++c) {
      const Key cell =
          (kKeypadRows == 4 && kKeypadCols == 4) ? kKeymapSmall[r][c] : kKeymapFull[r][c];
      if (cell == k) {
        g_cells[r][c] = true;
        return;
      }
    }
  }
  for (int i = 0; i < kButtonCount; ++i) {
    if (kButtonKeys[i] == k) g_buttons[i] = true;
  }
}

}  // namespace calc
