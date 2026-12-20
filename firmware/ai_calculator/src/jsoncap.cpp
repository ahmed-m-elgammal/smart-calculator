#include "jsoncap.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

namespace calc {
namespace {

constexpr int kMaxPath = 160;
constexpr int kMaxDepth = 24;

const char* skipWs(const char* p, const char* end) {
  while (p < end && (*p == ' ' || *p == '\t' || *p == '\n' || *p == '\r')) ++p;
  return p;
}

// Compare a capture path ("candidates/0/content/parts/*/text") with the path
// built while scanning ("/candidates/0/content/parts/0/text"). A component of
// "*" matches any single path element, so array indexes need no special case.
bool pathMatch(const char* p, const char* a) {
  for (;;) {
    if (*p == '/') ++p;
    if (*a == '/') ++a;
    if (!*p && !*a) return true;
    if (!*p || !*a) return false;
    const char* pe = p;
    while (*pe && *pe != '/') ++pe;
    const char* ae = a;
    while (*ae && *ae != '/') ++ae;
    int plen = (int)(pe - p);
    int alen = (int)(ae - a);
    bool wild = (plen == 1 && *p == '*');
    if (!wild && (plen != alen || strncmp(p, a, (size_t)plen) != 0)) return false;
    p = pe;
    a = ae;
  }
}

void utf8Append(char* out, int outSize, int* written, unsigned cp) {
  char tmp[4];
  int n = 0;
  if (cp < 0x80) {
    tmp[n++] = (char)cp;
  } else if (cp < 0x800) {
    tmp[n++] = (char)(0xC0 | (cp >> 6));
    tmp[n++] = (char)(0x80 | (cp & 0x3F));
  } else if (cp < 0x10000) {
    tmp[n++] = (char)(0xE0 | (cp >> 12));
    tmp[n++] = (char)(0x80 | ((cp >> 6) & 0x3F));
    tmp[n++] = (char)(0x80 | (cp & 0x3F));
  } else {
    tmp[n++] = (char)(0xF0 | (cp >> 18));
    tmp[n++] = (char)(0x80 | ((cp >> 12) & 0x3F));
    tmp[n++] = (char)(0x80 | ((cp >> 6) & 0x3F));
    tmp[n++] = (char)(0x80 | (cp & 0x3F));
  }
  for (int i = 0; i < n; ++i) {
    if (*written < outSize - 1) out[*written] = tmp[i];
    ++(*written);
  }
}

int hexVal(char c) {
  if (c >= '0' && c <= '9') return c - '0';
  if (c >= 'a' && c <= 'f') return c - 'a' + 10;
  if (c >= 'A' && c <= 'F') return c - 'A' + 10;
  return -1;
}

const char* readString(const char* p, const char* end, char* out, int outSize, int* written) {
  if (p >= end || *p != '"') return nullptr;
  ++p;
  *written = 0;
  while (p < end) {
    char c = *p++;
    if (c == '"') return p;
    if (c != '\\') {
      if (*written < outSize - 1) out[*written] = c;
      ++(*written);
      continue;
    }
    if (p >= end) return nullptr;
    char e = *p++;
    switch (e) {
      case '"': case '\\': case '/':
        if (*written < outSize - 1) out[*written] = e;
        ++(*written);
        break;
      case 'b':
        if (*written < outSize - 1) out[*written] = '\b';
        ++(*written);
        break;
      case 'f':
        if (*written < outSize - 1) out[*written] = '\f';
        ++(*written);
        break;
      case 'n':
        if (*written < outSize - 1) out[*written] = '\n';
        ++(*written);
        break;
      case 'r':
        if (*written < outSize - 1) out[*written] = '\r';
        ++(*written);
        break;
      case 't':
        if (*written < outSize - 1) out[*written] = '\t';
        ++(*written);
        break;
      case 'u': {
        if (end - p < 4) return nullptr;
        int h0 = hexVal(p[0]), h1 = hexVal(p[1]), h2 = hexVal(p[2]), h3 = hexVal(p[3]);
        if (h0 < 0 || h1 < 0 || h2 < 0 || h3 < 0) return nullptr;
        unsigned cp = (unsigned)((h0 << 12) | (h1 << 8) | (h2 << 4) | h3);
        p += 4;
        if (cp >= 0xD800 && cp <= 0xDBFF && end - p >= 6 && p[0] == '\\' && p[1] == 'u') {
          int g0 = hexVal(p[2]), g1 = hexVal(p[3]), g2 = hexVal(p[4]), g3 = hexVal(p[5]);
          if (g0 >= 0 && g1 >= 0 && g2 >= 0 && g3 >= 0) {
            unsigned lo = (unsigned)((g0 << 12) | (g1 << 8) | (g2 << 4) | g3);
            if (lo >= 0xDC00 && lo <= 0xDFFF) {
              cp = 0x10000 + ((cp - 0xD800) << 10) + (lo - 0xDC00);
              p += 6;
            }
          }
        }
        utf8Append(out, outSize, written, cp);
        break;
      }
      default:
        if (*written < outSize - 1) out[*written] = e;
        ++(*written);
        break;
    }
  }
  return nullptr;
}

void deliver(JsonCap* caps, int nCaps, const char* path, const char* value, int len, bool isNumber) {
  for (int i = 0; i < nCaps; ++i) {
    JsonCap& c = caps[i];
    if (!c.out || c.outSize <= 0) continue;
    if (!pathMatch(c.path, path)) continue;
    if (isNumber && !c.numbers) continue;
    int start = c.append ? c.written : 0;
    int n = len;
    if (start + n > c.outSize - 1) {
      n = c.outSize - 1 - start;
      c.overflow = true;
    }
    if (n > 0) memcpy(c.out + start, value, (size_t)n);
    c.written = start + n;
    c.out[c.written] = '\0';
    c.hits++;
    if (!c.append) return;
  }
}

void scanValue(const char*& p, const char* end, char* path, int pathLen, JsonCap* caps, int nCaps,
               int depth);

void scanObject(const char*& p, const char* end, char* path, int pathLen, JsonCap* caps,
                int nCaps, int depth) {
  ++p;  // '{'
  for (;;) {
    p = skipWs(p, end);
    if (p >= end) return;
    if (*p == '}') {
      ++p;
      return;
    }
    if (*p == ',') {
      ++p;
      continue;
    }
    char key[64];
    int keyLen = 0;
    const char* after = readString(p, end, key, sizeof(key), &keyLen);
    if (!after) return;
    if (keyLen >= (int)sizeof(key)) keyLen = (int)sizeof(key) - 1;
    key[keyLen] = '\0';
    p = skipWs(after, end);
    if (p >= end || *p != ':') return;
    ++p;
    char sub[kMaxPath];
    snprintf(sub, sizeof(sub), "%s/%s", path, key);
    scanValue(p, end, sub, (int)strlen(sub), caps, nCaps, depth + 1);
  }
}

void scanArray(const char*& p, const char* end, char* path, int pathLen, JsonCap* caps, int nCaps,
               int depth) {
  ++p;  // '['
  int index = 0;
  for (;;) {
    p = skipWs(p, end);
    if (p >= end) return;
    if (*p == ']') {
      ++p;
      return;
    }
    if (*p == ',') {
      ++p;
      continue;
    }
    char sub[kMaxPath];
    snprintf(sub, sizeof(sub), "%s/%d", path, index++);
    scanValue(p, end, sub, (int)strlen(sub), caps, nCaps, depth + 1);
  }
}

void scanValue(const char*& p, const char* end, char* path, int pathLen, JsonCap* caps, int nCaps,
               int depth) {
  if (depth > kMaxDepth) return;
  p = skipWs(p, end);
  if (p >= end) return;
  char c = *p;

  if (c == '{') {
    scanObject(p, end, path, pathLen, caps, nCaps, depth);
    return;
  }
  if (c == '[') {
    scanArray(p, end, path, pathLen, caps, nCaps, depth);
    return;
  }
  if (c == '"') {
    static char* buf = nullptr;
    static int bufSize = 0;
    if (!buf) {
      bufSize = 4096;
      buf = (char*)malloc((size_t)bufSize);
      if (!buf) {
        p = end;
        return;
      }
    }
    int written = 0;
    const char* after = readString(p, end, buf, bufSize, &written);
    if (!after) {
      p = end;
      return;
    }
    p = after;
    deliver(caps, nCaps, path, buf, written < bufSize ? written : bufSize, false);
    return;
  }
  const char* start = p;
  while (p < end && *p != ',' && *p != '}' && *p != ']' && *p != ' ' && *p != '\n' && *p != '\r' &&
         *p != '\t') {
    ++p;
  }
  deliver(caps, nCaps, path, start, (int)(p - start), true);
}

}  // namespace

void jsonCapture(const char* json, int len, JsonCap* caps, int nCaps) {
  for (int i = 0; i < nCaps; ++i) {
    caps[i].written = 0;
    caps[i].hits = 0;
    caps[i].overflow = false;
    if (caps[i].out && caps[i].outSize > 0) caps[i].out[0] = '\0';
  }
  if (!json || len <= 0) return;
  const char* p = json;
  const char* end = json + len;
  char root[4] = "";
  scanValue(p, end, root, 0, caps, nCaps, 0);
}

}  // namespace calc
