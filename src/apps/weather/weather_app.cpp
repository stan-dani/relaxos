#include "weather_app.h"
#include "../ui.h"
#include "../../core/date.h"
#include "../../core/env.h"
#include "../../core/text.h"
#include "../../gen/fonts.h"

namespace relax {

namespace {
// Sample forecast.
const int kHourTemp[8] = {4, 4, 3, 2, 2, 1, 1, 0};
const Sky kHourSky[8] = {Sky::Cloud, Sky::Cloud, Sky::Cloud, Sky::Rain, Sky::Rain, Sky::Rain, Sky::Cloud, Sky::Cloud};
const int kDayLow[5] = {1, 2, 0, -1, 1}, kDayHigh[5] = {6, 6, 3, 4, 5};
const Sky kDaySky[5] = {Sky::Cloud, Sky::Partly, Sky::Rain, Sky::Sun, Sky::Partly};

void degText(TextBuf<16>& b, int v) { b.num(v).add("°"); }

void stat(Canvas& c, int y, const char* label, const char* value) {
    c.text(F20_4, kMargin, y, label, kInk);
    textRight(c, F22_6, kScreenW - kMargin, y, value, kInk);
    divider(c, kMargin, y + 22, kContentW);
}

void drawNow(Canvas& c) {
    caption(c, kMargin, kTop, "PRAGUE · NOW");
    c.text(F110_7, kMargin - 6, 250, "4°", kInk);
    skyGlyph(c, Sky::Cloud, 260, 120, 180);
    c.text(F30_7, kMargin, 310, "Cloudy", kInk);
    c.text(F20_4, kMargin, 350, "Feels like 1° · rain from 18:00", kInk);
    divider(c, kMargin, 400, kContentW);
    stat(c, 450, "High / low", "6° / 1°");
    stat(c, 520, "Wind", "12 km/h");
    stat(c, 590, "Rain", "40%");
}

void drawHourly(Canvas& c, const Time& t) {
    caption(c, kMargin, kTop, "NEXT 8 HOURS");
    const int lo = -1, hi = 6;
    for (int k = 0; k < 8; k++) {
        int y = 116 + k * 80;
        TextBuf<8> h;
        h.num((t.hour + 1 + k) % 24, 2).add(":00");
        c.text(F22_6, kMargin, y + 46, h.c_str(), kInk);
        skyGlyph(c, kHourSky[k], kMargin + 92.0f, y + 12.0f, 52);
        float x0 = kMargin + 164.0f, full = kContentW - 164 - 70.0f;
        float w = full * (kHourTemp[k] - lo) / (hi - lo);
        c.fillRoundRect(x0, y + 30.0f, w < 16 ? 16 : w, 16, 8, kInk);
        TextBuf<16> v;
        degText(v, kHourTemp[k]);
        textRight(c, F22_6, kScreenW - kMargin, y + 46, v.c_str(), kInk);
        if (k < 7) divider(c, kMargin, y + 76, kContentW);
    }
}

void drawDays(Canvas& c, const Time& t) {
    caption(c, kMargin, kTop, "5 DAYS · PRAGUE");
    Date today = dateOf(t);
    const int lo = -3, hi = 8;
    for (int k = 0; k < 5; k++) {
        int y = 120 + k * 118;
        c.text(F22_6, kMargin, y + 62, k == 0 ? "Today" : dayShort(addDays(today, k).weekday), kInk);
        skyGlyph(c, kDaySky[k], kMargin + 92.0f, y + 26.0f, 60);
        float x0 = kMargin + 220.0f, full = kContentW - 220 - 60.0f;
        float a = x0 + full * (kDayLow[k] - lo) / (hi - lo), b = x0 + full * (kDayHigh[k] - lo) / (hi - lo);
        c.fillRect(Rect((int)x0, y + 54, (int)full, 4), kInk);           // the whole range, thin
        c.fillRoundRect(a, y + 46.0f, b - a, 20, 10, kInk);              // this day, thick
        TextBuf<16> l, h;
        degText(l, kDayLow[k]);
        degText(h, kDayHigh[k]);
        textRight(c, F22_6, (int)x0 - 12, y + 64, l.c_str(), kInk);
        textRight(c, F22_6, kScreenW - kMargin, y + 64, h.c_str(), kInk);
        if (k < 4) divider(c, kMargin, y + 112, kContentW);
    }
}

void drawIndoor(Canvas& c, const Time& t) {
    caption(c, kMargin, kTop, "INDOOR · MEASURED BY STICKY");
    const Indoor& in = indoor();
    if (!in.valid) {
        c.text(F30_7, kMargin, 260, "No reading yet", kInk);
        return;
    }
    int tenths = (int)(in.temperature * 10 + (in.temperature >= 0 ? 0.5f : -0.5f));
    TextBuf<16> v;
    v.num(tenths / 10).add(".").num((tenths < 0 ? -tenths : tenths) % 10).add("°");
    c.text(F110_7, kMargin - 6, 250, v.c_str(), kInk);
    TextBuf<24> h;
    h.num((int)(in.humidity + 0.5f)).add("% humidity");
    c.text(F22_6, kMargin, 310, h.c_str(), kInk);
    bool comfy = in.temperature >= 19 && in.temperature <= 24 && in.humidity >= 30 && in.humidity <= 60;
    const char* feel = comfy ? "Comfortable" : in.temperature < 19 ? "A bit cold" : in.temperature > 24 ? "A bit warm"
                       : in.humidity < 30 ? "Dry air" : "Humid";
    c.text(F30_7, kMargin, 400, feel, kInk);
    long now = t.hour * 60 + t.minute, ago = in.updatedAt < 0 ? -1 : (now - in.updatedAt + 1440) % 1440;
    TextBuf<32> u;
    if (ago < 0) u.add("Live reading");
    else if (ago == 0) u.add("Updated just now");
    else u.add("Updated ").num((int)ago).add(ago == 1 ? " minute ago" : " minutes ago");
    c.text(F20_4, kMargin, 440, u.c_str(), kInk);
}
}  // namespace

const char* WeatherApp::itemName(int i) const {
    static const char* n[4] = {"Now", "Hourly", "5 days", "Indoor"};
    return n[i];
}

const char* WeatherApp::itemMeta(int i) const {
    if (i == 3) {
        const Indoor& in = indoor();
        if (!in.valid) return "";
        TextBuf<12> m;
        int tenths = (int)(in.temperature * 10 + 0.5f);
        m.num(tenths / 10).add(".").num(tenths % 10).add("°");
        for (int k = 0; k < 11; k++) { indoorMeta_[k] = m.c_str()[k]; if (!indoorMeta_[k]) break; }
        indoorMeta_[11] = 0;
        return indoorMeta_;
    }
    static const char* m[3] = {"4°", "8 hours", "Rain in 2 days"};
    return m[i];
}

void WeatherApp::drawItem(Canvas& c, int i, const Time& t) const {
    switch (i) {
        case 0: drawNow(c); break;
        case 1: drawHourly(c, t); break;
        case 2: drawDays(c, t); break;
        default: drawIndoor(c, t); break;
    }
}

Rect WeatherApp::itemMinuteRegion(int) const { return Rect(0, 120, kScreenW, 340); }  // indoor reading

void WeatherApp::onMinute(Context& ctx) {
    GalleryApp::onMinute(ctx);
    // Hourly: the hour labels move on at each full hour.
    if (full_ && index_ == 1 && ctx.time().minute == 0) ctx.invalidate(Rect(0, 110, kScreenW, 650), "next hour");
}

}  // namespace relax
