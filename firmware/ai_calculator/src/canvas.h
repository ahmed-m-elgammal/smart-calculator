// An RGB565 framebuffer with dirty-row tracking.
//
// Everything the user sees is drawn here first, in plain C++ with no Arduino
// dependency, so the exact same code renders on the ESP32 and on a desktop
// test build. That is what makes the previews in sim/ trustworthy: they are
// the device's own pixels, not a mock-up.
#pragma once
#include <stdint.h>
#include "geometry.h"

namespace calc {

constexpr uint16_t rgb565(uint8_t r, uint8_t g, uint8_t b) {
  return (uint16_t)(((uint16_t)(r & 0xF8) << 8) | ((uint16_t)(g & 0xFC) << 3) | (b >> 3));
}

class Canvas {
 public:
  Canvas();

  void clear(uint16_t color);
  uint16_t at(int x, int y) const;

  void px(int x, int y, uint16_t c);
  void fillRect(int x, int y, int w, int h, uint16_t c);
  void strokeRect(int x, int y, int w, int h, uint16_t c);
  void hline(int x, int y, int w, uint16_t c);
  void vline(int x, int y, int h, uint16_t c);

  // 8x8 glyph, transparent background. scale 1..4.
  void glyph(int x, int y, unsigned char ch, int scale, uint16_t fg);
  void text(int x, int y, const char* s, int scale, uint16_t fg);
  void textBg(int x, int y, const char* s, int scale, uint16_t fg, uint16_t bg);

  // 1-bit bitmap, MSB first, rows padded to a byte.
  void bitmap(int x, int y, int w, int h, const uint8_t* data, uint16_t fg);

  uint16_t* pixels() { return buf_; }
  const uint16_t* pixels() const { return buf_; }

  void resetDirty();

  // Screens are drawn whole, so "what changed" cannot be inferred from what
  // was written: a fill erases text and the text is then drawn back, which
  // touches pixels without changing them. This re-checks each written row
  // against a hash of its previous contents and clears the rows that ended up
  // identical, so the panel is only sent the rows that really differ.
  void syncDirtyRows();

  // Test/simulator hook: pretend the panel shows nothing, so the next flush
  // sends a whole frame. Used to measure the worst case.
  void invalidateHashes();
  bool anyDirty() const { return dirtyTop_ <= dirtyBottom_; }
  int dirtyTop() const { return dirtyTop_; }
  int dirtyBottom() const { return dirtyBottom_; }
  bool rowDirty(int y) const { return rowMin_[y] <= rowMax_[y]; }
  int rowMin(int y) const { return rowMin_[y]; }
  int rowMax(int y) const { return rowMax_[y]; }
  void markDirty(int y, int x0, int x1);

 private:
  uint16_t* buf_;
  int16_t rowMin_[kHeight];
  int16_t rowMax_[kHeight];
  int16_t dirtyTop_;
  int16_t dirtyBottom_;
  uint32_t rowHash_[kHeight];
  uint8_t hashValid_[kHeight];
};

}  // namespace calc
