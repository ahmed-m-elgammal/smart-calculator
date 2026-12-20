// AI-991: a pocket calculator with a hidden chat terminal.
//
// The sketch is deliberately thin. Everything that decides behaviour lives in
// src/ so it can be compiled and tested on a desktop (see sim/), and this file
// only wires the board's loop to it.
#include <Arduino.h>

#include "src/app.h"
#include "src/canvas.h"
#include "src/config.h"
#include "src/device_config.h"
#include "src/keypad.h"
#include "src/ota.h"
#include "src/platform.h"
#include "src/providers.h"
#include "src/secrets_cli.h"

using namespace calc;

static App g_app;
static Canvas g_canvas;
static Keypad g_keypad;
static bool g_healthy = false;

// The splash is the progress bar: same pixels, dots counting up.
static void otaProgress(int pct, void*) {
  g_app.setOtaProgress(pct);
  g_app.render(g_canvas);
  plat_display_flush(g_canvas);
}

void setup() {
  Serial.begin(115200);
  delay(200);
  Serial.println();
  Serial.printf("AI-991 v%s  slot %s (%s)\n", CALC_VERSION, otaRunningPartition(), otaBootState());

  // Before anything else touches the flash: if the last update never reached a
  // healthy boot, go back to the image that worked.
  otaGuardBoot();

  if (!plat_display_begin()) {
    Serial.println("display did not start - check the SPI wiring");
  }
  g_keypad.begin();
  g_app.begin();
  plat_wifi_configure(g_app.config().wifiSsid, g_app.config().wifiPass);
  plat_wifi_begin();
  otaBegin("ai-991", g_app.config().otaPass);

  const DeviceConfig& cfg = g_app.config();
  Serial.printf("provider=%s model=%s key=%s\n", cfg.provider, cfg.model,
                cfg.apiKey[0] ? "set" : "missing");
  Serial.printf("local ota: %s\n", otaLocalStatus());
  Serial.println("type 'help' for the serial console");
}

void loop() {
  uint32_t now = plat_millis();

  KeyEvent ev;
  while (g_keypad.poll(now, &ev)) {
    g_app.onKey(ev);
  }

  cli_poll(g_app);
  plat_wifi_tick(now);
  otaTick();
  g_app.tick(now);

  if (g_app.takeOtaCheck()) {
    Serial.println("ota: checking the manifest");
    OtaOutcome r = otaPull(g_app.config().otaUrl, otaProgress, nullptr);
    g_app.setOtaProgress(-1);
    Serial.printf("ota: %s\n", r.detail);
    g_app.setScreen(Screen::kBoot);
    if (r.ok && !r.upToDate) {
      delay(400);
      ESP.restart();
    }
  }

  // Healthy means: the app is running, the network came up, and it has stayed
  // up for a while. Only then does a fresh image earn the right to stay.
  if (!g_healthy && plat_wifi_up() && now > 20000) {
    g_healthy = true;
    otaGuardHealthy();
    Serial.println("ota: image marked healthy");
  }

  if (g_app.needsRender()) {
    g_app.render(g_canvas);
    plat_display_flush(g_canvas);
  }
}
