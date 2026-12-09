// The OS owns the panel. Code marks regions dirty with the quality it needs; the RefreshManager
// merges them into one window, aligns it for the controller, and decides when a full refresh is due.
#pragma once
#include "../hal/display.h"

namespace relax {

class RefreshManager {
public:
    struct Policy {
        int maxPartialsBeforeFull = 20;     // classic "full refresh every N updates"
        float ghostBudgetScreens = 6.0f;    // accumulated ghosting allowed, in whole-screen equivalents
        float fastGhostWeight = 1.0f;       // ghosting per pixel of a Fast update
        float qualityGhostWeight = 0.25f;   // Quality updates ghost less
        int alignX = 8;                     // controllers address whole bytes of 8 pixels horizontally
    };

    RefreshManager() {}
    explicit RefreshManager(const Policy& p) : policy_(p) {}

    void begin(int screenW, int screenH) { screenW_ = screenW; screenH_ = screenH; }

    // Mark a region for the next commit. The merged window uses the best quality anyone asked for.
    void invalidate(const Rect& r, RefreshMode mode, const char* reason);
    void requestFull(const char* reason);

    bool pending() const { return full_ || !dirty_.empty(); }
    Rect pendingRegion() const { return full_ ? screen() : dirty_; }

    // Push pending changes to the panel. Returns true if anything was flushed.
    bool commit(DisplayDriver& display, const uint8_t* framebuffer);

    // Stats (shown in the simulator).
    float ghost() const { return ghost_; }                 // estimate, in screen equivalents
    float ghostBudget() const { return policy_.ghostBudgetScreens; }
    int partialsSinceFull() const { return partialsSinceFull_; }
    int fullCount() const { return fullCount_; }
    int partialCount() const { return partialCount_; }
    const Policy& policy() const { return policy_; }

    // Widen a region so its left and right edges fall on multiples of `align`, inside the screen.
    static Rect align(const Rect& r, int align, int screenW, int screenH);

private:
    Rect screen() const { return Rect(0, 0, screenW_, screenH_); }

    Policy policy_;
    int screenW_ = kScreenW, screenH_ = kScreenH;
    Rect dirty_;
    RefreshMode mode_ = RefreshMode::Fast;
    bool full_ = false;
    const char* reason_ = nullptr;
    const char* fullReason_ = nullptr;
    float ghost_ = 0;
    int partialsSinceFull_ = 0, fullCount_ = 0, partialCount_ = 0;
};

}  // namespace relax
