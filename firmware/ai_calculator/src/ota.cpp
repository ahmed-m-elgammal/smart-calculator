#include "ota.h"

#ifdef ARDUINO

#include <Arduino.h>
#include <ArduinoOTA.h>
#include <HTTPClient.h>
#include <Preferences.h>
#include <Update.h>
#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <esp_ota_ops.h>

#include <string.h>

#include "bootguard.h"
#include "config.h"
#include "jsoncap.h"
#include "platform.h"

namespace calc {
namespace {

const char* g_localStatus = "off";
bool g_localBusy = false;

// The guard lives in its own NVS namespace so a config reset cannot clear it.
const char* kGuardNs = "otag";

int guardRead(const char* key, int fallback) {
  Preferences p;
  if (!p.begin(kGuardNs, true)) return fallback;
  int v = p.getInt(key, fallback);
  p.end();
  return v;
}

void guardWrite(const char* key, int value) {
  Preferences p;
  if (!p.begin(kGuardNs, false)) return;
  p.putInt(key, value);
  p.end();
}

bool fetchText(const char* url, char* out, int size) {
  WiFiClientSecure client;
  client.setInsecure();  // same trade-off as the model call; see README
  HTTPClient http;
  http.setFollowRedirects(HTTPC_STRICT_FOLLOW_REDIRECTS);
  http.setTimeout(15000);
  if (!http.begin(client, url)) return false;
  int code = http.GET();
  bool ok = false;
  if (code == 200) {
    String body = http.getString();
    int n = body.length();
    if (n > 0 && n < size) {
      memcpy(out, body.c_str(), n);
      out[n] = '\0';
      ok = true;
    }
  }
  http.end();
  return ok;
}

}  // namespace

void otaBegin(const char* hostname, const char* password) {
  if (!password || password[0] == '\0') {
    g_localStatus = "needs a password (otapass=)";
    return;
  }
  ArduinoOTA.setHostname(hostname);
  ArduinoOTA.setPassword(password);
  ArduinoOTA.onStart([]() { g_localBusy = true; g_localStatus = "receiving"; });
  ArduinoOTA.onEnd([]() { g_localBusy = false; g_localStatus = "done, rebooting"; });
  ArduinoOTA.onError([](ota_error_t e) {
    g_localBusy = false;
    g_localStatus = (e == OTA_AUTH_ERROR)   ? "wrong password"
                    : (e == OTA_BEGIN_ERROR) ? "flash begin failed"
                    : (e == OTA_CONNECT_ERROR) ? "connect failed"
                    : (e == OTA_RECEIVE_ERROR) ? "receive failed"
                                               : "flash end failed";
  });
  ArduinoOTA.onProgress([](unsigned int done, unsigned int total) {
    if (total) g_localStatus = "receiving";
    (void)done;
  });
  ArduinoOTA.begin();
  g_localStatus = "listening";
}

void otaTick() { ArduinoOTA.handle(); }
bool otaLocalBusy() { return g_localBusy; }
const char* otaLocalStatus() { return g_localStatus; }

OtaOutcome otaPull(const char* manifestUrl, OtaProgress progress, void* ctx) {
  OtaOutcome out{};
  snprintf(out.detail, sizeof(out.detail), "no url");

  if (!manifestUrl || manifestUrl[0] == '\0') return out;
  if (!plat_wifi_up()) {
    snprintf(out.detail, sizeof(out.detail), "no wifi");
    return out;
  }

  static char manifest[768];
  if (!fetchText(manifestUrl, manifest, sizeof(manifest))) {
    snprintf(out.detail, sizeof(out.detail), "manifest fetch failed");
    return out;
  }

  char version[24] = "";
  char url[256] = "";
  JsonCap caps[] = {
      {"version", version, sizeof(version), 0, 0, false, false, false},
      {"url", url, sizeof(url), 0, 0, false, false, false},
  };
  jsonCapture(manifest, (int)strlen(manifest), caps, 2);
  if (url[0] == '\0') {
    snprintf(out.detail, sizeof(out.detail), "manifest has no url");
    return out;
  }

  if (version[0] && !strcmp(version, CALC_VERSION)) {
    out.ok = true;
    out.upToDate = true;
    snprintf(out.detail, sizeof(out.detail), "already %s", CALC_VERSION);
    return out;
  }

  WiFiClientSecure client;
  client.setInsecure();
  HTTPClient http;
  http.setFollowRedirects(HTTPC_STRICT_FOLLOW_REDIRECTS);
  http.setTimeout(20000);
  if (!http.begin(client, url)) {
    snprintf(out.detail, sizeof(out.detail), "bad url");
    return out;
  }
  int code = http.GET();
  if (code != 200) {
    snprintf(out.detail, sizeof(out.detail), "download HTTP %d", code);
    http.end();
    return out;
  }

  int total = http.getSize();  // -1 when the server uses chunked encoding
  if (!Update.begin(total > 0 ? (size_t)total : UPDATE_SIZE_UNKNOWN)) {
    snprintf(out.detail, sizeof(out.detail), "no room: %s", Update.errorString());
    http.end();
    return out;
  }

  Update.onProgress([](unsigned int done, unsigned int size) {
    (void)done;
    (void)size;
  });

  WiFiClient* stream = http.getStreamPtr();
  size_t written = 0;
  int lastPct = -1;
  uint8_t buf[1024];
  while (http.connected()) {
    size_t avail = stream->available();
    if (!avail) {
      delay(2);
      continue;
    }
    size_t n = stream->readBytes(buf, avail > sizeof(buf) ? sizeof(buf) : avail);
    if (n == 0) break;
    if (Update.write(buf, n) != n) break;
    written += n;
    if (progress && total > 0) {
      int pct = (int)((written * 100) / (size_t)total);
      if (pct != lastPct) {
        lastPct = pct;
        progress(pct, ctx);
      }
    }
    if (total > 0 && written >= (size_t)total) break;
  }
  http.end();

  if (total > 0 && written != (size_t)total) {
    Update.abort();
    snprintf(out.detail, sizeof(out.detail), "short read %u of %d", (unsigned)written, total);
    return out;
  }
  if (!Update.end(true)) {
    snprintf(out.detail, sizeof(out.detail), "flash failed: %s", Update.errorString());
    return out;
  }
  if (progress) progress(100, ctx);

  // A new image is installed: flag it so the boot guard can take it back if it
  // never becomes healthy.
  guardWrite("pending", 1);
  guardWrite("boot_n", 0);

  out.ok = true;
  snprintf(out.detail, sizeof(out.detail), "installed %s, rebooting",
           version[0] ? version : "update");
  return out;
}

const char* otaRunningPartition() {
  const esp_partition_t* p = esp_ota_get_running_partition();
  return p ? p->label : "?";
}

const char* otaBootState() {
  const esp_partition_t* p = esp_ota_get_running_partition();
  if (!p) return "?";
  esp_ota_img_states_t st;
  if (esp_ota_get_state_partition(p, &st) != ESP_OK) return "factory";
  switch (st) {
    case ESP_OTA_IMG_NEW: return "new";
    case ESP_OTA_IMG_PENDING_VERIFY: return "pending";
    case ESP_OTA_IMG_VALID: return "valid";
    case ESP_OTA_IMG_INVALID: return "invalid";
    case ESP_OTA_IMG_ABORTED: return "aborted";
    default: return "undefined";
  }
}

void otaMarkHealthy() {
  esp_ota_mark_app_valid_cancel_rollback();
  guardWrite("pending", 0);
  guardWrite("boot_n", 0);
}

bool otaRollbackToOther() {
  const esp_partition_t* next = esp_ota_get_next_update_partition(nullptr);
  if (!next) return false;
  if (esp_ota_set_boot_partition(next) != ESP_OK) return false;
  guardWrite("pending", 0);
  guardWrite("boot_n", 0);
  return true;
}

// Called from setup() before anything else touches the flash.
void otaGuardBoot() {
  int pending = guardRead("pending", 0);
  int boots = guardRead("boot_n", 0) + 1;
  guardWrite("boot_n", boots);
  if (bootGuardDecide(boots, pending != 0) == BootAction::kRollback) {
    if (otaRollbackToOther()) {
      plat_log("ota: update never became healthy, booting the previous image");
      delay(200);
      ESP.restart();
    }
  }
}

void otaGuardHealthy() { otaMarkHealthy(); }

}  // namespace calc

#else  // host build: OTA is device-only, but the signatures still exist

namespace calc {
void otaBegin(const char*, const char*) {}
void otaTick() {}
bool otaLocalBusy() { return false; }
const char* otaLocalStatus() { return "device only"; }
OtaOutcome otaPull(const char*, OtaProgress, void*) { return OtaOutcome{}; }
const char* otaRunningPartition() { return "host"; }
const char* otaBootState() { return "host"; }
void otaMarkHealthy() {}
bool otaRollbackToOther() { return false; }
void otaGuardBoot() {}
void otaGuardHealthy() {}
}  // namespace calc

#endif
