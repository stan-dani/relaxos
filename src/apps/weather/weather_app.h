// Weather: Now, Hourly, 5 days (sample forecast for Prague; Open-Meteo replaces it in phase 4) and
// Indoor, measured by the Sticky's own temperature and humidity sensor.
#pragma once
#include "../../os/gallery.h"

namespace relax {

class WeatherApp : public GalleryApp {
public:
    const char* name() const override { return "Weather"; }
    Icon icon() const override { return Icon::Weather; }

protected:
    const char* subtitle() const override { return "Prague · 4° cloudy"; }
    int itemCount() const override { return 4; }
    const char* itemName(int i) const override;
    const char* itemMeta(int i) const override;
    void drawItem(Canvas& c, int i, const Time& t) const override;
    void onMinute(Context& ctx) override;
    // Indoor shows a live reading ("updated 2 minutes ago").
    bool itemShowsTime(int i) const override { return i == 3; }
    Rect itemMinuteRegion(int i) const override;

private:
    mutable char indoorMeta_[12] = {0};
};

}  // namespace relax
