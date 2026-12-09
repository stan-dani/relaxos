// Calendar: Today, Week, Month, Upcoming. Sample events placed around the real date; the ICS link
// replaces them in phase 4.
#pragma once
#include "../../os/gallery.h"

namespace relax {

class CalendarApp : public GalleryApp {
public:
    const char* name() const override { return "Calendar"; }
    Icon icon() const override { return Icon::Calendar; }

protected:
    const char* subtitle() const override { return "Today, week, month, upcoming"; }
    int itemCount() const override { return 4; }
    const char* itemName(int i) const override;
    const char* itemMeta(int i) const override;
    void drawItem(Canvas& c, int i, const Time& t) const override;
};

}  // namespace relax
