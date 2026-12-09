// Clock app, "Classic" face (full screen, 480 x 800): big time, date, next alarm.
#pragma once
#include "../../gfx/canvas.h"

namespace relax {

struct ClassicFace {
    static void draw(Canvas& c, const Time& t);
    // The region that changes every minute (the time digits). Redrawn with a Quality partial.
    static Rect minuteRegion();
    // The region that changes at midnight (the date line).
    static Rect dayRegion();
};

}  // namespace relax
