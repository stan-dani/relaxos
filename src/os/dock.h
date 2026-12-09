// The overlay dock: drawn over the left edge of the current app, never resizing it.
// Opens with a swipe in from the left edge or a long press on UP.
#pragma once
#include "app.h"

namespace relax {

struct Dock {
    static constexpr int kW = 92;        // panel width
    static constexpr int kShadow = 8;    // dither strip beside it
    static constexpr int kCell = 64, kGap = 10;

    // The strip a show/hide touches (panel + shadow), for a partial refresh.
    static Rect region() { return Rect(0, 0, kW + kShadow, kScreenH); }
    static Rect cell(int i, int count) {
        int total = count * kCell + (count - 1) * kGap;
        int y0 = (kScreenH - total) / 2;
        return Rect((kW - 3 - kCell) / 2, y0 + i * (kCell + kGap), kCell, kCell);
    }
    // Index of the cell at (x, y), or -1.
    static int hit(int x, int y, int count) {
        for (int i = 0; i < count; i++)
            if (cell(i, count).contains(x, y)) return i;
        return -1;
    }
    // `current` = the open app (filled), `focus` = where the buttons point (outlined), -1 for none.
    static void draw(Canvas& c, App* const* apps, int count, int current, int focus);
};

}  // namespace relax
