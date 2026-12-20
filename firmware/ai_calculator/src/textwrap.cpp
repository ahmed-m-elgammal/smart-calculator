#include "textwrap.h"

#include "arabic.h"

#include <string.h>

namespace calc {
namespace {

struct Map {
  unsigned cp;
  char ascii;
};

// Only the characters a model actually emits in prose. Everything else
// non-ASCII becomes '?' so the failure is visible rather than silent.
const Map kMap[] = {
    {0x2018, '\''}, {0x2019, '\''}, {0x201A, '\''}, {0x201B, '\''},
    {0x201C, '"'},  {0x201D, '"'},  {0x201E, '"'},
    {0x2013, '-'},  {0x2014, '-'},  {0x2015, '-'},  {0x2212, '-'},
    {0x2026, '.'},  {0x2022, '*'},  {0x00B7, '.'},  {0x2032, '\''},
    {0x2033, '"'},  {0x00D7, 'x'},  {0x00F7, '/'},  {0x00B0, 'o'},
    {0x2192, '>'},  {0x2190, '<'},  {0x2264, '<'},  {0x2265, '>'},
    {0x2260, '!'},  {0x00A0, ' '},  {0x2009, ' '},  {0x200A, ' '},
    {0x00E9, 'e'},  {0x00E8, 'e'},  {0x00EA, 'e'},  {0x00EB, 'e'},
    {0x00E0, 'a'},  {0x00E2, 'a'},  {0x00E4, 'a'},  {0x00E7, 'c'},
    {0x00EE, 'i'},  {0x00EF, 'i'},  {0x00F4, 'o'},  {0x00F6, 'o'},
    {0x00F9, 'u'},  {0x00FB, 'u'},  {0x00FC, 'u'},  {0x00DF, 's'},
    {0x00C9, 'E'},  {0x00C8, 'E'},  {0x00C0, 'A'},  {0x00C7, 'C'},
};

char mapCodepoint(unsigned cp) {
  if (cp < 128) return (char)cp;
  for (const Map& m : kMap) {
    if (m.cp == cp) return m.ascii;
  }
  return '?';
}

// Decode one UTF-8 sequence. Returns bytes consumed (>=1) and sets *cp.
int decodeUtf8(const char* s, unsigned* cp) {
  const unsigned char* p = (const unsigned char*)s;
  if (p[0] < 0x80) {
    *cp = p[0];
    return 1;
  }
  if ((p[0] & 0xE0) == 0xC0 && (p[1] & 0xC0) == 0x80) {
    *cp = ((unsigned)(p[0] & 0x1F) << 6) | (p[1] & 0x3F);
    return 2;
  }
  if ((p[0] & 0xF0) == 0xE0 && (p[1] & 0xC0) == 0x80 && (p[2] & 0xC0) == 0x80) {
    *cp = ((unsigned)(p[0] & 0x0F) << 12) | ((unsigned)(p[1] & 0x3F) << 6) | (p[2] & 0x3F);
    return 3;
  }
  if ((p[0] & 0xF8) == 0xF0 && (p[1] & 0xC0) == 0x80 && (p[2] & 0xC0) == 0x80 &&
      (p[3] & 0xC0) == 0x80) {
    *cp = ((unsigned)(p[0] & 0x07) << 18) | ((unsigned)(p[1] & 0x3F) << 12) |
          ((unsigned)(p[2] & 0x3F) << 6) | (p[3] & 0x3F);
    return 4;
  }
  *cp = '?';
  return 1;
}

}  // namespace

int sanitizedLength(const char* in) {
  if (!in) return 0;
  char tmp[8];
  int n = 0;
  unsigned cp;
  for (const char* p = in; *p;) {
    int used = decodeUtf8(p, &cp);
    p += used;
    char c = mapCodepoint(cp);
    if (c == '`' || c == '*') continue;
    if (c == '\r') continue;
    if (c == '\t') { ++n; continue; }
    if ((unsigned char)c < 0x20 && c != '\n') continue;
    (void)tmp;
    ++n;
  }
  return n;
}

void sanitize(const char* in, char* out, int outSize) {
  if (outSize <= 0) return;
  out[0] = '\0';
  if (!in) return;

  int o = 0;
  unsigned cp;
  bool atLineStart = true;

  for (const char* p = in; *p && o < outSize - 1;) {
    int used = decodeUtf8(p, &cp);
    p += used;

    // Markdown noise that would look like garbage on a calculator screen.
    if (cp == '`' || cp == '*') continue;
    if (cp == '\r') continue;
    if (cp == '\t') cp = ' ';
    if (cp < 0x20 && cp != '\n') continue;

    // Arabic reaches the renderer intact. The ASCII font would print it as
    // "?" and the Arabic path in the app shapes and draws it, so the code
    // point has to survive this pass.
    if ((cp >= 0x0600 && cp <= 0x06FF) || (cp >= 0xFE70 && cp <= 0xFEFC)) {
      char enc[4];
      int n = utf8Encode(cp, enc);
      if (o + n < outSize - 1) {
        memcpy(out + o, enc, (size_t)n);
        o += n;
        atLineStart = false;
      }
      continue;
    }

    char c = mapCodepoint(cp);

    // Strip a leading "### " / "## " / "# " heading marker.
    if (atLineStart && c == '#') {
      const char* q = p;
      while (*q == '#') ++q;
      if (*q == ' ') {
        p = q;
        while (*p == ' ') ++p;
        atLineStart = false;
        continue;
      }
    }

    // Collapse runs of blank lines to one.
    if (c == '\n') {
      int trailing = 0;
      for (int i = o - 1; i >= 0 && out[i] == '\n'; --i) ++trailing;
      if (o == 0 || trailing >= 1) {
        if (trailing >= 1) continue;
      }
      atLineStart = true;
      out[o++] = '\n';
      continue;
    }

    if (c == ' ' && atLineStart) continue;  // no leading spaces
    atLineStart = false;
    out[o++] = c;
  }
  out[o] = '\0';
}

int wrapText(const char* s, int cols, TextLines* out) {
  out->count = 0;
  out->line[0][0] = '\0';
  if (!s || cols <= 0) return 0;
  if (cols > kMaxLineLen - 1) cols = kMaxLineLen - 1;

  int len = 0;
  int lastSpace = -1;
  int dropped = 0;

  // Finish the line currently being built, trimming its trailing spaces.
  auto commit = [&]() {
    if (out->count >= kMaxLines) {
      ++dropped;
      len = 0;
      lastSpace = -1;
      return;
    }
    while (len > 0 && out->line[out->count][len - 1] == ' ') --len;
    out->line[out->count][len] = '\0';
    ++out->count;
    len = 0;
    lastSpace = -1;
    if (out->count < kMaxLines) out->line[out->count][0] = '\0';
  };

  for (const char* p = s; *p; ++p) {
    if (out->count >= kMaxLines) {
      ++dropped;
      break;
    }
    char c = *p;

    if (c == '\n') {
      commit();
      continue;
    }

    if (c == ' ') {
      if (len == 0) continue;  // no leading spaces on a wrapped line
      if (len < cols) {
        out->line[out->count][len] = ' ';
        lastSpace = len;
        ++len;
        continue;
      }
      commit();  // the line is full and this space is where it breaks
      continue;
    }

    if (len >= cols) {
      if (lastSpace > 0) {
        char carry[kMaxLineLen];
        int carryLen = len - lastSpace - 1;
        if (carryLen < 0) carryLen = 0;
        if (carryLen > kMaxLineLen - 1) carryLen = kMaxLineLen - 1;
        memcpy(carry, out->line[out->count] + lastSpace + 1, (size_t)carryLen);
        carry[carryLen] = '\0';
        len = lastSpace;
        commit();
        if (out->count >= kMaxLines) {
          ++dropped;
          break;
        }
        memcpy(out->line[out->count], carry, (size_t)carryLen);
        len = carryLen;
        lastSpace = -1;
      } else {
        commit();
        if (out->count >= kMaxLines) {
          ++dropped;
          break;
        }
      }
    }

    out->line[out->count][len++] = c;
  }

  if (len > 0 || out->count == 0) commit();
  return dropped;
}

}  // namespace calc
