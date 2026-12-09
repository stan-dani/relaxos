// To-do: checklists. Tap an item (or press button 1 for the next open one) to tick it.
// Ticks live in memory for now; saving to flash comes with storage in phase 4.
#pragma once
#include "../../os/gallery.h"

namespace relax {

class TodoApp : public GalleryApp {
public:
    TodoApp();
    const char* name() const override { return "To-do"; }
    Icon icon() const override { return Icon::Todo; }

    static constexpr int kLists = 3, kMaxItems = 6;
    static constexpr int kRowTop = 196, kRowH = 76;
    int doneCount(int list) const;
    void toggle(int list, int item);

protected:
    const char* subtitle() const override;
    int itemCount() const override { return kLists; }
    const char* itemName(int i) const override;
    const char* itemMeta(int i) const override;
    void drawItem(Canvas& c, int i, const Time& t) const override;
    bool onFullEvent(Context& ctx, const InputEvent& e) override;

private:
    bool done_[kLists][kMaxItems];
    mutable char meta_[kLists][16];
    mutable char subtitle_[40];
};

}  // namespace relax
