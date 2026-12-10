// Clock app: a gallery of faces: Classic, Analog, Words and Pixel.
#pragma once
#include "../../os/gallery.h"

namespace relax {

class ClockApp : public GalleryApp {
public:
    const char* name() const override { return "Clock"; }
    Icon icon() const override { return Icon::Clock; }
    bool pillShowsTime() const override { return !full_; }  // a face already shows the time
    int wakeIn(const Time& t) const override { return 60 - t.second; }  // every minute

protected:
    const char* subtitle() const override;
    int itemCount() const override { return 4; }
    const char* itemName(int i) const override;
    const char* itemMeta(int i) const override { return i == 0 ? "Default" : ""; }
    void drawItem(Canvas& c, int i, const Time& t) const override;
    bool itemShowsTime(int) const override { return true; }
    Rect itemMinuteRegion(int i) const override;
};

}  // namespace relax
