// Clock app: a gallery of faces. Classic, Analog and Words so far; Pixel comes in phase 3.
#pragma once
#include "../../os/gallery.h"

namespace relax {

class ClockApp : public GalleryApp {
public:
    const char* name() const override { return "Clock"; }
    Icon icon() const override { return Icon::Clock; }
    bool pillShowsTime() const override { return !full_; }  // a face already shows the time

protected:
    const char* subtitle() const override { return "3 faces · tap one to use"; }
    int itemCount() const override { return 3; }
    const char* itemName(int i) const override;
    const char* itemMeta(int i) const override { return i == 0 ? "Default" : ""; }
    void drawItem(Canvas& c, int i, const Time& t) const override;
    bool itemShowsTime(int) const override { return true; }
    Rect itemMinuteRegion(int i) const override;
};

}  // namespace relax
