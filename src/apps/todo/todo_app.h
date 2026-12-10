// To-do: checklists from the shared store (core/store.h). Tap an item (or press button 1 for the
// next open one) to tick it; the platform saves the ticks to flash.
#pragma once
#include "../../os/gallery.h"

namespace relax {

class TodoApp : public GalleryApp {
public:
    const char* name() const override { return "To-do"; }
    Icon icon() const override { return Icon::Todo; }

    static constexpr int kRowTop = 196, kRowH = 64;
    int doneCount(int list) const;
    void toggle(int list, int item);

protected:
    const char* subtitle() const override;
    int itemCount() const override;
    const char* itemName(int i) const override;
    const char* itemMeta(int i) const override;
    void drawItem(Canvas& c, int i, const Time& t) const override;
    bool onFullEvent(Context& ctx, const InputEvent& e) override;
    // With a list open, what was said becomes a new item in it.
    bool onVoice(Context& ctx, const char* text, const char*& where) override;
    const char* emptyText() const override { return "No lists yet. Make one on the Sticky's web page."; }

private:
    mutable char meta_[4][16] = {};
    mutable char subtitle_[40] = {0};
};

}  // namespace relax
