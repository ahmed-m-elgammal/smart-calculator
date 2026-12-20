#!/usr/bin/env python3
"""Bake the Arabic bitmap font used by the panel.

Source face: Noto Sans Arabic UI Bold, SIL Open Font License 1.1. The licence
is in third_party/noto/OFL.txt and is shipped with the firmware.

A book naskh (Amiri, the previous face) has hairlines that fall between pixels
on a one-bit panel: at 15 px the letters bake as fragments, however the ink
threshold is set. This face is drawn for small UI sizes, and at 19 px its stems
are two pixels wide, which survives the bake.

The font contains the Arabic presentation forms (U+FE70..U+FEFC), which is
exactly what src/arabic.cpp produces after joining. Baking those code points
means the firmware never has to guess at shaping: it maps a letter to a form,
and the bitmap for that form already exists.

Run from the repo root:  python3 tools/make_arabic_font.py [--size 13]
"""
import argparse
import os
import urllib.request

from PIL import Image, ImageDraw, ImageFilter, ImageFont

FONT_URL = "https://github.com/aliftype/amiri/releases/download/1.000/Amiri-1.000.zip"
OUT = "firmware/ai_calculator/src/arabic_font.h"

# The presentation forms, in code point order. Every form of every letter the
# shaper can emit is here.
# The space is baked too: without it a space falls back to the Latin cell and
# advances 16 px, which widens every word gap and pushes a wrapped line's start
# away from the right margin.
CODEPOINTS = [0x0020] + [cp for cp in range(0xFE70, 0xFEFD)]


def load_face(size, path=None):
    """Open the face. A book naskh such as Amiri has hairlines that fall between
    pixels on a one-bit panel, so a UI face built for small sizes is preferred:
    pass --face with a bold or medium face and the stems survive the bake."""
    if path is None:
        path = "/tmp/Amiri-Regular.ttf"
        if not os.path.exists(path):
            import zipfile
            urllib.request.urlretrieve(FONT_URL, "/tmp/amiri.zip")
            with zipfile.ZipFile("/tmp/amiri.zip") as z:
                open(path, "wb").write(z.read("Amiri-1.000/Amiri-Regular.ttf"))
    return ImageFont.truetype(path, size)


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--size", type=int, default=21, help="pixel size of the face")
    ap.add_argument("--face", default="third_party/noto/NotoSansArabic-Medium.ttf",
                    help="path to the .ttf to bake")
    ap.add_argument("--threshold", type=int, default=140,
                    help="ink cutoff 0-255; lower is thinner, higher is fatter")
    ap.add_argument("--line-extra", type=int, default=3,
                    help="pixels added under the tallest glyph, to let lines breathe")
    ap.add_argument("--space-advance", type=int, default=0,
                    help="override the advance of U+0020; a monospaced cell face pads it too wide")
    ap.add_argument("--name", default="Noto Sans Arabic Medium 21 px",
                    help="face name written into the header")
    args = ap.parse_args()

    font = load_face(args.size, args.face)
    ascent, descent = font.getmetrics()
    line_h = ascent + descent

    glyphs = []          # (codepoint, w, h, advance, bits)
    for cp in CODEPOINTS:
        ch = chr(cp)
        try:
            adv = int(round(font.getlength(ch)))
        except Exception:
            continue
        if adv <= 0:
            continue
        if cp == 0x20 and args.space_advance:
            adv = args.space_advance
        img = Image.new("L", (adv + 2, line_h + 2), 255)
        ImageDraw.Draw(img).text((1, 1), ch, font=font, fill=0)
        # Ink as 255, background as 0, so getbbox() finds the ink and not the
        # page.
        # Amiri is a thin naskh: at LCD sizes most stems fall between 128 and
        # 210 grey, so a 128 threshold drops half of every letter and the text
        # reads as fragments. Take the grey, then thicken by one pixel.
        mask = img.point(lambda v: 255 if v < args.threshold else 0)
        bbox = mask.getbbox()
        if not bbox:
            # A blank glyph is still a glyph: the space has an advance and no
            # ink, and dropping it makes the panel fall back to the Latin cell.
            glyphs.append((cp, 0, 0, adv, [], 0))
            continue
        glyph = mask.crop(bbox)
        w, h = glyph.size
        rows = []
        for y in range(h):
            bits = 0
            for x in range(w):
                if glyph.getpixel((x, y)) > 127:
                    bits |= 0x80 >> (x % 8)
                if x % 8 == 7:
                    rows.append(bits)
                    bits = 0
            if w % 8:
                rows.append(bits)
        stride = (w + 7) // 8
        glyphs.append((cp, w, h, adv, rows, stride))

    with open(OUT, "w") as f:
        f.write("// Arabic presentation forms, baked from %s (SIL OFL 1.1).\n" % args.name)
        f.write("// Regenerate with tools/make_arabic_font.py. Do not edit by hand.\n")
        f.write("#pragma once\n#include <stdint.h>\n\n")
        f.write("namespace calc {\nnamespace arabic_font {\n\n")
        f.write("constexpr int kSize = %d;\n" % args.size)
        f.write("constexpr int kLineHeight = %d;\n"
                % (max(g[2] for g in glyphs) + 1 + args.line_extra))
        f.write("constexpr int kGlyphCount = %d;\n\n" % len(glyphs))

        offset = 0
        f.write("struct Glyph { uint16_t cp; uint8_t w, h, advance, stride; uint16_t offset; };\n\n")
        f.write("static const Glyph kGlyphs[] = {\n")
        for cp, w, h, adv, rows, stride in glyphs:
            f.write("  {0x%04X, %d, %d, %d, %d, %d},\n" % (cp, w, h, adv, stride, offset))
            offset += len(rows)
        f.write("};\n\n")
        f.write("static const uint8_t kBits[] = {\n")
        for cp, w, h, adv, rows, stride in glyphs:
            if not rows:
                continue
            f.write("  " + ",".join("0x%02X" % b for b in rows) + ",\n")
        f.write("};\n\n")
        f.write("}  // namespace arabic_font\n}  // namespace calc\n")

    total = sum(len(r) for *_x, r, _s in [(g[0], g[1], g[2], g[3], g[4], g[5]) for g in glyphs])
    print("glyphs %d, line height %d px, bitmap %d bytes, header %d bytes"
          % (len(glyphs), line_h, total, os.path.getsize(OUT)))
    widths = [g[3] for g in glyphs]
    print("advance width: min %d, mean %.1f, max %d px"
          % (min(widths), sum(widths) / len(widths), max(widths)))


if __name__ == "__main__":
    main()
