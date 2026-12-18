#!/usr/bin/env python3
"""Render the fonts RelaxOS uses into 4-level (2-bit) glyph tables for C++.

Writes src/gen/fonts.h (declarations) and src/gen/fonts.cpp (data).
Needs Pillow:  pip install pillow
Add a font: append a line to FONTS and use its name in C++ (for example F26_5).
"""
import os
from PIL import Image, ImageDraw, ImageFont

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
FONT_DIR = os.path.join(ROOT, 'assets', 'fonts')
WEIGHTS = {4: 'Inter-Regular.otf', 5: 'Inter-Medium.otf', 6: 'Inter-SemiBold.otf', 7: 'Inter-Bold.otf',
           # Reader: Literata (SIL OFL 1.1, LICENSE-Literata.txt), the 7 pt optical size, sturdy on e-paper
           'LR': 'Literata7pt-Medium.ttf', 'LI': 'Literata7pt-MediumItalic.ttf',
           'LB': 'Literata7pt-Bold.ttf', 'LBI': 'Literata7pt-BoldItalic.ttf',
           # Wall, Terminal style: DejaVu Sans Mono (Bitstream Vera licence, LICENSE-DejaVu.txt)
           'MR': 'DejaVuSansMono.ttf', 'MB': 'DejaVuSansMono-Bold.ttf'}
TEXT = ''.join(chr(c) for c in range(32, 127)) + '°·×–’…' + 'áčďéěíňóřšťúůýžÁČĎÉĚÍŇÓŘŠŤÚŮÝŽ'

# Books: Latin-1 and Latin Extended-A (most European languages) and typographic punctuation.
BOOK = ''.join(chr(c) for c in list(range(32, 127)) + list(range(0xA0, 0x180)) if chr(c) != '\xad') + '‘’‚“”„–—…•′″‹›€'
# (C++ name, pixel size, weight, characters)
FONTS = [
    ('F13_4', 13, 4, TEXT),               # card meta
    ('F13_6', 13, 6, TEXT),               # captions (upper case, tracked)
    ('F20_4', 20, 4, TEXT),               # body text
    ('F22_6', 22, 6, TEXT),               # row titles, times
    ('F30_7', 30, 7, TEXT),               # sub-headings (Cloudy, Comfortable)
    ('F15_4', 15, 4, TEXT),               # list subtitle
    ('F15_6', 15, 6, TEXT),               # status pill
    ('F16_4', 16, 4, TEXT),               # small body text
    ('F17_6', 17, 6, TEXT),               # card name
    ('F18_4', 18, 4, TEXT),               # Classic face: alarm line
    ('F18_6', 18, 6, TEXT),               # Analog face: date
    ('F22_4', 22, 4, TEXT),               # Words face: part of day
    ('F26_5', 26, 5, TEXT),               # Classic face: date
    ('F28_4', 28, 4, TEXT),               # Words face: "It's about"
    ('F34_7', 34, 7, TEXT),               # list title
    ('F38_7', 38, 7, TEXT),               # design title
    ('F78_7', 78, 7, 'abcdefghijklmnopqrstuvwxyz ’-'),  # Words face
    ('F110_7', 110, 7, '0123456789°-.'),  # Weather: big temperature
    ('F148_7', 148, 7, '0123456789:%.°-'),    # Classic face: time
    ('F96_7', 96, 7, '0123456789:%.°-'),      # Wall: clock widgets
    ('F64_7', 64, 7, '0123456789:%.°-'),
    ('F112_7', 112, 7, '0123456789:%.°-'),   # Wall, Bento: the time
    ('F170_7', 170, 7, '0123456789:%.°-'),   # Wall, Poster: the time
    ('F230_7', 230, 7, '0123456789:%.°-'),  # Wall, Poster: the temperature
    ('B22_R', 22, 'LR', BOOK),            # Reader: body text
    ('B22_I', 22, 'LI', BOOK),            #   italic
    ('B22_B', 22, 'LB', BOOK),            #   bold
    ('B22_BI', 22, 'LBI', BOOK),          #   bold italic
    ('L28_B', 28, 'LB', BOOK),            # Reader: book title on the cover and under it
    # Wall styles
    ('L96_B', 96, 'LB', '0123456789:%.°-'),   # Newspaper: the time
    ('L64_B', 64, 'LB', '0123456789:%.°-'),
    ('L40_B', 40, 'LB', TEXT),            # Newspaper: masthead; Planner: the day
    ('L18_I', 18, 'LI', TEXT),            # Newspaper, Planner: italic lines
    ('L24_B', 24, 'LB', TEXT),            # Newspaper: headlines
    ('L15_R', 15, 'LR', TEXT),            # Newspaper: articles
    ('L15_B', 15, 'LB', TEXT),
    ('L72_B', 72, 'LB', '0123456789:%.°-'),    # Planner: the day
    ('M15_R', 15, 'MR', TEXT),            # Terminal
    ('M16_R', 16, 'MR', TEXT),
    ('M18_R', 18, 'MR', TEXT),
    ('M15_B', 15, 'MB', TEXT),
    ('M22_B', 22, 'MB', TEXT),
    ('M96_B', 96, 'MB', '0123456789:%.°-'),
    ('M64_B', 64, 'MB', '0123456789:%.°-'),
    ('M76_B', 76, 'MB', '0123456789:%.°-'),   # Terminal: the time
]


def render(font, chars):
    glyphs = []
    for ch in chars:
        left, top, right, bottom = font.getbbox(ch, anchor='ls')
        w, h = max(0, right - left), max(0, bottom - top)
        levels = []
        if w and h:
            img = Image.new('L', (w, h), 0)
            ImageDraw.Draw(img).text((-left, -top), ch, font=font, fill=255, anchor='ls')
            px = img.load()
            levels = [min(3, round(px[x, y] / 255 * 3)) for y in range(h) for x in range(w)]
        glyphs.append((ord(ch), w, h, left, top, round(font.getlength(ch)), levels))
    return sorted(glyphs)


def emit(name, size, font, glyphs):
    data, rows = [], []
    for cp, w, h, left, top, adv, levels in glyphs:
        offset = len(data)
        for i in range(0, len(levels), 4):
            q = (levels[i:i + 4] + [0, 0, 0])[:4]
            data.append(q[0] | q[1] << 2 | q[2] << 4 | q[3] << 6)
        rows.append(f'{{{cp},{w},{h},{left},{top},{adv},{offset}}}')
    ascent, descent = font.getmetrics()
    return (f'static const uint8_t {name}_data[] = {{{",".join(map(str, data or [0]))}}};\n'
            f'static const Glyph {name}_glyphs[] = {{{",".join(rows)}}};\n'
            f'const Font {name} = {{{name}_glyphs, {len(rows)}, {name}_data, {ascent}, {ascent + descent}, {size}}};\n'), len(data)


# Chess pieces from DejaVu Sans (Bitstream Vera licence, LICENSE-DejaVu.txt): the filled symbols
# U+265A-265F. P52 is each piece's solid silhouette; P52W the same shrunk by 3 px, drawn in white on
# top for a white piece (a white body with a 3 px black outline: no thin lines for the panel).
def pieces(size=52, border=3):
    from PIL import ImageFilter
    font = ImageFont.truetype(os.path.join(FONT_DIR, 'DejaVuSans.ttf'), size)
    solid, inner = [], []
    for cp in range(0x265A, 0x2660):
        ch = chr(cp)
        left, top, right, bottom = font.getbbox(ch, anchor='ls')
        w, h = right - left + 2 * border, bottom - top + 2 * border
        img = Image.new('L', (w, h), 0)
        ImageDraw.Draw(img).text((border - left, border - top), ch, font=font, fill=255, anchor='ls')
        img = img.point(lambda v: 255 if v >= 128 else 0)
        # Fill holes so the silhouette is solid: flood the outside, everything else is the piece.
        outside = img.copy()
        ImageDraw.floodfill(outside, (0, 0), 128)
        sil = outside.point(lambda v: 0 if v == 128 else 255)
        ero = sil.filter(ImageFilter.MinFilter(2 * border + 1))
        adv = round(font.getlength(ch))
        for dst, im in ((solid, sil), (inner, ero)):
            px = im.load()
            levels = [3 if px[x, y] else 0 for y in range(h) for x in range(w)]
            dst.append((cp, w, h, left - border, top - border, adv, levels))
    return solid, inner


def main():
    out_dir = os.path.join(ROOT, 'src', 'gen')
    os.makedirs(out_dir, exist_ok=True)
    header = ['// Generated by tools/gen_fonts.py. Do not edit.\n#pragma once\n#include "../gfx/font.h"\n\nnamespace relax {\n']
    body = ['// Generated by tools/gen_fonts.py. Do not edit.\n#include "fonts.h"\n\nnamespace relax {\n\n']
    total = 0
    for name, size, weight, chars in FONTS:
        font = ImageFont.truetype(os.path.join(FONT_DIR, WEIGHTS[weight]), size)
        code, n = emit(name, size, font, render(font, chars))
        header.append(f'extern const Font {name};\n')
        body.append(code)
        total += n
    solid, inner = pieces()
    for name, glyphs in (('P52', solid), ('P52W', inner)):
        font = ImageFont.truetype(os.path.join(FONT_DIR, 'DejaVuSans.ttf'), 52)
        code, n = emit(name, 52, font, glyphs)
        header.append(f'extern const Font {name};  // chess pieces, U+265A king .. U+265F pawn\n')
        body.append(code)
        total += n
    header.append('\n}  // namespace relax\n')
    body.append('\n}  // namespace relax\n')
    open(os.path.join(out_dir, 'fonts.h'), 'w').write(''.join(header))
    open(os.path.join(out_dir, 'fonts.cpp'), 'w').write(''.join(body))
    print(f'fonts: {len(FONTS)} sizes, {total} bytes of glyph data')


if __name__ == '__main__':
    main()
