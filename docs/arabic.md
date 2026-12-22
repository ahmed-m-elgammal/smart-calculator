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
   320x141 strip is unverified. That is the gate before this can be called done.
5. **Glyph mirroring for brackets** inside Arabic runs, and Arabic-Indic digits
   (٠١٢٣) as an option.

## Drawing and paging (measured)

The answer panel draws Arabic itself, not through the Latin 6x8 cell grid, because a
cell grid cannot join letters. `arabic_draw.cpp` shapes the paragraph, lays the run out
on the real pixel width of the body (312 px), wraps it, and blits each presentation form
from the baked `arabic_font` table.

| | Latin | Arabic |
|---|---|---|
| Face | 6x8, 2x (12x16) | Noto Sans Arabic Medium, 21 px, 142 glyphs, 3,871 B |
| Line box | 16 px | 25 px |
| Rows per page | 9 | 3 |
| Chars per line (measured) | ~39 | ~30 |

Why this face and this size: the first bake used Amiri, a book naskh, at 15 px. Its
hairlines fall between pixels on a one-bit panel, so the letters came out as fragments
at every ink threshold. A face drawn for small UI sizes holds together because its stems
are two pixels wide at 19 px, and 19 px is the size where a native reader reads the
sentence rather than reconstructs it. The cost is density: 4 rows a page instead of 9.

Wrapping runs from the paragraph's own start, not from the visual buffer's left edge: the
visual buffer is the reversed paragraph, so measuring from its left would break lines at
the wrong word and hand the first line the paragraph's tail.

Frames: `docs/images/answer-arabic.png` (one sentence at real size),
`docs/images/answer-arabic-long.png` (275 characters, paging).

### Spaces and the right margin

The space is baked with the face (142 glyphs, one of them blank). Before that a space fell
back to the Latin cell and advanced 16 px, so every word gap was three times too wide and a
wrapped line started short of the right margin. Two smaller things keep the column straight:
a line never ends on a space, and the rightmost glyph's own side bearing is not counted as
ink. Measured across the three settings, every text line now ends 4 px from the panel edge.

### Latin and digits inside an Arabic answer

Numbers and Latin words keep their own order and are drawn with the panel's 8x8 face at
2x, on the Arabic baseline. Without that they were laid out but not drawn: the Arabic font
holds only presentation forms, so "المجموع (2+3) يساوي 5" came out with every digit
missing and a gap where the bracket pair should be. Frame: `docs/images/answer-arabic-brackets.png`.

Brackets are mirrored in the right-to-left run (UAX #9 rule L4), so a pair still encloses
its contents once the line is flipped. The Arabic test that asserted the unmirrored order
was pinning the old behaviour and was corrected with the fix.

### Long answers

The model caps an answer at `kMaxAnswer` (4096 bytes, about 2048 Arabic code points). The
layout holds 96 lines of 2048 code points, which is more than that, so a full answer always
fits. Measured on a 1470-character answer: 47 lines, 16 pages, page 1 through page 16, with
the last sentence intact on the final page. `docs/images/arabic-long-proof.png` shows the
before and after, `docs/images/arabic-clarity.png` shows the two sizes.

Two defects stood between the feature and a long answer, and both failed in silence:

- The run splitter kept its runs in a table of 64. An Arabic paragraph is two runs per word,
  so everything past about thirty words was dropped: a 1470-character answer laid out as 6
  lines and the panel said nothing. The splitter now walks the string from its end and needs
  no table, so there is no cap on direction changes.
- The paragraph buffer was filled and then quietly ignored. It is now flushed into the
  shaper before it fills.

What is left is honest: if an answer is longer than the buffers (past about 3100 characters
of Arabic), the layout stops, sets `truncated`, and the panel shows the same
`TRUNCATED at max_tokens` hint the English path uses. Nothing is dropped without a word.

### Gaps

- No kashida justification: lines are right-flush and ragged on the left, which is what a
  calculator should do anyway.

### A dedicated pixel face, as a sample

`docs/images/arabic-pixel-face.png` puts the shipped face next to a real pixel face on the
same two lines of the same answer, with the same word at 4x below.

| | shipped | pixel face |
|---|---|---|
| Face | Noto Sans Arabic Medium | GNU Unifont 15.1.05 |
| Em | 21 px | 16 px cell, drawn 1:1 |
| Stroke | 2 px | 1 px |
| Line box | 25 px | 26 px |
| Rows a page | 3 | 3 |
| Characters a line | 30 | 33 |
| Glyph data | 3,871 B | 1,103 B |

Unifont is a real pixel design and covers all 141 presentation forms, so nothing was
hand-drawn; the two sample lines use 34 of them. Its space had to be narrowed from the
font's 8 px cell to 5 px, which `make_arabic_font.py --space-advance` now does.

It is dual licensed SIL OFL 1.1 and GPLv2+ with the font embedding exception, so it can ship
the same way the other faces do. The font file is not in the repo; fetch it with
`https://unifoundry.com/pub/unifont/unifont-15.1.05/font-builds/unifont-15.1.05.otf`.
