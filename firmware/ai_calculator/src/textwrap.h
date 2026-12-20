// Turning a model's answer into lines that fit a 40-column strip, without
// losing a single character. If the text does not fit on one page it pages;
// it is never clipped.
#pragma once

namespace calc {

constexpr int kMaxLineLen = 44;
constexpr int kMaxLines = 96;

struct TextLines {
  char line[kMaxLines][kMaxLineLen];
  int count;
};

// UTF-8 in, printable ASCII out: smart quotes, dashes, bullets, accents and
// the like are mapped to the closest ASCII the 8x8 font has. Markdown markers
// (**bold**, `code`, "### heading") are stripped because they would otherwise
// render as literal punctuation on a calculator screen.
void sanitize(const char* in, char* out, int outSize);

// Greedy word wrap at `cols` columns. Honours explicit newlines, breaks words
// that are longer than a line, and never writes past kMaxLines (the caller
// sees count < expected and can report "answer too long" instead of silently
// dropping the tail).
int wrapText(const char* sanitized, int cols, TextLines* out);

// Number of characters a UTF-8 string will occupy after sanitize().
int sanitizedLength(const char* in);

}  // namespace calc
