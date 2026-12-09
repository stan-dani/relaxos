// Bitmap fonts made by tools/gen_fonts.py: each glyph is 2 bits per pixel (4 coverage levels).
#pragma once
#include <stdint.h>

namespace relax {

struct Glyph {
    uint16_t codepoint;
    int16_t w, h;       // bitmap size
    int16_t left, top;  // bitmap offset from the pen position on the baseline (top is negative = above)
    int16_t advance;    // pen advance
    uint32_t offset;    // byte offset into the font's data
};

struct Font {
    const Glyph* glyphs;  // sorted by codepoint
    int count;
    const uint8_t* data;
    int ascent;      // baseline distance from the top of a line box
    int lineHeight;  // ascent + descent
    int size;        // nominal pixel size

    const Glyph* find(uint32_t cp) const {
        int lo = 0, hi = count - 1;
        while (lo <= hi) {
            int mid = (lo + hi) / 2;
            if (glyphs[mid].codepoint == cp) return &glyphs[mid];
            if (glyphs[mid].codepoint < cp) lo = mid + 1; else hi = mid - 1;
        }
        return nullptr;
    }
    uint8_t coverage(const Glyph& g, int x, int y) const {
        int i = y * g.w + x;
        return (data[g.offset + (i >> 2)] >> ((i & 3) * 2)) & 3;
    }
};

}  // namespace relax
