// Hardware layer: the only code that talks to a panel. One implementation per target
// (src/hal/sticky for the reTerminal Sticky, src/hal/web for the browser simulator).
#pragma once
#include "../core/types.h"

namespace relax {

// How a region reaches the panel.
//   Fast    - 1-bit partial update: quickest, leaves the most ghosting (touch feedback, dock, pill)
//   Quality - grey-level partial update: slower, little ghosting (finished content, page turns)
//   Full    - whole-panel flashing refresh that clears all ghosting
enum class RefreshMode : uint8_t { Fast = 0, Quality = 1, Full = 2 };

inline const char* refreshModeName(RefreshMode m) {
    return m == RefreshMode::Fast ? "fast" : m == RefreshMode::Quality ? "quality" : "full";
}

class DisplayDriver {
public:
    virtual int width() const = 0;
    virtual int height() const = 0;
    // Push `region` of the framebuffer (one byte per pixel, kScreenW wide) to the panel.
    // `reason` is a short static string for logs and the simulator's stats panel.
    virtual void flush(const uint8_t* framebuffer, const Rect& region, RefreshMode mode, const char* reason) = 0;
};

}  // namespace relax
