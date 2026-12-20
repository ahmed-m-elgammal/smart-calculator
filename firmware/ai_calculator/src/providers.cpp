#include "providers.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

namespace calc {
namespace {

// Base URLs and paths checked against each provider's own documentation on
// 20 December 2026. Models are defaults only: the slug lives in config and is
// editable over serial, because providers retire model names constantly.
const ProviderPreset kProviders[] = {
    {"gemini", "GEM", "generativelanguage.googleapis.com", 443,
     "/v1beta/models/%s:generateContent", "gemini-3.5-flash-lite", Wire::kGemini},
    {"openrouter", "OR", "openrouter.ai", 443, "/api/v1/chat/completions",
     "~openai/gpt-sol-latest", Wire::kOpenAI},
    {"nvidia", "NIM", "integrate.api.nvidia.com", 443, "/v1/chat/completions",
     "meta/llama-3.3-70b-instruct", Wire::kOpenAI},
    {"xai", "GROK", "api.x.ai", 443, "/v1/chat/completions", "grok-4.7", Wire::kOpenAI},
    {"openai", "OAI", "api.openai.com", 443, "/v1/chat/completions", "gpt-6-luna",
     Wire::kOpenAI},
    {"custom", "CUSTOM", "", 443, "/v1/chat/completions", "", Wire::kOpenAI},
};

}  // namespace

int providerCount() { return (int)(sizeof(kProviders) / sizeof(kProviders[0])); }

const ProviderPreset& providerAt(int index) {
  if (index < 0 || index >= providerCount()) index = 0;
  return kProviders[index];
}

const ProviderPreset* providerById(const char* id) {
  if (!id) return nullptr;
  for (int i = 0; i < providerCount(); ++i) {
    if (!strcmp(kProviders[i].id, id)) return &kProviders[i];
  }
  return nullptr;
}

int providerIndex(const char* id) {
  if (!id) return 0;
  for (int i = 0; i < providerCount(); ++i) {
    if (!strcmp(kProviders[i].id, id)) return i;
  }
  return 0;
}

void jsonEscape(const char* in, char* out, int outSize) {
  if (outSize <= 0) return;
  int o = 0;
  for (const char* p = in; p && *p && o < outSize - 7; ++p) {
    unsigned char c = (unsigned char)*p;
    switch (c) {
      case '"': out[o++] = '\\'; out[o++] = '"'; break;
      case '\\': out[o++] = '\\'; out[o++] = '\\'; break;
      case '\n': out[o++] = '\\'; out[o++] = 'n'; break;
      case '\r': out[o++] = '\\'; out[o++] = 'r'; break;
      case '\t': out[o++] = '\\'; out[o++] = 't'; break;
      default:
        if (c < 0x20) {
          o += snprintf(out + o, (size_t)(outSize - o), "\\u%04x", c);
        } else {
          out[o++] = (char)c;
        }
    }
  }
  out[o] = '\0';
}

namespace {

// "https://host:port/prefix" -> host, port, path prefix. Returns false if the
// URL is not something this build can talk to.
bool splitBaseUrl(const char* url, char* host, int hostSize, uint16_t* port, char* path,
                  int pathSize) {
  const char* p = url;
  bool tls = true;
  if (!strncmp(p, "https://", 8)) {
    p += 8;
  } else if (!strncmp(p, "http://", 7)) {
    p += 7;
    tls = false;
  }
  const char* slash = strchr(p, '/');
  const char* colon = strchr(p, ':');
  int hostLen = slash ? (int)(slash - p) : (int)strlen(p);
  if (colon && (!slash || colon < slash)) hostLen = (int)(colon - p);
  if (hostLen <= 0 || hostLen >= hostSize) return false;
  memcpy(host, p, (size_t)hostLen);
  host[hostLen] = '\0';
  *port = tls ? 443 : 80;
  if (colon && (!slash || colon < slash)) {
    *port = (uint16_t)atoi(colon + 1);
  }
  if (slash) {
    snprintf(path, (size_t)pathSize, "%s", slash);
  } else {
    path[0] = '\0';
  }
  return true;
}

}  // namespace

bool buildRequest(const DeviceConfig& cfg, const char* prompt, BuiltRequest* out, char* why,
                  int whySize) {
  memset(out, 0, sizeof(*out));
  if (why && whySize) why[0] = '\0';

  const ProviderPreset* preset = providerById(cfg.provider);
  if (!preset) {
    if (why) snprintf(why, (size_t)whySize, "unknown provider");
    return false;
  }
  if (cfg.apiKey[0] == '\0') {
    if (why) snprintf(why, (size_t)whySize, "no API key set");
    return false;
  }
  if (cfg.model[0] == '\0' && preset->wire == Wire::kGemini) {
    if (why) snprintf(why, (size_t)whySize, "no model set");
    return false;
  }

  // Host / path, either the preset or the user's override.
  char pathPrefix[112] = "";
  if (cfg.baseUrl[0]) {
    if (!splitBaseUrl(cfg.baseUrl, out->host, sizeof(out->host), &out->port, pathPrefix,
                      sizeof(pathPrefix))) {
      if (why) snprintf(why, (size_t)whySize, "bad base URL");
      return false;
    }
  } else {
    snprintf(out->host, sizeof(out->host), "%s", preset->host);
    out->port = preset->port;
  }

  if (preset->wire == Wire::kGemini) {
    const char* tmpl = cfg.baseUrl[0] ? "%s/models/%s:generateContent" : preset->path;
    if (cfg.baseUrl[0] && strstr(pathPrefix, "models/")) {
      tmpl = "%s/%s:generateContent";
    }
    snprintf(out->path, sizeof(out->path), tmpl, pathPrefix, cfg.model);
    snprintf(out->headerName, sizeof(out->headerName), "x-goog-api-key");
    snprintf(out->headerValue, sizeof(out->headerValue), "%s", cfg.apiKey);
  } else {
    snprintf(out->path, sizeof(out->path), "%s", pathPrefix[0] ? pathPrefix : preset->path);
    snprintf(out->headerName, sizeof(out->headerName), "Authorization");
    snprintf(out->headerValue, sizeof(out->headerValue), "Bearer %s", cfg.apiKey);
  }

  char sys[400];
  char user[600];
  jsonEscape(cfg.systemPrompt, sys, sizeof(sys));
  jsonEscape(prompt, user, sizeof(user));

  if (preset->wire == Wire::kGemini) {
    snprintf(out->body, sizeof(out->body),
             "{\"system_instruction\":{\"parts\":[{\"text\":\"%s\"}]},"
             "\"contents\":[{\"role\":\"user\",\"parts\":[{\"text\":\"%s\"}]}],"
             "\"generationConfig\":{\"maxOutputTokens\":%u,\"temperature\":%u.%u}}",
             sys, user, (unsigned)cfg.maxTokens, (unsigned)(cfg.temperature10 / 10),
             (unsigned)(cfg.temperature10 % 10));
  } else {
    snprintf(out->body, sizeof(out->body),
             "{\"model\":\"%s\",\"messages\":[{\"role\":\"system\",\"content\":\"%s\"},"
             "{\"role\":\"user\",\"content\":\"%s\"}],"
             "\"max_tokens\":%u,\"temperature\":%u.%u,\"stream\":false}",
             cfg.model, sys, user, (unsigned)cfg.maxTokens,
             (unsigned)(cfg.temperature10 / 10), (unsigned)(cfg.temperature10 % 10));
  }
  return true;
}

}  // namespace calc
