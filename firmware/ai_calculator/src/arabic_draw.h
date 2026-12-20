// Drawing Arabic on the panel: the bitmap half of src/arabic.cpp.
//
// The answer screen asks this module whether a string needs Arabic at all. If
// it does not, nothing here runs and the Latin path is untouched, which is what
// keeps English answers pixel-identical to before.
#pragma once
#include <stdint.h>

#include "canvas.h"

namespace calc {

// True when the string holds at least one Arabic letter.
bool hasArabic(const char* utf8);

// A whole answer fits: the model caps an answer at kMaxAnswer bytes, which is
// about 2048 Arabic code points, and 96 lines of ~33 characters is more than
// that. Past it the layout stops and says so.
constexpr int kArabicMaxLines = 96;
// One line cannot hold more than this on a 312 px body at a 4 px minimum
// advance; the bound keeps the reorder buffer off the heap.
constexpr int kArabicMaxLineCps = 128;
struct ArabicLines {
  int count;
  // Set when the answer was longer than the buffers. The lines that did fit are
  // laid out and the panel says so, rather than dropping the tail in silence.
  bool truncated;
  int start[kArabicMaxLines];
  int len[kArabicMaxLines];
  uint32_t cps[2048];
};

// Lay a string out into visual lines that fit maxWidth. Returns the number of
// lines, or -1 on overflow.
int arabicLayout(const char* utf8, int maxWidth, ArabicLines* out);
void arabicDrawLine(Canvas& c, int x, int y, const ArabicLines& lines, int index, uint16_t colour);
int arabicLineWidth(const ArabicLines& lines, int index);

}  // namespace calc
