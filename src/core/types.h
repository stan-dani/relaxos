// RelaxOS core types. No STL and no heap: the same code builds for the ESP32-S3 and WebAssembly.
#pragma once
#include <stdint.h>

namespace relax {

// Screen geometry (portrait, as held like a phone).
constexpr int kScreenW = 480;
constexpr int kScreenH = 800;

// The panel shows four grey levels; the framebuffer stores one byte per pixel, always one of these.
constexpr uint8_t kInk = 0;      // black
constexpr uint8_t kDim = 85;     // secondary text (#6b6b6b in the designs)
constexpr uint8_t kSoft = 170;   // hairlines (#dcdcdc in the designs)
constexpr uint8_t kPaper = 255;  // white

inline int imin(int a, int b) { return a < b ? a : b; }
inline int imax(int a, int b) { return a > b ? a : b; }

struct Rect {
    int x = 0, y = 0, w = 0, h = 0;
    constexpr Rect() {}
    constexpr Rect(int x_, int y_, int w_, int h_) : x(x_), y(y_), w(w_), h(h_) {}
    bool empty() const { return w <= 0 || h <= 0; }
    int area() const { return empty() ? 0 : w * h; }
    int right() const { return x + w; }
    int bottom() const { return y + h; }
    bool contains(int px, int py) const { return px >= x && py >= y && px < x + w && py < y + h; }
    Rect unite(const Rect& o) const {
        if (empty()) return o;
        if (o.empty()) return *this;
        int x0 = imin(x, o.x), y0 = imin(y, o.y);
        return Rect(x0, y0, imax(right(), o.right()) - x0, imax(bottom(), o.bottom()) - y0);
    }
    Rect intersect(const Rect& o) const {
        int x0 = imax(x, o.x), y0 = imax(y, o.y);
        int x1 = imin(right(), o.right()), y1 = imin(bottom(), o.bottom());
        return Rect(x0, y0, imax(0, x1 - x0), imax(0, y1 - y0));
    }
    bool operator==(const Rect& o) const { return x == o.x && y == o.y && w == o.w && h == o.h; }
};

// Local wall-clock time, set by the platform (NTP on the device, the PC clock in the simulator).
struct Time {
    int hour = 0, minute = 0, second = 0;
    int weekday = 0;  // 0 = Sunday
    int day = 1, month = 1, year = 2026;
};

}  // namespace relax
