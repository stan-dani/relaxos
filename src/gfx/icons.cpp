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
    void ring(float cx, float cy, float r) { c.ring(x + cx * s, y + cy * s, r * s, w, color); }
    // Outline of a rounded rectangle, as four lines and four quarter arcs.
    void roundRect(float rx, float ry, float rw, float rh, float r) {
        line(rx + r, ry, rx + rw - r, ry);
        line(rx + rw, ry + r, rx + rw, ry + rh - r);
        line(rx + rw - r, ry + rh, rx + r, ry + rh);
        line(rx, ry + rh - r, rx, ry + r);
        arc(rx + rw - r, ry + r, r, -90, 0);
        arc(rx + rw - r, ry + rh - r, r, 0, 90);
        arc(rx + r, ry + rh - r, r, 90, 180);
        arc(rx + r, ry + r, r, 180, 270);
    }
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
            p.line(18, 16, 19.5f, 18);
            p.line(19.5f, 18, 4.5f, 18);
            p.line(4.5f, 18, 6, 16);
            p.arc(12, 20.5f, 2, 180, 0);
            break;
        case Icon::Wifi:  // the status pill's fan, on a 24 x 20 box: two arcs and a dot
            p.arc(12, 18.98f, 13, -135, -45);
            p.arc(12, 18.95f, 7.6f, -135, -45);
            p.dot(12, 17.4f, 2.2f);
            break;
        case Icon::Clock:  // circle r9, hands to 12 and to the right
            p.ring(12, 12, 9);
            p.line(12, 7, 12, 12);
            p.line(12, 12, 15.5f, 14);
            break;
        case Icon::Photos:  // frame, mountain line, sun
            p.roundRect(3, 5, 18, 14, 2);
            p.line(3, 17, 9, 11);
            p.line(9, 11, 13, 15);
            p.line(13, 15, 16, 12);
            p.line(16, 12, 21, 17);
            p.ring(16, 9, 1.5f);
            break;
        case Icon::Notes:  // sticky note with a folded corner and two lines
            p.line(14, 20, 5, 20);
            p.line(4, 19, 4, 5);
            p.line(5, 4, 19, 4);
            p.line(20, 5, 20, 14);
            p.arc(5, 19, 1, 90, 180);
            p.arc(5, 5, 1, 180, 270);
            p.arc(19, 5, 1, 270, 360);
            p.line(20, 14, 14, 20);
            p.line(14, 20, 14, 15);
            p.line(14, 15, 15, 14);
            p.line(15, 14, 20, 14);
            p.line(8, 9, 16, 9);
            p.line(8, 13, 12, 13);
            break;
        case Icon::Todo:  // two ticks with lines
            p.line(4, 7, 6, 9);
            p.line(6, 9, 9.5f, 5);
            p.line(12.5f, 7, 20, 7);
            p.line(4, 16, 6, 18);
            p.line(6, 18, 9.5f, 14);
            p.line(12.5f, 16, 20, 16);
            break;
        case Icon::Calendar:  // M3.5 5h17v15.5h-17z, a header line, two rings, three days
            p.roundRect(3.5f, 5, 17, 15.5f, 2);
            p.line(3.5f, 10, 20.5f, 10);
            p.line(8, 3, 8, 7);
            p.line(16, 3, 16, 7);
            p.line(8, 14, 10, 14);
            p.line(14, 14, 16, 14);
            p.line(8, 17.5f, 10, 17.5f);
            break;
        case Icon::Weather:  // sun peeking over a cloud
            p.line(8, 3, 8, 4.5f);
            p.line(3.8f, 4.8f, 4.8f, 5.8f);
            p.line(2, 9, 3.5f, 9);
            p.line(12.2f, 4.8f, 11.2f, 5.8f);
            p.arc(8.5f, 9.5f, 3.5f, 150, 300);
            p.line(9, 20, 17, 20);
            p.arc(17, 16, 4, -90, 90);
            p.arc(12.2f, 14.6f, 5.4f, 190, 330);
            p.arc(9, 17, 3, 90, 200);
            break;
        case Icon::Book:  // an open book: two pages meeting at the spine
            p.line(12, 6.5f, 12, 20);
            p.line(12, 6.5f, 9, 5);
            p.line(9, 5, 3, 5);
            p.line(3, 5, 3, 18);
            p.line(3, 18, 9, 18);
            p.line(9, 18, 12, 20);
            p.line(12, 6.5f, 15, 5);
            p.line(15, 5, 21, 5);
            p.line(21, 5, 21, 18);
            p.line(21, 18, 15, 18);
            p.line(15, 18, 12, 20);
            break;
        case Icon::Games:  // a die showing five
            p.roundRect(4, 4, 16, 16, 3);
            p.dot(8.5f, 8.5f, 1.6f);
            p.dot(15.5f, 8.5f, 1.6f);
            p.dot(12, 12, 1.6f);
            p.dot(8.5f, 15.5f, 1.6f);
            p.dot(15.5f, 15.5f, 1.6f);
            break;
        case Icon::Wall:  // tiles: one wide on top, two below
            p.roundRect(3, 3, 18, 7, 2);
            p.roundRect(3, 13, 7.5f, 8, 2);
            p.roundRect(13.5f, 13, 7.5f, 8, 2);
            break;
        case Icon::Drift:  // a sun over hills, water below
            p.ring(16.5f, 6.5f, 2.8f);
            p.line(2, 15, 8, 9);
            p.line(8, 9, 12, 13);
            p.line(12, 13, 15, 10.5f);
            p.line(15, 10.5f, 22, 15);
            p.line(2, 18.5f, 22, 18.5f);
            p.line(6, 21.5f, 18, 21.5f);
            break;
    }
}

}  // namespace relax
