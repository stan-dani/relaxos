#include "ui.h"
#include "../core/fmath.h"
#include "../gen/fonts.h"

namespace relax {

int caption(Canvas& c, int x, int baseline, const char* text, uint8_t color) {
    return c.text(F13_6, x, baseline, text, color, 1.4f);
}

void divider(Canvas& c, int x, int y, int w) { c.fillRect(Rect(x, y, w, 2), kInk); }

int textRight(Canvas& c, const Font& f, int right, int baseline, const char* text, uint8_t color) {
    int w = Canvas::measure(f, text);
    c.text(f, right - w, baseline, text, color);
    return w;
}

int textCentre(Canvas& c, const Font& f, int cx, int baseline, const char* text, uint8_t color) {
    int w = Canvas::measure(f, text);
    c.text(f, cx - w / 2, baseline, text, color);
    return w;
}

void checkbox(Canvas& c, float x, float y, float s, bool checked) {
    float r = s * 0.25f;
    if (!checked) { c.strokeRoundRect(x, y, s, s, r, 3, kInk); return; }
    c.fillRoundRect(x, y, s, s, r, kInk);
    float w = s * 0.12f > 3 ? s * 0.12f : 3;
    c.line(x + s * 0.25f, y + s * 0.52f, x + s * 0.43f, y + s * 0.70f, w, kPaper);
    c.line(x + s * 0.43f, y + s * 0.70f, x + s * 0.76f, y + s * 0.32f, w, kPaper);
}

int badge(Canvas& c, int x, int baseline, const char* text) {
    int w = Canvas::measure(F13_6, text, 1.4f) + 20;
    c.fillRoundRect((float)x, (float)(baseline - 18), (float)w, 26, 13, kInk);
    c.text(F13_6, x + 10, baseline, text, kPaper, 1.4f);
    return w;
}

namespace {
void sun(Canvas& c, float cx, float cy, float r, float w) {
    c.ring(cx, cy, r, w, kInk);
    for (int k = 0; k < 8; k++) {
        float a = deg(k * 45.0f);
        c.line(cx + (r + w * 1.6f) * fcos(a), cy + (r + w * 1.6f) * fsin(a), cx + (r + w * 3.6f) * fcos(a),
               cy + (r + w * 3.6f) * fsin(a), w, kInk);
    }
}
// Cloud outline: the shape in black, then the same shape shrunk by the stroke in white, which also
// hides whatever is behind it (the sun in "partly").
void cloud(Canvas& c, float x, float y, float s, float w) {
    for (int pass = 0; pass < 2; pass++) {
        float d = pass ? w : 0;
        uint8_t col = pass ? kPaper : kInk;
        c.fillRoundRect(x + 0.08f * s + d, y + 0.50f * s + d, 0.84f * s - 2 * d, 0.32f * s - 2 * d, 0.16f * s - d, col);
        c.disc(x + 0.36f * s, y + 0.50f * s, 0.20f * s - d, col);
        c.disc(x + 0.60f * s, y + 0.44f * s, 0.24f * s - d, col);
    }
}
}  // namespace

void skyGlyph(Canvas& c, Sky sky, float x, float y, float s) {
    float w = s * 0.065f < 3 ? 3 : s * 0.065f;
    switch (sky) {
        case Sky::Sun: sun(c, x + s / 2, y + s / 2, s * 0.2f, w); break;
        case Sky::Partly:
            sun(c, x + s * 0.34f, y + s * 0.34f, s * 0.14f, w * 0.85f);
            cloud(c, x + s * 0.12f, y + s * 0.12f, s * 0.88f, w);
            break;
        case Sky::Cloud: cloud(c, x, y, s, w); break;
        case Sky::Rain:
            cloud(c, x, y - s * 0.12f, s, w);
            for (int k = 0; k < 3; k++) {
                float dx = x + s * (0.3f + 0.2f * k);
                c.line(dx, y + s * 0.78f, dx - s * 0.06f, y + s * 0.94f, w, kInk);
            }
            break;
    }
}

}  // namespace relax
