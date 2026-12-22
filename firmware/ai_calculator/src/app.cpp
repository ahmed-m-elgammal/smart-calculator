#include "app.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "assets.h"
#include "config.h"
#include "arabic_draw.h"
#include "arabic_font.h"
#include "fraction.h"
#include "platform.h"
#include "providers.h"
#include "theme.h"

namespace calc {
namespace {

constexpr int kHintY = kHeight - 9;

void textRight(Canvas& c, int y, const char* s, int scale, uint16_t color) {
  int w = (int)strlen(s) * kCharW * scale;
  int x = kWidth - 3 - w;
  if (x < 0) x = 0;
  c.text(x, y, s, scale, color);
}

// Show the tail of a long string, with a leading '<' so it is obvious the
// line is scrolled rather than silently cut.
const char* tailOf(const char* s, int maxChars, char* buf, int bufSize) {
  int n = (int)strlen(s);
  if (n <= maxChars) {
    snprintf(buf, (size_t)bufSize, "%s", s);
    return buf;
  }
  int start = n - (maxChars - 1);
  buf[0] = '<';
  snprintf(buf + 1, (size_t)(bufSize - 1), "%s", s + start);
  return buf;
}

void drawWifiIcon(Canvas& c, int x, int y, bool up, int rssi) {
  if (!up) {
    for (int i = 0; i < 4; ++i) c.vline(x + i * 3, y + 5, 3, theme::kRule);
    for (int i = 0; i < 11; ++i) c.px(x + i, y + 8 - i * 8 / 11, theme::kRule);
    return;
  }
  int level = 4;
  if (rssi < -80) level = 1;
  else if (rssi < -70) level = 2;
  else if (rssi < -60) level = 3;
  for (int i = 0; i < 4; ++i) {
    int h = 2 + i * 2;
    int bx = x + i * 3;
    int by = y + 7 - h;
    if (i < level) {
      c.fillRect(bx, by, 2, h, theme::kInk);
    } else {
      c.vline(bx, by + 1, h - 1, theme::kRule);
    }
  }
}

void drawBatteryIcon(Canvas& c, int x, int y, int pct, bool charging) {
  c.strokeRect(x, y, 11, 7, theme::kInk);
  c.fillRect(x + 11, y + 2, 2, 3, theme::kInk);
  int w = (pct * 8) / 100;
  if (w < 1) w = 1;
  if (w > 8) w = 8;
  c.fillRect(x + 2, y + 2, w, 3, charging ? theme::kAccent : theme::kInk);
}

}  // namespace

void App::begin() {
  configLoad(&cfg_);
  screen_ = Screen::kBoot;
  screenSince_ = plat_millis();
  dirty_ = true;
}

void App::setConfig(const DeviceConfig& cfg) {
  cfg_ = cfg;
  dirty_ = true;
}

bool App::saveConfig() { return configSave(cfg_); }

void App::setScreen(Screen s) {
  screen_ = s;
  screenSince_ = nowMs_;
  dirty_ = true;
}

void App::gotoHome() {
  // Nothing from the hidden mode survives: no prompt, no answer, no page.
  promptLen_ = 0;
  prompt_[0] = '\0';
  lastA1_[0] = '\0';
  lastA2_[0] = '\0';
  lines_.count = 0;
  page_ = 0;
  pages_ = 0;
  exprLen_ = 0;
  expr_[0] = '\0';
  hasResult_ = false;
  resultIsError_ = false;
  setScreen(Screen::kHome);
}

void App::appendExpr(const char* s) {
  int n = (int)strlen(s);
  if (exprLen_ + n >= (int)sizeof(expr_) - 1) return;
  memcpy(expr_ + exprLen_, s, (size_t)n);
  exprLen_ += n;
  expr_[exprLen_] = '\0';
  dirty_ = true;
}

void App::onKey(const KeyEvent& ev) {
  Key k = ev.key;
  if (k == Key::kNone) return;
  lastRow_ = -1;
  lastCol_ = -1;

  switch (screen_) {
    case Screen::kBoot:
      if (k == Key::kAC) gotoHome();
      break;
    case Screen::kHome: handleHome(k, ev.longPress); break;
    case Screen::kAsk: handleAsk(k, ev.longPress); break;
    case Screen::kThinking:
      if (k == Key::kAC) {
        modelCancel();
        setScreen(Screen::kAsk);
      }
      break;
    case Screen::kAnswer: handleAnswer(k, ev.longPress); break;
    case Screen::kError: handleError(k, ev.longPress); break;
    case Screen::kSettings: handleSettings(k, ev.longPress); break;
    case Screen::kWiring:
      if (k == Key::kAC) gotoHome();
      break;
  }
}

void App::handleHome(Key k, bool longPress) {
  char d[2] = {0, 0};

  if (isDigit(k)) {
    d[0] = keyDigit(k);
    appendExpr(d);
    return;
  }
  switch (k) {
    case Key::kDot: appendExpr("."); break;
    case Key::kAdd: appendExpr("+"); break;
    case Key::kSub: appendExpr("-"); break;
    case Key::kMul: appendExpr("*"); break;
    case Key::kDiv: appendExpr("/"); break;
    case Key::kPow: appendExpr("^"); break;
    case Key::kPercent: appendExpr("%"); break;
    case Key::kParenOpen: appendExpr("("); break;
    case Key::kParenClose: appendExpr(")"); break;
    case Key::kSin: appendExpr("sin("); break;
    case Key::kCos: appendExpr("cos("); break;
    case Key::kTan: appendExpr("tan("); break;
    case Key::kLog: appendExpr("log("); break;
    case Key::kLn: appendExpr("ln("); break;
    case Key::kSqrt: appendExpr("sqrt("); break;
    case Key::kSinh: appendExpr("sinh("); break;
    case Key::kCosh: appendExpr("cosh("); break;
    case Key::kTanh: appendExpr("tanh("); break;
    case Key::kPi: appendExpr("pi"); break;
    case Key::kE: appendExpr("e"); break;
    case Key::kFact: appendExpr("!"); break;
    case Key::kSD: {
      // Only meaningful when the value on screen has a simple fraction behind
      // it. Otherwise the key does nothing, exactly like the real one.
      if (!hasResult_ || resultIsError_) break;
      double v = atof(result_);
      Fraction f;
      if (!toFraction(v, &f)) {
        fracMode_ = 0;
        dirty_ = true;
        break;
      }
      fracMode_ = (fracMode_ + 1) % 3;
      dirty_ = true;
      break;
    }
    case Key::kSto:
      // STO takes the value on screen into M and says so in the indicator.
      if (hasResult_ && !resultIsError_) {
        mem_ = atof(result_);
        memSet_ = true;
        dirty_ = true;
      }
      break;
    case Key::kRcl:
      if (memSet_) {
        char buf[32];
        formatNumber(mem_, buf, sizeof(buf));
        appendExpr(buf);
      }
      break;
    case Key::kMPlus:
    case Key::kMMinus: {
      double v = 0;
      if (hasResult_ && !resultIsError_) {
        v = atof(result_);
      } else if (exprLen_ > 0) {
        EvalResult r = evaluate(expr_, angle_);
        if (r.ok) v = r.value;
      }
      mem_ += (k == Key::kMPlus) ? v : -v;
      memSet_ = true;
      dirty_ = true;
      break;
    }
    case Key::kDel:
      if (exprLen_ > 0) {
        expr_[--exprLen_] = '\0';
        dirty_ = true;
      }
      break;
    case Key::kAC:
      exprLen_ = 0;
      expr_[0] = '\0';
      hasResult_ = false;
      resultIsError_ = false;
      dirty_ = true;
      break;
    case Key::kEq: {
      // Typed on the keypad, the PIN looks like ordinary input: the digits are
      // already on the display. Pressing = with it opens the hidden mode and
      // leaves nothing behind.
      if (cfg_.pin[0] && exprLen_ > 0 && !strcmp(expr_, cfg_.pin)) {
        exprLen_ = 0;
        expr_[0] = '\0';
        hasResult_ = false;
        resultIsError_ = false;
        promptLen_ = 0;
        prompt_[0] = '\0';
        setScreen(Screen::kAsk);
        break;
      }
      EvalResult r = evaluate(expr_, angle_);
      if (r.ok) {
        formatNumber(r.value, result_, sizeof(result_));
        resultIsError_ = false;
      } else {
        snprintf(result_, sizeof(result_), "%s", r.errorText);
        resultIsError_ = true;
      }
      hasResult_ = true;
      dirty_ = true;
      break;
    }
    case Key::kAI:
      // No visible meaning on the calculator face. It does nothing here.
      break;
    case Key::kMode:
      // Cycles the angle unit, the way the real MODE key does.
      angle_ = (angle_ == AngleMode::kDeg)
                   ? AngleMode::kRad
                   : (angle_ == AngleMode::kRad ? AngleMode::kGrad : AngleMode::kDeg);
      dirty_ = true;
      break;
    default:
      break;
  }
}

void App::typeChar(Key k) {
  static const char* kSets[10] = {
      " ",              // 0 -> space
      ".,?!'-:;",       // 1 -> punctuation
      "abc", "def", "ghi", "jkl", "mno", "pqrs", "tuv", "wxyz",
  };
  if (!isDigit(k)) return;
  int digit = (int)k - (int)Key::k0;
  const char* set = kSets[digit];
  int n = (int)strlen(set);

  bool sameKey = (k == lastTapKey_) && (nowMs_ - lastTapMs_ <= kMultiTapMs) && promptLen_ > 0;

  if (sameKey) {
    tapIndex_ = (tapIndex_ + 1) % n;
    prompt_[promptLen_ - 1] = set[tapIndex_];
  } else {
    if (promptLen_ >= (int)sizeof(prompt_) - 1) return;
    tapIndex_ = 0;
    prompt_[promptLen_++] = set[0];
    prompt_[promptLen_] = '\0';
  }
  char ch = prompt_[promptLen_ - 1];
  if (shift_ && ch >= 'a' && ch <= 'z') prompt_[promptLen_ - 1] = (char)(ch - 32);

  lastTapKey_ = k;
  lastTapMs_ = nowMs_;
  dirty_ = true;
}

void App::handleAsk(Key k, bool longPress) {
  switch (k) {
    case Key::kAC:
      gotoHome();  // clears everything the hidden mode held
      break;
    case Key::kDel:
      if (promptLen_ > 0) {
        prompt_[--promptLen_] = '\0';
        dirty_ = true;
        lastTapKey_ = Key::kNone;
      }
      break;
    case Key::kEq:
      sendPrompt(nullptr);
      break;
    case Key::kMode:
      // Settings only exist inside the hidden mode; a long press gets there.
      if (longPress) {
        setScreen(Screen::kSettings);
      } else {
        shift_ = !shift_;
        dirty_ = true;
      }
      break;
    case Key::kRight:
      presetIndex_ = (presetIndex_ + 1) % 6;
      dirty_ = true;
      break;
    case Key::kLeft:
      presetIndex_ = (presetIndex_ + 5) % 6;
      dirty_ = true;
      break;
    case Key::kDot:
      if (promptLen_ < (int)sizeof(prompt_) - 1) {
        prompt_[promptLen_++] = '.';
        prompt_[promptLen_] = '\0';
      }
      dirty_ = true;
      lastTapKey_ = Key::kNone;
      break;
    default:
      if (isDigit(k)) typeChar(k);
      break;
  }
}

void App::sendPrompt(const char* text) {
  static const char* kPresets[6] = {"explain", "solve", "define", "why", "how", "compare"};
  char finalPrompt[220];

  if (text) {
    snprintf(finalPrompt, sizeof(finalPrompt), "%s", text);
  } else if (promptLen_ > 0) {
    snprintf(finalPrompt, sizeof(finalPrompt), "%s", prompt_);
  } else {
    snprintf(finalPrompt, sizeof(finalPrompt), "%s", kPresets[presetIndex_]);
  }

  modelReset();
  outcome_ = OutcomeView{};
  page_ = 0;
  pages_ = 1;
  setScreen(Screen::kThinking);
  modelStart(cfg_, finalPrompt);
  dirty_ = true;
}

void App::handleAnswer(Key k, bool longPress) {
  (void)longPress;
  switch (k) {
    case Key::kAC: gotoHome(); break;
    case Key::kUp:
      if (page_ > 0) {
        --page_;
        dirty_ = true;
      }
      break;
    case Key::kDown:
      if (page_ + 1 < pages_) {
        ++page_;
        dirty_ = true;
      }
      break;
    case Key::kAI: setScreen(Screen::kAsk); break;
    case Key::kEq:
      if (promptLen_ > 0) sendPrompt(prompt_);
      break;
    default: break;
  }
}

void App::handleError(Key k, bool longPress) {
  (void)longPress;
  switch (k) {
    case Key::kAC: gotoHome(); break;
    case Key::kEq:
      if (promptLen_ > 0) sendPrompt(prompt_);
      else setScreen(Screen::kAsk);
      break;
    case Key::kUp:
      if (page_ > 0) {
        --page_;
        dirty_ = true;
      }
      break;
    case Key::kDown:
      if (page_ + 1 < pages_) {
        ++page_;
        dirty_ = true;
      }
      break;
    default: break;
  }
}

void App::handleSettings(Key k, bool longPress) {
  (void)longPress;
  const int kRows = 8;
  switch (k) {
    case Key::kAC:
      saveConfig();
      gotoHome();
      break;
    case Key::kUp:
      settingsRow_ = (settingsRow_ + kRows - 1) % kRows;
      dirty_ = true;
      break;
    case Key::kDown:
      settingsRow_ = (settingsRow_ + 1) % kRows;
      dirty_ = true;
      break;
    case Key::kRight:
    case Key::kLeft: {
      int dir = (k == Key::kRight) ? 1 : -1;
      if (settingsRow_ == 0) {
        int oldIdx = providerIndex(cfg_.provider);
        int i = (oldIdx + dir + providerCount()) % providerCount();
        snprintf(cfg_.provider, sizeof(cfg_.provider), "%s", providerAt(i).id);
        // Only replace the model when the old one was the old preset's default.
        if (cfg_.model[0] == '\0' || !strcmp(cfg_.model, providerAt(oldIdx).defaultModel)) {
          snprintf(cfg_.model, sizeof(cfg_.model), "%s", providerAt(i).defaultModel);
        }
      } else if (settingsRow_ == 4) {
        angle_ = (angle_ == AngleMode::kDeg) ? AngleMode::kRad : AngleMode::kDeg;
      }
      dirty_ = true;
      break;
    }
    case Key::kEq:
      saveConfig();
      dirty_ = true;
      break;
    default: break;
  }
}

namespace {
ArabicLines g_arabic;
bool g_arabicValid = false;
// The panel is 141 px tall: the status rule, the hint bar and the pad leave 116
// for text, which is 4 lines at the Arabic line box of 27 px against 12 at the
// Latin one of 9 px. The taller crop bought one Arabic line and three Latin
// ones; at 111 px it was 3 and 9.
constexpr int kArabicRows =
    (kBodyBottom - kBodyTop - kBodyPadTop) / arabic_font::kLineHeight;
}  // namespace

void App::finishThinking() {
  const ModelOutcome& o = modelOutcome();
  outcome_.error = o.error;
  outcome_.httpStatus = o.httpStatus;
  outcome_.truncated = o.truncated;
  outcome_.elapsedMs = o.elapsedMs;
  outcome_.attempts = o.attempts;

  if (o.state == ModelState::kDone) {
    wrapText(o.text, kTextCols, &lines_);
    g_arabicValid = hasArabic(o.text) && arabicLayout(o.text, kWidth - 8, &g_arabic) >= 0;
    if (o.truncated && lines_.count < kMaxLines) {
      // Say so on the page rather than letting the answer look complete.
      snprintf(lines_.line[lines_.count], kMaxLineLen, "[stopped at max_tokens]");
      ++lines_.count;
    }
    snprintf(lastA1_, sizeof(lastA1_), "%.43s", lines_.count > 0 ? lines_.line[0] : "");
    snprintf(lastA2_, sizeof(lastA2_), "%.43s", lines_.count > 1 ? lines_.line[1] : "");
    if (g_arabicValid) {
      pages_ = (g_arabic.count + kArabicRows - 1) / kArabicRows;
    } else {
      pages_ = (lines_.count + kBodyRows - 1) / kBodyRows;
    }
    if (pages_ < 1) pages_ = 1;
    page_ = 0;
    setScreen(Screen::kAnswer);
  } else {
    wrapText(o.detail[0] ? o.detail : modelErrorText(o.error), kTextCols, &lines_);
    pages_ = (lines_.count + (kBodyRows - 3) - 1) / (kBodyRows - 3);
    if (pages_ < 1) pages_ = 1;
    page_ = 0;
    setScreen(Screen::kError);
  }
}

void App::tick(uint32_t nowMs) {
  nowMs_ = nowMs;

  if (screen_ == Screen::kBoot) {
    if (nowMs - screenSince_ > 1200) gotoHome();
    else if ((nowMs / 60) != (lastBootTick_ / 60)) dirty_ = true;
    lastBootTick_ = nowMs;
  }

  if (screen_ == Screen::kThinking) {
    ModelState st = modelState();
    if (st != ModelState::kBusy) {
      finishThinking();
    } else {
      static uint32_t lastDot = 0;
      if (nowMs / 300 != lastDot) {
        lastDot = nowMs / 300;
        dirty_ = true;
      }
    }
  }

  if (screen_ == Screen::kAsk && nowMs - lastBlink_ > 500) {
    lastBlink_ = nowMs;
    blinkOn_ = !blinkOn_;
    dirty_ = true;
  }
  if (screen_ == Screen::kHome && nowMs - lastBlink_ > 2000) {
    lastBlink_ = nowMs;
    dirty_ = true;  // keeps the clock and signal bars honest
  }
}

void App::drawStatusBar(Canvas& c) {
  c.fillRect(0, 0, kWidth, kStatusH, theme::kPaper);

  // Left block, as on the reference device: two mode marks, "SCI", "i".
  c.fillRect(4, 3, 3, 5, theme::kInk);
  c.fillRect(9, 3, 3, 5, theme::kInk);
  c.text(16, 1, "SCI", 1, theme::kInk);
  c.text(44, 1, "i", 1, theme::kInkDim);

  // Right block: play mark, a small block, signal bars, percentage, battery.
  for (int i = 0; i < 4; ++i) c.hline(239 + i, 2 + i, 8 - i * 2, theme::kInk);
  c.fillRect(252, 3, 4, 5, theme::kInk);
  drawWifiIcon(c, 262, 1, plat_wifi_up(), plat_wifi_rssi());

  char buf[16];
  snprintf(buf, sizeof(buf), "%d%%", plat_battery_percent());
  c.text(300 - (int)strlen(buf) * 8, 1, buf, 1, theme::kInk);
  drawBatteryIcon(c, 303, 2, plat_battery_percent(), plat_battery_charging());

  c.hline(0, kStatusH - 1, kWidth, theme::kRule);
}

void App::drawHint(Canvas& c, const char* left, const char* right, uint16_t leftColor) {
  c.fillRect(0, kHintY, kWidth, kHintH, theme::kPaper);
  c.hline(0, kHintY, kWidth, theme::kRule);
  if (left) c.text(3, kHintY + 1, left, 1, leftColor);
  if (right) textRight(c, kHintY + 1, right, 1, theme::kInkDim);
}

void App::drawHome(Canvas& c) {
  c.fillRect(0, kBodyTop, kWidth, kHeight - kBodyTop, theme::kPaper);

  char buf[64];
  textRight(c, kBodyTop + 2, tailOf(expr_, kCols, buf, sizeof(buf)), 1, theme::kInkDim);

  char fracText[32];
  const char* shown = hasResult_ ? result_ : "0";
  if (hasResult_ && !resultIsError_ && fracMode_ != 0) {
    Fraction f;
    if (toFraction(atof(result_), &f)) {
      formatFraction(f, fracText, sizeof(fracText), fracMode_ == 2);
      shown = fracText;
    }
  }
  int len = (int)strlen(shown);
  int scale = 3;
  if (len > 13) scale = 2;
  if (len > 20) scale = 1;
  textRight(c, kBodyTop + 13, shown, scale, resultIsError_ ? theme::kError : theme::kInk);

  int y = kBodyTop + 46;
  c.hline(3, y, kWidth - 6, theme::kRule);
  c.text(4, y + 3,
         angle_ == AngleMode::kDeg ? "DEG" : (angle_ == AngleMode::kRad ? "RAD" : "GRA"), 1,
         theme::kInkDim);
  // A real calculator shows nothing here but the memory flag. No hint that
  // anything else exists.
  if (memSet_) c.text(40, y + 3, "M", 1, theme::kInk);

  // Nothing from the hidden mode appears on the calculator face, so the last
  // answer is not echoed here at all.

  // Nothing in the hint bar: a real calculator does not advertise itself.
  drawHint(c, "", "", theme::kInkDim);
}

void App::drawAsk(Canvas& c) {
  c.fillRect(0, kBodyTop, kWidth, kHeight - kBodyTop, theme::kPaper);

  c.text(4, kBodyTop + 2, "ASK", 1, theme::kAccent);
  char right[32];
  const ProviderPreset* p = providerById(cfg_.provider);
  snprintf(right, sizeof(right), "%s %s", shift_ ? "ABC" : "abc", p ? p->label : "");
  textRight(c, kBodyTop + 2, right, 1, theme::kInkDim);

  int fy = kBodyTop + 13;
  c.fillRect(2, fy, kWidth - 4, 21, theme::kPaper2);
  c.strokeRect(2, fy, kWidth - 4, 21, theme::kRule);

  char buf[48];
  const char* tail = tailOf(prompt_, 18, buf, sizeof(buf));
  c.text(6, fy + 3, tail, 2, theme::kInk);
  if (blinkOn_) {
    int cx = 6 + (int)strlen(tail) * 16;
    if (cx > kWidth - 8) cx = kWidth - 8;
    c.fillRect(cx, fy + 2, 2, 17, theme::kInk);  // block cursor
  }

  static const char* kPresets[6] = {"explain", "solve", "define", "why", "how", "compare"};
  char pl[48];
  snprintf(pl, sizeof(pl), "< %s >", kPresets[presetIndex_]);
  c.text(4, fy + 28, pl, 1, theme::kInkDim);

  drawHint(c, "2-9 type  0 space", "= send  AC back", theme::kInkDim);
}

void App::drawThinking(Canvas& c) {
  // Same splash, dots cycling: the reference device shows exactly this while
  // it waits, so there is no separate "thinking" screen to learn.
  int dots = (int)((nowMs_ / 220) % 6);
  drawSplash(c, dots);
}

void App::drawAnswer(Canvas& c) {
  c.fillRect(0, kBodyTop, kWidth, kHeight - kBodyTop, theme::kPaper);

  if (g_arabicValid) {
    int first = page_ * kArabicRows;
    for (int i = 0; i < kArabicRows; ++i) {
      int idx = first + i;
      if (idx >= g_arabic.count) break;
      int w = arabicLineWidth(g_arabic, idx);
      int x = kWidth - 4 - w;
      if (x < 4) x = 4;
      arabicDrawLine(c, x, kBodyTop + kBodyPadTop + i * arabic_font::kLineHeight, g_arabic, idx,
                     theme::kInk);
    }
    char right[40];
    snprintf(right, sizeof(right), "%d/%d %lus", page_ + 1, pages_,
             (unsigned long)(outcome_.elapsedMs / 1000));
    const bool cut = outcome_.truncated || g_arabic.truncated;
    drawHint(c, cut ? "TRUNCATED at max_tokens" : "up/down page", right,
             cut ? theme::kError : theme::kInkDim);
    return;
  }

  int first = page_ * kBodyRows;
  for (int i = 0; i < kBodyRows; ++i) {
    int idx = first + i;
    if (idx >= lines_.count) break;
    c.text(3, kBodyTop + kBodyPadTop + i * kLineH, lines_.line[idx], 1, theme::kInk);
  }

  char right[40];
  snprintf(right, sizeof(right), "%d/%d %lus", page_ + 1, pages_,
           (unsigned long)(outcome_.elapsedMs / 1000));
  drawHint(c, outcome_.truncated ? "TRUNCATED at max_tokens" : "up/down page", right,
           outcome_.truncated ? theme::kError : theme::kInkDim);
}

void App::drawError(Canvas& c) {
  c.fillRect(0, kBodyTop, kWidth, kHeight - kBodyTop, theme::kPaper);

  c.text(4, kBodyTop + 3, "ERROR", 2, theme::kError);
  char code[24];
  snprintf(code, sizeof(code), "%s", modelErrorText(outcome_.error));
  textRight(c, kBodyTop + 3, code, 1, theme::kError);

  constexpr int kErrorRows = kBodyRows - 3;  // the ERROR header takes three
  int first = page_ * kErrorRows;
  for (int i = 0; i < kErrorRows; ++i) {
    int idx = first + i;
    if (idx >= lines_.count) break;
    c.text(4, kBodyTop + 24 + i * kCharH, lines_.line[idx], 1, theme::kInk);
  }

  char right[32];
  snprintf(right, sizeof(right), "http %d", outcome_.httpStatus);
  drawHint(c, "= retry   AC home", right, theme::kInkDim);
}

void App::drawSettings(Canvas& c) {
  c.fillRect(0, kBodyTop, kWidth, kHeight - kBodyTop, theme::kPaper);

  const ProviderPreset* p = providerById(cfg_.provider);
  char rows[8][52];
  snprintf(rows[0], sizeof(rows[0]), "provider  %s", p ? p->label : "?");
  snprintf(rows[1], sizeof(rows[1]), "model     %.26s", cfg_.model);
  snprintf(rows[2], sizeof(rows[2]), "wifi      %s", plat_wifi_up() ? "up" : plat_wifi_status());
  snprintf(rows[3], sizeof(rows[3]), "battery   %d%%", plat_battery_percent());
  snprintf(rows[4], sizeof(rows[4]), "angle     %s", angle_ == AngleMode::kDeg ? "DEG" : "RAD");
  snprintf(rows[5], sizeof(rows[5]), "key       %s", cfg_.apiKey[0] ? "set" : "NOT SET");
  snprintf(rows[6], sizeof(rows[6]), "max tok   %u", (unsigned)cfg_.maxTokens);
  snprintf(rows[7], sizeof(rows[7]), "firmware  v%s", CALC_VERSION);

  // 12 px rows: eight of them fill the 141 px body instead of stopping halfway
  // down it, which is what a 10 px pitch did on the old 111 px crop.
  for (int i = 0; i < 8; ++i) {
    int y = kBodyTop + 2 + i * 12;
    if (i == settingsRow_) {
      c.fillRect(0, y - 1, kWidth, 12, theme::kHighlight);
      c.text(2, y, ">", 1, theme::kInk);
    }
    c.text(12, y, rows[i], 1, theme::kInk);
  }

  drawHint(c, "left/right change", "= save", theme::kInkDim);
}

void App::drawWiring(Canvas& c) {
  c.fillRect(0, kBodyTop, kWidth, kHeight - kBodyTop, theme::kPaper);
  c.text(4, kBodyTop + 3, "KEY TEST", 2, theme::kAccent);
  char buf[48];
  snprintf(buf, sizeof(buf), "row %d  col %d", lastRow_, lastCol_);
  c.text(4, kBodyTop + 26, buf, 1, theme::kInk);
  drawHint(c, "press keys to map the donor", "AC exit", theme::kInkDim);
}

void App::drawSplash(Canvas& c, int filledDots) {
  c.fillRect(0, kBodyTop, kWidth, kHeight - kBodyTop, theme::kPaper);

  // The block is 53 px tall, mark top to dots bottom. Centre it in the body so
  // the splash sits in the middle of whatever crop the window gives us,
  // instead of hanging from a fixed y that was tuned for a shorter strip.
  const int mx = 70;
  const int my = kBodyTop + ((kBodyBottom - kBodyTop) - 53) / 2;
  c.bitmap(mx, my, kMarkW, kMarkH, kMarkBits, theme::kInk);
  c.bitmap(mx + kMarkW + 14, my + 8, kWordW, kWordH, kWordBits, theme::kInk);

  // The reference shows a long dash then five round dots under the wordmark.
  c.fillRect(mx + 54, my + 50, 14, 3, theme::kInk);
  for (int i = 0; i < 5; ++i) {
    int dx = mx + 76 + i * 17;
    if (i < filledDots) {
      c.fillRect(dx, my + 49, 4, 4, theme::kInk);
    } else {
      c.strokeRect(dx, my + 49, 4, 4, theme::kRule);
    }
  }
}

void App::drawBoot(Canvas& c) {
  int dots;
  if (otaProgress_ >= 0) {
    // An update in flight: the same splash, the dots counting it up.
    dots = (otaProgress_ * 5) / 100;
    if (dots > 5) dots = 5;
  } else {
    uint32_t elapsed = nowMs_ - screenSince_;
    dots = (int)((elapsed * 5) / 900);
    if (dots > 5) dots = 5;
  }
  drawSplash(c, dots);
}

void App::render(Canvas& c) {
  switch (screen_) {
    case Screen::kBoot:
      drawStatusBar(c);
      drawBoot(c);
      break;
    case Screen::kHome: drawStatusBar(c); drawHome(c); break;
    case Screen::kAsk: drawStatusBar(c); drawAsk(c); break;
    case Screen::kThinking: drawStatusBar(c); drawThinking(c); break;
    case Screen::kAnswer: drawStatusBar(c); drawAnswer(c); break;
    case Screen::kError: drawStatusBar(c); drawError(c); break;
    case Screen::kSettings: drawStatusBar(c); drawSettings(c); break;
    case Screen::kWiring: drawStatusBar(c); drawWiring(c); break;
  }
  dirty_ = false;
}

}  // namespace calc
