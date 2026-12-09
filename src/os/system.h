// Phase 1 system shell: owns the framebuffer and the RefreshManager, shows the Clock "Classic"
// face with the status pill, and turns time changes into the smallest refresh that covers them.
// Phase 2 replaces the fixed screen with the AppManager.
#pragma once
#include "../gfx/canvas.h"
#include "refresh_manager.h"

namespace relax {

enum class InputKind : uint8_t { None, TouchDown, TouchMove, TouchUp, ButtonDown, ButtonUp };

struct InputRecord {
    InputKind kind = InputKind::None;
    int x = 0, y = 0;  // touch position; for buttons x = button number (1-3, left to right)
};

class System {
public:
    // `framebuffer` holds kScreenW * kScreenH bytes (PSRAM on the device).
    void begin(DisplayDriver& display, uint8_t* framebuffer);
    void setTime(const Time& t);
    void setBattery(float level);  // 0..1
    void forceFull(const char* reason);
    void onInput(InputKind kind, int x, int y);  // phase 1 records input; phase 2 routes it

    // Draw and push whatever is pending. Returns true if the panel was updated.
    bool step();

    const uint8_t* framebuffer() const { return fb_; }
    const RefreshManager& refresh() const { return refresh_; }
    const InputRecord& lastInput() const { return lastInput_; }

private:
    void render();

    uint8_t* fb_ = nullptr;
    Canvas canvas_;
    RefreshManager refresh_;
    DisplayDriver* display_ = nullptr;
    Time now_;
    bool hasTime_ = false;
    float battery_ = 0.82f;
    InputRecord lastInput_;
};

}  // namespace relax
