// Everything that decides where a question goes and how it is asked. Stored
// in NVS so a provider switch survives a reboot without reflashing.
#pragma once
#include <stdint.h>

namespace calc {

constexpr int kMaxAnswer = 4096;

struct DeviceConfig {
  char provider[24];      // preset id: "gemini", "openrouter", "nvidia", "xai", ...
  char model[72];         // provider-specific model slug
  char apiKey[160];       // kept in NVS, never printed in full
  char baseUrl[112];      // optional full override, "" = preset default
  char systemPrompt[192];
  char wifiSsid[33];
  char wifiPass[65];
  uint16_t maxTokens;     // cap on the answer length
  uint8_t temperature10;  // tenths of a degree, 2 = 0.2
};

void configDefaults(DeviceConfig* cfg);
bool configLoad(DeviceConfig* cfg);
bool configSave(const DeviceConfig& cfg);

}  // namespace calc
