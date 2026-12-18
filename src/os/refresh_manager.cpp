#include "refresh_manager.h"

namespace relax {

Rect RefreshManager::align(const Rect& r, int a, int screenW, int screenH) {
    if (r.empty()) return r;
    int x0 = r.x / a * a;
    int x1 = (r.right() + a - 1) / a * a;
    return Rect(x0, r.y, x1 - x0, r.h).intersect(Rect(0, 0, screenW, screenH));
}

bool RefreshManager::hasGray(const uint8_t* fb, int count) {
    for (int i = 0; i < count; i++)
        if (fb[i] != kInk && fb[i] != kPaper) return true;
    return false;
}

void RefreshManager::invalidate(const Rect& r, const char* reason) {
    Rect clipped = r.intersect(screen());
    if (clipped.empty()) return;
    if (dirty_.empty()) reason_ = reason;
    dirty_ = dirty_.unite(clipped);
}

void RefreshManager::requestFull(const char* reason) {
    if (!full_) fullReason_ = reason;
    full_ = true;
}

bool RefreshManager::commit(DisplayDriver& display, const uint8_t* fb) {
    if (!pending()) return false;

    if (!full_ && panelHasGray_) requestFull("leaving a grey screen");
    if (!full_) {
        Rect region = align(dirty_, policy_.alignX, screenW_, screenH_);
        float next = ghost_ + (float)region.area() / (float)screen().area();
        // A partial that would cross a limit becomes the full refresh instead.
        int maxPartials = override_ > 0 ? override_ : policy_.maxPartialsBeforeFull;
        float budget = override_ > 0 ? (float)override_ : policy_.ghostBudgetScreens;
        if (partialsSinceFull_ + 1 > maxPartials) requestFull("partial limit reached");
        else if (next > budget) requestFull("ghosting budget");
        else {
            display.flush(fb, region, RefreshMode::Partial, reason_ ? reason_ : "update");
            ghost_ = next;
            partialsSinceFull_++;
            partialCount_++;
        }
    }
    if (full_) {
        RefreshMode mode = hasGray(fb, screen().area()) ? RefreshMode::FullGray : RefreshMode::FullMono;
        display.flush(fb, screen(), mode, fullReason_ ? fullReason_ : "full refresh");
        panelHasGray_ = mode == RefreshMode::FullGray;
        ghost_ = 0;
        partialsSinceFull_ = 0;
        fullCount_++;
    }
    dirty_ = Rect();
    full_ = false;
    reason_ = fullReason_ = nullptr;
    return true;
}

}  // namespace relax
