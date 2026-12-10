#include "status_pill.h"
#include "../gfx/icons.h"
#include "../gen/fonts.h"

namespace relax {

void StatusPill::formatAsleep(char out[24], const Time& t) {
    auto two = [](char* p, int v) { p[0] = (char)('0' + v / 10 % 10); p[1] = (char)('0' + v % 10); };
    two(out, t.hour); out[2] = ':'; two(out + 3, t.minute); out[5] = '\n';
    two(out + 6, t.day); out[8] = '.'; two(out + 9, t.month); out[11] = '.';
    two(out + 12, t.year % 100); out[14] = 0;
}

void StatusPill::drawAsleep(Canvas& c, int x, int y, const char* since) {
    // The same outer size as the awake pill (its 3.5 px outline reaches kW x kH): a 2 px white
    // ring round a black pill, so it reads over dark pictures too.
    c.fillRoundRect((float)x, (float)y, (float)kW, (float)kH, kH / 2.0f, kPaper);
    float rx = x + 2.0f, ry = y + 2.0f, rw = kW - 4.0f, rh = kH - 4.0f, rr = rh / 2;
    c.fillRoundRect(rx, ry, rw, rh, rr, kInk);
    // Moon: a white disc with a black disc over its upper right.
    float mx = rx + 17, my = ry + rh / 2, mr = 8;
    c.disc(mx, my, mr, kPaper);
    c.disc(mx + 4.5f, my - 3.5f, 6.5f, kInk);
    // Time on top, the date under it, centred in the space right of the moon.
    char line[24];
    const char* nl = since;
    while (*nl && *nl != '\n') nl++;
    int n = (int)(nl - since) < 23 ? (int)(nl - since) : 23;
    for (int i = 0; i < n; i++) line[i] = since[i];
    line[n] = 0;
    float left = rx + 29, right = rx + rw - 8, mid = (left + right) / 2;
    if (*nl) {
        c.text(F15_6, (int)(mid - Canvas::measure(F15_6, line) / 2.0f), (int)(ry + 13), line, kPaper);
        c.text(F13_6, (int)(mid - Canvas::measure(F13_6, nl + 1) / 2.0f), (int)(ry + 26), nl + 1, kPaper);
    } else {
        c.text(F17_6, (int)(mid - Canvas::measure(F17_6, line) / 2.0f), (int)(ry + rh / 2 + 6), line, kPaper);
    }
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
