// The whole user-facing behaviour: screens, key handling, paging, and the
// rules for what happens when the network or the provider misbehaves.
#pragma once
#include <stdint.h>

#include "canvas.h"
#include "device_config.h"
#include "eval.h"
#include "keypad.h"
#include "model.h"
#include "textwrap.h"

namespace calc {

enum class Screen { kBoot, kHome, kAsk, kThinking, kAnswer, kError, kSettings, kWiring };

class App {
 public:
  void begin();
  void onKey(const KeyEvent& ev);
  void tick(uint32_t nowMs);
  void render(Canvas& c);
  bool needsRender() const { return dirty_; }

  const DeviceConfig& config() const { return cfg_; }
  void setConfig(const DeviceConfig& cfg);
  bool saveConfig();

  Screen screen() const { return screen_; }

  // OTA: the boot splash doubles as the progress display, so an update adds no
  // new screen. -1 means "not updating".
  void setOtaProgress(int pct) { otaProgress_ = pct; dirty_ = true; }
  void requestOtaCheck() { otaCheck_ = true; }
  bool takeOtaCheck() {
    bool v = otaCheck_;
    otaCheck_ = false;
    return v;
  }
  void setScreen(Screen s);

 private:
  void drawStatusBar(Canvas& c);
  void drawHint(Canvas& c, const char* left, const char* right, uint16_t leftColor);
  void drawHome(Canvas& c);
  void drawAsk(Canvas& c);
  void drawThinking(Canvas& c);
  void drawAnswer(Canvas& c);
  void drawError(Canvas& c);
  void drawSettings(Canvas& c);
  void drawWiring(Canvas& c);
  void drawBoot(Canvas& c);
  void drawSplash(Canvas& c, int filledDots);

  void handleHome(Key k, bool longPress);
  void handleAsk(Key k, bool longPress);
  void handleAnswer(Key k, bool longPress);
  void handleError(Key k, bool longPress);
  void handleSettings(Key k, bool longPress);
  void sendPrompt(const char* text);
  void finishThinking();
  void appendExpr(const char* s);
  void typeChar(Key k);
  void gotoHome();

  DeviceConfig cfg_;
  Screen screen_ = Screen::kBoot;
  int fracMode_ = 0;          // 0 decimal, 1 improper, 2 mixed
  double mem_ = 0.0;          // M register, the calculator's own memory
  bool memSet_ = false;
  int otaProgress_ = -1;
  bool otaCheck_ = false;
  bool dirty_ = true;
  uint32_t nowMs_ = 0;
  uint32_t screenSince_ = 0;

  char expr_[80];
  int exprLen_ = 0;
  char result_[24];
  char lastA1_[44];
  char lastA2_[44];
  bool hasResult_ = false;
  bool resultIsError_ = false;

  char prompt_[200];
  int promptLen_ = 0;
  bool shift_ = false;
  int presetIndex_ = 0;

  TextLines lines_;
  int page_ = 0;
  int pages_ = 1;
  // Only the parts of the outcome the UI draws. Keeping a whole ModelOutcome
  // here would duplicate the 4 KB answer buffer for no reason.
  struct OutcomeView {
    ModelError error = ModelError::kNone;
    int httpStatus = 0;
    bool truncated = false;
    unsigned long elapsedMs = 0;
    int attempts = 0;
  } outcome_;
  int settingsRow_ = 0;
  int lastRow_ = -1;
  int lastCol_ = -1;

  Key lastTapKey_ = Key::kNone;
  uint32_t lastTapMs_ = 0;
  int tapIndex_ = 0;

  AngleMode angle_ = AngleMode::kDeg;
  uint32_t lastBlink_ = 0;
  uint32_t lastBootTick_ = 0;
  bool blinkOn_ = true;
};

}  // namespace calc
