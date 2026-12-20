# Arabic

Scope, set by the user: **answer text only**. The calculator face, the menus and
the settings stay English, which is also what keeps the disguise. If an answer
is English, nothing about it changes.

Status: the text engine is in and tested; the panel does not draw it yet. What
is below is what exists, what it costs, and what is left.

## The font

`tools/make_arabic_font.py` bakes `firmware/ai_calculator/src/arabic_font.h`
from **Amiri 1.000** by Khaled Hosny, SIL Open Font License 1.1. The licence is
committed at `third_party/amiri/OFL.txt` and ships with the firmware. The script
downloads the face if it is not cached, so the header can be regenerated on any
machine without a copy of the font in the repo.

It bakes the Arabic **presentation forms** (U+FE70..U+FEFC), 141 glyphs, at
13 px: 1,322 bytes of bitmap, 11.7 KB of header. That set is exactly what the
shaper emits, which is why shaping is the firmware's job and not the font's.

## Joining

`src/arabic.cpp` maps each letter to its isolated, final, initial or medial
form from its neighbours' joining class, so a word is shaped at runtime rather
than pre-shaped per word:

- 36 letters with their joining class (dual, right-only, non-joining)
- harakat do not break a join
- lam + alef (and lam + alef with hamza, in both alef forms) becomes a
  ligature, which is why a shaped word can be shorter than its input
- Latin and digits pass through untouched

## Right-to-left

`layoutRtl` splits a line into runs, places the runs right to left, reverses the
characters inside Arabic runs, and leaves numbers and Latin words in their own
order. So `سعر 42` renders with the Arabic at the right and `42` at the left,
never `24`.

Brackets inside an Arabic run are placed by the reversal itself. Unicode also
mirrors the glyph; that is a known simplification here and is noted below.

## What it costs on the panel

Measured from the baked font, not estimated:

| | English (8x8 font) | Arabic (Amiri at 13 px) |
|---|---|---|
| characters per line | 39 | about 44 (mean advance 6.8 px) |
| rows per page | 9 | 7 (a 13 px line box against 9 px) |
| answer pages for a 400-character answer | 2 | 2 |

So Arabic gives up about 22% of the rows and takes back about 12% of the
columns. A long answer pages at roughly the same count because the wider line
compensates for the shorter page.

## Tests

`tests/test_arabic.cpp`, 20 cases: joining classes, isolated and initial forms,
medial and final forms in three-letter words, the lam-alef ligature with and
without a preceding join, a full word (`سلام`), Latin and digits passing
through, run reversal, digits keeping their order next to Arabic, bracket
placement, every letter in every form landing inside the presentation block, and
the UTF-8 round trip.

## Not done yet

Stated plainly, because this is not finished:

1. **Drawing.** `Canvas` has no Arabic path yet: the renderer still goes
   through the 8x8 ASCII font. The next step is a `drawArabic` that walks the
   visual codepoints, looks each up in `arabic_font::kGlyphs`, and blits.
2. **Paging with Arabic line boxes.** `textwrap.cpp` assumes 8 px lines. It
   needs a line height parameter before Arabic answers can page correctly.
3. **The language setting.** `lang=ar|en` in NVS, with the calculator's own
   screens identical in both (they already are: they use no prose).
4. **Frames at real size.** Not produced yet, so legibility at 13 px on the
   320x111 strip is unverified. That is the gate before this can be called done.
5. **Glyph mirroring for brackets** inside Arabic runs, and Arabic-Indic digits
   (٠١٢٣) as an option.

## Drawing and paging (measured)

The answer panel draws Arabic itself, not through the Latin 6x8 cell grid, because a
cell grid cannot join letters. `arabic_draw.cpp` lays the shaped run out on the real
pixel width of the body (312 px) and blits each presentation-form glyph from the baked
`arabic_font` table.

| | Latin | Arabic |
|---|---|---|
| Face | 6x8, 2x (12x16) | Amiri 15 px, baked, 141 glyphs, 2,114 B |
| Line box | 16 px | 19 px |
| Rows per page | 9 | 4 |
| Chars per line (measured) | ~39 | ~55 |

Frames: `docs/images/answer-arabic.png` (short answer), `docs/images/answer-arabic-long.png`
(275 characters, 4 lines, one page).

The face is baked from Amiri with the ink threshold at 190/255 rather than 128: Amiri is a
thin naskh and at a 128 threshold most stems at LCD size fall in the grey band and drop
out, which reads as fragments. No dilation is applied, because one pixel of growth on a
15 px face closes the counters.
