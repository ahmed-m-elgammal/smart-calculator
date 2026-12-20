#include "secrets_cli.h"

#ifdef ARDUINO
#include <Arduino.h>

#include <string.h>

#include "app.h"
#include "config.h"
#include "device_config.h"
#include "ota.h"
#include "platform.h"
#include "providers.h"

namespace calc {
namespace {

char g_line[220];
int g_len = 0;

void apply(App& app, char* line) {
  DeviceConfig cfg = app.config();
  char* eq = strchr(line, '=');
  if (!eq) {
    Serial.println("expected key=value");
    return;
  }
  *eq = '\0';
  char* key = line;
  char* value = eq + 1;
  bool changed = true;

  if (!strcmp(key, "provider")) {
    if (!providerById(value)) {
      Serial.printf("unknown provider '%s'\n", value);
      return;
    }
    snprintf(cfg.provider, sizeof(cfg.provider), "%s", value);
    const ProviderPreset* p = providerById(value);
    snprintf(cfg.model, sizeof(cfg.model), "%s", p->defaultModel);
  } else if (!strcmp(key, "model")) {
    snprintf(cfg.model, sizeof(cfg.model), "%s", value);
  } else if (!strcmp(key, "key")) {
    snprintf(cfg.apiKey, sizeof(cfg.apiKey), "%s", value);
  } else if (!strcmp(key, "base")) {
    snprintf(cfg.baseUrl, sizeof(cfg.baseUrl), "%s", value);
  } else if (!strcmp(key, "sys")) {
    snprintf(cfg.systemPrompt, sizeof(cfg.systemPrompt), "%s", value);
  } else if (!strcmp(key, "mtok")) {
    cfg.maxTokens = (uint16_t)atoi(value);
  } else if (!strcmp(key, "temp")) {
    cfg.temperature10 = (uint8_t)atoi(value);
  } else if (!strcmp(key, "ssid")) {
    snprintf(cfg.wifiSsid, sizeof(cfg.wifiSsid), "%s", value);
  } else if (!strcmp(key, "pass")) {
    snprintf(cfg.wifiPass, sizeof(cfg.wifiPass), "%s", value);
  } else if (!strcmp(key, "otaurl")) {
    snprintf(cfg.otaUrl, sizeof(cfg.otaUrl), "%s", value);
  } else if (!strcmp(key, "otapass")) {
    snprintf(cfg.otaPass, sizeof(cfg.otaPass), "%s", value);
  } else if (!strcmp(key, "pin")) {
    bool digits = value[0] != '\0';
    for (const char* q = value; *q; ++q) {
      if (*q < '0' || *q > '9') digits = false;
    }
    if (!digits) {
      Serial.println("pin must be 1-9 digits");
      return;
    }
    snprintf(cfg.pin, sizeof(cfg.pin), "%s", value);
  } else {
    changed = false;
    Serial.printf("unknown setting '%s'\n", key);
  }

  if (!changed) return;
  app.setConfig(cfg);
  app.saveConfig();
  Serial.printf("%s saved\n", key);
}

void show(App& app) {
  const DeviceConfig& c = app.config();
  Serial.printf("provider  %s\n", c.provider);
  Serial.printf("model     %s\n", c.model);
  Serial.printf("base      %s\n", c.baseUrl[0] ? c.baseUrl : "(preset)");
  Serial.printf("key       %s\n", c.apiKey[0] ? "set" : "missing");
  Serial.printf("max tok   %u\n", (unsigned)c.maxTokens);
  Serial.printf("temp      %u.%u\n", c.temperature10 / 10, c.temperature10 % 10);
  Serial.printf("wifi      %s  ssid=%s\n", plat_wifi_status(), c.wifiSsid);
  Serial.printf("ota url   %s\n", c.otaUrl[0] ? c.otaUrl : "(unset)");
  Serial.printf("ota pass  %s\n", c.otaPass[0] ? "set" : "unset");
  Serial.printf("pin       %u digits\n", (unsigned)strlen(c.pin));
}

void help() {
  Serial.println("provider=gemini|openrouter|nvidia|xai|openai|custom");
  Serial.println("model=<slug>   key=<api key>   base=<https://host/prefix>");
  Serial.println("mtok=<n>  temp=<0-9>  sys=<system prompt>");
  Serial.println("ssid=<wifi>  pass=<wifi password>   (reboot after changing wifi)");
  Serial.println("otaurl=<https://.../manifest.json>  otapass=<local ota password>");
  Serial.println("pin=<digits>   (unlocks the hidden mode; never shown on screen)");
  Serial.println("show | wifi | reboot | ota | otacheck");
}

}  // namespace

void cli_poll(App& app) {
  while (Serial.available()) {
    char c = (char)Serial.read();
    if (c == '\r') continue;
    if (c != '\n') {
      if (g_len < (int)sizeof(g_line) - 1) g_line[g_len++] = c;
      continue;
    }
    g_line[g_len] = '\0';
    g_len = 0;
    if (g_line[0] == '\0') continue;

    if (!strcmp(g_line, "help")) {
      help();
    } else if (!strcmp(g_line, "show")) {
      show(app);
    } else if (!strcmp(g_line, "wifi")) {
      Serial.printf("wifi: %s  rssi %d\n", plat_wifi_status(), plat_wifi_rssi());
    } else if (!strcmp(g_line, "reboot")) {
      ESP.restart();
    } else if (!strcmp(g_line, "ota")) {
      Serial.printf("local ota: %s  running %s (%s)  version %s\n", otaLocalStatus(),
                    otaRunningPartition(), otaBootState(), CALC_VERSION);
    } else if (!strcmp(g_line, "otacheck")) {
      if (!app.config().otaUrl[0]) {
        Serial.println("no otaurl set");
      } else {
        app.requestOtaCheck();
      }
    } else {
      apply(app, g_line);
    }
  }
}

}  // namespace calc

#else
namespace calc {
void cli_poll(App&) {}
}  // namespace calc
#endif
