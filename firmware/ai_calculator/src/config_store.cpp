#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "device_config.h"
#include "providers.h"

#ifdef ARDUINO
#include <Preferences.h>
#include "secrets_defaults.h"
#endif

namespace calc {

void configDefaults(DeviceConfig* cfg) {
  memset(cfg, 0, sizeof(*cfg));
  snprintf(cfg->provider, sizeof(cfg->provider), "gemini");
  const ProviderPreset* p = providerById(cfg->provider);
  snprintf(cfg->model, sizeof(cfg->model), "%s", p ? p->defaultModel : "");
  cfg->apiKey[0] = '\0';
  cfg->baseUrl[0] = '\0';
  snprintf(cfg->systemPrompt, sizeof(cfg->systemPrompt),
           "You are the assistant inside a pocket calculator. Answer in plain text, no markdown, "
           "at most 60 words, no preamble.");
  cfg->otaUrl[0] = '\0';
  cfg->otaPass[0] = '\0';
  snprintf(cfg->pin, sizeof(cfg->pin), "123456");
  cfg->maxTokens = 512;
  cfg->temperature10 = 2;
#ifdef ARDUINO
  snprintf(cfg->wifiSsid, sizeof(cfg->wifiSsid), "%s", CALC_WIFI_SSID);
  snprintf(cfg->wifiPass, sizeof(cfg->wifiPass), "%s", CALC_WIFI_PASS);
#else
  cfg->wifiSsid[0] = '\0';
  cfg->wifiPass[0] = '\0';
#endif
}

#ifdef ARDUINO

bool configLoad(DeviceConfig* cfg) {
  configDefaults(cfg);
  Preferences prefs;
  if (!prefs.begin("calc", true)) return false;
  String v;
  v = prefs.getString("provider", "");
  if (v.length()) snprintf(cfg->provider, sizeof(cfg->provider), "%s", v.c_str());
  v = prefs.getString("model", "");
  if (v.length()) snprintf(cfg->model, sizeof(cfg->model), "%s", v.c_str());
  v = prefs.getString("key", "");
  if (v.length()) snprintf(cfg->apiKey, sizeof(cfg->apiKey), "%s", v.c_str());
  v = prefs.getString("base", "");
  if (v.length()) snprintf(cfg->baseUrl, sizeof(cfg->baseUrl), "%s", v.c_str());
  v = prefs.getString("sys", "");
  if (v.length()) snprintf(cfg->systemPrompt, sizeof(cfg->systemPrompt), "%s", v.c_str());
  cfg->maxTokens = (uint16_t)prefs.getUShort("mtok", cfg->maxTokens);
  cfg->temperature10 = prefs.getUChar("temp", cfg->temperature10);
  v = prefs.getString("ssid", "");
  if (v.length()) snprintf(cfg->wifiSsid, sizeof(cfg->wifiSsid), "%s", v.c_str());
  v = prefs.getString("pass", "");
  if (v.length()) snprintf(cfg->wifiPass, sizeof(cfg->wifiPass), "%s", v.c_str());
  v = prefs.getString("otaurl", "");
  if (v.length()) snprintf(cfg->otaUrl, sizeof(cfg->otaUrl), "%s", v.c_str());
  v = prefs.getString("otapass", "");
  if (v.length()) snprintf(cfg->otaPass, sizeof(cfg->otaPass), "%s", v.c_str());
  v = prefs.getString("pin", "");
  if (v.length()) snprintf(cfg->pin, sizeof(cfg->pin), "%s", v.c_str());
  prefs.end();

  // First boot: fall back to whatever secrets.h was compiled with.
  if (cfg->apiKey[0] == '\0' && strlen(CALC_API_KEY) > 0) {
    snprintf(cfg->apiKey, sizeof(cfg->apiKey), "%s", CALC_API_KEY);
    snprintf(cfg->provider, sizeof(cfg->provider), "%s", CALC_PROVIDER);
    if (strlen(CALC_MODEL) > 0) snprintf(cfg->model, sizeof(cfg->model), "%s", CALC_MODEL);
  }
  return true;
}

bool configSave(const DeviceConfig& cfg) {
  Preferences prefs;
  if (!prefs.begin("calc", false)) return false;
  prefs.putString("provider", cfg.provider);
  prefs.putString("model", cfg.model);
  prefs.putString("key", cfg.apiKey);
  prefs.putString("base", cfg.baseUrl);
  prefs.putString("sys", cfg.systemPrompt);
  prefs.putUShort("mtok", cfg.maxTokens);
  prefs.putUChar("temp", cfg.temperature10);
  prefs.putString("ssid", cfg.wifiSsid);
  prefs.putString("pass", cfg.wifiPass);
  prefs.putString("otaurl", cfg.otaUrl);
  prefs.putString("otapass", cfg.otaPass);
  prefs.putString("pin", cfg.pin);
  prefs.end();
  return true;
}

#else  // host build: a plain key=value file, so the simulator can be scripted

static const char* kPath = "sim/devconfig.ini";

bool configLoad(DeviceConfig* cfg) {
  configDefaults(cfg);
  FILE* f = fopen(kPath, "r");
  if (!f) return false;
  char line[256];
  while (fgets(line, sizeof(line), f)) {
    char* eq = strchr(line, '=');
    if (!eq) continue;
    *eq = '\0';
    char* k = line;
    char* v = eq + 1;
    size_t n = strlen(v);
    while (n && (v[n - 1] == '\n' || v[n - 1] == '\r')) v[--n] = '\0';
    if (!strcmp(k, "provider")) snprintf(cfg->provider, sizeof(cfg->provider), "%s", v);
    else if (!strcmp(k, "model")) snprintf(cfg->model, sizeof(cfg->model), "%s", v);
    else if (!strcmp(k, "key")) snprintf(cfg->apiKey, sizeof(cfg->apiKey), "%s", v);
    else if (!strcmp(k, "base")) snprintf(cfg->baseUrl, sizeof(cfg->baseUrl), "%s", v);
    else if (!strcmp(k, "sys")) snprintf(cfg->systemPrompt, sizeof(cfg->systemPrompt), "%s", v);
    else if (!strcmp(k, "mtok")) cfg->maxTokens = (uint16_t)atoi(v);
    else if (!strcmp(k, "temp")) cfg->temperature10 = (uint8_t)atoi(v);
    else if (!strcmp(k, "ssid")) snprintf(cfg->wifiSsid, sizeof(cfg->wifiSsid), "%s", v);
    else if (!strcmp(k, "pass")) snprintf(cfg->wifiPass, sizeof(cfg->wifiPass), "%s", v);
    else if (!strcmp(k, "otaurl")) snprintf(cfg->otaUrl, sizeof(cfg->otaUrl), "%s", v);
    else if (!strcmp(k, "otapass")) snprintf(cfg->otaPass, sizeof(cfg->otaPass), "%s", v);
    else if (!strcmp(k, "pin")) snprintf(cfg->pin, sizeof(cfg->pin), "%s", v);
  }
  fclose(f);
  return true;
}

bool configSave(const DeviceConfig& cfg) {
  FILE* f = fopen(kPath, "w");
  if (!f) return false;
  fprintf(f, "provider=%s\nmodel=%s\nkey=%s\nbase=%s\nmtok=%u\ntemp=%u\nssid=%s\npass=%s\nsys=%s\n"
             "otaurl=%s\notapass=%s\npin=%s\n",
          cfg.provider, cfg.model, cfg.apiKey, cfg.baseUrl, (unsigned)cfg.maxTokens,
          (unsigned)cfg.temperature10, cfg.wifiSsid, cfg.wifiPass, cfg.systemPrompt,
          cfg.otaUrl, cfg.otaPass, cfg.pin);
  fclose(f);
  return true;
}

#endif

}  // namespace calc
