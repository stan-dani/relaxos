#include "refresh_manager.h"

namespace relax {

Rect RefreshManager::align(const Rect& r, int a, int screenW, int screenH) {
    if (r.empty()) return r;
    int x0 = r.x / a * a;
    int x1 = (r.right() + a - 1) / a * a;
    return Rect(x0, r.y, x1 - x0, r.h).intersect(Rect(0, 0, screenW, screenH));
}

void RefreshManager::invalidate(const Rect& r, RefreshMode mode, const char* reason) {
    if (mode == RefreshMode::Full) { requestFull(reason); return; }
    Rect clipped = r.intersect(screen());
    if (clipped.empty()) return;
    if (dirty_.empty()) reason_ = reason;
    dirty_ = dirty_.unite(clipped);
    if (mode > mode_) mode_ = mode;
}

void RefreshManager::requestFull(const char* reason) {
    if (!full_) fullReason_ = reason;
    full_ = true;
}

bool RefreshManager::commit(DisplayDriver& display, const uint8_t* fb) {
    if (!pending()) return false;

    if (!full_) {
        Rect region = align(dirty_, policy_.alignX, screenW_, screenH_);
        float weight = mode_ == RefreshMode::Fast ? policy_.fastGhostWeight : policy_.qualityGhostWeight;
        float next = ghost_ + weight * (float)region.area() / (float)screen().area();
        // This partial would cross a limit: do the full refresh now instead.
        if (partialsSinceFull_ + 1 > policy_.maxPartialsBeforeFull) requestFull("partial limit reached");
        else if (next > policy_.ghostBudgetScreens) requestFull("ghosting budget");
        else {
            display.flush(fb, region, mode_, reason_ ? reason_ : "update");
            ghost_ = next;
            partialsSinceFull_++;
            partialCount_++;
        }
    }
    if (full_) {
        display.flush(fb, screen(), RefreshMode::Full, fullReason_ ? fullReason_ : "full refresh");
        ghost_ = 0;
        partialsSinceFull_ = 0;
        fullCount_++;
    }
    dirty_ = Rect();
    mode_ = RefreshMode::Fast;
    full_ = false;
    reason_ = fullReason_ = nullptr;
    return true;
}

}  // namespace relax
