// Calendar: Today, Week, Month, Upcoming. Events from the ICS link set on the settings page (phase 4);
// sample events placed around the real date until there is one.
#pragma once
#include "../../os/gallery.h"

namespace relax {

class CalendarApp : public GalleryApp {
public:
    const char* name() const override { return "Calendar"; }
    Icon icon() const override { return Icon::Calendar; }
    // Asleep: once an hour, with fresh data (a full refresh then: the data changes).
    int wakeIn(const Time& t) const override { return (59 - t.minute) * 60 + (60 - t.second) + 30; }
    bool wakeNeedsNetwork() const override { return true; }

protected:
    const char* subtitle() const override;
    int itemCount() const override { return 4; }
    const char* itemName(int i) const override;
    const char* itemMeta(int i) const override;
    void drawItem(Canvas& c, int i, const Time& t) const override;

private:
    mutable Time lastTime_;
};

}  // namespace relax
