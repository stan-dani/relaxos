// Photos: four sample pictures, drawn from solid shapes (the panel shows no grey and streaks on
// dithered images). Uploaded photos come with the Sticky's web page in phase 4.
#pragma once
#include "../../os/gallery.h"

namespace relax {

class PhotosApp : public GalleryApp {
public:
    const char* name() const override { return "Photos"; }
    Icon icon() const override { return Icon::Photos; }

protected:
    const char* subtitle() const override { return "4 photos · sample images"; }
    int itemCount() const override { return 4; }
    const char* itemName(int i) const override;
    const char* itemMeta(int) const override { return "Sample"; }
    void drawItem(Canvas& c, int i, const Time& t) const override;
};

}  // namespace relax
