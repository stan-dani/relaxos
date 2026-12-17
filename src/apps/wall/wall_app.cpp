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

void card(Canvas& c, const Rect& r) { c.strokeRoundRect(r.x + 1.5f, r.y + 1.5f, r.w - 3.0f, r.h - 3.0f, 12.5f, 3, kInk); }
int label(Canvas& c, const Rect& r, const char* text) {
    caption(c, r.x + kPadX, r.y + kPadY + F13_6.ascent, text);
    return r.y + kPadY + F13_6.lineHeight + 6;  // where the content starts
}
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
    bool open = r.h >= 4 * 90 - 10;  // tall: no card, the time alone in the middle (the Calm wall)
    int room = r.w - 2 * kPadX;
    const Font* f = &F38_7;
    for (const Font* k : fonts) {
        int cap = k->ascent * 3 / 4;
        if (Canvas::measure(*k, tm.c_str(), -0.03f * k->ascent) <= room && cap + 46 <= r.h - 2 * kPadY) { f = k; break; }
    }
    float track = -0.03f * f->ascent;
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
    c.text(F18_4, r.x + kPadX + 4, base + 30, fit(F18_4, date.c_str(), room, buf, sizeof buf), kInk);
}

void clockSmall(Canvas& c, const Rect& r, const Time& t) {
    card(c, r);
    TextBuf<8> tm;
    hhmm(tm, t.hour, t.minute);
    const Font& f = r.h >= 170 && Canvas::measure(F64_7, tm.c_str(), -2) <= r.w - 2 * kPadX ? F64_7 : F38_7;
    int y = r.y + kPadY + f.ascent * 3 / 4 + 4;
    c.text(f, r.x + kPadX, y, tm.c_str(), kInk, -0.03f * f.ascent);
    if (r.h < 170) {  // one row: the date beside it
        TextBuf<24> d;
        d.add(dayShort(t.weekday)).add(" ").num(t.day).add(" ").add(monthShort(t.month));
        textRight(c, F15_4, r.right() - kPadX, y, d.c_str());
        return;
    }
    c.text(F15_4, r.x + kPadX, y + 28, dayName(t.weekday), kInk);
    TextBuf<24> d;
    d.num(t.day).add(" ").add(monthName(t.month));
    c.text(F15_4, r.x + kPadX, y + 48, d.c_str(), kInk);
}

void clockLine(Canvas& c, const Rect& r, const Time& t) {
    card(c, r);
    TextBuf<8> tm;
    hhmm(tm, t.hour, t.minute);
    int y = r.y + r.h / 2 + 8;
    int w = c.text(F22_6, r.x + kPadX, y, tm.c_str(), kInk);
    TextBuf<40> d;
    d.add(dayName(t.weekday)).add(", ").num(t.day).add(" ").add(monthName(t.month));
    if (Canvas::measure(F18_4, d.c_str()) > r.w - 2 * kPadX - w - 16) {
        d.len = 0; d.buf[0] = 0;
        d.add(dayShort(t.weekday)).add(" ").num(t.day).add(" ").add(monthShort(t.month));
    }
    c.text(F18_4, r.x + kPadX + w + 16, y - 1, d.c_str(), kInk);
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
        c.text(F15_4, r.x + kPadX, y + 72, fit(F15_4, line.c_str(), r.w - 2 * kPadX, buf, sizeof buf), kInk);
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
        c.text(F15_6, r.x + kPadX, base, h.c_str(), kInk);
        skyGlyph(c, weatherSky(f.hours[k].code), (float)(r.x + r.w / 2 - 12), (float)(base - 19), 24);
        TextBuf<8> tp;
        tp.num(f.hours[k].temperature).add("°");
        textRight(c, F15_4, r.right() - kPadX, base, tp.c_str());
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
    c.text(F18_4, x, y, fit(F18_4, line.c_str(), r.right() - kPadX - x, buf, sizeof buf), kInk);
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
    if (n == 0) { c.text(F16_4, r.x + kPadX, y + 20, "Nothing coming up", kInk); return; }
    char buf[64];
    for (int k = 0; k < rows && k < n; k++) {
        int base = y + 20 + k * 29;
        TextBuf<24> w;
        if (ev[k].daysAway == 0) { if (ev[k].hour < 0) w.add("All day"); else { TextBuf<8> tm; hhmm(tm, ev[k].hour, ev[k].minute); w.add(tm.c_str()); } }
        else if (ev[k].daysAway == 1) w.add("Tmrw");
        else w.add(dayShort(ev[k].date.weekday));
        c.text(F15_6, r.x + kPadX, base, w.c_str(), kInk);
        int x = r.x + kPadX + 64;
        c.text(F16_4, x, base, fit(F16_4, ev[k].title, r.right() - kPadX - x, buf, sizeof buf), kInk);
    }
}

void calendarOneW(Canvas& c, const Rect& r, const Time& t) {
    card(c, r);
    UpcomingEvent ev[1];
    int n = calendarUpcoming(t, ev, 1);
    char buf[64];
    if (r.h < 120) {  // one row
        int y = r.y + r.h / 2 + 7;
        int x = r.x + kPadX + c.text(F15_6, r.x + kPadX, y, "NEXT", kInk, 1.4f) + 14;
        if (!n) { c.text(F16_4, x, y, "Nothing coming up", kInk); return; }
        TextBuf<24> w;
        whenText(w, ev[0]);
        x += c.text(F16_4, x, y, w.c_str(), kInk) + 10;
        c.text(F16_4, x, y, fit(F16_4, ev[0].title, r.right() - kPadX - x, buf, sizeof buf), kInk);
        return;
    }
    int y = label(c, r, "NEXT");
    if (!n) { c.text(F16_4, r.x + kPadX, y + 22, "Nothing coming up", kInk); return; }
    c.text(F22_6, r.x + kPadX, y + 24, fit(F22_6, ev[0].title, r.w - 2 * kPadX, buf, sizeof buf), kInk);
    TextBuf<64> w;
    TextBuf<24> when;
    whenText(when, ev[0]);
    w.add(when.c_str());
    if (ev[0].detail && ev[0].detail[0]) w.add(" · ").add(ev[0].detail);
    c.text(F16_4, r.x + kPadX, y + 50, fit(F16_4, w.c_str(), r.w - 2 * kPadX, buf, sizeof buf), kInk);
}

// To-do: the first list. Rows are remembered for taps.
struct TodoRow { Rect r; int item; };
TodoRow gTodoRows[16];
int gTodoRowCount = 0;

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
        c.text(F16_4, x, top + 17, fit(F16_4, l.items[i], r.right() - kPadX - x, buf, sizeof buf), kInk);
        if (l.done[i]) {  // struck through
            int tw = Canvas::measure(F16_4, l.items[i]), room = r.right() - kPadX - x;
            c.fillRect(Rect(x, top + 10, tw < room ? tw : room, 2), kInk);
        }
        if (gTodoRowCount < 16) gTodoRows[gTodoRowCount++] = {Rect(r.x, top - 4, r.w, 30), i};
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
    if (info.author[0]) c.text(F15_4, x, last + 26, fit(F15_4, info.author, room, buf, sizeof buf), kInk);
    int bottom = r.bottom() - kPadY - 4;
    int section = 0, page = 0;
    bool started = lib.position(book, section, page) && info.permille >= 0;
    if (!started) { c.text(F15_4, x, bottom, "Not started", kInk); return; }
    TextBuf<32> ch;
    ch.add("Chapter ").num(section + 1);
    if (info.chapters > 0) ch.add(" of ").num(info.chapters);
    c.text(F15_4, x, bottom - 22, ch.c_str(), kInk);
    TextBuf<8> pct;
    pct.num(info.permille / 10).add("%");
    int pw = Canvas::measure(F15_6, pct.c_str());
    int bw = room - pw - 10;
    c.strokeRoundRect((float)x + 1, (float)bottom - 9, (float)bw - 2, 8, 4, 2, kInk);
    int fill = bw * info.permille / 1000;
    if (fill > 0) c.fillRoundRect((float)x, (float)bottom - 10, (float)(fill < 8 ? 8 : fill), 10, 5, kInk);
    c.text(F15_6, x + bw + 10, bottom, pct.c_str(), kInk);
}

void noteW(Canvas& c, const Rect& r) {
    card(c, r);
    int y = label(c, r, "NOTE");
    Store& s = store();
    if (s.noteCount == 0) { c.text(F16_4, r.x + kPadX, y + 20, "No notes yet", kInk); return; }
    const NoteRec& n = s.notes[0];
    char buf[64];
    int lines = (r.bottom() - 10 - y) / 30;
    if (n.title[0]) {
        c.text(F17_6, r.x + kPadX, y + 20, fit(F17_6, n.title, r.w - 2 * kPadX, buf, sizeof buf), kInk);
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
        int x = r.x + kPadX + c.text(F15_6, r.x + kPadX, y - 1, "INDOOR", kInk, 1.4f) + 14;
        x += c.text(F22_6, x, y, tp.c_str(), kInk) + 12;
        return;
    }
    int y = label(c, r, "INDOOR");
    c.text(F38_7, r.x + kPadX, y + 40, tp.c_str(), kInk, -1);
    c.text(F15_4, r.x + kPadX, y + 68, hum.c_str(), kInk);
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
    c.text(F16_4, r.x + kPadX, y, fit(F16_4, s.c_str(), r.w - 2 * kPadX, buf, sizeof buf), kInk);
}

void drawWidget(Canvas& c, const Widget& w, Context& ctx) {
    Rect r = wallCell(w.col, w.row, w.w, w.h);
    const Time& t = ctx.time();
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
}

}  // namespace

const WallRec& WallApp::wall() const {
    Walls& ws = walls();
    if (ws.count == 0) seedWalls(ws);
    if (ws.current < 0 || ws.current >= ws.count) ws.current = 0;
    return ws.walls[ws.current];
}

int WallApp::updates() const {
    const WallRec& w = wall();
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
    for (int i = 0; i < w.count; i++) hourly |= widgetInfo(w.widgets[i].kind).update == 2;
    if (!hourly) return false;
    // With a clock the wall wakes every minute: fetch only at the full hour.
    return updates() == 2 || shown.minute == 59;
}

void WallApp::draw(Canvas& c, Context& ctx) {
    const WallRec& w = wall();
    gTodoRowCount = 0;
    // The wall's name, and where it is among the walls.
    int x = 16 + c.text(F22_6, 16, 24 + F22_6.ascent, w.name, kInk) + 14;
    int n = walls().count;
    if (n > 1)
        for (int k = 0; k < n; k++) {
            float cx = x + k * 16 + 5;
            if (k == walls().current) c.disc(cx, 24 + F22_6.ascent - 8, 5, kInk);
            else c.ring(cx, 24 + F22_6.ascent - 8, 4, 2, kInk);
        }
    if (w.count == 0) {
        c.textWrapped(F18_4, 28, 200, kScreenW - 56, 28,
                      "This wall is empty. Add widgets on the Sticky's web page: tap the pill, then open the address on the bottom line and choose Wall.",
                      kInk);
        return;
    }
    for (int i = 0; i < w.count; i++) drawWidget(c, w.widgets[i], ctx);
}

void WallApp::onMinute(Context& ctx) {
    const WallRec& w = wall();
    for (int i = 0; i < w.count; i++) {
        const Widget& x = w.widgets[i];
        int u = widgetInfo(x.kind).update;
        bool now = u == 1 || (u == 2 && ctx.time().minute == 0) || x.kind == WidgetKind::CalendarNext || x.kind == WidgetKind::CalendarOne;
        if (now) ctx.invalidate(wallCell(x.col, x.row, x.w, x.h), "minute tick");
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
        case Action::Tap: {
            const WallRec& w = wall();
            for (int i = 0; i < w.count; i++) {
                const Widget& x = w.widgets[i];
                Rect r = wallCell(x.col, x.row, x.w, x.h);
                if (!r.contains(e.x, e.y)) continue;
                if (x.kind == WidgetKind::Todo && store().listCount > 0) {
                    for (int k = 0; k < gTodoRowCount; k++)
                        if (gTodoRows[k].r.contains(e.x, e.y)) {
                            ListRec& l = store().lists[0];
                            l.done[gTodoRows[k].item] = !l.done[gTodoRows[k].item];
                            store().listsDirty = true;
                            ctx.invalidate(r, "to-do ticked");
                            return true;
                        }
                }
                const char* app = widgetInfo(x.kind).app;
                if (app[0]) ctx.openApp(app);
                return true;
            }
            return false;
        }
        default: return false;
    }
}

}  // namespace relax
