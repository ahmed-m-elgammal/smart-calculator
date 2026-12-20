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
#include "src/platform.h"
#include "src/providers.h"
#include "src/secrets_cli.h"

using namespace calc;

static App g_app;
static Canvas g_canvas;
static Keypad g_keypad;

void setup() {
  Serial.begin(115200);
  delay(200);
  Serial.println();
  Serial.printf("AI-991 v%s\n", CALC_VERSION);

  if (!plat_display_begin()) {
    Serial.println("display did not start - check the SPI wiring");
  }
  g_keypad.begin();
  g_app.begin();
  plat_wifi_configure(g_app.config().wifiSsid, g_app.config().wifiPass);
  plat_wifi_begin();

  const DeviceConfig& cfg = g_app.config();
  Serial.printf("provider=%s model=%s key=%s\n", cfg.provider, cfg.model,
                cfg.apiKey[0] ? "set" : "missing");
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
  g_app.tick(now);

  if (g_app.needsRender()) {
    g_app.render(g_canvas);
    plat_display_flush(g_canvas);
  }
}
