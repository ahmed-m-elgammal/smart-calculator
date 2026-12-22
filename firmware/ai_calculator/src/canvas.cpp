#include "canvas.h"

#include <stdlib.h>
#include <string.h>

#include "font8x8.h"

namespace calc {
namespace {
// One framebuffer for the whole firmware: 320 * 141 * 2 = 90,240 bytes.
// It is taken from the heap at first use rather than reserved in .bss, because
// the ESP32's static DRAM segment is also carrying the WiFi stack and the
// linker runs out of room long before the runtime heap does.
uint16_t* g_pixels = nullptr;
}  // namespace

Canvas::Canvas() : buf_(nullptr) {
  if (!g_pixels) {
    g_pixels = (uint16_t*)malloc((size_t)kWidth * kHeight * sizeof(uint16_t));
    if (!g_pixels) {
      // Nothing can be drawn without it; leave buf_ null and let every draw
      // call fall on the floor rather than crash.
      resetDirty();
      for (int y = 0; y < kHeight; ++y) hashValid_[y] = 0;
      return;
    }
    memset(g_pixels, 0, (size_t)kWidth * kHeight * sizeof(uint16_t));
  }
  buf_ = g_pixels;
  resetDirty();
  for (int y = 0; y < kHeight; ++y) hashValid_[y] = 0;
}

void Canvas::resetDirty() {
  for (int y = 0; y < kHeight; ++y) {
    rowMin_[y] = 1;
    rowMax_[y] = 0;  // min > max means clean
  }
  dirtyTop_ = kHeight;
  dirtyBottom_ = -1;
}

void Canvas::markDirty(int y, int x0, int x1) {
  if (y < 0 || y >= kHeight) return;
  if (x0 < 0) x0 = 0;
  if (x1 >= kWidth) x1 = kWidth - 1;
  if (x0 > x1) return;
  if (rowMin_[y] > rowMax_[y]) {
    rowMin_[y] = (int16_t)x0;
    rowMax_[y] = (int16_t)x1;
  } else {
    if (x0 < rowMin_[y]) rowMin_[y] = (int16_t)x0;
    if (x1 > rowMax_[y]) rowMax_[y] = (int16_t)x1;
  }
  if (y < dirtyTop_) dirtyTop_ = (int16_t)y;
  if (y > dirtyBottom_) dirtyBottom_ = (int16_t)y;
}

void Canvas::clear(uint16_t color) {
  if (!buf_) return;
  for (int i = 0; i < kWidth * kHeight; ++i) buf_[i] = color;
  for (int y = 0; y < kHeight; ++y) {
    rowMin_[y] = 0;
    rowMax_[y] = kWidth - 1;
    hashValid_[y] = 0;  // force a full push
  }
  dirtyTop_ = 0;
  dirtyBottom_ = kHeight - 1;
}

namespace {
inline uint32_t hashRow(const uint16_t* p, int n) {
  uint32_t h = 2166136261u;
  for (int i = 0; i < n; ++i) {
    h ^= p[i];
    h *= 16777619u;
  }
  return h;
}
}  // namespace

void Canvas::invalidateHashes() {
  for (int y = 0; y < kHeight; ++y) hashValid_[y] = 0;
}

void Canvas::syncDirtyRows() {
  if (!buf_) return;
  int top = kHeight, bottom = -1;
  for (int y = 0; y < kHeight; ++y) {
    if (!rowDirty(y)) continue;
    uint32_t h = hashRow(buf_ + y * kWidth, kWidth);
    if (hashValid_[y] && h == rowHash_[y]) {
      rowMin_[y] = 1;
      rowMax_[y] = 0;  // identical to what the panel already shows
      continue;
    }
    rowHash_[y] = h;
    hashValid_[y] = 1;
    if (y < top) top = y;
    if (y > bottom) bottom = y;
  }
  dirtyTop_ = (int16_t)top;
  dirtyBottom_ = (int16_t)bottom;
}

uint16_t Canvas::at(int x, int y) const {
  if (!buf_) return 0;
  if (x < 0 || x >= kWidth || y < 0 || y >= kHeight) return 0;
  return buf_[y * kWidth + x];
}

void Canvas::px(int x, int y, uint16_t c) {
  if (!buf_) return;
  if (x < 0 || x >= kWidth || y < 0 || y >= kHeight) return;
  uint16_t* p = buf_ + y * kWidth + x;
  if (*p == c) return;  // unchanged: do not cost the panel a byte
  *p = c;
  markDirty(y, x, x);
}

void Canvas::hline(int x, int y, int w, uint16_t c) {
  if (!buf_) return;
  if (y < 0 || y >= kHeight) return;
  int x0 = x < 0 ? 0 : x;
  int x1 = x + w - 1;
  if (x1 >= kWidth) x1 = kWidth - 1;
  if (x0 > x1) return;
  uint16_t* p = buf_ + y * kWidth;
  int changedFrom = -1, changedTo = -1;
  for (int i = x0; i <= x1; ++i) {
    if (p[i] == c) continue;
    p[i] = c;
    if (changedFrom < 0) changedFrom = i;
    changedTo = i;
  }
  if (changedFrom >= 0) markDirty(y, changedFrom, changedTo);
}

void Canvas::vline(int x, int y, int h, uint16_t c) {
  if (!buf_) return;
  if (x < 0 || x >= kWidth) return;
  int y0 = y < 0 ? 0 : y;
  int y1 = y + h - 1;
  if (y1 >= kHeight) y1 = kHeight - 1;
  for (int i = y0; i <= y1; ++i) {
    if (buf_[i * kWidth + x] == c) continue;
    buf_[i * kWidth + x] = c;
    markDirty(i, x, x);
  }
}

void Canvas::fillRect(int x, int y, int w, int h, uint16_t c) {
  if (w <= 0 || h <= 0) return;
  int y0 = y < 0 ? 0 : y;
  int y1 = y + h - 1;
  if (y1 >= kHeight) y1 = kHeight - 1;
  for (int yy = y0; yy <= y1; ++yy) hline(x, yy, w, c);
}

void Canvas::strokeRect(int x, int y, int w, int h, uint16_t c) {
  if (w <= 0 || h <= 0) return;
  hline(x, y, w, c);
  hline(x, y + h - 1, w, c);
  vline(x, y, h, c);
  vline(x + w - 1, y, h, c);
}

void Canvas::glyph(int x, int y, unsigned char ch, int scale, uint16_t fg) {
  if (scale < 1) scale = 1;
  if (ch >= 128) ch = '?';
  const uint8_t* g = kFont8x8[ch];
  for (int row = 0; row < 8; ++row) {
    uint8_t bits = g[row];
    if (!bits) continue;
    for (int col = 0; col < 8; ++col) {
      if (bits & (1u << col)) {
        if (scale == 1) {
          px(x + col, y + row, fg);
        } else {
          fillRect(x + col * scale, y + row * scale, scale, scale, fg);
        }
      }
    }
  }
}

void Canvas::text(int x, int y, const char* s, int scale, uint16_t fg) {
  if (!s) return;
  if (scale < 1) scale = 1;
  int cx = x;
  for (const char* p = s; *p; ++p) {
    if (*p != ' ') glyph(cx, y, (unsigned char)*p, scale, fg);
    cx += kCharW * scale;
  }
}

void Canvas::textBg(int x, int y, const char* s, int scale, uint16_t fg, uint16_t bg) {
  if (!s) return;
  if (scale < 1) scale = 1;
  int n = (int)strlen(s);
  fillRect(x, y, n * kCharW * scale, kCharH * scale, bg);
  text(x, y, s, scale, fg);
}

void Canvas::bitmap(int x, int y, int w, int h, const uint8_t* data, uint16_t fg) {
  int stride = (w + 7) / 8;
  for (int row = 0; row < h; ++row) {
    for (int col = 0; col < w; ++col) {
      uint8_t bits = data[row * stride + (col >> 3)];
      if (bits & (0x80 >> (col & 7))) px(x + col, y + row, fg);
    }
  }
}

}  // namespace calc
