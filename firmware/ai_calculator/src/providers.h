// One request builder, several providers.
//
// OpenRouter, NVIDIA NIM, xAI and OpenAI all speak the same chat-completions
// shape, so they share one code path and differ only in host, path, model and
// auth header. Gemini is not that shape, so it gets an adapter behind the same
// interface. The UI never knows which one is in use.
#pragma once
#include <stdint.h>

#include "device_config.h"

namespace calc {

enum class Wire {
  kOpenAI,  // POST {model, messages[], max_tokens, temperature}
  kGemini,  // POST {contents[], system_instruction, generationConfig}
};

struct ProviderPreset {
  const char* id;
  const char* label;       // short tag for the status bar
  const char* host;
  uint16_t port;
  const char* path;        // "%s" is replaced by the model slug (Gemini only)
  const char* defaultModel;
  Wire wire;
};

int providerCount();
const ProviderPreset& providerAt(int index);
const ProviderPreset* providerById(const char* id);
int providerIndex(const char* id);

struct BuiltRequest {
  char host[64];
  uint16_t port;
  char path[160];
  char headerName[32];
  char headerValue[176];
  char body[1400];
};

// Fills *out for cfg + prompt. Returns false if the config cannot produce a
// request (no key, no model, bad base URL) and writes a reason to *why.
bool buildRequest(const DeviceConfig& cfg, const char* prompt, BuiltRequest* out,
                  char* why, int whySize);

void jsonEscape(const char* in, char* out, int outSize);

}  // namespace calc
