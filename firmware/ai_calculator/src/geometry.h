// Screen geometry for the cropped 320x141 window strip.
#pragma once

namespace calc {

// The panel is a 240x320 ILI9341 rotated to landscape (320 wide, 240 tall).
// Only the top 141 rows sit behind the calculator's window, so that is the
// whole drawing surface. 320 px across 57.6 mm = 0.18 mm per pixel, the same
// pitch as the panel, and 141 px is 25.4 mm, which is the window height
// measured on the donor on 22 December 2026. The other 99 rows are behind
// plastic and are never drawn.
constexpr int kWidth = 320;
constexpr int kHeight = 141;

constexpr int kCharW = 8;   // font8x8 advance
constexpr int kCharH = 8;
constexpr int kCols = kWidth / kCharW;  // 40 characters, edge to edge
constexpr int kTextCols = 39;           // body text keeps a pixel of margin
constexpr int kRows = kHeight / kCharH; // 17 rows of text, edge to edge

// Layout bands (y coordinates).
constexpr int kStatusH = 11;   // status bar, drawn as a 1px rule under it
constexpr int kBodyTop = kStatusH + 1;
constexpr int kHintH = 10;  // one pixel of air under the glyphs
constexpr int kBodyBottom = kHeight - kHintH;   // exclusive
constexpr int kLineH = 9;   // 8px glyphs with one pixel of leading
constexpr int kBodyPadTop = 3;
// Rows that fit between the status rule and the hint bar without touching
// either: (131 - 12 - 3) / 9 = 12.
constexpr int kBodyRows = (kBodyBottom - kBodyTop - kBodyPadTop) / kLineH;

}  // namespace calc
