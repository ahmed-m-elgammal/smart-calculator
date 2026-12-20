// A tiny JSON reader that pulls named values out of a response without
// building a document tree. On a 320 KB microcontroller, allocating a parse
// tree for an API response is the kind of thing that works until it doesn't.
#pragma once

namespace calc {

struct JsonCap {
  const char* path;   // "choices/0/message/content", '*' matches any array index
  char* out;
  int outSize;
  int written;
  int hits;
  bool append;        // concatenate repeated hits (Gemini splits text in parts)
  bool numbers;       // also capture numeric values as text
  bool overflow;      // the value did not fit
};

// Scans `json` and fills every cap whose path matches a value in the document.
void jsonCapture(const char* json, int len, JsonCap* caps, int nCaps);

}  // namespace calc
