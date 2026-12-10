// The overlay dock: drawn over the left edge of the current app, never resizing it.
// Opens with a swipe in from the left edge or with button 2.
#pragma once
#include "app.h"

namespace relax {

struct Dock {
    // Sized for a thumb: the panel is ~235 px per inch, so a 126 x 110 px cell is about 14 x 12 mm.
    static constexpr int kW = 150;       // panel width
    static constexpr int kShadow = 8;    // dither strip beside it
    static constexpr int kCellW = 126, kCellH = 110, kGap = 8;
    static constexpr int kIcon = 56;

    // The strip a show/hide touches (panel + shadow), for a partial refresh.
    static Rect region() { return Rect(0, 0, kW + kShadow, kScreenH); }
    // Up to 6 apps get the full cell; more share the height (8 apps: 87 px, still about 9 mm).
    static int cellH(int count) {
        if (count <= 6) return kCellH;
        int h = (kScreenH - 48 - (count - 1) * kGap) / count;
        return h < kCellH ? h : kCellH;
    }
    static Rect cell(int i, int count) {
        int h = cellH(count);
        int total = count * h + (count - 1) * kGap;
        int y0 = (kScreenH - total) / 2;
        return Rect((kW - 3 - kCellW) / 2, y0 + i * (h + kGap), kCellW, h);
    }
    // The app whose row is nearest to (x, y): anywhere on the dock panel counts, gaps included,
    // so a thumb never misses. -1 when the touch is outside the panel.
    static int hit(int x, int y, int count) {
        if (x < 0 || x >= kW + kShadow || count <= 0) return -1;
        int best = 0, bestDist = 1 << 30;
        for (int i = 0; i < count; i++) {
            Rect r = cell(i, count);
            int cy = r.y + r.h / 2, d = y > cy ? y - cy : cy - y;
            if (d < bestDist) { bestDist = d; best = i; }
        }
        return best;
    }
    // `current` = the open app (filled), `focus` = where the buttons point (outlined), -1 for none.
    static void draw(Canvas& c, App* const* apps, int count, int current, int focus);
};

}  // namespace relax
