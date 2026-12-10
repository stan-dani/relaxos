// The status pill: one icon for Wi-Fi, battery and time, floating top right over every app.
// Its outline doubles as the battery bar (a thick stroke round `battery` of the way, dotted track
// for the rest); inside sit the Wi-Fi fan and the time, or the battery % in the Clock app.
#pragma once
#include "../gfx/canvas.h"
#include "../core/types.h"

namespace relax {

struct StatusPill {
    static constexpr int kW = 112, kH = 34;
    static constexpr int kRight = 28, kTop = 22;  // margins from the screen's top-right corner

    static Rect bounds(int screenW) { return Rect(screenW - kRight - kW, kTop, kW, kH); }
    // `online` false crosses out the Wi-Fi fan.
    static void draw(Canvas& c, int x, int y, const char* text, float battery /* 0..1 */, bool online = true);
    // Asleep: a black pill with a white moon and the time it fell asleep ("20:36"), in a white ring
    // so it reads over dark pictures too. Wi-Fi, battery and the time are not live then.
    // `since` is "20:36\n10.12.26" (time, then date), as `formatAsleep` writes it.
    // Same outer size as the awake pill (kW x kH).
    static void drawAsleep(Canvas& c, int x, int y, const char* since);
    static void formatAsleep(char out[24], const Time& t);
};

}  // namespace relax
