#include "icons.h"

namespace relax {

namespace {
struct Pen {
    Canvas& c;
    float x, y, s, w;
    uint8_t color;
    void line(float x0, float y0, float x1, float y1) { c.line(x + x0 * s, y + y0 * s, x + x1 * s, y + y1 * s, w, color); }
    void arc(float cx, float cy, float r, float a0, float a1) { c.arc(x + cx * s, y + cy * s, r * s, a0, a1, w, color); }
    void dot(float cx, float cy, float r) { c.disc(x + cx * s, y + cy * s, r * s, color); }
};
}  // namespace

void drawIcon(Canvas& c, Icon icon, float x, float y, float size, float stroke, uint8_t color) {
    float s = size / 24.0f;
    Pen p{c, x, y, s, stroke * s, color};
    switch (icon) {
        case Icon::Bell:  // M6 16V11a6 6 0 0 1 12 0v5l1.5 2h-15z  +  M10 20.5a2 2 0 0 0 4 0
            p.line(6, 16, 6, 11);
            p.arc(12, 11, 6, 180, 360);
            p.line(18, 11, 18, 16);
            p.line(18, 16, 19.5, 18);
            p.line(19.5, 18, 4.5, 18);
            p.line(4.5, 18, 6, 16);
            p.arc(12, 20.5, 2, 180, 0);
            break;
        case Icon::Wifi:  // the status pill's fan, on a 24 x 20 box: two arcs and a dot
            p.arc(12, 18.98f, 13, -135, -45);
            p.arc(12, 18.95f, 7.6f, -135, -45);
            p.dot(12, 17.4f, 2.2f);
            break;
    }
}

}  // namespace relax
