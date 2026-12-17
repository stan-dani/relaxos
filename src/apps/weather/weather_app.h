// Weather: Now, Hourly, 5 days (live from Open-Meteo once the Sticky is online, a sample until then) and
// Indoor, measured by the Sticky's own temperature and humidity sensor.
#pragma once
#include "../../core/env.h"
#include "../ui.h"
#include "../../os/gallery.h"

namespace relax {

// The forecast to show (the fetched one, or the sample), its sky and words: for the Wall too.
const Forecast& weatherNow(const Time& t);
Sky weatherSky(int code);
const char* weatherCondition(int code);

class WeatherApp : public GalleryApp {
public:
    const char* name() const override { return "Weather"; }
    Icon icon() const override { return Icon::Weather; }
    // Asleep: once an hour, with fresh data (a full refresh then: the data changes).
    int wakeIn(const Time& t) const override { return (59 - t.minute) * 60 + (60 - t.second) + 30; }
    bool wakeNeedsNetwork(const Time&) const override { return true; }

protected:
    const char* subtitle() const override;
    int itemCount() const override { return 4; }
    const char* itemName(int i) const override;
    const char* itemMeta(int i) const override;
    void drawItem(Canvas& c, int i, const Time& t) const override;
    void onMinute(Context& ctx) override;
    // Indoor shows a live reading ("updated 2 minutes ago").
    bool itemShowsTime(int i) const override { return i == 3; }
    Rect itemMinuteRegion(int i) const override;

private:
    mutable char meta_[4][24] = {};
    mutable char subtitle_[48] = {0};
};

}  // namespace relax
