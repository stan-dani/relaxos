// Renderer: draws into an 8-bit framebuffer.
// Black-and-white mode (the default, `Canvas::mono`): the framebuffer only holds black (0) and
// white (255). The Sticky's fast partial refresh is black and white, and a partial refresh after a
// grey one scrambles the panel, so the UI never uses real grey. The two greys become dot patterns:
// kDim = 3 of 4 pixels black, kSoft = 1 of 4 black. Text is solid: coverage of half or more draws
// the pixel, in black (or white for kPaper text).
// Grey mode (mono = false): the four panel grey levels, text blended and snapped to them.
#pragma once
#include "../core/types.h"
#include "font.h"

namespace relax {

class Canvas {
public:
    Canvas() {}
    Canvas(uint8_t* pixels, int width, int height) : px_(pixels), w_(width), h_(height), clip_(0, 0, width, height) {}

    int width() const { return w_; }
    int height() const { return h_; }
    uint8_t* pixels() { return px_; }
    void setClip(const Rect& r) { clip_ = r.intersect(Rect(0, 0, w_, h_)); }
    void resetClip() { clip_ = Rect(0, 0, w_, h_); }
    const Rect& clip() const { return clip_; }

    void clear(uint8_t c);
    void fillRect(const Rect& r, uint8_t c);
    void plot(int x, int y, uint8_t c) {
        if (clip_.contains(x, y)) px_[y * w_ + x] = mono ? shade(x, y, c) : c;
    }
    // The colour a pixel gets in black-and-white mode: greys become fixed dot patterns.
    static uint8_t shade(int x, int y, uint8_t c) {
        if (c == kInk || c == kPaper) return c;
        bool corner = !(x & 1) && !(y & 1);  // one pixel in every 2x2 block
        if (c == kDim) return corner ? kPaper : kInk;
        if (c == kSoft) return corner ? kInk : kPaper;
        return c < 128 ? kInk : kPaper;
    }
    static bool mono;
    uint8_t get(int x, int y) const { return px_[y * w_ + x]; }

    // Rounded rectangles; float geometry so the designs' half-pixel values carry over.
    void fillRoundRect(float x, float y, float w, float h, float r, uint8_t c);
    void strokeRoundRect(float x, float y, float w, float h, float r, float width, uint8_t c);

    // Strokes are drawn by stamping discs, which gives round caps and joins like the SVG designs.
    void disc(float cx, float cy, float r, uint8_t c);
    void line(float x0, float y0, float x1, float y1, float width, uint8_t c);
    void arc(float cx, float cy, float r, float fromDeg, float toDeg, float width, uint8_t c);  // 0° = right, 90° = down
    void ring(float cx, float cy, float r, float width, uint8_t c);
    // Filled polygon (even-odd), points as x0, y0, x1, y1, ... (at most 64 points).
    void fillPolygon(const float* xy, int points, uint8_t c);

    // A stroke that runs along a rounded rectangle's outline, starting after the top-left corner and
    // going clockwise (the SVG path order), for `fraction` (0..1) of the way round.
    void strokeRoundRectPath(float x, float y, float w, float h, float r, float width, float fraction, uint8_t c);
    // The same outline as small dots every `step` pixels: a dotted track.
    void dotRoundRectPath(float x, float y, float w, float h, float r, float dotRadius, float step, uint8_t c);

    // Text on a baseline. `tracking` adds pixels between letters (negative = tighter). Returns the width.
    int text(const Font& f, int x, int baseline, const char* utf8, uint8_t c, float tracking = 0);
    // Text in fonts smaller than this is drawn as a solid bar of the same width ("greeking").
    // Used for thumbnails: shrunk small text becomes a mesh of single pixels that the panel streaks.
    void setGreekBelow(int px) { greekBelow_ = px; }
    // Text broken into lines at spaces to fit `width`; returns the number of lines drawn.
    int textWrapped(const Font& f, int x, int baseline, int width, int lineHeight, const char* utf8, uint8_t c,
                    int maxLines = 20);
    static int measure(const Font& f, const char* utf8, float tracking = 0);

private:
    static uint8_t snap(int v) { return (uint8_t)(((v < 0 ? 0 : v > 255 ? 255 : v) + 42) / 85 * 85); }
    bool insideRoundRect(float px, float py, float x, float y, float w, float h, float r) const;
    float pathLength(float w, float h, float r) const;
    void pathPoint(float x, float y, float w, float h, float r, float s, float& ox, float& oy) const;

    uint8_t* px_ = nullptr;
    int w_ = 0, h_ = 0;
    Rect clip_;
    int greekBelow_ = 0;
};

}  // namespace relax
