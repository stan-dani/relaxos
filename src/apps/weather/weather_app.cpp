#include "weather_app.h"
#include "../ui.h"
#include "../../core/date.h"
#include "../../core/env.h"
#include "../../core/text.h"
#include "../../gen/fonts.h"

namespace relax {

namespace {
// Sample forecast, used until the Sticky has fetched a real one (and in the simulator).
Forecast sampleForecast(const Time& t) {
    Forecast f;
    f.valid = true;
    const char* city = "Prague";
    for (int i = 0; city[i]; i++) f.city[i] = city[i];
    f.temperature = 4; f.feelsLike = 1; f.windKmh = 12; f.code = 3;
    f.high = 6; f.low = 1; f.rainChance = 40;
    const int ht[8] = {4, 4, 3, 2, 2, 1, 1, 0}, hc[8] = {3, 3, 3, 61, 61, 61, 3, 3}, hr[8] = {10, 20, 30, 60, 70, 60, 30, 20};
    for (int k = 0; k < 8; k++) f.hours[k] = {(t.hour + 1 + k) % 24, ht[k], hc[k], hr[k]};
    const int dl[5] = {1, 2, 0, -1, 1}, dh[5] = {6, 6, 3, 4, 5}, dc[5] = {3, 2, 61, 0, 2}, dr[5] = {40, 20, 80, 0, 10};
    int wd = weekdayOf(t.day, t.month, t.year);
    for (int k = 0; k < 5; k++) f.days[k] = {(wd + k) % 7, dl[k], dh[k], dc[k], dr[k]};
    return f;
}

Time gLastTime;  // the clock at the last draw, for the list's subtitle and metas

const Forecast& activeForecast(const Time& t) {
    static Forecast sample;
    if (forecast().valid) return forecast();
    sample = sampleForecast(t);
    return sample;
}

bool isRain(int code) { return (code >= 51 && code <= 67) || (code >= 80 && code <= 82) || code >= 95; }

Sky skyOf(int code) {
    if (code == 0) return Sky::Sun;
    if (code == 1 || code == 2) return Sky::Partly;
    if (isRain(code)) return Sky::Rain;
    return Sky::Cloud;  // overcast, fog, snow
}

const char* conditionOf(int code) {
    if (code == 0) return "Clear";
    if (code == 1) return "Mostly clear";
    if (code == 2) return "Partly cloudy";
    if (code == 3) return "Cloudy";
    if (code == 45 || code == 48) return "Fog";
    if (code >= 51 && code <= 57) return "Drizzle";
    if (code >= 61 && code <= 67) return "Rain";
    if (code >= 71 && code <= 77) return "Snow";
    if (code >= 80 && code <= 82) return "Showers";
    if (code == 85 || code == 86) return "Snow showers";
    if (code >= 95) return "Thunderstorm";
    return "Cloudy";
}

int rounded(float v) { return (int)(v + (v >= 0 ? 0.5f : -0.5f)); }
void degText(TextBuf<16>& b, int v) { b.num(v).add("°"); }

void stat(Canvas& c, int y, const char* label, const char* value) {
    c.text(F20_4, kMargin, y, label, kInk);
    textRight(c, F22_6, kScreenW - kMargin, y, value, kInk);
    divider(c, kMargin, y + 22, kContentW);
}

void upperCity(TextBuf<64>& b, const char* city) {
    for (const char* p = city; *p; p++) {
        char ch = *p >= 'a' && *p <= 'z' ? (char)(*p - 32) : *p;
        char s[2] = {ch, 0};
        b.add(s);
    }
}

void drawNow(Canvas& c, const Forecast& f) {
    TextBuf<64> head;
    upperCity(head, f.city);
    head.add(" · NOW");
    caption(c, kMargin, kTop, head.c_str());
    TextBuf<16> t;
    degText(t, rounded(f.temperature));
    c.text(F110_7, kMargin - 6, 250, t.c_str(), kInk);
    skyGlyph(c, skyOf(f.code), 260, 120, 180);
    c.text(F30_7, kMargin, 310, conditionOf(f.code), kInk);
    TextBuf<64> feel;
    feel.add("Feels like ").num(rounded(f.feelsLike)).add("°");
    int rainAt = -1;
    for (int k = 0; k < 8 && rainAt < 0; k++)
        if (isRain(f.hours[k].code) || f.hours[k].rainChance >= 50) rainAt = k;
    if (isRain(f.code)) feel.add(" · raining now");
    else if (rainAt >= 0) feel.add(" · rain from ").num(f.hours[rainAt].hour, 2).add(":00");
    else feel.add(" · no rain soon");
    c.text(F20_4, kMargin, 350, feel.c_str(), kInk);
    divider(c, kMargin, 400, kContentW);
    TextBuf<16> hl, wind, rain;
    hl.num(f.high).add("° / ").num(f.low).add("°");
    wind.num(rounded(f.windKmh)).add(" km/h");
    rain.num(f.rainChance).add("%");
    stat(c, 450, "High / low", hl.c_str());
    stat(c, 520, "Wind", wind.c_str());
    stat(c, 590, "Rain", rain.c_str());
}

void drawHourly(Canvas& c, const Forecast& f) {
    caption(c, kMargin, kTop, "NEXT 8 HOURS");
    int lo = f.hours[0].temperature, hi = lo;
    for (int k = 1; k < 8; k++) {
        if (f.hours[k].temperature < lo) lo = f.hours[k].temperature;
        if (f.hours[k].temperature > hi) hi = f.hours[k].temperature;
    }
    lo -= 2;
    if (hi - lo < 4) hi = lo + 4;
    for (int k = 0; k < 8; k++) {
        int y = 116 + k * 80;
        TextBuf<8> h;
        h.num(f.hours[k].hour, 2).add(":00");
        c.text(F22_6, kMargin, y + 46, h.c_str(), kInk);
        skyGlyph(c, skyOf(f.hours[k].code), kMargin + 92.0f, y + 12.0f, 52);
        float x0 = kMargin + 164.0f, full = kContentW - 164 - 70.0f;
        float w = full * (f.hours[k].temperature - lo) / (hi - lo);
        c.fillRoundRect(x0, y + 30.0f, w < 16 ? 16 : w, 16, 8, kInk);
        TextBuf<16> v;
        degText(v, f.hours[k].temperature);
        textRight(c, F22_6, kScreenW - kMargin, y + 46, v.c_str(), kInk);
        if (k < 7) divider(c, kMargin, y + 76, kContentW);
    }
}

void drawDays(Canvas& c, const Forecast& f) {
    TextBuf<64> head;
    head.add("5 DAYS · ");
    upperCity(head, f.city);
    caption(c, kMargin, kTop, head.c_str());
    int lo = f.days[0].low, hi = f.days[0].high;
    for (int k = 1; k < 5; k++) {
        if (f.days[k].low < lo) lo = f.days[k].low;
        if (f.days[k].high > hi) hi = f.days[k].high;
    }
    lo -= 2; hi += 2;
    for (int k = 0; k < 5; k++) {
        int y = 120 + k * 118;
        c.text(F22_6, kMargin, y + 62, k == 0 ? "Today" : dayShort(f.days[k].weekday), kInk);
        skyGlyph(c, skyOf(f.days[k].code), kMargin + 92.0f, y + 26.0f, 60);
        float x0 = kMargin + 220.0f, full = kContentW - 220 - 60.0f;
        float a = x0 + full * (f.days[k].low - lo) / (hi - lo), b = x0 + full * (f.days[k].high - lo) / (hi - lo);
        c.fillRect(Rect((int)x0, y + 54, (int)full, 4), kInk);  // the whole range, thin
        c.fillRoundRect(a, y + 46.0f, b - a < 20 ? 20 : b - a, 20, 10, kInk);
        TextBuf<16> l, h;
        degText(l, f.days[k].low);
        degText(h, f.days[k].high);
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
    int tenths = rounded(in.temperature * 10);
    TextBuf<16> v;
    v.num(tenths / 10).add(".").num((tenths < 0 ? -tenths : tenths) % 10).add("°");
    c.text(F110_7, kMargin - 6, 250, v.c_str(), kInk);
    TextBuf<24> h;
    h.num(rounded(in.humidity)).add("% humidity");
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

void copyTo(char* dst, int cap, const char* src) {
    int i = 0;
    for (; src[i] && i < cap - 1; i++) dst[i] = src[i];
    dst[i] = 0;
}
}  // namespace

const char* WeatherApp::subtitle() const {
    // "Prague · 4° cloudy", from the live forecast once there is one.
    const Forecast& f = forecast().valid ? forecast() : activeForecast(gLastTime);
    TextBuf<48> s;
    s.add(f.city).add(" · ").num(rounded(f.temperature)).add("° ");
    const char* cond = conditionOf(f.code);
    char low[24];
    copyTo(low, sizeof low, cond);
    if (low[0] >= 'A' && low[0] <= 'Z') low[0] = (char)(low[0] + 32);
    s.add(low);
    copyTo(subtitle_, sizeof subtitle_, s.c_str());
    return subtitle_;
}

const char* WeatherApp::itemName(int i) const {
    static const char* n[4] = {"Now", "Hourly", "5 days", "Indoor"};
    return n[i];
}

const char* WeatherApp::itemMeta(int i) const {
    const Forecast& f = forecast().valid ? forecast() : activeForecast(gLastTime);
    TextBuf<24> m;
    if (i == 0) m.num(rounded(f.temperature)).add("°");
    else if (i == 1) m.add("8 hours");
    else if (i == 2) {
        int rainDay = -1;
        for (int k = 0; k < 5 && rainDay < 0; k++)
            if (isRain(f.days[k].code) || f.days[k].rainChance >= 60) rainDay = k;
        if (rainDay == 0) m.add("Rain today");
        else if (rainDay > 0) m.add(dayShort(f.days[rainDay].weekday)).add(" rain");
        else m.add("Dry days");
    } else {
        const Indoor& in = indoor();
        if (!in.valid) return "";
        int tenths = rounded(in.temperature * 10);
        m.num(tenths / 10).add(".").num(tenths % 10).add("°");
    }
    copyTo(meta_[i], sizeof meta_[i], m.c_str());
    return meta_[i];
}

void WeatherApp::drawItem(Canvas& c, int i, const Time& t) const {
    gLastTime = t;
    const Forecast& f = activeForecast(t);
    switch (i) {
        case 0: drawNow(c, f); break;
        case 1: drawHourly(c, f); break;
        case 2: drawDays(c, f); break;
        default: drawIndoor(c, t); break;
    }
}

Rect WeatherApp::itemMinuteRegion(int) const { return Rect(0, 120, kScreenW, 340); }  // indoor reading

void WeatherApp::onMinute(Context& ctx) {
    GalleryApp::onMinute(ctx);
    // Hourly with the sample forecast: the hour labels move on at each full hour.
    if (full_ && index_ == 1 && !forecast().valid && ctx.time().minute == 0)
        ctx.invalidate(Rect(0, 110, kScreenW, 650), "next hour");
}

// For the Wall's widgets.
const Forecast& weatherNow(const Time& t) { return activeForecast(t); }
Sky weatherSky(int code) { return skyOf(code); }
const char* weatherCondition(int code) { return conditionOf(code); }

}  // namespace relax
