#include "arabic.h"

#include <string.h>

namespace calc {
namespace {

struct Letter {
  uint32_t base;
  Join join;
  uint32_t iso, fin, ini, med;  // 0 when the form does not exist
};

// The Arabic block, in code point order. Forms are the Unicode presentation
// forms, which is exactly the set a bitmap font has to carry.
const Letter kLetters[] = {
    {0x0621, Join::kNone, 0xFE80, 0, 0, 0},           // ء
    {0x0622, Join::kRight, 0xFE81, 0xFE82, 0, 0},     // آ
    {0x0623, Join::kRight, 0xFE83, 0xFE84, 0, 0},     // أ
    {0x0624, Join::kRight, 0xFE85, 0xFE86, 0, 0},     // ؤ
    {0x0625, Join::kRight, 0xFE87, 0xFE88, 0, 0},     // إ
    {0x0626, Join::kDual, 0xFE89, 0xFE8A, 0xFE8B, 0xFE8C},   // ئ
    {0x0627, Join::kRight, 0xFE8D, 0xFE8E, 0, 0},     // ا
    {0x0628, Join::kDual, 0xFE8F, 0xFE90, 0xFE91, 0xFE92},   // ب
    {0x0629, Join::kRight, 0xFE93, 0xFE94, 0, 0},     // ة
    {0x062A, Join::kDual, 0xFE95, 0xFE96, 0xFE97, 0xFE98},   // ت
    {0x062B, Join::kDual, 0xFE99, 0xFE9A, 0xFE9B, 0xFE9C},   // ث
    {0x062C, Join::kDual, 0xFE9D, 0xFE9E, 0xFE9F, 0xFEA0},   // ج
    {0x062D, Join::kDual, 0xFEA1, 0xFEA2, 0xFEA3, 0xFEA4},   // ح
    {0x062E, Join::kDual, 0xFEA5, 0xFEA6, 0xFEA7, 0xFEA8},   // خ
    {0x062F, Join::kRight, 0xFEA9, 0xFEAA, 0, 0},     // د
    {0x0630, Join::kRight, 0xFEAB, 0xFEAC, 0, 0},     // ذ
    {0x0631, Join::kRight, 0xFEAD, 0xFEAE, 0, 0},     // ر
    {0x0632, Join::kRight, 0xFEAF, 0xFEB0, 0, 0},     // ز
    {0x0633, Join::kDual, 0xFEB1, 0xFEB2, 0xFEB3, 0xFEB4},   // س
    {0x0634, Join::kDual, 0xFEB5, 0xFEB6, 0xFEB7, 0xFEB8},   // ش
    {0x0635, Join::kDual, 0xFEB9, 0xFEBA, 0xFEBB, 0xFEBC},   // ص
    {0x0636, Join::kDual, 0xFEBD, 0xFEBE, 0xFEBF, 0xFEC0},   // ض
    {0x0637, Join::kDual, 0xFEC1, 0xFEC2, 0xFEC3, 0xFEC4},   // ط
    {0x0638, Join::kDual, 0xFEC5, 0xFEC6, 0xFEC7, 0xFEC8},   // ظ
    {0x0639, Join::kDual, 0xFEC9, 0xFECA, 0xFECB, 0xFECC},   // ع
    {0x063A, Join::kDual, 0xFECD, 0xFECE, 0xFECF, 0xFED0},   // غ
    {0x0641, Join::kDual, 0xFED1, 0xFED2, 0xFED3, 0xFED4},   // ف
    {0x0642, Join::kDual, 0xFED5, 0xFED6, 0xFED7, 0xFED8},   // ق
    {0x0643, Join::kDual, 0xFED9, 0xFEDA, 0xFEDB, 0xFEDC},   // ك
    {0x0644, Join::kDual, 0xFEDD, 0xFEDE, 0xFEDF, 0xFEE0},   // ل
    {0x0645, Join::kDual, 0xFEE1, 0xFEE2, 0xFEE3, 0xFEE4},   // م
    {0x0646, Join::kDual, 0xFEE5, 0xFEE6, 0xFEE7, 0xFEE8},   // ن
    {0x0647, Join::kDual, 0xFEE9, 0xFEEA, 0xFEEB, 0xFEEC},   // ه
    {0x0648, Join::kRight, 0xFEED, 0xFEEE, 0, 0},     // و
    {0x0649, Join::kRight, 0xFEEF, 0xFEF0, 0, 0},     // ى
    {0x064A, Join::kDual, 0xFEF1, 0xFEF2, 0xFEF3, 0xFEF4},   // ي
};
const int kLetterCount = (int)(sizeof(kLetters) / sizeof(kLetters[0]));

// Lam followed by one of the alef forms is a single glyph.
struct Ligature {
  uint32_t second;
  uint32_t iso, fin;
};
const Ligature kLigatures[] = {
    {0x0622, 0xFEF5, 0xFEF6},  // لآ
    {0x0623, 0xFEF7, 0xFEF8},  // لأ
    {0x0625, 0xFEF9, 0xFEFA},  // لإ
    {0x0627, 0xFEFB, 0xFEFC},  // لا
};

const Letter* find(uint32_t cp) {
  for (int i = 0; i < kLetterCount; ++i) {
    if (kLetters[i].base == cp) return &kLetters[i];
  }
  return nullptr;
}

// Letters that must not be split from the previous one when reversing.
bool isMark(uint32_t cp) { return cp >= 0x064B && cp <= 0x065F; }  // harakat


bool isMirrored(uint32_t cp) {
  return cp == '(' || cp == ')' || cp == '[' || cp == ']' || cp == '{' || cp == '}' ||
         cp == '<' || cp == '>';
}


// UAX #9 rule L4: a mirrored pair is flipped when it is drawn in a
// right-to-left run, so the bracket still opens toward its contents.
uint32_t mirror(uint32_t cp) {
  switch (cp) {
    case '(': return ')';
    case ')': return '(';
    case '[': return ']';
    case ']': return '[';
    case '{': return '}';
    case '}': return '{';
    case '<': return '>';
    case '>': return '<';
    default: return cp;
  }
}

}  // namespace

bool isArabicLetter(uint32_t cp) { return find(cp) != nullptr; }

Join joinType(uint32_t cp) {
  const Letter* l = find(cp);
  return l ? l->join : Join::kNone;
}

uint32_t presentationForm(uint32_t cp, Form form) {
  const Letter* l = find(cp);
  if (!l) return cp;
  uint32_t v = 0;
  switch (form) {
    case Form::kIsolated: v = l->iso; break;
    case Form::kFinal: v = l->fin; break;
    case Form::kInitial: v = l->ini; break;
    case Form::kMedial: v = l->med; break;
  }
  return v ? v : l->iso;
}

int shapeArabic(const uint32_t* in, int inLen, uint32_t* out, int outMax) {
  int n = 0;
  for (int i = 0; i < inLen; ++i) {
    uint32_t cp = in[i];

    // lam + alef collapses to one glyph.
    if (cp == 0x0644 && i + 1 < inLen) {
      for (const Ligature& lig : kLigatures) {
        if (lig.second == in[i + 1]) {
          bool joinsPrev = i > 0 && (joinType(in[i - 1]) == Join::kDual);
          if (n >= outMax) return -1;
          out[n++] = joinsPrev ? lig.fin : lig.iso;
          ++i;
          cp = 0;
          break;
        }
      }
      if (cp == 0) continue;
    }

    const Letter* l = find(cp);
    if (!l) {
      if (n >= outMax) return -1;
      out[n++] = cp;
      continue;
    }

    bool prevJoins = false;
    if (i > 0) {
      uint32_t p = in[i - 1];
      // Skip over marks when looking back: they do not break a join.
      int j = i - 1;
      while (j > 0 && isMark(in[j])) --j;
      p = in[j];
      prevJoins = joinType(p) == Join::kDual;
    }
    bool nextJoins = false;
    if (i + 1 < inLen) {
      uint32_t nx = in[i + 1];
      int j = i + 1;
      while (j < inLen - 1 && isMark(in[j])) ++j;
      nx = in[j];
      Join nj = joinType(nx);
      nextJoins = (nj == Join::kDual || nj == Join::kRight);
    }

    Form f;
    if (prevJoins && nextJoins && l->med) {
      f = Form::kMedial;
    } else if (prevJoins && l->fin) {
      f = Form::kFinal;
    } else if (nextJoins && l->ini) {
      f = Form::kInitial;
    } else {
      f = Form::kIsolated;
    }
    if (n >= outMax) return -1;
    out[n++] = presentationForm(cp, f);
  }
  return n;
}

// A code point belongs to the right-to-left side of the line when it is an
// Arabic letter, one of their presentation forms, a haraka, or a bracket that
// appears inside Arabic text.
bool isRtlChar(uint32_t cp) {
  return isArabicLetter(cp) || (cp >= 0xFE70 && cp <= 0xFEFC) || isMark(cp) || isMirrored(cp);
}

int layoutRtl(const uint32_t* logical, int len, uint32_t* visual, int outMax) {
  // Runs of one direction, then the runs are placed right to left: the last
  // logical run is drawn first. Inside an Arabic run the characters are
  // reversed, because Arabic is written from the right. Numbers and Latin
  // words keep their own order, which is why "42" never comes out as "24".
  int n = 0;
  int i = 0;
  int runs = 0;
  struct Run {
    int start, len;
    bool rtl;
  } run[64];
  while (i < len && runs < 64) {
    bool rtl = isRtlChar(logical[i]);
    int start = i;
    while (i < len && isRtlChar(logical[i]) == rtl) ++i;
    if (i == start) ++i;
    run[runs].start = start;
    run[runs].len = i - start;
    run[runs].rtl = rtl;
    ++runs;
  }

  for (int r = runs - 1; r >= 0; --r) {
    if (run[r].rtl) {
      for (int k = run[r].start + run[r].len - 1; k >= run[r].start; --k) {
        if (n >= outMax) return -1;
        visual[n++] = mirror(logical[k]);
      }
    } else {
      for (int k = run[r].start; k < run[r].start + run[r].len; ++k) {
        if (n >= outMax) return -1;
        visual[n++] = logical[k];
      }
    }
  }
  return n;
}

int utf8Decode(const char* s, uint32_t* cp) {
  const unsigned char* p = (const unsigned char*)s;
  if (!p[0]) return 0;
  if (p[0] < 0x80) {
    *cp = p[0];
    return 1;
  }
  if ((p[0] & 0xE0) == 0xC0 && p[1]) {
    *cp = ((uint32_t)(p[0] & 0x1F) << 6) | (p[1] & 0x3F);
    return 2;
  }
  if ((p[0] & 0xF0) == 0xE0 && p[1] && p[2]) {
    *cp = ((uint32_t)(p[0] & 0x0F) << 12) | ((uint32_t)(p[1] & 0x3F) << 6) | (p[2] & 0x3F);
    return 3;
  }
  if ((p[0] & 0xF8) == 0xF0 && p[1] && p[2] && p[3]) {
    *cp = ((uint32_t)(p[0] & 0x07) << 18) | ((uint32_t)(p[1] & 0x3F) << 12) |
          ((uint32_t)(p[2] & 0x3F) << 6) | (p[3] & 0x3F);
    return 4;
  }
  *cp = '?';
  return 1;
}

int utf8Encode(uint32_t cp, char* out) {
  if (cp < 0x80) {
    out[0] = (char)cp;
    return 1;
  }
  if (cp < 0x800) {
    out[0] = (char)(0xC0 | (cp >> 6));
    out[1] = (char)(0x80 | (cp & 0x3F));
    return 2;
  }
  if (cp < 0x10000) {
    out[0] = (char)(0xE0 | (cp >> 12));
    out[1] = (char)(0x80 | ((cp >> 6) & 0x3F));
    out[2] = (char)(0x80 | (cp & 0x3F));
    return 3;
  }
  out[0] = (char)(0xF0 | (cp >> 18));
  out[1] = (char)(0x80 | ((cp >> 12) & 0x3F));
  out[2] = (char)(0x80 | ((cp >> 6) & 0x3F));
  out[3] = (char)(0x80 | (cp & 0x3F));
  return 4;
}

int arabicVisualFrom(const uint32_t* logical, int len, uint32_t* out, int outMax) {
  uint32_t shaped[512];
  if (len > 512) len = 512;
  int sn = shapeArabic(logical, len, shaped, 512);
  if (sn < 0) return -1;
  return layoutRtl(shaped, sn, out, outMax);
}

int arabicVisual(const char* utf8, uint32_t* out, int outMax) {
  uint32_t logical[512];
  int n = 0;
  const char* p = utf8;
  while (*p && n < 512) {
    uint32_t cp;
    int used = utf8Decode(p, &cp);
    if (used <= 0) break;
    p += used;
    logical[n++] = cp;
  }
  uint32_t shaped[512];
  int sn = shapeArabic(logical, n, shaped, 512);
  if (sn < 0) return -1;
  return layoutRtl(shaped, sn, out, outMax);
}

}  // namespace calc
