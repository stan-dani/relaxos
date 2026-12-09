// Drawing pieces shared by the apps. Everything is solid black and white with strokes of 2 px or
// more: the Sticky's panel streaks along single-pixel patterns (see docs/PLAN.md).
#pragma once
#include "../gfx/canvas.h"

namespace relax {

constexpr int kMargin = 28;
constexpr int kContentW = kScreenW - 2 * kMargin;
constexpr int kTop = 96;  // first caption baseline in a full view (the status pill sits above)

// Small upper-case label, letter-spaced.
int caption(Canvas& c, int x, int baseline, const char* text, uint8_t color = kInk);
// Horizontal divider, 2 px.
void divider(Canvas& c, int x, int y, int w);
// Text right-aligned to `right`.
int textRight(Canvas& c, const Font& f, int right, int baseline, const char* text, uint8_t color = kInk);
// Text centred on `cx`.
int textCentre(Canvas& c, const Font& f, int cx, int baseline, const char* text, uint8_t color = kInk);
// Rounded checkbox, `size` px; checked = filled with a white tick.
void checkbox(Canvas& c, float x, float y, float size, bool checked);
// Black rounded badge with white upper-case text; returns its width.
int badge(Canvas& c, int x, int baseline, const char* text);

enum class Sky { Sun, Partly, Cloud, Rain };
// Weather glyph in a size x size box at (x, y).
void skyGlyph(Canvas& c, Sky sky, float x, float y, float size);

}  // namespace relax
