#include "dock.h"

namespace relax {

void Dock::draw(Canvas& c, App* const* apps, int count, int current, int focus) {
    c.fillRect(Rect(0, 0, kW, kScreenH), kPaper);
    c.fillRect(Rect(kW - 3, 0, 3, kScreenH), kInk);
    // Dither shadow: a 50% checkerboard, which a black-and-white partial refresh shows exactly.
    for (int y = 0; y < kScreenH; y++)
        for (int x = kW; x < kW + kShadow; x++)
            c.plot(x, y, ((x / 2 + y / 2) & 1) ? kInk : kPaper);
    for (int i = 0; i < count; i++) {
        Rect r = cell(i, count);
        bool on = i == current;
        if (on) c.fillRoundRect((float)r.x, (float)r.y, (float)r.w, (float)r.h, 20, kInk);
        else if (i == focus) c.strokeRoundRect(r.x + 2.0f, r.y + 2.0f, r.w - 4.0f, r.h - 4.0f, 18, 4, kInk);
        drawIcon(c, apps[i]->icon(), r.x + (r.w - kIcon) / 2.0f, r.y + (r.h - kIcon) / 2.0f, kIcon, 2, on ? kPaper : kInk);
    }
}

}  // namespace relax
