// Copy to secrets.h. Everything here can also be set at runtime over the
// serial console, which is the point: changing provider or key never needs a
// reflash. Leave a value empty to skip it.
#pragma once

// WiFi
#define CALC_WIFI_SSID "your-network"
#define CALC_WIFI_PASS "your-password"

// Model provider. Any of: gemini, openrouter, nvidia, xai, openai, custom
#define CALC_PROVIDER "gemini"
#define CALC_API_KEY "your-api-key"
#define CALC_MODEL ""   // empty = the provider preset's default model
