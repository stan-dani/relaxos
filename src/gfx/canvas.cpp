#include "canvas.h"
#include "../core/fmath.h"
#include "../core/text.h"

namespace relax {

bool Canvas::mono = true;

void Canvas::clear(uint8_t c) {
    for (int y = 0; y < h_; y++)
        for (int x = 0; x < w_; x++) px_[y * w_ + x] = mono ? shade(x, y, c) : c;
}

void Canvas::fillRect(const Rect& r, uint8_t c) {
    Rect a = r.intersect(clip_);
    for (int y = a.y; y < a.bottom(); y++) {
        uint8_t* row = px_ + y * w_;
        for (int x = a.x; x < a.right(); x++) row[x] = mono ? shade(x, y, c) : c;
    }
}

bool Canvas::insideRoundRect(float px, float py, float x, float y, float w, float h, float r) const {
    if (px < x || py < y || px > x + w || py > y + h) return false;
    if (r <= 0) return true;
    float cx = px < x + r ? x + r : px > x + w - r ? x + w - r : px;
    float cy = py < y + r ? y + r : py > y + h - r ? y + h - r : py;
    float dx = px - cx, dy = py - cy;
    return dx * dx + dy * dy <= r * r;
}

void Canvas::fillRoundRect(float x, float y, float w, float h, float r, uint8_t c) {
    int x0 = (int)ffloor(x), y0 = (int)ffloor(y), x1 = (int)fceil(x + w), y1 = (int)fceil(y + h);
    for (int py = y0; py < y1; py++)
        for (int px = x0; px < x1; px++)
            if (insideRoundRect(px + 0.5f, py + 0.5f, x, y, w, h, r)) plot(px, py, c);
}

void Canvas::strokeRoundRect(float x, float y, float w, float h, float r, float width, uint8_t c) {
    float hw = width / 2;
    float ix = x + hw, iy = y + hw, iw = w - width, ih = h - width, ir = r - hw > 0 ? r - hw : 0;
    float ox = x - hw, oy = y - hw, ow = w + width, oh = h + width, orr = r + hw;
    int x0 = (int)ffloor(ox), y0 = (int)ffloor(oy), x1 = (int)fceil(ox + ow), y1 = (int)fceil(oy + oh);
    for (int py = y0; py < y1; py++)
        for (int px = x0; px < x1; px++) {
            float cx = px + 0.5f, cy = py + 0.5f;
            if (insideRoundRect(cx, cy, ox, oy, ow, oh, orr) && !insideRoundRect(cx, cy, ix, iy, iw, ih, ir)) plot(px, py, c);
        }
}

void Canvas::disc(float cx, float cy, float r, uint8_t c) {
    int x0 = (int)ffloor(cx - r), x1 = (int)fceil(cx + r), y0 = (int)ffloor(cy - r), y1 = (int)fceil(cy + r);
    for (int py = y0; py <= y1; py++)
        for (int px = x0; px <= x1; px++) {
            float dx = px + 0.5f - cx, dy = py + 0.5f - cy;
            if (dx * dx + dy * dy <= r * r) plot(px, py, c);
        }
}

void Canvas::line(float x0, float y0, float x1, float y1, float width, uint8_t c) {
    float dx = x1 - x0, dy = y1 - y0;
    float len = fsqrt(dx * dx + dy * dy);
    int steps = (int)(len * 2) + 1;
    for (int i = 0; i <= steps; i++) {
        float t = (float)i / steps;
        disc(x0 + dx * t, y0 + dy * t, width / 2, c);
    }
}

void Canvas::arc(float cx, float cy, float r, float fromDeg, float toDeg, float width, uint8_t c) {
    float span = toDeg - fromDeg;
    int steps = (int)(fabsf_(span) / 360.0f * 2 * kPi * r * 2) + 2;
    for (int i = 0; i <= steps; i++) {
        float a = deg(fromDeg + span * i / steps);
        disc(cx + r * fcos(a), cy + r * fsin(a), width / 2, c);
    }
}

void Canvas::ring(float cx, float cy, float r, float width, uint8_t c) {
    float ro = r + width / 2, ri = r - width / 2;
    int x0 = (int)ffloor(cx - ro), x1 = (int)fceil(cx + ro), y0 = (int)ffloor(cy - ro), y1 = (int)fceil(cy + ro);
    for (int py = y0; py <= y1; py++)
        for (int px = x0; px <= x1; px++) {
            float dx = px + 0.5f - cx, dy = py + 0.5f - cy, d2 = dx * dx + dy * dy;
            if (d2 <= ro * ro && d2 >= ri * ri) plot(px, py, c);
        }
}

float Canvas::pathLength(float w, float h, float r) const {
    return 2 * (w - 2 * r) + 2 * (h - 2 * r) + 2 * kPi * r;
}

// Point at distance s along the outline: top edge (left to right), top-right corner, right edge,
// bottom-right corner, bottom edge (right to left), bottom-left corner, left edge, top-left corner.
void Canvas::pathPoint(float x, float y, float w, float h, float r, float s, float& ox, float& oy) const {
    float top = w - 2 * r, side = h - 2 * r, quarter = kPi * r / 2;
    float segs[8] = {top, quarter, side, quarter, top, quarter, side, quarter};
    int i = 0;
    while (i < 7 && s > segs[i]) { s -= segs[i]; i++; }
    float t = segs[i] > 0 ? s / segs[i] : 0;
    switch (i) {
        case 0: ox = x + r + top * t; oy = y; break;
        case 1: { float a = deg(-90 + 90 * t); ox = x + w - r + r * fcos(a); oy = y + r + r * fsin(a); break; }
        case 2: ox = x + w; oy = y + r + side * t; break;
        case 3: { float a = deg(90 * t); ox = x + w - r + r * fcos(a); oy = y + h - r + r * fsin(a); break; }
        case 4: ox = x + w - r - top * t; oy = y + h; break;
        case 5: { float a = deg(90 + 90 * t); ox = x + r + r * fcos(a); oy = y + h - r + r * fsin(a); break; }
        case 6: ox = x; oy = y + h - r - side * t; break;
        default: { float a = deg(180 + 90 * t); ox = x + r + r * fcos(a); oy = y + r + r * fsin(a); break; }
    }
}

void Canvas::strokeRoundRectPath(float x, float y, float w, float h, float r, float width, float fraction, uint8_t c) {
    float total = pathLength(w, h, r) * fraction;
    for (float s = 0; s <= total; s += 0.5f) {
        float px, py;
        pathPoint(x, y, w, h, r, s, px, py);
        disc(px, py, width / 2, c);
    }
}

void Canvas::dotRoundRectPath(float x, float y, float w, float h, float r, float dotRadius, float step, uint8_t c) {
    float total = pathLength(w, h, r);
    for (float s = 0; s < total; s += step) {
        float px, py;
        pathPoint(x, y, w, h, r, s, px, py);
        disc(px, py, dotRadius, c);
    }
}

int Canvas::measure(const Font& f, const char* s, float tracking) {
    float pen = 0;
    int n = 0;
    while (*s) {
        const Glyph* g = f.find(nextCodepoint(s));
        if (!g) continue;
        pen += g->advance + tracking;
        n++;
    }
    if (n) pen -= tracking;
    return (int)(pen + 0.5f);
}

int Canvas::text(const Font& f, int x, int baseline, const char* s, uint8_t c, float tracking) {
    if (f.size < greekBelow_) {
        int w = measure(f, s, tracking);
        int h = f.size * 2 / 5 > 2 ? f.size * 2 / 5 : 2;
        fillRect(Rect(x, baseline - f.size * 3 / 5, w, h), c == kPaper ? kPaper : kInk);
        return w;
    }
    float pen = (float)x;
    while (*s) {
        const Glyph* g = f.find(nextCodepoint(s));
        if (!g) continue;
        int gx = (int)(pen + 0.5f) + g->left, gy = baseline + g->top;
        for (int y = 0; y < g->h; y++)
            for (int xx = 0; xx < g->w; xx++) {
                uint8_t a = f.coverage(*g, xx, y);
                if (!a) continue;
                int px = gx + xx, py = gy + y;
                if (!clip_.contains(px, py)) continue;
                uint8_t& dst = px_[py * w_ + px];
                if (mono) { if (a >= 2) dst = c == kPaper ? kPaper : kInk; }
                else dst = a == 3 ? c : snap(dst + (c - dst) * a / 3);
            }
        pen += g->advance + tracking;
    }
    return (int)(pen + 0.5f) - x;
}

}  // namespace relax
