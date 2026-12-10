#include "status_pill.h"
#include "../gfx/icons.h"
#include "../gen/fonts.h"

namespace relax {

void StatusPill::drawAsleep(Canvas& c, int x, int y, const char* since) {
    float rx = x + 1.75f, ry = y + 1.75f, rw = 108.5f, rh = 30.5f, rr = 15.25f;
    c.fillRoundRect(rx - 3, ry - 3, rw + 6, rh + 6, rr + 3, kPaper);  // white ring
    c.fillRoundRect(rx, ry, rw, rh, rr, kInk);
    // Moon: a white disc with a black disc over its upper right.
    float mx = rx + 22, my = ry + rh / 2, mr = 9;
    c.disc(mx, my, mr, kPaper);
    c.disc(mx + 5, my - 4, 7.5f, kInk);
    int w = Canvas::measure(F17_6, since);
    int tx = (int)(rx + 38 + (rw - 38 - 12 - w) / 2);
    c.text(F17_6, tx, (int)(ry + rh / 2 + 6), since, kPaper);
}

void StatusPill::draw(Canvas& c, int x, int y, const char* text, float battery, bool online) {
    // Geometry from the design: rect at 1.75 inset, 108.5 x 30.5, radius 15.25.
    float rx = x + 1.75f, ry = y + 1.75f, rw = 108.5f, rh = 30.5f, rr = 15.25f;
    c.fillRoundRect(rx - 0.75f, ry - 0.75f, rw + 1.5f, rh + 1.5f, rr + 0.75f, kPaper);  // white backing over photos
    c.dotRoundRectPath(rx, ry, rw, rh, rr, 0.75f, 4.0f, kInk);                          // dotted track
    if (battery > 0) c.strokeRoundRectPath(rx, ry, rw, rh, rr, 3.5f, battery > 1 ? 1 : battery, kInk);

    // Wi-Fi fan (18 x 15) + text, centred as one group with an 8 px gap.
    const int iconW = 18, gap = 8;
    int textW = Canvas::measure(F15_6, text);
    int groupX = x + (kW - (iconW + gap + textW)) / 2;
    float iy = y + (kH - 15) / 2.0f - 0.5f;
    drawIcon(c, Icon::Wifi, (float)groupX, iy, 18.0f, 3.0f, kInk);
    if (!online) {  // a slash with a white edge so it reads over the fan
        c.line(groupX - 1.0f, iy - 2, groupX + 19.0f, iy + 17, 6, kPaper);
        c.line(groupX - 1.0f, iy - 2, groupX + 19.0f, iy + 17, 2.5f, kInk);
    }
    int baseline = y + kH / 2 + 5;
    c.text(F15_6, groupX + iconW + gap, baseline, text, kInk);
}

}  // namespace relax
