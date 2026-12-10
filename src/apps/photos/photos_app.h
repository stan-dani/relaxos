// Photos: from the shared store (core/store.h). Built-in pictures are drawn from solid shapes;
// uploaded ones arrive from the Sticky's web page already in black and white (an e-ink-safe
// halftone with no single-pixel dots: the panel streaks on those).
#pragma once
#include "../../os/gallery.h"

namespace relax {

class PhotosApp : public GalleryApp {
public:
    const char* name() const override { return "Photos"; }
    Icon icon() const override { return Icon::Photos; }

protected:
    const char* subtitle() const override;
    int itemCount() const override;
    const char* itemName(int i) const override;
    const char* itemMeta(int i) const override;
    const char* emptyText() const override { return "No photos yet. Upload some on the Sticky's web page."; }

private:
    mutable char subtitle_[40] = {0};
    void drawItem(Canvas& c, int i, const Time& t) const override;
};

}  // namespace relax
