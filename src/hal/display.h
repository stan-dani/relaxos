// Hardware layer: the only code that talks to a panel. One implementation per target
// (src/hal/sticky for the reTerminal Sticky, src/hal/web for the browser simulator).
#pragma once
#include "../core/types.h"

namespace relax {

// How an update reaches the panel. This follows what the Sticky's controllers (SSD1677 / SSD2677)
// can do, per Seeed's guides:
//   Partial  - black and white only, no flash; greys in the region come out black or white
//   FullMono - whole screen, black and white, flashes; clears ghosting
//   FullGray - whole screen in 4 grey levels, flashes; the only way to show grey
enum class RefreshMode : uint8_t { Partial = 0, FullMono = 1, FullGray = 2 };

inline const char* refreshModeName(RefreshMode m) {
    return m == RefreshMode::Partial ? "partial" : m == RefreshMode::FullMono ? "full b/w" : "full grey";
}

class DisplayDriver {
public:
    virtual int width() const = 0;
    virtual int height() const = 0;
    // Push `region` of the framebuffer (one byte per pixel, kScreenW wide, values kInk..kPaper).
    // For full modes the region is the whole screen. `reason` is a short static string for logs.
    virtual void flush(const uint8_t* framebuffer, const Rect& region, RefreshMode mode, const char* reason) = 0;
};

}  // namespace relax
