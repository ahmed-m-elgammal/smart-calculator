#include "model.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "jsoncap.h"
#include "platform.h"
#include "providers.h"
#include "textwrap.h"

#ifdef ARDUINO
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>
#endif

namespace calc {
namespace {

ModelOutcome g_outcome;
volatile ModelState g_state = ModelState::kIdle;
volatile bool g_cancel = false;
DeviceConfig g_cfg;
char g_prompt[512];

constexpr int kTimeoutMs = 25000;
constexpr int kMaxAttempts = 2;
constexpr int kRetryDelayMs = 1200;
constexpr int kBodySize = 8192;

// The response body is the largest temporary in the firmware. It lives on the
// heap for the length of one request rather than in .bss, because the ESP32's
// static DRAM is already carrying the 71 KB framebuffer.
char* g_body = nullptr;

bool retryable(int status) {
  return status == 429 || status == 500 || status == 502 || status == 503 || status == 504;
}

}  // namespace

const char* modelErrorText(ModelError e) {
  switch (e) {
    case ModelError::kNone: return "ok";
    case ModelError::kNoWifi: return "no wifi";
    case ModelError::kNoKey: return "no api key";
    case ModelError::kAuth: return "key rejected";
    case ModelError::kRateLimited: return "rate limited";
    case ModelError::kHttp: return "http error";
    case ModelError::kNetwork: return "network error";
    case ModelError::kTimeout: return "timeout";
    case ModelError::kParse: return "bad response";
    case ModelError::kEmpty: return "empty answer";
    case ModelError::kCanceled: return "canceled";
    default: return "error";
  }
}

void modelReset() {
  g_outcome = ModelOutcome{};
  g_state = ModelState::kIdle;
  g_cancel = false;
}

ModelState modelState() { return g_state; }

const ModelOutcome& modelOutcome() { return g_outcome; }

bool modelExecute(const DeviceConfig& cfg, const char* prompt, ModelOutcome* out) {
  memset(out, 0, sizeof(*out));
  out->state = ModelState::kBusy;
  uint32_t t0 = plat_millis();

  if (!plat_wifi_up()) {
    out->state = ModelState::kFailed;
    out->error = ModelError::kNoWifi;
    snprintf(out->detail, sizeof(out->detail), "No WiFi (%s). Check the network, then press =.",
             plat_wifi_status());
    return false;
  }

  BuiltRequest req;
  char why[64];
  if (!buildRequest(cfg, prompt, &req, why, sizeof(why))) {
    out->state = ModelState::kFailed;
    out->error = (cfg.apiKey[0] == '\0') ? ModelError::kNoKey : ModelError::kParse;
    if (cfg.apiKey[0] == '\0') {
      snprintf(out->detail, sizeof(out->detail),
               "No API key. Set one over serial: key=YOUR_KEY (saved, no reflash).");
    } else {
      snprintf(out->detail, sizeof(out->detail), "Cannot build the request: %s.", why);
    }
    return false;
  }

  int respLen = 0;
  int status = 0;
  bool ok = false;

  if (!g_body) {
    g_body = (char*)malloc(kBodySize);
    if (!g_body) {
      out->state = ModelState::kFailed;
      out->error = ModelError::kNetwork;
      snprintf(out->detail, sizeof(out->detail), "out of memory");
      return false;
    }
  }

  for (int attempt = 1; attempt <= kMaxAttempts; ++attempt) {
    out->attempts = attempt;
    respLen = 0;
    g_body[0] = '\0';
    ok = plat_http_post(req.host, req.port, req.path, req.headerName, req.headerValue, req.body,
                        g_body, kBodySize, &respLen, &status, kTimeoutMs);
    if (g_cancel) break;
    if (!ok) {
      if (attempt < kMaxAttempts) {
        plat_delay(kRetryDelayMs);
        continue;
      }
      break;
    }
    if (retryable(status) && attempt < kMaxAttempts) {
      plat_delay(kRetryDelayMs);
      continue;
    }
    break;
  }

  out->elapsedMs = plat_millis() - t0;
  out->httpStatus = status;

  if (g_cancel) {
    out->state = ModelState::kFailed;
    out->error = ModelError::kCanceled;
    snprintf(out->detail, sizeof(out->detail), "canceled");
    return false;
  }
  if (!ok) {
    out->state = ModelState::kFailed;
    out->error = (status == 0) ? ModelError::kNetwork : ModelError::kHttp;
    snprintf(out->detail, sizeof(out->detail), "%s",
             status ? "The provider sent a reply with no body." :
                      "Could not reach the provider. Check WiFi, then press =.");
    return false;
  }
  if (status == 401 || status == 403) {
    out->state = ModelState::kFailed;
    out->error = ModelError::kAuth;
    snprintf(out->detail, sizeof(out->detail),
             "The provider rejected the key (HTTP %d). Set a new one over serial.", status);
    return false;
  }
  if (status == 429) {
    out->state = ModelState::kFailed;
    out->error = ModelError::kRateLimited;
    snprintf(out->detail, sizeof(out->detail),
             "Rate limited (HTTP 429). Wait a minute, then press =.");
    return false;
  }
  if (status < 200 || status >= 300) {
    char msg[64] = "";
    JsonCap caps[] = {{"error/message", msg, sizeof(msg), 0, 0, false, false, false}};
    jsonCapture(g_body, respLen, caps, 1);
    out->state = ModelState::kFailed;
    out->error = ModelError::kHttp;
    snprintf(out->detail, sizeof(out->detail), "HTTP %d %s", status, msg);
    return false;
  }

  // Success: pull the text out, whichever shape the provider used.
  static char raw[kMaxAnswer + 1];
  static char finish[32];
  static char blockReason[48];
  const ProviderPreset* preset = providerById(cfg.provider);
  bool gemini = preset && preset->wire == Wire::kGemini;

  if (gemini) {
    JsonCap caps[] = {
        {"candidates/0/content/parts/*/text", raw, sizeof(raw), 0, 0, true, false, false},
        {"candidates/0/finishReason", finish, sizeof(finish), 0, 0, false, false, false},
        {"promptFeedback/blockReason", blockReason, sizeof(blockReason), 0, 0, false, false, false},
    };
    jsonCapture(g_body, respLen, caps, 3);
  } else {
    JsonCap caps[] = {
        {"choices/0/message/content", raw, sizeof(raw), 0, 0, false, false, false},
        {"choices/0/finish_reason", finish, sizeof(finish), 0, 0, false, false, false},
        {"error/message", blockReason, sizeof(blockReason), 0, 0, false, false, false},
    };
    jsonCapture(g_body, respLen, caps, 3);
  }

  out->truncated = (strcmp(finish, "length") == 0 || strcmp(finish, "MAX_TOKENS") == 0);

  sanitize(raw, out->text, sizeof(out->text));
  if (out->text[0] == '\0') {
    out->state = ModelState::kFailed;
    out->error = ModelError::kEmpty;
    if (blockReason[0]) {
      snprintf(out->detail, sizeof(out->detail), "blocked: %.60s", blockReason);
    } else {
      snprintf(out->detail, sizeof(out->detail), "The provider returned no text.");
    }
    return false;
  }
  out->textLen = (int)strlen(out->text);
  out->state = ModelState::kDone;
  out->error = ModelError::kNone;
  return true;
}

#ifdef ARDUINO
namespace {
void worker(void*) {
  ModelOutcome local;
  modelExecute(g_cfg, g_prompt, &local);
  if (g_cancel && local.state == ModelState::kDone) {
    local.state = ModelState::kFailed;
    local.error = ModelError::kCanceled;
  }
  g_outcome = local;
  g_state = local.state;
  vTaskDelete(nullptr);
}
}  // namespace

bool modelStart(const DeviceConfig& cfg, const char* prompt) {
  if (g_state == ModelState::kBusy) return false;
  g_cfg = cfg;
  snprintf(g_prompt, sizeof(g_prompt), "%s", prompt ? prompt : "");
  g_cancel = false;
  g_outcome = ModelOutcome{};
  g_outcome.state = ModelState::kBusy;
  g_state = ModelState::kBusy;
  BaseType_t ok = xTaskCreatePinnedToCore(worker, "model", 10240, nullptr, 1, nullptr, 1);
  if (ok != pdPASS) {
    g_state = ModelState::kFailed;
    g_outcome.state = ModelState::kFailed;
    g_outcome.error = ModelError::kNetwork;
    snprintf(g_outcome.detail, sizeof(g_outcome.detail), "out of memory");
    return false;
  }
  return true;
}

void modelCancel() {
  g_cancel = true;
  if (g_state == ModelState::kBusy) {
    // The socket is not interruptible mid-read; the worker finishes and its
    // result is dropped. The UI returns immediately, which is what matters.
    g_state = ModelState::kFailed;
    g_outcome.state = ModelState::kFailed;
    g_outcome.error = ModelError::kCanceled;
    snprintf(g_outcome.detail, sizeof(g_outcome.detail), "canceled");
  }
}

#else  // host build: run inline, fixtures are instant

bool modelStart(const DeviceConfig& cfg, const char* prompt) {
  g_cfg = cfg;
  snprintf(g_prompt, sizeof(g_prompt), "%s", prompt ? prompt : "");
  g_cancel = false;
  g_outcome = ModelOutcome{};
  if (plat_sim_hold_model()) {
    g_outcome.state = ModelState::kBusy;
    g_state = ModelState::kBusy;
    return true;
  }
  modelExecute(cfg, prompt, &g_outcome);
  g_state = g_outcome.state;
  return g_state == ModelState::kDone;
}

void modelCancel() {
  g_cancel = true;
  g_outcome.state = ModelState::kFailed;
  g_outcome.error = ModelError::kCanceled;
  g_state = ModelState::kFailed;
}

#endif

}  // namespace calc
