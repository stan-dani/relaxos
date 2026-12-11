// The overlay dock: drawn over the left edge of the current app, never resizing it.
// Opens with a swipe in from the left edge or with button 2.
#pragma once
#include "app.h"

namespace relax {

struct Dock {
    // Sized for a thumb: the panel is ~235 px per inch, so a 126 x 87 px cell is about 14 x 9 mm.
    // Up to 8 apps sit in one column, as before; each further 8 add a column to the right, and the
    // third column makes the dock the whole screen (24 apps).
    static constexpr int kColW = 150;    // width of the one-column dock
    static constexpr int kStep = 134;    // each further column: a cell plus the gap
    static constexpr int kShadow = 8;    // white strip beside it
    static constexpr int kCellW = 126, kCellH = 110, kGap = 8;
    static constexpr int kIcon = 56;
    static constexpr int kPerColumn = 8, kMaxColumns = 3;

    static int columns(int count) {
        int c = (count + kPerColumn - 1) / kPerColumn;
        return c < 1 ? 1 : (c > kMaxColumns ? kMaxColumns : c);
    }
    static bool fullScreen(int count) { return columns(count) >= kMaxColumns; }
    // Panel width, its right border included.
    static int width(int count) { return fullScreen(count) ? kScreenW : kColW + (columns(count) - 1) * kStep; }
    // The strip a show/hide touches (panel + white strip), for a partial refresh.
    static Rect region(int count) {
        int w = width(count) + (fullScreen(count) ? 0 : kShadow);
        return Rect(0, 0, w > kScreenW ? kScreenW : w, kScreenH);
    }
    // Rows in a column: up to 6 get the full cell height, 7-8 share it (8: 87 px, about 9 mm).
    static int rows(int count) { return count < kPerColumn ? count : kPerColumn; }
    static int cellH(int count) {
        int n = rows(count);
        if (n <= 6) return kCellH;
        int h = (kScreenH - 48 - (n - 1) * kGap) / n;
        return h < kCellH ? h : kCellH;
    }
    static Rect cell(int i, int count) {
        int n = rows(count), h = cellH(count);
        int total = n * h + (n - 1) * kGap;
        int y0 = (kScreenH - total) / 2;
        int col = i / kPerColumn, row = i % kPerColumn;
        int x0 = (kColW - 3 - kCellW) / 2;
        if (fullScreen(count)) x0 = (kScreenW - (kMaxColumns * kCellW + (kMaxColumns - 1) * kGap)) / 2;
        return Rect(x0 + col * kStep, y0 + row * (h + kGap), kCellW, h);
    }
    // The app nearest to (x, y): anywhere on the dock panel counts, gaps included, so a thumb
    // never misses. -1 when the touch is outside the panel or on an empty slot.
    static int hit(int x, int y, int count) {
        if (x < 0 || x >= region(count).w || count <= 0) return -1;
        int best = -1, bestDist = 1 << 30;
        for (int i = 0; i < count; i++) {
            Rect r = cell(i, count);
            int cx = r.x + r.w / 2, cy = r.y + r.h / 2;
            int dx = x > cx ? x - cx : cx - x, dy = y > cy ? y - cy : cy - y;
            if (dx > r.w / 2 + kGap) continue;  // another column
            if (dy < bestDist) { bestDist = dy; best = i; }
        }
        return best;
    }
    // `current` = the open app (filled), `focus` = where the buttons point (outlined), -1 for none.
    static void draw(Canvas& c, App* const* apps, int count, int current, int focus);
};

}  // namespace relax
