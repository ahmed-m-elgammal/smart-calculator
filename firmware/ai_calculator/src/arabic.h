// Arabic shaping and right-to-left layout.
//
// The firmware does the joining, not the font: each letter is mapped to its
// isolated, final, initial or medial presentation form (Unicode FE70..FEFC)
// according to its neighbours, and lam-alef becomes a ligature. The bitmap
// font then only has to contain those presentation codepoints, which is why
// the same code works for any Arabic face.
//
// Portable on purpose: no Arduino, no display. tests/test_arabic.cpp covers it.
#pragma once
#include <stdint.h>

namespace calc {

// Joining behaviour of a letter.
enum class Join : uint8_t {
  kNone,  // never joins (space, punctuation, Latin)
  kRight, // joins to the previous letter only: ا د ذ ر ز و ة ى
  kDual,  // joins both ways: ب ت ث ...
};

// True when the codepoint is an Arabic letter this module shapes.
bool isArabicLetter(uint32_t cp);
Join joinType(uint32_t cp);

// The presentation form for one letter in one position. Returns the input
// codepoint when the letter has no such form.
enum class Form : uint8_t { kIsolated, kFinal, kInitial, kMedial };
uint32_t presentationForm(uint32_t cp, Form form);

// Shaping: logical Arabic codepoints in, presentation forms out, in the same
// logical order. Ligatures (lam + alef) reduce the count, which is why the
// caller gets a length back rather than assuming one out per one in.
int shapeArabic(const uint32_t* in, int inLen, uint32_t* out, int outMax);

// Layout: logical order in, visual order out. Arabic runs are reversed, Latin
// and digit runs keep their order, and the runs themselves are placed
// right-to-left. Punctuation inside an Arabic run is mirrored where Unicode
// says it should be.
int layoutRtl(const uint32_t* logical, int len, uint32_t* visual, int outMax);

// Convenience: UTF-8 text to visual codepoints, shaped. Returns the count, or
// -1 when the output buffer is too small.
int arabicVisual(const char* utf8, uint32_t* out, int outMax);

// The same, when the caller already has logical code points (the renderer
// works one paragraph at a time).
int arabicVisualFrom(const uint32_t* logical, int len, uint32_t* out, int outMax);

// UTF-8 helpers, used by the renderer and the tests.
int utf8Decode(const char* s, uint32_t* cp);  // bytes consumed, 0 at end
int utf8Encode(uint32_t cp, char* out);       // bytes written

}  // namespace calc
