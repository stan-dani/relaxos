#include "planned_app.h"
#include "../core/text.h"
#include "../gen/fonts.h"

namespace relax {

void PlannedApp::drawItem(Canvas& c, int i, const Time&) const {
    // Big app icon, the design's name, and where it stands.
    drawIcon(c, spec_.icon, 32, 200, 120, 1.6f, kInk);
    c.text(F38_7, 32, 380, spec_.items[i], kInk, -0.02f * 38);
    TextBuf<48> line;
    line.add(spec_.name).add(" · design ").num(i + 1).add(" of ").num(spec_.count);
    c.text(F16_4, 32, 416, line.c_str(), kDim);
    c.text(F16_4, 32, 446, "Designed on the canvas, built in phase 3.", kDim);
    c.text(F16_4, 32, 476, "Swipe, or press button 3 for the next one.", kDim);
}

}  // namespace relax
