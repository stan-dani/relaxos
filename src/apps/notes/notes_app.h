// Notes: short messages from the family, one per design, from the shared store (core/store.h):
// samples at first, then whatever is written on the Sticky's web page.
#pragma once
#include "../../os/gallery.h"

namespace relax {

class NotesApp : public GalleryApp {
public:
    const char* name() const override { return "Notes"; }
    Icon icon() const override { return Icon::Notes; }

protected:
    const char* subtitle() const override;
    int itemCount() const override;
    const char* itemName(int i) const override;
    const char* itemMeta(int i) const override;
    void drawItem(Canvas& c, int i, const Time& t) const override;
    const char* emptyText() const override { return "No notes yet. Write one on the Sticky's web page."; }

private:
    mutable char subtitle_[40] = {0};
    mutable char meta_[4][40] = {};
};

}  // namespace relax
