// The OS owns the panel. Code marks regions dirty; the RefreshManager merges them into one window,
// aligns it for the controller, and decides when a full refresh is due and whether it needs grey.
#pragma once
#include "../hal/display.h"

namespace relax {

class RefreshManager {
public:
    struct Policy {
        int maxPartialsBeforeFull = 20;    // Seeed's own firmware forces a full refresh after 20 partials
        float ghostBudgetScreens = 6.0f;   // partial-refreshed area allowed, in whole-screen equivalents
        int alignX = 8;                    // partial windows come in whole bytes of 8 pixels
    };

    RefreshManager() {}
    explicit RefreshManager(const Policy& p) : policy_(p) {}

    void begin(int screenW, int screenH) { screenW_ = screenW; screenH_ = screenH; }

    // Mark a region for a partial (black-and-white) update at the next commit.
    void invalidate(const Rect& r, const char* reason);
    // Ask for a full refresh at the next commit (app switch, boot, too much ghosting).
    void requestFull(const char* reason);

    bool pending() const { return full_ || !dirty_.empty(); }
    // An app may allow more partial updates before a full refresh (0: the policy's limits).
    void setPartialLimit(int n) { override_ = n; }
    // Drop what is pending without refreshing (the frame was drawn only to match the panel).
    void discard() { full_ = false; dirty_ = Rect(); }
    // Counters kept through deep sleep, so a full refresh still comes after 20 fast ones.
    void restoreCounters(int partials, float ghost) { partialsSinceFull_ = partials; ghost_ = ghost; }
    Rect pendingRegion() const { return full_ ? screen() : dirty_; }

    // Push pending changes to the panel. A full refresh uses FullGray only when the frame holds grey.
    // After a grey refresh the next one is always full: on the Sticky a partial refresh after grey
    // scrambles the whole panel (phase 0 test).
    bool commit(DisplayDriver& display, const uint8_t* framebuffer);

    // Stats (shown in the simulator).
    float ghost() const { return ghost_; }
    float ghostBudget() const { return policy_.ghostBudgetScreens; }
    int partialsSinceFull() const { return partialsSinceFull_; }
    int fullCount() const { return fullCount_; }
    int partialCount() const { return partialCount_; }
    const Policy& policy() const { return policy_; }

    static Rect align(const Rect& r, int align, int screenW, int screenH);
    static bool hasGray(const uint8_t* fb, int count);

private:
    Rect screen() const { return Rect(0, 0, screenW_, screenH_); }

    Policy policy_;
    int screenW_ = kScreenW, screenH_ = kScreenH;
    Rect dirty_;
    bool full_ = false;
    bool panelHasGray_ = false;  // the last full refresh was grey: the next refresh must be full
    const char* reason_ = nullptr;
    const char* fullReason_ = nullptr;
    float ghost_ = 0;
    int partialsSinceFull_ = 0, fullCount_ = 0, partialCount_ = 0;
    int override_ = 0;
};

}  // namespace relax
