#include "arabic_draw.h"

#include <string.h>

#include "arabic.h"
#include "arabic_font.h"
#include "geometry.h"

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

// Latin and digits keep the panel's own 8x8 face at 2x, which is the size the
// rest of the device uses, so a number inside an Arabic answer looks like a
// number on this calculator and not like a hole in the line.
constexpr int kLatinScale = 2;
constexpr int kLatinAdvance = kCharW * kLatinScale;
// Top offset that puts a 16 px Latin cell on the Arabic baseline.
constexpr int kLatinDrop = 3;

bool isLatinText(uint32_t cp) { return cp >= 0x20 && cp < 0x7F; }

int advanceOf(uint32_t cp) {
  const arabic_font::Glyph* g = findGlyph(cp);
  if (g) return g->advance;
  return isLatinText(cp) ? kLatinAdvance : 4;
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
  out->truncated = false;
  int n = 0;

  uint32_t para[512];
  int paraLen = 0;
  const char* p = utf8;

  auto flush = [&]() -> bool {
    uint32_t visual[512];
    int vn = arabicVisualFrom(para, paraLen, visual, 512);
    paraLen = 0;
    if (vn < 0) return false;
    const int firstLine = out->count;
    // visual[] runs left to right, so the paragraph begins at the END of the
    // buffer. Walk it backwards: that way each chunk is measured from the
    // paragraph's own start, which is where a line actually begins, and the
    // chunk itself is already in the order it must be drawn.
    int i = vn - 1;
    while (i >= 0) {
      if (out->count >= kArabicMaxLines) {
        out->truncated = true;
        return true;
      }
      int width = 0;
      int lastSpace = -1;
      int s = i;
      while (s >= 0) {
        int w = advanceOf(visual[s]);
        if (width + w > maxWidth && width > 0) break;
        width += w;
        if (visual[s] == ' ') lastSpace = s;
        --s;
      }
      int first = s + 1;
      if (s >= 0 && lastSpace >= first) first = lastSpace + 1;
      if (first > i) first = i;  // never stall on a single wide glyph
      // A line does not end on a space: the space that separated it from the
      // next line belongs to the break, and counting it would start the line
      // short of the right margin.
      while (i > first && visual[i] == ' ') --i;
      if (n + (i - first + 1) >= (int)(sizeof(out->cps) / sizeof(out->cps[0]))) {
        out->truncated = true;
        return true;
      }
      out->start[out->count] = n;
      out->len[out->count] = i - first + 1;
      for (int k = first; k <= i; ++k) out->cps[n++] = visual[k];
      ++out->count;
      i = first - 1;
      while (i >= 0 && visual[i] == ' ') --i;
    }
    (void)firstLine;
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
    // The shaper works on one paragraph at a time, so a long answer is fed to
    // it in chunks rather than dropped once the buffer fills.
    if (paraLen >= 448) {
      if (!flush()) return -1;
    }
    para[paraLen++] = cp;
  }
  if (paraLen && !flush()) return -1;
  return out->count;
}

int arabicLineWidth(const ArabicLines& lines, int index) {
  if (index < 0 || index >= lines.count) return 0;
  int w = 0;
  for (int i = 0; i < lines.len[index]; ++i) w += advanceOf(lines.cps[lines.start[index] + i]);
  // The rightmost glyph's own side bearing is not ink, so it should not count
  // toward the margin: without this, every line starts a different distance
  // from the right edge and the column looks ragged.
  if (lines.len[index] > 0) {
    const arabic_font::Glyph* last = findGlyph(lines.cps[lines.start[index] + lines.len[index] - 1]);
    if (last && last->w && last->advance > last->w) w -= (last->advance - last->w);
  }
  return w;
}

void arabicDrawLine(Canvas& c, int x, int y, const ArabicLines& lines, int index, uint16_t colour) {
  if (index < 0 || index >= lines.count) return;
  int cx = x;
  for (int i = 0; i < lines.len[index]; ++i) {
    uint32_t cp = lines.cps[lines.start[index] + i];
    const arabic_font::Glyph* g = findGlyph(cp);
    if (!g && isLatinText(cp)) {
      c.glyph(cx, y + kLatinDrop, (unsigned char)cp, kLatinScale, colour);
    } else if (g && g->w && g->h) {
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
