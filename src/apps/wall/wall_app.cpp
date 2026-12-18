#include "wall_app.h"
#include "../ui.h"
#include "../weather/weather_app.h"
#include "../calendar/calendar_app.h"
#include "../../core/books.h"
#include "../../core/date.h"
#include "../../core/env.h"
#include "../../core/store.h"
#include "../../core/text.h"
#include "../../gen/fonts.h"

namespace relax {

namespace {

constexpr int kPadX = 14, kPadY = 12;

// The look of the wall being drawn (a skin: Boxes, Bento, Newspaper, Terminal).
WallStyle gStyle = WallStyle::Boxes;
bool gNoCard = false;  // Bento: this widget is a black tile (inverted after drawing)
bool terminal() { return gStyle == WallStyle::Terminal; }
const Font& fBody() { return terminal() ? M16_R : F16_4; }
const Font& fSmall() { return terminal() ? M15_R : F15_4; }
const Font& fSmallB() { return terminal() ? M15_B : F15_6; }
const Font& fLine() { return terminal() ? M18_R : F18_4; }
const Font& fTitle() { return terminal() ? M22_B : gStyle == WallStyle::Newspaper ? B22_B : F22_6; }
float trackFor(const Font& f) { return terminal() ? 0.0f : -0.03f * f.ascent; }

bool insideRound(float x, float y, float w, float h, float r) {
    float cx = x < r ? r : x > w - r ? w - r : x, cy = y < r ? r : y > h - r ? h - r : y;
    float dx = x - cx, dy = y - cy;
    return dx * dx + dy * dy <= r * r;
}

// Swaps black and white in a rectangle (rounded corners if r > 0), inside the clip.
void invert(Canvas& c, const Rect& box, float radius) {
    Rect r = box.intersect(c.clip());
    uint8_t* px = c.pixels();
    for (int y = r.y; y < r.bottom(); y++)
        for (int x = r.x; x < r.right(); x++)
            if (radius <= 0 || insideRound(x + 0.5f - box.x, y + 0.5f - box.y, (float)box.w, (float)box.h, radius))
                px[y * c.width() + x] = (uint8_t)(255 - px[y * c.width() + x]);
}

void card(Canvas& c, const Rect& r) {
    switch (gStyle) {
        case WallStyle::Bento:
            if (!gNoCard) c.strokeRoundRect(r.x + 1.5f, r.y + 1.5f, r.w - 3.0f, r.h - 3.0f, 18.5f, 3, kInk);
            break;
        case WallStyle::Newspaper:  // a rule above, and one between columns
            c.fillRect(Rect(r.x, r.y, r.w, 2), kInk);
            if (r.x > 20) c.fillRect(Rect(r.x - 7, r.y + 10, 1, r.h - 10), kInk);
            break;
        case WallStyle::Terminal: break;
        default: c.strokeRoundRect(r.x + 1.5f, r.y + 1.5f, r.w - 3.0f, r.h - 3.0f, 12.5f, 3, kInk); break;
    }
}
int label(Canvas& c, const Rect& r, const char* text) {
    if (terminal()) {  // "> weather"
        char low[40] = "> ";
        int n = 2;
        for (const char* q = text; *q && n < 39; q++) low[n++] = (*q >= 'A' && *q <= 'Z') ? (char)(*q + 32) : *q;
        low[n] = 0;
        c.text(M15_B, r.x + kPadX, r.y + kPadY + M15_B.ascent, low, kInk);
        return r.y + kPadY + M15_B.lineHeight + 6;
    }
    caption(c, r.x + kPadX, r.y + kPadY + F13_6.ascent, text);
    return r.y + kPadY + F13_6.lineHeight + 6;  // where the content starts
}

// Where a tap goes: filled in while drawing (to-do rows first, then whole widgets).
struct Hit { Rect r; const char* app; int todo; };
Hit gHits[32];
int gHitCount = 0;
void hit(const Rect& r, const char* app, int todo = -1) { if (gHitCount < 32) gHits[gHitCount++] = {r, app, todo}; }
// Cuts text with "…" to fit `room` px.
const char* fit(const Font& f, const char* text, int room, char* buf, int size) {
    if (Canvas::measure(f, text) <= room) return text;
    int n = 0;
    while (text[n] && n < size - 4) { buf[n] = text[n]; n++; }
    while (n > 0) {
        do { n--; } while (n > 0 && ((unsigned char)buf[n] & 0xC0) == 0x80);
        while (n > 0 && buf[n - 1] == ' ') n--;
        buf[n] = '\xE2'; buf[n + 1] = '\x80'; buf[n + 2] = '\xA6'; buf[n + 3] = 0;
        if (Canvas::measure(f, buf) <= room) return buf;
    }
    return "";
}
void two(TextBuf<8>& b, int v) { if (v < 10) b.add("0"); b.num(v); }
void hhmm(TextBuf<8>& b, int h, int m) { two(b, h); b.add(":"); two(b, m); }
const char* monthShort(int m) {
    static const char* n[12] = {"Jan", "Feb", "Mar", "Apr", "May", "Jun", "Jul", "Aug", "Sep", "Oct", "Nov", "Dec"};
    return n[(m + 11) % 12];
}

// ---- The widgets. Each draws into its rectangle and adapts to the size it was given. ----

void clockLarge(Canvas& c, const Rect& r, const Time& t) {
    TextBuf<8> tm;
    hhmm(tm, t.hour, t.minute);
    TextBuf<40> date;
    date.add(dayName(t.weekday)).add(", ").num(t.day).add(" ").add(monthName(t.month));
    const Font* fonts[4] = {&F148_7, &F96_7, &F64_7, &F38_7};
    if (gStyle == WallStyle::Newspaper) { fonts[0] = &L96_B; fonts[1] = &L64_B; fonts[2] = &L40_B; fonts[3] = &L40_B; }
    if (terminal()) { fonts[0] = &M96_B; fonts[1] = &M64_B; fonts[2] = &M22_B; fonts[3] = &M22_B; }
    bool open = r.h >= 4 * 90 - 10;  // tall: no card, the time alone in the middle (the Calm wall)
    int room = r.w - 2 * kPadX;
    const Font* f = &F38_7;
    for (const Font* k : fonts) {
        int cap = k->ascent * 3 / 4;
        if (Canvas::measure(*k, tm.c_str(), trackFor(*k)) <= room && cap + 46 <= r.h - 2 * kPadY) { f = k; break; }
    }
    float track = trackFor(*f);
    int cap = f->ascent * 3 / 4;
    if (open) {
        int top = r.y + (r.h - cap - 46) / 2;
        int w = Canvas::measure(*f, tm.c_str(), track);
        c.text(*f, r.x + (r.w - w) / 2, top + cap, tm.c_str(), kInk, track);
        textCentre(c, F22_4, r.x + r.w / 2, top + cap + 40, date.c_str(), kInk);
        return;
    }
    card(c, r);
    int base = r.y + kPadY + cap + (r.h - 2 * kPadY - cap - 34) / 2;
    c.text(*f, r.x + kPadX + 4, base, tm.c_str(), kInk, track);
    char buf[48];
    c.text(fLine(), r.x + kPadX + 4, base + 30, fit(fLine(), date.c_str(), room, buf, sizeof buf), kInk);
}

void clockSmall(Canvas& c, const Rect& r, const Time& t) {
    card(c, r);
    TextBuf<8> tm;
    hhmm(tm, t.hour, t.minute);
    const Font& big = gStyle == WallStyle::Newspaper ? L64_B : terminal() ? M64_B : F64_7;
    const Font& small = gStyle == WallStyle::Newspaper ? L40_B : terminal() ? M22_B : F38_7;
    const Font& f = r.h >= 170 && Canvas::measure(big, tm.c_str(), -2) <= r.w - 2 * kPadX ? big : small;
    int y = r.y + kPadY + f.ascent * 3 / 4 + 4;
    c.text(f, r.x + kPadX, y, tm.c_str(), kInk, trackFor(f));
    if (r.h < 170) {  // one row: the date beside it
        TextBuf<24> d;
        d.add(dayShort(t.weekday)).add(" ").num(t.day).add(" ").add(monthShort(t.month));
        textRight(c, fSmall(), r.right() - kPadX, y, d.c_str());
        return;
    }
    c.text(fSmall(), r.x + kPadX, y + 28, dayName(t.weekday), kInk);
    TextBuf<24> d;
    d.num(t.day).add(" ").add(monthName(t.month));
    c.text(fSmall(), r.x + kPadX, y + 48, d.c_str(), kInk);
}

void clockLine(Canvas& c, const Rect& r, const Time& t) {
    card(c, r);
    TextBuf<8> tm;
    hhmm(tm, t.hour, t.minute);
    int y = r.y + r.h / 2 + 8;
    int w = c.text(fTitle(), r.x + kPadX, y, tm.c_str(), kInk);
    TextBuf<40> d;
    d.add(dayName(t.weekday)).add(", ").num(t.day).add(" ").add(monthName(t.month));
    if (Canvas::measure(fLine(), d.c_str()) > r.w - 2 * kPadX - w - 16) {
        d.len = 0; d.buf[0] = 0;
        d.add(dayShort(t.weekday)).add(" ").num(t.day).add(" ").add(monthShort(t.month));
    }
    c.text(fLine(), r.x + kPadX + w + 16, y - 1, d.c_str(), kInk);
}

void weatherNowW(Canvas& c, const Rect& r, const Time& t) {
    card(c, r);
    const Forecast& f = weatherNow(t);
    int y = label(c, r, "WEATHER");
    skyGlyph(c, weatherSky(f.code), (float)(r.x + kPadX), (float)y + 4, 44);
    TextBuf<8> tp;
    tp.num((int)(f.temperature < 0 ? f.temperature - 0.5f : f.temperature + 0.5f)).add("°");
    c.text(F38_7, r.x + kPadX + 54, y + 4 + 38, tp.c_str(), kInk, -1);
    TextBuf<40> line;
    line.add(weatherCondition(f.code)).add(" · ").num(f.high).add("° / ").num(f.low).add("°");
    char buf[48];
    if (y + 74 < r.bottom() - 8)
        c.text(fSmall(), r.x + kPadX, y + 72, fit(fSmall(), line.c_str(), r.w - 2 * kPadX, buf, sizeof buf), kInk);
}

void weatherHoursW(Canvas& c, const Rect& r, const Time& t) {
    card(c, r);
    const Forecast& f = weatherNow(t);
    int y = label(c, r, "NEXT HOURS");
    int rows = (r.bottom() - 10 - y) / 31;
    if (rows > 8) rows = 8;
    for (int k = 0; k < rows; k++) {
        int base = y + 20 + k * 31;
        TextBuf<8> h;
        two(h, f.hours[k].hour);
        c.text(fSmallB(), r.x + kPadX, base, h.c_str(), kInk);
        skyGlyph(c, weatherSky(f.hours[k].code), (float)(r.x + r.w / 2 - 12), (float)(base - 19), 24);
        TextBuf<8> tp;
        tp.num(f.hours[k].temperature).add("°");
        textRight(c, fSmall(), r.right() - kPadX, base, tp.c_str());
    }
}

void weatherLineW(Canvas& c, const Rect& r, const Time& t) {
    card(c, r);
    const Forecast& f = weatherNow(t);
    int y = r.y + r.h / 2 + 7;
    skyGlyph(c, weatherSky(f.code), (float)(r.x + kPadX), (float)(r.y + r.h / 2 - 13), 26);
    TextBuf<8> tp;
    tp.num((int)(f.temperature < 0 ? f.temperature - 0.5f : f.temperature + 0.5f)).add("°");
    int x = r.x + kPadX + 36;
    x += c.text(F18_6, x, y, tp.c_str(), kInk) + 12;
    TextBuf<48> line;
    line.add(weatherCondition(f.code));
    if (f.rainChance >= 30) line.add(" · rain ").num(f.rainChance).add("%");
    else line.add(" · ").num(f.high).add("° / ").num(f.low).add("°");
    char buf[64];
    c.text(fLine(), x, y, fit(fLine(), line.c_str(), r.right() - kPadX - x, buf, sizeof buf), kInk);
}

void whenText(TextBuf<24>& b, const UpcomingEvent& e) {
    if (e.daysAway == 1) b.add("Tomorrow ");
    else if (e.daysAway > 1) b.add(dayShort(e.date.weekday)).add(" ");
    if (e.hour < 0) b.add(e.daysAway ? "all day" : "All day");
    else { TextBuf<8> t; hhmm(t, e.hour, e.minute); b.add(t.c_str()); }
}

void calendarNextW(Canvas& c, const Rect& r, const Time& t, int want) {
    card(c, r);
    UpcomingEvent ev[8];
    int n = calendarUpcoming(t, ev, 8);
    bool today = n > 0 && ev[0].daysAway == 0;
    int y = label(c, r, today ? "TODAY" : "NEXT");
    int rows = (r.bottom() - 10 - y) / 29;
    if (want > 0 && rows > want) rows = want;
    if (n == 0) { c.text(fBody(), r.x + kPadX, y + 20, "Nothing coming up", kInk); return; }
    char buf[64];
    for (int k = 0; k < rows && k < n; k++) {
        int base = y + 20 + k * 29;
        TextBuf<24> w;
        if (ev[k].daysAway == 0) { if (ev[k].hour < 0) w.add("All day"); else { TextBuf<8> tm; hhmm(tm, ev[k].hour, ev[k].minute); w.add(tm.c_str()); } }
        else if (ev[k].daysAway == 1) w.add("Tmrw");
        else w.add(dayShort(ev[k].date.weekday));
        c.text(fSmallB(), r.x + kPadX, base, w.c_str(), kInk);
        int x = r.x + kPadX + 64;
        c.text(fBody(), x, base, fit(fBody(), ev[k].title, r.right() - kPadX - x, buf, sizeof buf), kInk);
    }
}

void calendarOneW(Canvas& c, const Rect& r, const Time& t) {
    card(c, r);
    UpcomingEvent ev[1];
    int n = calendarUpcoming(t, ev, 1);
    char buf[64];
    if (r.h < 120) {  // one row
        int y = r.y + r.h / 2 + 7;
        int x = r.x + kPadX + c.text(fSmallB(), r.x + kPadX, y, "NEXT", kInk, 1.4f) + 14;
        if (!n) { c.text(fBody(), x, y, "Nothing coming up", kInk); return; }
        TextBuf<24> w;
        whenText(w, ev[0]);
        x += c.text(fBody(), x, y, w.c_str(), kInk) + 10;
        c.text(fBody(), x, y, fit(fBody(), ev[0].title, r.right() - kPadX - x, buf, sizeof buf), kInk);
        return;
    }
    int y = label(c, r, "NEXT");
    if (!n) { c.text(fBody(), r.x + kPadX, y + 22, "Nothing coming up", kInk); return; }
    c.text(fTitle(), r.x + kPadX, y + 24, fit(fTitle(), ev[0].title, r.w - 2 * kPadX, buf, sizeof buf), kInk);
    TextBuf<64> w;
    TextBuf<24> when;
    whenText(when, ev[0]);
    w.add(when.c_str());
    if (ev[0].detail && ev[0].detail[0]) w.add(" · ").add(ev[0].detail);
    c.text(fBody(), r.x + kPadX, y + 50, fit(fBody(), w.c_str(), r.w - 2 * kPadX, buf, sizeof buf), kInk);
}

// To-do: the first list. Rows are remembered for taps.

void todoW(Canvas& c, const Rect& r, int want) {
    card(c, r);
    Store& s = store();
    if (s.listCount == 0) { label(c, r, "TO DO"); return; }
    const ListRec& l = s.lists[0];
    int left = 0;
    for (int i = 0; i < l.count; i++) left += !l.done[i];
    TextBuf<32> head;
    head.add("TO DO · ").num(left).add(" LEFT");
    int y = label(c, r, head.c_str());
    int rows = (r.bottom() - 8 - y) / 30;
    if (want > 0 && rows > want) rows = want;
    // Open items first, then done ones.
    int order[kMaxListItems], n = 0;
    for (int i = 0; i < l.count; i++) if (!l.done[i]) order[n++] = i;
    for (int i = 0; i < l.count; i++) if (l.done[i]) order[n++] = i;
    char buf[64];
    for (int k = 0; k < rows && k < n; k++) {
        int i = order[k], top = y + 2 + k * 30;
        checkbox(c, (float)(r.x + kPadX), (float)(top + 2), 18, l.done[i]);
        int x = r.x + kPadX + 28;
        c.text(fBody(), x, top + 17, fit(fBody(), l.items[i], r.right() - kPadX - x, buf, sizeof buf), kInk);
        if (l.done[i]) {  // struck through
            int tw = Canvas::measure(fBody(), l.items[i]), room = r.right() - kPadX - x;
            c.fillRect(Rect(x, top + 10, tw < room ? tw : room, 2), kInk);
        }
        hit(Rect(r.x, top - 4, r.w, 30), "", i);
    }
}

void readerW(Canvas& c, const Rect& r) {
    card(c, r);
    Library& lib = library();
    int book = currentBook();
    if (book < 0 || book >= lib.count()) book = 0;
    if (lib.count() == 0) { label(c, r, "READER"); return; }
    BookInfo info;
    lib.info(book, info);
    int coverH = r.h - 2 * kPadY - 6, coverW = coverH * 2 / 3;
    bool cover = r.w >= 300 && coverW >= 60;
    int x = r.x + kPadX;
    if (cover) {
        int cx = r.x + kPadX, cy = r.y + kPadY + 3;
        c.fillRoundRect((float)cx, (float)cy, (float)coverW, (float)coverH, 5, kInk);
        if (!lib.drawCover(book, c, cx + 3, cy + 3, coverW - 6, coverH - 6)) {
            c.fillRect(Rect(cx + 3, cy + 3, coverW - 6, coverH - 6), kPaper);
            for (int yy = 0; yy < coverH - 6; yy++)
                for (int xx = 0; xx < coverW - 6; xx++)
                    if ((xx + yy) % 13 < 4) c.plot(cx + 3 + xx, cy + 3 + yy, kInk);
        }
        x = cx + coverW + 16;
    }
    int room = r.right() - kPadX - x;
    int y = r.y + kPadY + F13_6.ascent;
    caption(c, x, y, "CONTINUE READING");
    char buf[96];
    const char* title = lib.title(book);
    const Font& tf = Canvas::measure(L28_B, title) <= room ? L28_B : B22_B;
    int first = y + 14 + tf.ascent;
    int lines = c.textWrapped(tf, x, first, room, tf.lineHeight, title, kInk, 2);
    int last = first + (lines - 1) * tf.lineHeight;
    if (info.author[0]) c.text(fSmall(), x, last + 26, fit(fSmall(), info.author, room, buf, sizeof buf), kInk);
    int bottom = r.bottom() - kPadY - 4;
    int section = 0, page = 0;
    bool started = lib.position(book, section, page) && info.permille >= 0;
    if (!started) { c.text(fSmall(), x, bottom, "Not started", kInk); return; }
    TextBuf<32> ch;
    ch.add("Chapter ").num(section + 1);
    if (info.chapters > 0) ch.add(" of ").num(info.chapters);
    c.text(fSmall(), x, bottom - 22, ch.c_str(), kInk);
    TextBuf<8> pct;
    pct.num(info.permille / 10).add("%");
    int pw = Canvas::measure(fSmallB(), pct.c_str());
    int bw = room - pw - 10;
    c.strokeRoundRect((float)x + 1, (float)bottom - 9, (float)bw - 2, 8, 4, 2, kInk);
    int fill = bw * info.permille / 1000;
    if (fill > 0) c.fillRoundRect((float)x, (float)bottom - 10, (float)(fill < 8 ? 8 : fill), 10, 5, kInk);
    c.text(fSmallB(), x + bw + 10, bottom, pct.c_str(), kInk);
}

void noteW(Canvas& c, const Rect& r) {
    card(c, r);
    int y = label(c, r, "NOTE");
    Store& s = store();
    if (s.noteCount == 0) { c.text(fBody(), r.x + kPadX, y + 20, "No notes yet", kInk); return; }
    const NoteRec& n = s.notes[0];
    char buf[64];
    int lines = (r.bottom() - 10 - y) / 30;
    if (n.title[0]) {
        c.text(fSmallB(), r.x + kPadX, y + 20, fit(fSmallB(), n.title, r.w - 2 * kPadX, buf, sizeof buf), kInk);
        y += 30;
        lines--;
    }
    if (lines > 0) c.textWrapped(B22_R, r.x + kPadX, y + 22, r.w - 2 * kPadX, 30, n.body, kInk, lines);
}

void indoorW(Canvas& c, const Rect& r) {
    card(c, r);
    const Indoor& in = indoor();
    TextBuf<16> tp, hum;
    if (in.valid) {
        int t10 = (int)(in.temperature * 10 + (in.temperature < 0 ? -0.5f : 0.5f));
        tp.num(t10 / 10).add(".").num(t10 < 0 ? -t10 % 10 : t10 % 10).add("°");
        hum.add("Humidity ").num((int)(in.humidity + 0.5f)).add("%");
    } else {
        tp.add("–");
        hum.add("No reading yet");
    }
    if (r.h < 120) {
        int y = r.y + r.h / 2 + 8;
        int x = r.x + kPadX + c.text(fSmallB(), r.x + kPadX, y - 1, "INDOOR", kInk, 1.4f) + 14;
        x += c.text(fTitle(), x, y, tp.c_str(), kInk) + 12;
        return;
    }
    int y = label(c, r, "INDOOR");
    c.text(F38_7, r.x + kPadX, y + 40, tp.c_str(), kInk, -1);
    c.text(fSmall(), r.x + kPadX, y + 68, hum.c_str(), kInk);
}

void statusW(Canvas& c, const Rect& r, Context& ctx) {
    card(c, r);
    TextBuf<48> s;
    float b = ctx.batteryLevel();
    s.add("Battery ");
    if (b >= 0) s.num((int)(b * 100 + 0.5f)).add("%"); else s.add("–");
    s.add(ctx.wifiOn() ? " · Wi-Fi on" : " · Wi-Fi off");
    int y = r.h < 120 ? r.y + r.h / 2 + 7 : label(c, r, "STATUS") + 22;
    char buf[64];
    c.text(fBody(), r.x + kPadX, y, fit(fBody(), s.c_str(), r.w - 2 * kPadX, buf, sizeof buf), kInk);
}

// Bento: the clocks and the next event are black tiles.
bool blackTile(const Widget& w) {
    if (gStyle != WallStyle::Bento) return false;
    switch (w.kind) {
        case WidgetKind::ClockLarge: return w.h < 4;
        case WidgetKind::ClockSmall: case WidgetKind::ClockLine: case WidgetKind::CalendarOne: return true;
        default: return false;
    }
}

void drawWidget(Canvas& c, const Widget& w, Context& ctx) {
    Rect r = wallCell(w.col, w.row, w.w, w.h);
    const Time& t = ctx.time();
    gNoCard = blackTile(w);
    switch (w.kind) {
        case WidgetKind::ClockLarge: clockLarge(c, r, t); break;
        case WidgetKind::ClockSmall: clockSmall(c, r, t); break;
        case WidgetKind::ClockLine: clockLine(c, r, t); break;
        case WidgetKind::WeatherNow: weatherNowW(c, r, t); break;
        case WidgetKind::WeatherHours: weatherHoursW(c, r, t); break;
        case WidgetKind::WeatherLine: weatherLineW(c, r, t); break;
        case WidgetKind::CalendarNext: calendarNextW(c, r, t, w.opt); break;
        case WidgetKind::CalendarOne: calendarOneW(c, r, t); break;
        case WidgetKind::Todo: todoW(c, r, w.opt); break;
        case WidgetKind::Reader: readerW(c, r); break;
        case WidgetKind::Note: noteW(c, r); break;
        case WidgetKind::Indoor: indoorW(c, r); break;
        case WidgetKind::Status: statusW(c, r, ctx); break;
        default: card(c, r); break;
    }
    if (gNoCard) invert(c, r, 18);
    gNoCard = false;
    hit(r, widgetInfo(w.kind).app);
}

// ---- Layouts: a fixed arrangement, showing the parts ticked for the wall. ----

int roundTemp(float t) { return (int)(t < 0 ? t - 0.5f : t + 0.5f); }

void tempText(TextBuf<8>& b, float t) { b.num(roundTemp(t)).add("°"); }

// The dots that say which wall this is, from x.
void wallDots(Canvas& c, int x, int y) {
    int n = walls().count;
    if (n < 2) return;
    for (int k = 0; k < n; k++) {
        float cx = x + k * 16 + 5;
        if (k == walls().current) c.disc(cx, (float)y, 5, kInk);
        else c.ring(cx, (float)y, 4, 2, kInk);
    }
}

int todayEvents(const Time& t, UpcomingEvent* ev, int cap) {
    UpcomingEvent all[12];
    int n = calendarUpcoming(t, all, 12), m = 0;
    for (int k = 0; k < n && m < cap; k++) if (all[k].daysAway == 0) ev[m++] = all[k];
    return m;
}

// ---- Shared bits for the layouts. ----

int dayOfYear(const Time& t) {
    static const int start[12] = {0, 31, 59, 90, 120, 151, 181, 212, 243, 273, 304, 334};
    bool leap = (t.year % 4 == 0 && t.year % 100 != 0) || t.year % 400 == 0;
    return start[(t.month + 11) % 12] + t.day + (leap && t.month > 2 ? 1 : 0);
}

int isoWeek(const Time& t) {
    int wd = t.weekday == 0 ? 7 : t.weekday;  // Monday 1 … Sunday 7
    int w = (dayOfYear(t) - wd + 10) / 7;
    return w < 1 ? 52 : w > 52 && (dayOfYear(t) - wd + 10) % 7 < 3 ? 1 : w;
}

const char* partOfDay(int hour) {
    return hour < 5 ? "night" : hour < 12 ? "morning" : hour < 18 ? "afternoon" : hour < 22 ? "evening" : "night";
}

const char* skyWord(Sky s) {
    switch (s) {
        case Sky::Sun: return "sun";
        case Sky::Partly: return "some sun";
        case Sky::Rain: return "rain";
        default: return "clouds";
    }
}

// "sun by noon": the first coming hour whose sky differs from now. False if it stays the same.
bool skyChange(const Forecast& f, TextBuf<32>& out) {
    Sky now = weatherSky(f.code);
    for (int k = 1; k < 8; k++) {
        if (weatherSky(f.hours[k].code) == now) continue;
        out.add(skyWord(weatherSky(f.hours[k].code))).add(" by ");
        if (f.hours[k].hour == 12) out.add("noon");
        else if (f.hours[k].hour == 0) out.add("midnight");
        else { TextBuf<8> h; two(h, f.hours[k].hour); out.add(h.c_str()).add(":00"); }
        return true;
    }
    return false;
}

const char* numberWord(int n) {
    static const char* w[] = {"No", "One", "Two", "Three", "Four", "Five", "Six", "Seven", "Eight", "Nine", "Ten"};
    return n >= 0 && n <= 10 ? w[n] : "Many";
}

// The to-dos of the first list: not done first, then done. Returns how many.
int todoOrder(int* order) {
    if (store().listCount == 0) return 0;
    const ListRec& l = store().lists[0];
    int n = 0;
    for (int i = 0; i < l.count; i++) if (!l.done[i]) order[n++] = i;
    for (int i = 0; i < l.count; i++) if (l.done[i]) order[n++] = i;
    return n;
}

int todoLeft() {
    if (store().listCount == 0) return 0;
    const ListRec& l = store().lists[0];
    int n = 0;
    for (int i = 0; i < l.count; i++) n += !l.done[i];
    return n;
}

void strike(Canvas& c, int x, int y, int w) { c.fillRect(Rect(x, y, w, 2), kInk); }

// A to-do row: box, text (struck through when done). Adds a tap target that ticks it.
void todoRow(Canvas& c, const Font& f, int x, int base, int width, int box, int item) {
    const ListRec& l = store().lists[0];
    checkbox(c, (float)x, (float)(base - box + 3), (float)box, l.done[item]);
    char buf[64];
    const char* t = fit(f, l.items[item], width - box - 10, buf, sizeof buf);
    int tw = c.text(f, x + box + 10, base, t, kInk);
    if (l.done[item]) strike(c, x + box + 10, base - f.ascent / 3, tw);
    hit(Rect(x - 6, base - 22, width + 12, 30), "", item);
}

int bookNow() {
    Library& lib = library();
    if (lib.count() == 0) return -1;
    int b = currentBook();
    return b >= 0 && b < lib.count() ? b : 0;
}

// Poster: the time, the temperature and the next event, as big as they go.
void poster(Canvas& c, const WallRec& w, Context& ctx) {
    const Time& t = ctx.time();
    TextBuf<24> d;
    const char* days[7] = {"SUN", "MON", "TUE", "WED", "THU", "FRI", "SAT"};
    const char* months[12] = {"JAN", "FEB", "MAR", "APR", "MAY", "JUN", "JUL", "AUG", "SEP", "OCT", "NOV", "DEC"};
    d.add(days[t.weekday % 7]).add(" ").num(t.day).add(" ").add(months[(t.month + 11) % 12]);
    int dw = c.text(F15_6, 24, 38, d.c_str(), kInk, 1.5f);
    wallDots(c, 24 + dw + 14, 33);
    int y = 92;
    if (w.show & kPartTime) {
        TextBuf<8> tm;
        hhmm(tm, t.hour, t.minute);
        const Font& f = Canvas::measure(F170_7, tm.c_str(), -9) <= 456 ? F170_7 : F112_7;
        int cap = f.ascent * 3 / 4;
        c.text(f, 14, y + cap, tm.c_str(), kInk, -9);
        hit(Rect(0, y - 10, kScreenW, cap + 30), "Clock");
        y += cap + 52;
        c.fillRect(Rect(24, y, kScreenW - 48, 6), kInk);
        y += 34;
    }
    if (w.show & kPartWeather) {
        const Forecast& f = weatherNow(t);
        TextBuf<8> tp;
        tempText(tp, f.temperature);
        const Font& big = Canvas::measure(F230_7, tp.c_str(), -14) <= 440 ? F230_7 : F110_7;
        int cap = big.ascent * 3 / 4;
        c.text(big, 16, y + cap, tp.c_str(), kInk, big.size > 150 ? -14.0f : -4.0f);
        TextBuf<40> one, two;
        TextBuf<32> change;
        one.add(weatherCondition(f.code)).add(" now.");
        if (skyChange(f, change)) {
            char* q = (char*)change.c_str();
            if (*q >= 'a' && *q <= 'z') *q -= 32;
            two.add(change.c_str()).add(".");
        } else if (f.rainChance >= 30) two.add("Rain ").num(f.rainChance).add("% today.");
        else two.add("High ").num(f.high).add("°, low ").num(f.low).add("°.");
        int ty = y + cap + 64;
        if (ty + 40 > kScreenH - 110) ty = kScreenH - 150;
        c.text(F30_7, 26, ty, one.c_str(), kInk);
        c.text(F30_7, 26, ty + 38, two.c_str(), kInk);
        hit(Rect(0, y - 10, kScreenW, ty + 50 - y), "Weather");
    }
    if (w.show & kPartEvents) {
        Rect bar(0, kScreenH - 96, kScreenW, 96);
        c.fillRect(bar, kInk);
        UpcomingEvent ev[1];
        char buf[64];
        if (calendarUpcoming(t, ev, 1)) {
            TextBuf<24> when;
            if (ev[0].daysAway == 0 && ev[0].hour >= 0) { TextBuf<8> h; hhmm(h, ev[0].hour, ev[0].minute); when.add(h.c_str()); }
            else whenText(when, ev[0]);
            int ww = textRight(c, F38_7, kScreenW - 26, bar.y + 62, when.c_str(), kPaper);
            caption(c, 26, bar.y + 34, "NEXT", kPaper);
            c.text(F22_6, 26, bar.y + 66, fit(F22_6, ev[0].title, kScreenW - 26 - ww - 40, buf, sizeof buf), kPaper);
        } else {
            c.text(F22_6, 26, bar.y + 56, "Nothing coming up", kPaper);
        }
        hit(bar, "Calendar");
    }
}

// Planner: a diary page. The day, its hours with the events written in, to-dos, a bookmark.
void planner(Canvas& c, const WallRec& w, Context& ctx) {
    const Time& t = ctx.time();
    TextBuf<4> day;
    day.num(t.day);
    int dw = c.text(L72_B, 22, 82, day.c_str(), kInk, -2);
    c.text(B22_B, 24 + dw + 14, 52, dayName(t.weekday), kInk);
    TextBuf<24> m;
    m.add(monthName(t.month)).add(" ").num(t.year);
    c.text(L18_I, 24 + dw + 14, 76, m.c_str(), kInk);
    wallDots(c, 24 + dw + 14 + Canvas::measure(B22_B, dayName(t.weekday)) + 14, 45);
    c.fillRect(Rect(24, 100, kScreenW - 48, 3), kInk);
    hit(Rect(0, 0, kScreenW - 140, 100), "Calendar");
    int y = 112;
    if (w.show & kPartWeather) {
        const Forecast& f = weatherNow(t);
        skyGlyph(c, weatherSky(f.code), 24, (float)y, 22);
        TextBuf<48> line;
        line.num(roundTemp(f.temperature)).add("° ").add(weatherCondition(f.code)).add(", high ").num(f.high).add("°");
        c.text(F15_4, 54, y + 17, line.c_str(), kInk);
        hit(Rect(0, y - 4, kScreenW, 30), "Weather");
        y += 34;
    }
    // The hours, 8 to 19, on ruled lines.
    UpcomingEvent ev[8];
    int n = (w.show & kPartEvents) ? todayEvents(t, ev, 8) : 0;
    const int rowH = 32, first = 8, rows = 12;
    char buf[64];
    for (int k = 0; k < rows; k++) {
        int top = y + k * rowH, base = top + rowH - 8, hour = first + k;
        c.fillRect(Rect(24, top + rowH - 1, kScreenW - 48, 1), kInk);
        TextBuf<8> h;
        two(h, hour);
        c.text(F13_6, 24, base, h.c_str(), kInk);
        int x = 64;
        for (int e = 0; e < n; e++) {
            int eh = ev[e].hour < 0 ? first : ev[e].hour < first ? first : ev[e].hour > first + rows - 1 ? first + rows - 1 : ev[e].hour;
            if (eh != hour || x > kScreenW - 80) continue;
            TextBuf<64> line;
            line.add(ev[e].title);
            if (ev[e].hour >= 0 && ev[e].minute) { TextBuf<8> tm; hhmm(tm, ev[e].hour, ev[e].minute); line.add(" · ").add(tm.c_str()); }
            x += c.text(L18_I, x, base, fit(L18_I, line.c_str(), kScreenW - 24 - x, buf, sizeof buf), kInk) + 18;
        }
    }
    if (n) hit(Rect(0, y, kScreenW, rows * rowH), "Calendar");
    y += rows * rowH + 16;
    if ((w.show & kPartTodo) && store().listCount > 0) {
        c.fillRect(Rect(24, y, kScreenW - 48, 3), kInk);
        c.text(B22_B, 24, y + 32, "To do", kInk);
        const ListRec& l = store().lists[0];
        int order[kMaxListItems], cnt = 0;
        for (int i = 0; i < l.count; i++) if (!l.done[i]) order[cnt++] = i;
        for (int i = 0; i < l.count; i++) if (l.done[i]) order[cnt++] = i;
        int maxRows = (w.show & kPartReading) ? 2 : 4;
        for (int k = 0; k < cnt && k < maxRows * 2; k++) {
            int i = order[k], col = k % 2, row = k / 2;
            int x = 24 + col * 220, top = y + 46 + row * 32;
            checkbox(c, (float)x, (float)top, 18, l.done[i]);
            c.text(F16_4, x + 28, top + 15, fit(F16_4, l.items[i], 180, buf, sizeof buf), kInk);
            if (l.done[i]) {
                int tw = Canvas::measure(F16_4, l.items[i]);
                c.fillRect(Rect(x + 28, top + 8, tw < 180 ? tw : 180, 2), kInk);
            }
            hit(Rect(x - 6, top - 6, 216, 32), "", i);
        }
    }
    if ((w.show & kPartReading) && library().count() > 0) {
        Library& lib = library();
        int book = currentBook();
        if (book < 0 || book >= lib.count()) book = 0;
        float rib[10] = {396, 690, 440, 690, 440, 800, 418, 782, 396, 800};
        c.fillPolygon(rib, 5, kInk);
        TextBuf<96> line;
        line.add(lib.title(book));
        int section = 0, page = 0;
        if (lib.position(book, section, page) && (section || page)) line.add(", ").add(lib.fullScreen(book) ? "page " : "chapter ").num(section + 1);
        int x = 24 + c.text(L18_I, 24, 770, "Bookmark:", kInk) + 8;
        c.text(B22_B, x, 770, fit(B22_B, line.c_str(), 380 - x, buf, sizeof buf), kInk);
        hit(Rect(0, 740, kScreenW, 60), "Reader");
    }
}

// Timeline: the next 15 hours down a line, events on it, the weather beside it, a dot for now.
void timeline(Canvas& c, const WallRec& w, Context& ctx) {
    const Time& t = ctx.time();
    TextBuf<32> head;
    head.add(dayName(t.weekday)).add(" ").num(t.day);
    int hw = c.text(F22_6, 20, 24 + F22_6.ascent, head.c_str(), kInk);
    wallDots(c, 20 + hw + 14, 24 + F22_6.ascent - 8);
    const int y0 = 96, pxh = 44, hours = 15;
    int start = t.hour;
    c.fillRect(Rect(73, y0, 3, (hours - 1) * pxh + 20), kInk);
    for (int k = 0; k < hours; k++) {
        int y = y0 + k * pxh, h = (start + k) % 24;
        TextBuf<8> lab;
        two(lab, h);
        textRight(c, F15_6, 58, y + 6, lab.c_str());
        c.fillRect(Rect(66, y - 1, 16, 2), kInk);
    }
    if (w.show & kPartWeather) {
        const Forecast& f = weatherNow(t);
        for (int k = 0; k < 8; k++) {
            int off = (f.hours[k].hour - start + 24) % 24;
            if (off >= hours || (k > 0 && f.hours[k].hour == f.hours[0].hour)) continue;
            int y = y0 + off * pxh;
            skyGlyph(c, weatherSky(f.hours[k].code), 404, (float)(y - 11), 22);
            TextBuf<8> tp;
            tp.num(f.hours[k].temperature).add("°");
            textRight(c, F15_4, kScreenW - 16, y + 6, tp.c_str());
        }
        hit(Rect(380, y0 - 20, 100, hours * pxh), "Weather");
    }
    if (w.show & kPartEvents) {
        UpcomingEvent ev[8];
        int n = calendarUpcoming(t, ev, 8);
        char buf[64];
        for (int e = 0; e < n; e++) {
            if (ev[e].hour < 0 || ev[e].daysAway > 1) continue;
            int mins = (ev[e].daysAway * 24 + ev[e].hour - start) * 60 + ev[e].minute;
            if (mins < 0 || mins > (hours - 1) * 60) continue;
            int y = y0 + mins * pxh / 60;
            Rect r(104, y - 19, 266, 38);
            c.fillRect(r, kPaper);
            c.strokeRoundRect(r.x + 1.5f, r.y + 1.5f, r.w - 3.0f, r.h - 3.0f, 9, 3, kInk);
            TextBuf<8> tm;
            hhmm(tm, ev[e].hour, ev[e].minute);
            int tw = textRight(c, F15_4, r.right() - 12, y + 6, tm.c_str());
            c.text(F17_6, r.x + 12, y + 6, fit(F17_6, ev[e].title, r.w - 36 - tw, buf, sizeof buf), kInk);
            hit(r, "Calendar");
        }
    }
    int ny = y0 + t.minute * pxh / 60;
    c.disc(74.5f, (float)ny, 15, kInk);
    c.disc(74.5f, (float)ny, 11, kPaper);
    c.disc(74.5f, (float)ny, 8, kInk);
    TextBuf<16> now;
    TextBuf<8> tm;
    hhmm(tm, t.hour, t.minute);
    now.add("NOW ").add(tm.c_str());
    int nw = Canvas::measure(F13_6, now.c_str(), 1.2f);
    Rect chip(96, ny - 12, nw + 16, 24);
    c.fillRoundRect((float)chip.x, (float)chip.y, (float)chip.w, (float)chip.h, 5, kInk);
    c.text(F13_6, chip.x + 8, ny + 5, now.c_str(), kPaper, 1.2f);
    hit(Rect(0, y0 - 20, 380, hours * pxh), "Calendar");
}

// Dials: rings for the day, the battery, the book and the to-dos.
void dial(Canvas& c, int cx, int cy, float frac, const char* big, const char* small, const char* name) {
    const int r = 82;
    for (int a = 0; a < 360; a += 8) {
        float rad = a * 3.14159265f / 180;
        c.disc(cx + r * __builtin_cosf(rad), cy + r * __builtin_sinf(rad), 1.2f, kInk);
    }
    if (frac > 0.005f) c.arc((float)cx, (float)cy, (float)r, -90, -90 + 360 * (frac > 1 ? 1 : frac), 16, kInk);
    textCentre(c, F34_7, cx, cy + 6, big);
    char buf[40];
    textCentre(c, F13_4, cx, cy + 28, fit(F13_4, small, 120, buf, sizeof buf));
    caption(c, cx - Canvas::measure(F13_6, name, 1.4f) / 2, cy + r + 30, name);
}

void dials(Canvas& c, const WallRec& w, Context& ctx) {
    const Time& t = ctx.time();
    int y = 70;
    if (w.show & kPartTime) {
        TextBuf<8> tm;
        hhmm(tm, t.hour, t.minute);
        int cap = F96_7.ascent * 3 / 4;
        c.text(F96_7, 18, y + cap, tm.c_str(), kInk, -3);
        hit(Rect(0, y - 10, kScreenW, cap + 20), "Clock");
        y += cap + 36;
    } else {
        y = 54;
    }
    TextBuf<64> line;
    line.add(dayName(t.weekday)).add(", ").num(t.day).add(" ").add(monthName(t.month));
    if (w.show & kPartWeather) {
        const Forecast& f = weatherNow(t);
        TextBuf<8> tp;
        tempText(tp, f.temperature);
        line.add(" · ").add(tp.c_str()).add(" ").add(weatherCondition(f.code));
    }
    char buf[80];
    c.text(F18_6, 22, y, fit(F18_6, line.c_str(), kScreenW - 44, buf, sizeof buf), kInk);
    wallDots(c, 22, y + 22);
    // Up to four rings, 2 x 2.
    int cxs[2] = {124, 356}, top = y + 130;
    int k = 0;
    auto place = [&](float frac, const char* big, const char* small, const char* name, const char* app) {
        if (k >= 4) return;
        int cx = cxs[k % 2], cy = top + (k / 2) * 250;
        dial(c, cx, cy, frac, big, small, name);
        hit(Rect(cx - 110, cy - 110, 220, 240), app);
        k++;
    };
    if (w.show & kPartDay) {
        int mins = t.hour * 60 + t.minute;
        TextBuf<8> v;
        v.num(mins * 100 / 1440).add("%");
        place(mins / 1440.0f, v.c_str(), "of the day", "DAY", "Clock");
    }
    if (w.show & kPartBattery) {
        float b = ctx.batteryLevel();
        TextBuf<8> v;
        if (b >= 0) v.num((int)(b * 100 + 0.5f)).add("%"); else v.add("–");
        place(b < 0 ? 0 : b, v.c_str(), ctx.wifiOn() ? "Wi-Fi on" : "Wi-Fi off", "BATTERY", "");
    }
    if ((w.show & kPartReading) && library().count() > 0) {
        Library& lib = library();
        int book = currentBook();
        if (book < 0 || book >= lib.count()) book = 0;
        BookInfo info;
        lib.info(book, info);
        int pm = info.permille < 0 ? 0 : info.permille;
        TextBuf<8> v;
        v.num(pm / 10).add("%");
        place(pm / 1000.0f, v.c_str(), lib.title(book), "READING", "Reader");
    }
    if ((w.show & kPartTodo) && store().listCount > 0) {
        const ListRec& l = store().lists[0];
        int done = 0;
        for (int i = 0; i < l.count; i++) done += l.done[i];
        TextBuf<12> v;
        v.num(done).add("/").num(l.count);
        place(l.count ? (float)done / l.count : 0, v.c_str(), "done", "TO DO", "To-do");
    }
    if (w.show & kPartEvents) {
        int by = kScreenH - 30;
        c.fillRect(Rect(20, by - 34, kScreenW - 40, 3), kInk);
        UpcomingEvent ev[1];
        if (calendarUpcoming(t, ev, 1)) {
            TextBuf<24> when;
            whenText(when, ev[0]);
            int ww = textRight(c, F17_6, kScreenW - 20, by, when.c_str());
            int x = 20 + c.text(F17_6, 20, by, "Next: ", kInk);
            c.text(F17_6, x, by, fit(F17_6, ev[0].title, kScreenW - 40 - ww - x, buf, sizeof buf), kInk);
        } else {
            c.text(F17_6, 20, by, "Nothing coming up", kInk);
        }
        hit(Rect(0, by - 40, kScreenW, 50), "Calendar");
    }
}

// ---- Newspaper: a front page. ----

void newspaper(Canvas& c, const WallRec& w, Context& ctx) {
    const Time& t = ctx.time();
    const int L = 20, R = kScreenW - 20, W = R - L;
    char buf[96];
    // Masthead
    c.fillRect(Rect(L, 70, W, 4), kInk);
    c.fillRect(Rect(L, 76, W, 1), kInk);
    TextBuf<48> mast;
    bool hasWall = false;
    for (const char* q = w.name; *q; q++)
        if ((q[0] == 'W' || q[0] == 'w') && q[1] == 'a' && q[2] == 'l' && q[3] == 'l') hasWall = true;
    mast.add("The ").add(w.name);
    if (!hasWall) mast.add(" Wall");
    textCentre(c, L40_B, kScreenW / 2, 124, fit(L40_B, mast.c_str(), W, buf, sizeof buf));
    c.fillRect(Rect(L, 140, W, 1), kInk);
    TextBuf<48> date;
    date.add(dayName(t.weekday)).add(" ").num(t.day).add(" ").add(monthName(t.month)).add(" ").num(t.year);
    for (char* q = (char*)date.c_str(); *q; q++) if (*q >= 'a' && *q <= 'z') *q -= 32;
    c.text(F13_6, L, 159, date.c_str(), kInk, 0.6f);
    TextBuf<48> no;
    const Forecast& f = weatherNow(t);
    if (f.city[0]) {
        no.add(f.city).add(" · ");
        for (char* q = (char*)no.c_str(); *q; q++) if (*q >= 'a' && *q <= 'z') *q -= 32;
    }
    no.add("NO. ").num(dayOfYear(t));
    textRight(c, F13_6, R, 159, no.c_str());
    c.fillRect(Rect(L, 165, W, 1), kInk);
    c.fillRect(Rect(L, 168, W, 1), kInk);
    wallDots(c, L, 50);
    int y = 170;
    // The time, as the headline
    if (w.show & kPartTime) {
        TextBuf<8> tm;
        hhmm(tm, t.hour, t.minute);
        int base = y + 14 + L96_B.ascent * 3 / 4;
        int tw = c.text(L96_B, L, base, tm.c_str(), kInk, -3);
        TextBuf<40> one, two;
        one.add("Week ").num(isoWeek(t)).add(", day ").num(dayOfYear(t)).add(".");
        int left = 365 + ((t.year % 4 == 0) ? 1 : 0) - dayOfYear(t);
        two.num(left).add(left == 1 ? " day" : " days").add(" left this year.");
        c.text(L18_I, L + tw + 14, base - 24, one.c_str(), kInk);
        c.text(L18_I, L + tw + 14, base, fit(L18_I, two.c_str(), R - L - tw - 14, buf, sizeof buf), kInk);
        hit(Rect(0, y, kScreenW, base - y + 10), "Clock");
        y = base + 18;
        c.fillRect(Rect(L, y, W, 1), kInk);
    }
    // Two columns: the weather, the day
    bool wx = w.show & kPartWeather, ev = w.show & kPartEvents;
    if (wx || ev) {
        int top = y + 12, colW = (W - 29) / 2, bottom = top;
        auto column = [&](int x, int cw, bool weather) {
            caption(c, x, top + 11, weather ? "WEATHER" : "TODAY");
            int yy = top + 11 + 8;
            if (weather) {
                TextBuf<64> head;
                TextBuf<32> change;
                const char* adj = weatherSky(f.code) == Sky::Sun ? "Bright" : weatherSky(f.code) == Sky::Partly ? "Mixed"
                                  : weatherSky(f.code) == Sky::Rain ? "Wet" : "Grey";
                head.add(adj).add(" ").add(partOfDay(t.hour));
                if (skyChange(f, change)) head.add(", ").add(change.c_str());
                int n = c.textWrapped(L24_B, x, yy + 22, cw, 27, head.c_str(), kInk, 3);
                yy += 22 + (n - 1) * 27 + 10;
                TextBuf<160> body;
                body.add(weatherCondition(f.code)).add(" and ").num(roundTemp(f.temperature)).add("° now, reaching ")
                    .num(f.high).add("°. Low of ").num(f.low).add("° tonight.");
                if (f.rainChance >= 30) body.add(" ").num(f.rainChance).add("% chance of rain.");
                n = c.textWrapped(L15_R, x, yy + 14, cw, 22, body.c_str(), kInk, 6);
                yy += 14 + (n - 1) * 22;
                hit(Rect(x - 6, top, cw + 12, yy - top + 10), "Weather");
            } else {
                UpcomingEvent evs[6];
                int n = todayEvents(t, evs, 6);
                TextBuf<48> head;
                head.add(numberWord(n)).add(n == 1 ? " thing" : " things").add(" on the calendar");
                int lines = c.textWrapped(L24_B, x, yy + 22, cw, 27, head.c_str(), kInk, 3);
                yy += 22 + (lines - 1) * 27 + 10;
                for (int k = 0; k < n && k < 5; k++) {
                    yy += k ? 24 : 14;
                    int xx = x;
                    if (evs[k].hour >= 0) {
                        TextBuf<8> tm;
                        hhmm(tm, evs[k].hour, evs[k].minute);
                        xx += c.text(L15_B, x, yy, tm.c_str(), kInk) + 8;
                    }
                    c.text(L15_R, xx, yy, fit(L15_R, evs[k].title, x + cw - xx, buf, sizeof buf), kInk);
                }
                hit(Rect(x - 6, top, cw + 12, yy - top + 10), "Calendar");
            }
            if (yy > bottom) bottom = yy;
        };
        if (wx && ev) {
            column(L, colW, true);
            column(L + colW + 29, colW, false);
            c.fillRect(Rect(L + colW + 14, top, 1, bottom - top + 6), kInk);
        } else {
            column(L, W, wx);
        }
        y = bottom + 16;
    }
    // Notices (to-dos) and the serial (the book)
    bool td = (w.show & kPartTodo) && store().listCount > 0, rd = (w.show & kPartReading) && bookNow() >= 0;
    if (td || rd) {
        c.fillRect(Rect(L, y, W, 1), kInk);
        c.fillRect(Rect(L, y + 3, W, 1), kInk);
        int top = y + 14, colW = (td && rd) ? (W - 14) / 2 : W;
        int x = L;
        if (td) {
            caption(c, x, top + 11, "NOTICES");
            int order[kMaxListItems], n = todoOrder(order);
            for (int k = 0; k < n && k < 4; k++) todoRow(c, L15_R, x, top + 40 + k * 26, colW, 16, order[k]);
            x += colW + 14;
        }
        if (rd) {
            Library& lib = library();
            int b = bookNow();
            BookInfo info;
            lib.info(b, info);
            caption(c, x, top + 11, lib.fullScreen(b) ? "COMIC" : "SERIAL");
            c.text(L18_I, x, top + 40, fit(L18_I, lib.title(b), colW, buf, sizeof buf), kInk);
            TextBuf<80> line;
            int sec = 0, pg = 0;
            if (lib.position(b, sec, pg) && (sec || pg)) line.add(lib.fullScreen(b) ? "Page " : "Chapter ").num(sec + 1).add(" continues. ");
            line.num(info.permille < 0 ? 0 : info.permille / 10).add("% read.");
            c.textWrapped(L15_R, x, top + 64, colW, 22, line.c_str(), kInk, 3);
            hit(Rect(x - 6, top, colW + 12, 110), "Reader");
        }
    }
}

// ---- Bento: rounded tiles, the important ones black. ----

void tile(Canvas& c, const Rect& r, bool black) {
    if (black) c.fillRoundRect((float)r.x, (float)r.y, (float)r.w, (float)r.h, 20, kInk);
    else c.strokeRoundRect(r.x + 1.5f, r.y + 1.5f, r.w - 3.0f, r.h - 3.0f, 18.5f, 3, kInk);
}

void bento(Canvas& c, const WallRec& w, Context& ctx) {
    const Time& t = ctx.time();
    char buf[96];
    TextBuf<24> hello;
    hello.add("Good ").add(t.hour < 5 || t.hour >= 22 ? "night" : partOfDay(t.hour));
    int hw = c.text(F22_6, 16, 24 + F22_6.ascent, hello.c_str(), kInk);
    wallDots(c, 16 + hw + 14, 24 + F22_6.ascent - 8);
    // The big black tile: the time and the date (or just the date)
    Rect top(16, 72, 448, 180);
    tile(c, top, true);
    TextBuf<40> date;
    date.add(dayName(t.weekday)).add(", ").num(t.day).add(" ").add(monthName(t.month));
    if (w.show & kPartTime) {
        TextBuf<8> tm;
        hhmm(tm, t.hour, t.minute);
        c.text(F112_7, 32, 88 + F112_7.ascent * 3 / 4, tm.c_str(), kPaper, -5);
        c.text(F18_6, 32, 228, date.c_str(), kPaper);
        hit(top, "Clock");
    } else {
        c.text(F38_7, 32, 150, dayName(t.weekday), kPaper);
        TextBuf<24> d2;
        d2.num(t.day).add(" ").add(monthName(t.month));
        c.text(F30_7, 32, 200, d2.c_str(), kPaper);
        hit(top, "Calendar");
    }
    // Middle row: weather (left), battery and next (right)
    bool wx = w.show & kPartWeather, bat = w.show & kPartBattery, ev = w.show & kPartEvents;
    int y = 264;
    if (wx || bat || ev) {
        bool right = bat || ev;
        Rect wr(16, y, right ? 218 : 448, 218);
        if (wx) {
            const Forecast& f = weatherNow(t);
            tile(c, wr, false);
            skyGlyph(c, weatherSky(f.code), (float)wr.x + 16, (float)wr.y + 16, 56);
            TextBuf<8> tp;
            tempText(tp, f.temperature);
            c.text(F64_7, wr.x + 16, wr.y + 84 + F64_7.ascent * 3 / 4, tp.c_str(), kInk, -2);
            TextBuf<48> line;
            TextBuf<32> change;
            if (skyChange(f, change)) { line.add(change.c_str()); line.add(" · "); }
            line.add("high ").num(f.high).add("°");
            char* q = (char*)line.c_str();
            if (*q >= 'a' && *q <= 'z') *q -= 32;
            c.text(F15_4, wr.x + 16, wr.y + 194, fit(F15_4, line.c_str(), wr.w - 32, buf, sizeof buf), kInk);
            hit(wr, "Weather");
        }
        int rx = wx ? 246 : 16, rw = wx ? 218 : 448;
        int bh = (bat && ev) ? 103 : 218;
        if (bat) {
            Rect br(rx, y, rw, bh);
            tile(c, br, false);
            float lvl = ctx.batteryLevel();
            int cy = br.y + br.h / 2;
            caption(c, br.x + 16, cy - 8, "BATTERY");
            TextBuf<8> pct;
            if (lvl >= 0) pct.num((int)(lvl * 100 + 0.5f)).add("%"); else pct.add("–");
            int pw = textRight(c, F18_6, br.right() - 16, cy + 24, pct.c_str());
            Rect bar(br.x + 16, cy + 10, br.w - 32 - pw - 12, 18);
            c.strokeRoundRect(bar.x + 1.25f, bar.y + 1.25f, bar.w - 2.5f, bar.h - 2.5f, 9, 2.5f, kInk);
            if (lvl > 0) c.fillRoundRect(bar.x + 5.0f, bar.y + 5.0f, (bar.w - 10) * (lvl > 1 ? 1 : lvl), bar.h - 10.0f, 4, kInk);
        }
        if (ev) {
            Rect nr(rx, bat ? y + bh + 12 : y, rw, bat ? 103 : 218);
            tile(c, nr, true);
            UpcomingEvent e[1];
            int cy = nr.y + nr.h / 2;
            if (calendarUpcoming(t, e, 1)) {
                TextBuf<32> cap;
                TextBuf<24> when;
                if (e[0].daysAway == 0 && e[0].hour >= 0) { TextBuf<8> h; hhmm(h, e[0].hour, e[0].minute); when.add(h.c_str()); }
                else whenText(when, e[0]);
                cap.add("NEXT · ").add(when.c_str());
                for (char* q = (char*)cap.c_str(); *q; q++) if (*q >= 'a' && *q <= 'z') *q -= 32;
                caption(c, nr.x + 16, cy - 8, cap.c_str(), kPaper);
                c.text(F22_6, nr.x + 16, cy + 22, fit(F22_6, e[0].title, nr.w - 32, buf, sizeof buf), kPaper);
            } else {
                caption(c, nr.x + 16, cy - 8, "NEXT", kPaper);
                c.text(F22_6, nr.x + 16, cy + 22, "Nothing planned", kPaper);
            }
            hit(nr, "Calendar");
        }
        y += 230;
    }
    // Bottom row: to-dos and the book
    bool td = (w.show & kPartTodo) && store().listCount > 0, rd = (w.show & kPartReading) && bookNow() >= 0;
    int h = kScreenH - 16 - y;
    if (td) {
        Rect tr(16, y, rd ? 290 : 448, h);
        tile(c, tr, false);
        TextBuf<24> cap;
        cap.add("TO DO");
        caption(c, tr.x + 16, tr.y + 28, cap.c_str());
        int order[kMaxListItems], n = todoOrder(order);
        int rows = (h - 60) / 36;
        for (int k = 0; k < n && k < rows; k++) todoRow(c, F18_4, tr.x + 16, tr.y + 70 + k * 36, tr.w - 32, 22, order[k]);
        hit(tr, "To-do");
    }
    if (rd) {
        Rect rr(td ? 318 : 16, y, td ? 146 : 448, h);
        tile(c, rr, false);
        caption(c, rr.x + 16, rr.y + 28, "READING");
        Library& lib = library();
        int b = bookNow();
        BookInfo info;
        lib.info(b, info);
        Rect book(rr.x + 16, rr.y + 42, rr.w - 32, rr.h - 42 - 56);
        c.strokeRoundRect(book.x + 1.25f, book.y + 1.25f, book.w - 2.5f, book.h - 2.5f, 6, 2.5f, kInk);
        c.textWrapped(B22_B, book.x + 10, book.y + book.h / 2 - 4, book.w - 20, 26,
                      fit(B22_B, lib.title(b), (book.w - 20) * 3, buf, sizeof buf), kInk, 3);
        int pm = info.permille < 0 ? 0 : info.permille;
        Rect bar(rr.x + 16, rr.bottom() - 46, rr.w - 32, 10);
        c.strokeRoundRect(bar.x + 1.0f, bar.y + 1.0f, bar.w - 2.0f, bar.h - 2.0f, 4, 2, kInk);
        c.fillRect(Rect(bar.x, bar.y, bar.w * pm / 1000, bar.h), kInk);
        TextBuf<8> pct;
        pct.num(pm / 10).add("%");
        c.text(F15_6, rr.x + 16, rr.bottom() - 16, pct.c_str(), kInk);
        hit(rr, "Reader");
    }
}

// ---- Terminal: the wall as a command's output, white on black. ----

void lower(TextBuf<96>& out, const char* s, bool underscores = false) {
    for (const char* q = s; *q; q++) {
        char ch[2] = {(*q >= 'A' && *q <= 'Z') ? (char)(*q + 32) : *q, 0};
        if (underscores && ch[0] == ' ') ch[0] = '_';
        out.add(ch);
    }
}

void terminalWall(Canvas& c, const WallRec& w, Context& ctx) {
    const Time& t = ctx.time();
    const Font& f = M16_R;
    const Font& b = M15_B;
    const int x = 20, lh = 25;
    int y = 24 + f.ascent;
    char buf[96];
    auto line = [&](const char* s, bool bold = false) {
        c.text(bold ? M16_R : f, x, y, fit(f, s, kScreenW - 2 * x, buf, sizeof buf), kInk);
        if (bold) c.text(f, x + 1, y, buf, kInk);  // a heavier line
        y += lh;
    };
    TextBuf<96> cmd;
    cmd.add("relax@sticky:~$ wall ");
    lower(cmd, w.name, true);
    c.text(f, x, y, fit(f, cmd.c_str(), kScreenW - 160, buf, sizeof buf), kInk);
    y += lh;
    if (w.show & kPartTime) {
        TextBuf<8> tm;
        hhmm(tm, t.hour, t.minute);
        int base = y - lh + 14 + M76_B.ascent * 3 / 4 + 8;
        c.text(M76_B, x, base, tm.c_str(), kInk);
        hit(Rect(0, y - lh, kScreenW, base - y + lh + 10), "Clock");
        y = base + lh + 4;
    }
    TextBuf<64> d;
    static const char* wd[7] = {"sun", "mon", "tue", "wed", "thu", "fri", "sat"};
    d.add(wd[t.weekday % 7]).add(" ").num(t.year).add("-");
    { TextBuf<8> m; two(m, t.month); d.add(m.c_str()).add("-"); }
    { TextBuf<8> dd; two(dd, t.day); d.add(dd.c_str()); }
    d.add("  wk").num(isoWeek(t));
    line(d.c_str());
    (void)b;
    if (w.show & kPartWeather) {
        y += lh;
        int top = y - lh;
        line("> weather", true);
        const Forecast& fc = weatherNow(t);
        auto wline = [&](const char* when, int temp, int code) {
            TextBuf<96> s;
            TextBuf<8> tp;
            tp.num(temp).add("°");
            s.add("  ").add(when);
            { int len = 0; while (when[len]) len++; for (int k = len; k < 6; k++) s.add(" "); }
            s.add(tp.c_str());
            for (int k = Canvas::measure(f, tp.c_str()) / Canvas::measure(f, " "); k < 5; k++) s.add(" ");
            lower(s, weatherCondition(code));
            line(s.c_str());
        };
        wline("now", roundTemp(fc.temperature), fc.code);
        for (int k = 3; k < 8; k += 3) {
            TextBuf<8> h;
            two(h, fc.hours[k].hour);
            h.add("h");
            wline(h.c_str(), fc.hours[k].temperature, fc.hours[k].code);
        }
        TextBuf<64> lo;
        lo.add("  low   ").num(fc.low).add("°");
        if (fc.rainChance >= 30) lo.add("  rain ").num(fc.rainChance).add("%");
        line(lo.c_str());
        hit(Rect(0, top, kScreenW, y - top), "Weather");
    }
    if (w.show & kPartEvents) {
        y += lh;
        int top = y - lh;
        line("> today", true);
        UpcomingEvent ev[4];
        int n = todayEvents(t, ev, 4);
        if (!n) line("  nothing planned");
        for (int k = 0; k < n && k < 3; k++) {
            TextBuf<96> s;
            s.add("  ");
            if (ev[k].hour >= 0) { TextBuf<8> tm; hhmm(tm, ev[k].hour, ev[k].minute); s.add(tm.c_str()); }
            else s.add("all day");
            s.add("  ");
            lower(s, ev[k].title);
            line(s.c_str());
        }
        hit(Rect(0, top, kScreenW, y - top), "Calendar");
    }
    if ((w.show & kPartTodo) && store().listCount > 0) {
        y += lh;
        TextBuf<32> h;
        h.add("> todo (").num(todoLeft()).add(" left)");
        line(h.c_str(), true);
        int order[kMaxListItems], n = todoOrder(order);
        const ListRec& l = store().lists[0];
        for (int k = 0; k < n && k < 4; k++) {
            TextBuf<96> s;
            s.add(l.done[order[k]] ? "  [x] " : "  [ ] ");
            lower(s, l.items[order[k]]);
            hit(Rect(0, y - lh + 6, kScreenW, lh), "", order[k]);
            line(s.c_str());
        }
    }
    if ((w.show & kPartReading) && bookNow() >= 0) {
        y += lh;
        int top = y - lh;
        line("> reading", true);
        Library& lib = library();
        int bk = bookNow();
        BookInfo info;
        lib.info(bk, info);
        int pm = info.permille < 0 ? 0 : info.permille;
        TextBuf<96> s, name;
        lower(name, lib.title(bk), true);
        s.add("  ").add(fit(f, name.c_str(), 150, buf, sizeof buf)).add("  [");
        for (int k = 0; k < 16; k++) s.add(k < pm * 16 / 1000 ? "#" : "-");
        s.add("] ").num(pm / 10).add("%");
        line(s.c_str());
        hit(Rect(0, top, kScreenW, y - top), "Reader");
    }
    y += lh;
    int pw = c.text(f, x, y, "relax@sticky:~$ ", kInk);
    c.fillRect(Rect(x + pw, y - f.ascent + 2, 10, f.ascent), kInk);  // the cursor
    invert(c, Rect(0, 0, kScreenW, kScreenH), 0);  // white on black
}

// The skins' header: the wall's name and the dots.
void skinHeader(Canvas& c, const WallRec& w) {
    if (gStyle == WallStyle::Newspaper) {
        int x = 16 + c.text(L40_B, 16, 50, w.name, kInk, -0.5f) + 14;
        wallDots(c, x, 38);
        c.fillRect(Rect(16, 58, kScreenW - 32, 4), kInk);
        return;
    }
    if (terminal()) {
        TextBuf<64> p;
        p.add("relax@sticky:~$ wall ");
        for (const char* q = w.name; *q; q++) { char ch[2] = {(*q >= 'A' && *q <= 'Z') ? (char)(*q + 32) : *q, 0}; p.add(ch[0] == ' ' ? "_" : ch); }
        char buf[80];
        c.text(M15_R, 16, 44, fit(M15_R, p.c_str(), kScreenW - 160, buf, sizeof buf), kInk);
        return;
    }
    int x = 16 + c.text(F22_6, 16, 24 + F22_6.ascent, w.name, kInk) + 14;
    wallDots(c, x, 24 + F22_6.ascent - 8);
}

}  // namespace

const WallRec& WallApp::wall() const {
    Walls& ws = walls();
    if (ws.count == 0) seedWalls(ws);
    if (ws.current < 0 || ws.current >= ws.count) ws.current = 0;
    return ws.walls[ws.current];
}

// A layout's parts that are shown (ticked, and offered by the layout).
static uint8_t partsShown(const WallRec& w) { return w.show & wallStyleInfo(w.style).parts; }

int WallApp::updates() const {
    const WallRec& w = wall();
    if (wallStyleInfo(w.style).layout) {
        uint8_t p = partsShown(w);
        if (w.style == WallStyle::Timeline || (p & (kPartTime | kPartDay))) return 1;
        return (p & (kPartWeather | kPartEvents)) ? 2 : 0;
    }
    int most = 0;
    for (int i = 0; i < w.count; i++) {
        int u = widgetInfo(w.widgets[i].kind).update;
        if (u == 1) return 1;
        if (u > most) most = u;
    }
    return most;
}

bool WallApp::pillShowsTime() const {
    const WallRec& w = wall();
    if (wallStyleInfo(w.style).layout) return !(partsShown(w) & kPartTime) && w.style != WallStyle::Timeline;
    for (int i = 0; i < w.count; i++)
        if (widgetInfo(w.widgets[i].kind).update == 1) return false;  // a clock on the wall
    return true;
}

int WallApp::wakeIn(const Time& t) const {
    switch (updates()) {
        case 1: return 60 - t.second;
        case 2: return (59 - t.minute) * 60 + (60 - t.second) + 30;
        default: return -1;
    }
}

bool WallApp::wakeNeedsNetwork(const Time& shown) const {
    const WallRec& w = wall();
    bool hourly = false;
    if (wallStyleInfo(w.style).layout) hourly = partsShown(w) & (kPartWeather | kPartEvents);
    else
        for (int i = 0; i < w.count; i++) hourly |= widgetInfo(w.widgets[i].kind).update == 2;
    if (!hourly) return false;
    // With a clock the wall wakes every minute: fetch only at the full hour.
    return updates() == 2 || shown.minute == 59;
}

void WallApp::draw(Canvas& c, Context& ctx) {
    const WallRec& w = wall();
    gHitCount = 0;
    gStyle = w.style;
    if (wallStyleInfo(w.style).layout) {
        WallRec shown = w;
        shown.show = partsShown(w);
        gStyle = WallStyle::Boxes;
        switch (w.style) {
            case WallStyle::Poster: poster(c, shown, ctx); break;
            case WallStyle::Planner: planner(c, shown, ctx); break;
            case WallStyle::Timeline: timeline(c, shown, ctx); break;
            case WallStyle::Newspaper: newspaper(c, shown, ctx); break;
            case WallStyle::Bento: bento(c, shown, ctx); break;
            case WallStyle::Terminal: terminalWall(c, shown, ctx); break;
            default: dials(c, shown, ctx); break;
        }
        return;
    }
    skinHeader(c, w);
    if (w.count == 0)
        c.textWrapped(fLine(), 28, 200, kScreenW - 56, 28,
                      "This wall is empty. Add widgets on the Sticky's web page: tap the pill, then open the address on the bottom line and choose Wall.",
                      kInk);
    for (int i = 0; i < w.count; i++) drawWidget(c, w.widgets[i], ctx);
    if (terminal()) invert(c, Rect(0, 0, kScreenW, kScreenH), 0);  // white on black
    gStyle = WallStyle::Boxes;
}

void WallApp::onMinute(Context& ctx) {
    const WallRec& w = wall();
    if (wallStyleInfo(w.style).layout) {
        int u = updates();
        if (u == 2 && ctx.time().minute != 0) return;
        if (u == 0) return;
        if (w.style == WallStyle::Poster && !(partsShown(w) & kPartEvents) && ctx.time().minute != 0)
            ctx.invalidate(Rect(0, 0, kScreenW, 300), "minute tick");
        else
            ctx.invalidate(Rect(0, 0, kScreenW, kScreenH), "minute tick");
        return;
    }
    for (int i = 0; i < w.count; i++) {
        const Widget& x = w.widgets[i];
        int u = widgetInfo(x.kind).update;
        bool now = u == 1 || (u == 2 && ctx.time().minute == 0) || x.kind == WidgetKind::CalendarNext || x.kind == WidgetKind::CalendarOne;
        if (!now) continue;
        // Terminal: the whole screen is inverted, so a region must be redrawn whole (it is, by draw()).
        ctx.invalidate(wallCell(x.col, x.row, x.w, x.h), "minute tick");
    }
}

void WallApp::move(Context& ctx, int delta) {
    Walls& ws = walls();
    if (ws.count <= 1) return;
    ws.current = (ws.current + delta + ws.count) % ws.count;
    ws.dirty = true;
    ctx.invalidate(Rect(0, 0, kScreenW, kScreenH), delta > 0 ? "next wall" : "previous wall");
}

bool WallApp::onEvent(Context& ctx, const InputEvent& e) {
    switch (e.action) {
        case Action::Next:
        case Action::SwipeLeft: move(ctx, +1); return true;
        case Action::SwipeRight: move(ctx, -1); return true;
        case Action::Tap:
            for (int k = 0; k < gHitCount; k++) {
                const Hit& h = gHits[k];
                if (!h.r.contains(e.x, e.y)) continue;
                if (h.todo >= 0 && store().listCount > 0) {
                    ListRec& l = store().lists[0];
                    if (h.todo < l.count) {
                        l.done[h.todo] = !l.done[h.todo];
                        store().listsDirty = true;
                        ctx.invalidate(Rect(0, 0, kScreenW, kScreenH), "to-do ticked");
                    }
                    return true;
                }
                if (h.app && h.app[0]) ctx.openApp(h.app);
                return true;
            }
            return false;
        default: return false;
    }
}

}  // namespace relax
