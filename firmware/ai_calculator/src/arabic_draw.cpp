#include "arabic_draw.h"

#include <string.h>

#include "arabic.h"
#include "arabic_font.h"

namespace calc {
namespace {

const arabic_font::Glyph* findGlyph(uint32_t cp) {
  int lo = 0;
  int hi = arabic_font::kGlyphCount - 1;
  while (lo <= hi) {
    int mid = (lo + hi) / 2;
    uint32_t v = arabic_font::kGlyphs[mid].cp;
    if (v == cp) return &arabic_font::kGlyphs[mid];
    if (v < cp) {
      lo = mid + 1;
    } else {
      hi = mid - 1;
    }
  }
  return nullptr;
}

int advanceOf(uint32_t cp) {
  const arabic_font::Glyph* g = findGlyph(cp);
  return g ? g->advance : 4;
}

}  // namespace

bool hasArabic(const char* utf8) {
  if (!utf8) return false;
  const char* p = utf8;
  while (*p) {
    uint32_t cp;
    int used = utf8Decode(p, &cp);
    if (used <= 0) break;
    p += used;
    if (isArabicLetter(cp)) return true;
  }
  return false;
}

int arabicLayout(const char* utf8, int maxWidth, ArabicLines* out) {
  if (!utf8 || !out) return -1;
  out->count = 0;
  int n = 0;

  uint32_t para[512];
  int paraLen = 0;
  const char* p = utf8;

  auto flush = [&]() -> bool {
    uint32_t visual[512];
    int vn = arabicVisualFrom(para, paraLen, visual, 512);
    paraLen = 0;
    if (vn < 0) return false;
    int i = 0;
    while (i < vn) {
      if (out->count >= kArabicMaxLines) return false;
      int width = 0;
      int lastSpace = -1;
      int j = i;
      while (j < vn) {
        int w = advanceOf(visual[j]);
        if (width + w > maxWidth) break;
        width += w;
        if (visual[j] == ' ') lastSpace = j;
        ++j;
      }
      int end = j;
      if (j < vn && lastSpace > i) end = lastSpace;
      if (end == i) end = i + 1;  // never stall on a single wide glyph
      if (n + (end - i) >= (int)(sizeof(out->cps) / sizeof(out->cps[0]))) return false;
      out->start[out->count] = n;
      out->len[out->count] = end - i;
      for (int k = i; k < end; ++k) out->cps[n++] = visual[k];
      ++out->count;
      i = end;
      while (i < vn && visual[i] == ' ') ++i;
    }
    return true;
  };

  while (*p) {
    uint32_t cp;
    int used = utf8Decode(p, &cp);
    if (used <= 0) break;
    p += used;
    if (cp == '\n') {
      if (!flush()) return -1;
      continue;
    }
    if (paraLen < 512) para[paraLen++] = cp;
  }
  if (paraLen && !flush()) return -1;
  return out->count;
}

int arabicLineWidth(const ArabicLines& lines, int index) {
  if (index < 0 || index >= lines.count) return 0;
  int w = 0;
  for (int i = 0; i < lines.len[index]; ++i) w += advanceOf(lines.cps[lines.start[index] + i]);
  return w;
}

void arabicDrawLine(Canvas& c, int x, int y, const ArabicLines& lines, int index, uint16_t colour) {
  if (index < 0 || index >= lines.count) return;
  int cx = x;
  for (int i = 0; i < lines.len[index]; ++i) {
    uint32_t cp = lines.cps[lines.start[index] + i];
    const arabic_font::Glyph* g = findGlyph(cp);
    if (g && g->w && g->h) {
      const uint8_t* bits = &arabic_font::kBits[g->offset];
      for (int gy = 0; gy < g->h; ++gy) {
        for (int gx = 0; gx < g->w; ++gx) {
          int byte = gy * g->stride + (gx >> 3);
          if (bits[byte] & (0x80 >> (gx & 7))) c.px(cx + gx, y + gy, colour);
        }
      }
    }
    cx += advanceOf(cp);
  }
}

}  // namespace calc
