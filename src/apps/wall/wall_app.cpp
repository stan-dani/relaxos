// The Wall: your arrangement of widgets, drawn in a style (design "RelaxOS Wall widgets", 18 Dec).
// Every widget works at every size: small shows the key number, bigger sizes add a caption, more
// lines, a progress bar or a picture. The style decides the frame, the type and a few special
// forms (Dials draws numbers as rings, Timeline hangs widgets on a line).
#include "wall_app.h"
#include "../apps.h"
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

WallStyle gStyle = WallStyle::Boxes;
bool gFull = false;   // the wall being drawn is full screen
uint8_t gCol = kInk;  // the widget's ink (white on Bento's black tiles)

enum class Family { Sans, Serif, Mono };
Family family() {
    switch (gStyle) {
        case WallStyle::Newspaper: case WallStyle::Planner: return Family::Serif;
        case WallStyle::Terminal: return Family::Mono;
        default: return Family::Sans;
    }
}

// ---- Text ----

// Big fonts, largest first. digits: the font has only "0123456789:%.-°".
struct Big { const Font* f; bool digits; };
const Big kSansBig[] = {{&F230_7, true}, {&F170_7, true}, {&F148_7, true}, {&F112_7, true}, {&F96_7, true},
                        {&F64_7, true}, {&F38_7, false}, {&F34_7, false}, {&F30_7, false}, {&F26_5, false},
                        {&F22_6, false}, {&F18_6, false}, {&F15_6, false}, {&F13_6, false}};
const Big kSerifBig[] = {{&L96_B, true}, {&L72_B, true}, {&L64_B, true}, {&L40_B, false}, {&L28_B, false},
                         {&L24_B, false}, {&B22_B, false}, {&L15_B, false}};
const Big kMonoBig[] = {{&M96_B, true}, {&M76_B, true}, {&M64_B, true}, {&M22_B, false}, {&M15_B, false}};

bool onlyDigits(const char* s) {
    for (const unsigned char* q = (const unsigned char*)s; *q; q++) {
        if (*q == 0xC2 && q[1] == 0xB0) { q++; continue; }  // °
        if (!((*q >= '0' && *q <= '9') || *q == ':' || *q == '%' || *q == '.' || *q == '-')) return false;
    }
    return true;
}

float trackOf(const Font& f) { return family() == Family::Mono ? 0.0f : -0.03f * f.size; }

// The largest font of the style that fits `text` in w x h (h: the height of a capital).
const Font& bigFont(const char* text, int w, int h) {
    const Big* list = kSansBig;
    int n = sizeof kSansBig / sizeof *kSansBig;
    if (family() == Family::Serif) { list = kSerifBig; n = sizeof kSerifBig / sizeof *kSerifBig; }
    if (family() == Family::Mono) { list = kMonoBig; n = sizeof kMonoBig / sizeof *kMonoBig; }
    bool digits = onlyDigits(text);
    for (int i = 0; i < n; i++) {
        if (list[i].digits && !digits) continue;
        const Font& f = *list[i].f;
        if (f.ascent * 3 / 4 <= h && Canvas::measure(f, text, trackOf(f)) <= w) return f;
    }
    return *list[n - 1].f;
}

const Font& bodyFont() {
    switch (family()) {
        case Family::Serif: return gStyle == WallStyle::Planner ? L18_I : L15_R;
        case Family::Mono: return M15_R;
        default: return F15_4;
    }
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
template <int N> void lower(TextBuf<N>& out, const char* s) {
    for (const char* q = s; *q; q++) { char ch[2] = {(*q >= 'A' && *q <= 'Z') ? (char)(*q + 32) : *q, 0}; out.add(ch); }
}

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

// Where a tap goes: filled in while drawing (to-do rows first, then whole widgets).
struct Hit { Rect r; const char* app; int todo; int item; };
Hit gHits[40];
int gHitCount = 0;
void hit(const Rect& r, const char* app, int todo = -1, int item = -1) { if (gHitCount < 40) gHits[gHitCount++] = {r, app, todo, item}; }

int roundTemp(float t) { return (int)(t < 0 ? t - 0.5f : t + 0.5f); }

int dayOfYear(const Time& t) {
    static const int start[12] = {0, 31, 59, 90, 120, 151, 181, 212, 243, 273, 304, 334};
    bool leap = (t.year % 4 == 0 && t.year % 100 != 0) || t.year % 400 == 0;
    return start[(t.month + 11) % 12] + t.day + (leap && t.month > 2 ? 1 : 0);
}
int isoWeek(const Time& t) {
    int wd = t.weekday == 0 ? 7 : t.weekday;
    int w = (dayOfYear(t) - wd + 10) / 7;
    return w < 1 ? 52 : w > 52 ? 1 : w;
}

// "sun by noon": the first coming hour whose sky differs from now.
bool skyChange(const Forecast& f, TextBuf<32>& out) {
    static const char* word[4] = {"sun", "some sun", "clouds", "rain"};
    Sky now = weatherSky(f.code);
    for (int k = 1; k < 8; k++) {
        Sky s = weatherSky(f.hours[k].code);
        if (s == now) continue;
        out.add(word[(int)s]).add(" by ");
        if (f.hours[k].hour == 12) out.add("noon");
        else { TextBuf<8> h; two(h, f.hours[k].hour); out.add(h.c_str()).add(":00"); }
        return true;
    }
    return false;
}

// ---- What a widget says ----

struct Content {
    TextBuf<40> label;       // "WEATHER"
    TextBuf<64> big;         // "3°"
    TextBuf<96> lines[3];    // more, as room allows
    int lineCount = 0;
    float frac = -1;         // a share (battery, reading, the day), -1 none
    bool bar = false;        // show `frac` as a bar under the lines
    bool sky = false; Sky skyKind = Sky::Cloud;
    bool todo = false, photo = false, scene = false, game = false;
    int item = -1;           // the photo, game, book or Drift scene shown
    const char* app = "";
};

void addLine(Content& d, const char* s) { if (d.lineCount < 3) d.lines[d.lineCount++].add(s); }

int currentPhoto(const Time& t) {
    int n = store().photoCount;
    return n > 0 ? (dayOfYear(t) * 24 + t.hour) % n : -1;  // changes every hour
}

void describe(const Widget& w, Context& ctx, Content& d) {
    WidgetKind k = w.kind;
    int opt = w.opt;
    const Time& t = ctx.time();
    d.app = widgetInfo(k).app;
    switch (k) {
        case WidgetKind::Clock: {
            d.label.add("TIME");
            TextBuf<8> tm; hhmm(tm, t.hour, t.minute); d.big.add(tm.c_str());
            TextBuf<40> l; l.add(dayName(t.weekday)).add(", ").num(t.day).add(" ").add(monthName(t.month)); addLine(d, l.c_str());
            d.frac = (t.hour * 60 + t.minute) / 1440.0f;
            break;
        }
        case WidgetKind::Weather: {
            const Forecast& f = weatherNow(t);
            d.label.add("WEATHER");
            d.big.num(roundTemp(f.temperature)).add("°");
            d.sky = true; d.skyKind = weatherSky(f.code);
            TextBuf<64> l; l.add(weatherCondition(f.code));
            TextBuf<32> ch; if (skyChange(f, ch)) l.add(", ").add(ch.c_str());
            addLine(d, l.c_str());
            TextBuf<48> l2; l2.add("High ").num(f.high).add("° · low ").num(f.low).add("°");
            if (f.rainChance >= 30) l2.add(" · rain ").num(f.rainChance).add("%");
            addLine(d, l2.c_str());
            break;
        }
        case WidgetKind::Calendar: {
            UpcomingEvent ev[3];
            int n = calendarUpcoming(t, ev, 3);
            if (!n) { d.label.add("CALENDAR"); d.big.add("Free"); addLine(d, "Nothing coming up"); break; }
            d.label.add("NEXT");
            if (ev[0].daysAway == 1) d.label.add(" · TOMORROW");
            else if (ev[0].daysAway > 1) { d.label.add(" · "); TextBuf<8> w; w.add(dayShort(ev[0].date.weekday)); for (char* q = (char*)w.c_str(); *q; q++) if (*q >= 'a' && *q <= 'z') *q -= 32; d.label.add(w.c_str()); }
            if (ev[0].hour >= 0) { TextBuf<8> tm; hhmm(tm, ev[0].hour, ev[0].minute); d.label.add(" · ").add(tm.c_str()); }
            d.big.add(ev[0].title);
            for (int i = 1; i < n; i++) {
                TextBuf<96> l;
                if (ev[i].hour >= 0) { TextBuf<8> tm; hhmm(tm, ev[i].hour, ev[i].minute); l.add(tm.c_str()).add(" "); }
                if (ev[i].daysAway == 1) l.add("tmrw ");
                l.add(ev[i].title);
                addLine(d, l.c_str());
            }
            break;
        }
        case WidgetKind::Todo: {
            int left = 0, all = 0;
            if (store().listCount > 0) { const ListRec& l = store().lists[0]; all = l.count; for (int i = 0; i < l.count; i++) left += !l.done[i]; }
            d.label.add("TO DO · ").num(left).add(" LEFT");
            d.big.num(left).add(" left");
            d.frac = all ? (float)(all - left) / all : 0;
            d.todo = true;
            break;
        }
        case WidgetKind::Reader: {
            Library& lib = library();
            d.label.add("READING");
            if (lib.count() == 0) { d.big.add("No books"); addLine(d, "Add some in the setup app"); break; }
            int b = lib.find(w.pick);  // the chosen book, by its file
            if (b < 0) b = opt > 0 && opt - 1 < lib.count() && !w.pick[0] ? opt - 1 : currentBook();  // or the one being read
            if (b < 0 || b >= lib.count()) b = 0;
            d.item = b;
            if (opt > 0 && b != currentBook()) { d.label.len = 0; d.label.buf[0] = 0; d.label.add("BOOK"); }
            BookInfo info; lib.info(b, info);
            d.big.add(lib.title(b));
            int pm = info.permille < 0 ? 0 : info.permille;
            int sec = 0, pg = 0;
            TextBuf<64> l;
            if (lib.position(b, sec, pg) && (sec || pg)) l.add(lib.fullScreen(b) ? "Page " : "Chapter ").num(sec + 1).add(" · ");
            l.num(pm / 10).add("%");
            addLine(d, l.c_str());
            if (info.author && info.author[0]) addLine(d, info.author);
            d.frac = pm / 1000.0f; d.bar = true;
            break;
        }
        case WidgetKind::Notes: {
            d.label.add("NOTE");
            if (store().noteCount == 0) { d.big.add("No notes"); break; }
            const NoteRec& n = store().notes[0];
            d.big.add(n.title);
            if (n.body[0]) addLine(d, n.body);
            break;
        }
        case WidgetKind::Photos: {
            int p = opt > 0 && opt - 1 < store().photoCount ? opt - 1 : currentPhoto(t);  // chosen, or one an hour
            d.item = p;
            d.label.add("PHOTO");
            d.big.add(p >= 0 ? store().photos[p].name : "No photos");
            d.photo = p >= 0;
            break;
        }
        case WidgetKind::Games: {
            int g = opt > 0 && opt - 1 < appItemCount("Games") ? opt - 1 : 2;  // Sudoku unless chosen
            d.item = g;
            for (const char* q = appItemName("Games", g); *q; q++) { char ch[2] = {(*q >= 'a' && *q <= 'z') ? (char)(*q - 32) : *q, 0}; d.label.add(ch); }
            const char* meta = appItemMeta("Games", g);
            d.big.add(meta[0] ? meta : "Play");
            addLine(d, "Tap to play");
            d.game = true;
            break;
        }
        case WidgetKind::Drift:
            static const char* names[5] = {"Lake", "Rain", "Snow", "Night", "Falls"};
            d.item = opt > 0 && opt <= 5 ? opt - 1 : 0;
            d.label.add("DRIFT");
            d.big.add(names[d.item]);
            d.scene = true;
            break;
        case WidgetKind::Day: {
            int mins = t.hour * 60 + t.minute;
            d.label.add("DAY");
            d.big.num(mins * 100 / 1440).add("%");
            TextBuf<40> l; l.add("Week ").num(isoWeek(t)).add(" · day ").num(dayOfYear(t)); addLine(d, l.c_str());
            d.frac = mins / 1440.0f; d.bar = true;
            break;
        }
        case WidgetKind::Battery: {
            float b = ctx.batteryLevel();
            d.label.add("BATTERY");
            if (b < 0) { d.big.add("--"); break; }
            int pct = (int)(b * 100 + 0.5f);
            d.big.num(pct).add("%");
            int days = (int)(pct / 0.4f / 24 + 0.5f);
            TextBuf<32> l; l.add("about ").num(days < 1 ? 1 : days).add(days == 1 ? " day" : " days"); addLine(d, l.c_str());
            d.frac = b; d.bar = true;
            break;
        }
        case WidgetKind::Indoor: {
            const Indoor& in = indoor();
            d.label.add("INDOOR");
            if (!in.valid) { d.big.add("--"); addLine(d, "No sensor reading yet"); break; }
            int t10 = (int)(in.temperature * 10 + (in.temperature < 0 ? -0.5f : 0.5f));
            d.big.num(t10 / 10).add(".").num(t10 < 0 ? -t10 % 10 : t10 % 10).add("°");
            TextBuf<32> l; l.add("Humidity ").num((int)(in.humidity + 0.5f)).add("%"); addLine(d, l.c_str());
            break;
        }
        default: break;
    }
}

// ---- Drawing ----

bool heroTile(WidgetKind k) { return k == WidgetKind::Clock || k == WidgetKind::Calendar; }

// The frame of a widget in the style, and the box inside it for the content.
Rect frame(Canvas& c, const Rect& r, WidgetKind k) {
    int pad = 14, left = 0;
    switch (gStyle) {
        case WallStyle::Boxes: c.strokeRoundRect(r.x + 1.5f, r.y + 1.5f, r.w - 3.0f, r.h - 3.0f, 12.5f, 3, kInk); break;
        case WallStyle::Bento:
            if (heroTile(k)) { c.fillRoundRect((float)r.x, (float)r.y, (float)r.w, (float)r.h, 20, kInk); gCol = kPaper; pad = 16; }
            else c.strokeRoundRect(r.x + 1.5f, r.y + 1.5f, r.w - 3.0f, r.h - 3.0f, 18.5f, 3, kInk);
            break;
        case WallStyle::Newspaper:
            c.fillRect(Rect(r.x, r.y, r.w, 2), kInk);
            if (r.x > 20) c.fillRect(Rect(r.x - 7, r.y + 10, 1, r.h - 10), kInk);
            pad = 10;
            break;
        case WallStyle::Poster: c.fillRect(Rect(r.x, r.y, r.w, 5), kInk); pad = 10; break;
        case WallStyle::Timeline:
            c.fillRect(Rect(r.x + 5, r.y, 2, r.h), kInk);
            c.disc(r.x + 6.0f, r.y + 14.0f, 6, kInk);
            pad = 8; left = 22;
            break;
        case WallStyle::Terminal: pad = 6; break;
        default: pad = 8; break;  // Planner, Dials
    }
    return Rect(r.x + pad + left, r.y + pad, r.w - 2 * pad - left, r.h - 2 * pad);
}

// The caption above the content; returns its height.
int drawCaption(Canvas& c, const Rect& in, const char* text) {
    if (gStyle == WallStyle::Terminal) {
        TextBuf<48> s; s.add("> "); lower(s, text);
        c.text(M15_B, in.x, in.y + M15_B.ascent, s.c_str(), gCol);
        return M15_B.lineHeight + 4;
    }
    if (gStyle == WallStyle::Planner) {  // "Weather", underlined
        TextBuf<48> s;
        bool first = true;
        for (const char* q = text; *q; q++) { char ch[2] = {first ? *q : (*q >= 'A' && *q <= 'Z' ? (char)(*q + 32) : *q), 0}; s.add(ch); first = false; }
        c.text(L15_B, in.x, in.y + L15_B.ascent, s.c_str(), gCol);
        c.fillRect(Rect(in.x, in.y + L15_B.lineHeight + 1, in.w, 1), gCol);
        return L15_B.lineHeight + 8;
    }
    caption(c, in.x, in.y + F13_6.ascent, text, gCol);
    return F13_6.lineHeight + 4;
}

void ring(Canvas& c, int cx, int cy, int r, float frac, int width) {
    for (int a = 0; a < 360; a += 8) {
        float rad = a * 3.14159265f / 180;
        c.disc(cx + r * __builtin_cosf(rad), cy + r * __builtin_sinf(rad), 1.2f, gCol);
    }
    if (frac > 0.005f) c.arc((float)cx, (float)cy, (float)r, -90, -90 + 360 * (frac > 1 ? 1 : frac), (float)width, gCol);
}

// A small Drift scene for the widget, on black: 0 Lake, 1 Rain, 2 Snow, 3 Night, 4 Falls.
int gDriftFrame = 0;  // moves the Drift widgets on, like the Drift app (WallApp::onIdle)

void driftScene(Canvas& c, const Rect& r, int scene) {
    const int f = gDriftFrame;
    c.fillRoundRect((float)r.x, (float)r.y, (float)r.w, (float)r.h, 6, kInk);
    Rect cl = r.intersect(c.clip());
    int horizon = r.y + r.h * 58 / 100;
    for (int y = cl.y; y < cl.bottom(); y++)
        for (int x = cl.x; x < cl.right(); x++) {
            float u = (float)(x - r.x) / r.w;
            int ridge = r.y + (int)(r.h * (0.38f + 0.12f * __builtin_sinf(u * 9.0f) + 0.06f * __builtin_sinf(u * 23.0f)));
            bool dots = ((x >> 1) + (y >> 1)) % 2 == 0;
            switch (scene) {
                case 1:  // rain: slanted streaks over a grey sky
                {
                    int yy = y - r.y - f * 7, xx = x - r.x + 1000 - f * 2;  // falling, a little slanted
                    if (yy < 0) yy += 7 * 1200;
                    if (((xx + yy / 3) % 9) < 2 && (yy / 6 + (xx / 9)) % 4 < 2) c.plot(x, y, kPaper);
                }
                    break;
                case 2:  // snow: white field, flakes
                    if (y > ridge + 6) c.plot(x, y, kPaper);
                    else {
                        int yy = y - r.y - f * 3 + 3000;  // flakes drift down slowly, swaying
                        int xx = x - r.x + 300 + ((yy / 24) % 2 ? (f % 4 < 2 ? 1 : 0) : 0) * 3;
                        if (((unsigned)(xx / 3 * 73856093) ^ (unsigned)(yy / 3 * 19349663)) % 23 == 0 && xx % 3 == 0 && yy % 3 == 0)
                            c.fillRect(Rect(x, y, 2, 2), kPaper);
                    }
                    break;
                case 3:  // night: stars, a dark ridge
                    if (y < ridge && x % 3 == 0 && y % 3 == 0) {
                        unsigned h = (unsigned)(x * 73856093) ^ (unsigned)(y * 19349663);
                        if (h % 37 == 0 && (h / 37 + f) % 5 != 0) c.fillRect(Rect(x, y, 2, 2), kPaper);  // some twinkle
                    }
                    break;
                case 4: {  // falls: a white band down the middle, spray at the bottom
                    int mid = r.x + r.w / 2, half = r.w / 7 + (y - r.y) / 12;
                    int yy = y - f * 4 + 3000;  // the water runs down
                    if (x > mid - half && x < mid + half && ((yy >> 1) + (x >> 2)) % 3) c.plot(x, y, kPaper);
                    else if (y > r.bottom() - r.h / 5 && (((x >> 1) + (y >> 1) + f) % 2 == 0)) c.plot(x, y, kPaper);  // spray
                    break;
                }
                default:  // lake: dotted hills down to the water
                    if (y > ridge && y < horizon && dots) c.plot(x, y, kPaper);
                    break;
            }
        }
    if (scene == 0 || scene == 3) c.disc(r.x + r.w * 0.72f, r.y + r.h * 0.24f, r.h * 0.1f + 2, kPaper);
    if (scene == 3) c.disc(r.x + r.w * 0.72f + r.h * 0.05f, r.y + r.h * 0.22f, r.h * 0.09f + 1, kInk);  // a crescent
    if (scene == 0 || scene == 3)
        for (int k = 0; k < 3; k++) {
            int y = horizon + (k + 1) * (r.bottom() - horizon) / 4;
            int shift = ((f + k * 2) % 6 - 3) * r.w / 60;  // the ripples sway
            int x0 = r.x + r.w * (8 + k * 13) / 100 + shift, x1 = x0 + r.w * (30 + k * 7) / 100;
            if (x1 > r.right() - 6) x1 = r.right() - 6;
            c.fillRect(Rect(x0, y, x1 - x0, 2), kPaper);
        }
}

// Big words that wrap: the largest text font of the style that fits all of `text` in the box.
int wrappedBig(Canvas& c, const Rect& box, const char* text, bool draw = true) {
    const Big* list = kSansBig;
    int n = sizeof kSansBig / sizeof *kSansBig;
    if (family() == Family::Serif) { list = kSerifBig; n = sizeof kSerifBig / sizeof *kSerifBig; }
    if (family() == Family::Mono) { list = kMonoBig; n = sizeof kMonoBig / sizeof *kMonoBig; }
    for (int i = 0; i < n; i++) {
        if (list[i].digits) continue;
        const Font& f = *list[i].f;
        // Greedy wrap, counting lines.
        int lines = 1, lineW = 0, space = Canvas::measure(f, " ");
        bool ok = true;
        const char* q = text;
        while (*q && ok) {
            const char* e = q;
            while (*e && *e != ' ') e++;
            char word[40];
            int len = (int)(e - q) < 39 ? (int)(e - q) : 39;
            for (int k = 0; k < len; k++) word[k] = q[k];
            word[len] = 0;
            int ww = Canvas::measure(f, word);
            if (ww > box.w) ok = false;
            else if (lineW && lineW + space + ww > box.w) { lines++; lineW = ww; }
            else lineW += (lineW ? space : 0) + ww;
            q = *e ? e + 1 : e;
        }
        int lh = f.lineHeight;
        if (ok && lines * lh <= box.h) {
            if (draw) c.textWrapped(f, box.x, box.y + f.ascent + (box.h - lines * lh) / 2, box.w, lh, text, gCol, lines);
            return lines;
        }
    }
    if (draw) c.textWrapped(*list[n - 1].f, box.x, box.y + list[n - 1].f->ascent, box.w, list[n - 1].f->lineHeight, text, gCol, 3);
    return 0;
}

// "twenty to three", to the nearest five minutes.
void timeInWords(const Time& t, TextBuf<64>& out) {
    static const char* hours[12] = {"twelve", "one", "two", "three", "four", "five", "six", "seven", "eight", "nine", "ten", "eleven"};
    static const char* mins[6] = {"", "five", "ten", "quarter", "twenty", "twenty-five"};
    int m = (t.minute + 2) / 5 * 5, h = t.hour;
    if (m == 60) { m = 0; h++; }
    if (m > 30) h++;
    const char* hw = hours[h % 12];
    if (m == 0) out.add(hw).add(" o'clock");
    else if (m == 30) out.add("half past ").add(hw);
    else if (m < 30) out.add(mins[m / 5]).add(" past ").add(hw);
    else out.add(mins[(60 - m) / 5]).add(" to ").add(hw);
}

void clockAnalog(Canvas& c, const Rect& in, const Time& t) {
    bool wide = in.w > in.h * 16 / 10;
    int size = wide ? in.h : (in.w < in.h ? in.w : in.h);
    float r = size / 2.0f - 2, cx = in.x + (wide ? r + 2 : in.w / 2.0f), cy = in.y + in.h / 2.0f;
    c.ring(cx, cy, r, r > 60 ? 4.0f : 3.0f, gCol);
    for (int k = 0; k < 12; k++) {
        float a = k * 30 * 3.14159265f / 180, ca = __builtin_cosf(a), sa = __builtin_sinf(a);
        float in0 = k % 3 ? 0.86f : 0.78f;
        c.line(cx + ca * r * in0, cy + sa * r * in0, cx + ca * r * 0.94f, cy + sa * r * 0.94f, k % 3 ? 2.0f : 4.0f, gCol);
    }
    float mA = (t.minute * 6 - 90) * 3.14159265f / 180, hA = ((t.hour % 12) * 30 + t.minute * 0.5f - 90) * 3.14159265f / 180;
    c.line(cx, cy, cx + __builtin_cosf(hA) * r * 0.5f, cy + __builtin_sinf(hA) * r * 0.5f, r > 60 ? 7.0f : 4.0f, gCol);
    c.line(cx, cy, cx + __builtin_cosf(mA) * r * 0.8f, cy + __builtin_sinf(mA) * r * 0.8f, r > 60 ? 4.0f : 3.0f, gCol);
    c.disc(cx, cy, r > 60 ? 6.0f : 4.0f, gCol);
    if (wide) {  // the date beside the face
        Rect side(in.x + size + 16, in.y, in.w - size - 16, in.h);
        TextBuf<48> d; d.add(dayName(t.weekday)).add(" ").num(t.day).add(" ").add(monthName(t.month));
        wrappedBig(c, side, d.c_str());
    }
}

void clockDate(Canvas& c, const Rect& in, const Time& t) {
    TextBuf<8> day; day.num(t.day);
    TextBuf<40> name; name.add(dayName(t.weekday)).add(", ").add(monthName(t.month));
    TextBuf<8> tm; hhmm(tm, t.hour, t.minute);
    const Font& body = bodyFont();
    int lineH = body.lineHeight + 4;
    bool two = in.h > 3 * lineH + 30;
    const Font& f = bigFont(day.c_str(), in.w / 2, in.h - (two ? 2 * lineH : lineH) - 6);
    int cap = f.ascent * 3 / 4;
    int dw = c.text(f, in.x, in.y + cap, day.c_str(), gCol, trackOf(f));
    char buf[64];
    if (two) {
        c.text(body, in.x, in.y + cap + lineH + 4, fit(body, name.c_str(), in.w, buf, sizeof buf), gCol);
        c.text(body, in.x, in.y + cap + 2 * lineH + 4, tm.c_str(), gCol);
    } else {  // beside the number
        int x = in.x + dw + 10;
        c.text(body, x, in.y + cap / 2, fit(body, name.c_str(), in.right() - x, buf, sizeof buf), gCol);
        c.text(body, x, in.y + cap, tm.c_str(), gCol);
    }
}

void weatherHours(Canvas& c, const Rect& in, const Forecast& f) {
    int n = in.w / 54;
    if (n > 8) n = 8;
    if (n < 1) n = 1;
    int colW = in.w / n;
    const Font& small = family() == Family::Mono ? M15_R : F15_6;
    float glyph = (float)(in.h - 2 * small.lineHeight - 8);
    if (glyph > colW - 10) glyph = (float)(colW - 10);
    if (glyph < 14) glyph = 14;
    for (int k = 0; k < n; k++) {
        int cx = in.x + k * colW + colW / 2;
        TextBuf<8> h; two(h, f.hours[k].hour);
        textCentre(c, small, cx, in.y + small.ascent, h.c_str(), gCol);
        skyGlyph(c, weatherSky(f.hours[k].code), cx - glyph / 2, (float)(in.y + small.lineHeight + 4), glyph);
        TextBuf<8> tp; tp.num(f.hours[k].temperature).add("°");
        textCentre(c, small, cx, in.y + small.lineHeight + 8 + (int)glyph + small.ascent, tp.c_str(), gCol);
    }
}

void weatherIcon(Canvas& c, const Rect& in, const Forecast& f) {
    TextBuf<8> tp; tp.num(roundTemp(f.temperature)).add("°");
    bool wide = in.w > in.h * 13 / 10;
    float g = (float)(wide ? in.h : in.h * 6 / 10);
    if (g > in.w * 0.6f) g = in.w * 0.6f;
    if (wide) {
        skyGlyph(c, weatherSky(f.code), (float)in.x, (float)in.y + (in.h - g) / 2, g);
        Rect rest(in.x + (int)g + 12, in.y, in.w - (int)g - 12, in.h);
        const Font& ft = bigFont(tp.c_str(), rest.w, rest.h * 6 / 10);
        c.text(ft, rest.x, in.y + in.h / 2 + ft.ascent * 3 / 8, tp.c_str(), gCol, trackOf(ft));
    } else {
        skyGlyph(c, weatherSky(f.code), in.x + (in.w - g) / 2, (float)in.y, g);
        const Font& ft = bigFont(tp.c_str(), in.w, in.h - (int)g - 8);
        textCentre(c, ft, in.x + in.w / 2, in.bottom() - 2, tp.c_str(), gCol);
    }
}

void weatherWords(Canvas& c, const Rect& in, const Forecast& f) {
    TextBuf<160> s;
    s.add(weatherCondition(f.code)).add(", ").num(roundTemp(f.temperature)).add("°.");
    TextBuf<32> ch;
    if (skyChange(f, ch)) { char* q = (char*)ch.c_str(); if (*q >= 'a' && *q <= 'z') *q -= 32; s.add(" ").add(ch.c_str()).add("."); }
    s.add(" High ").num(f.high).add("°.");
    wrappedBig(c, in, s.c_str());
}

void drawWidget(Canvas& c, const Widget& w, Context& ctx) {
    Rect r = wallCell(w.col, w.row, w.w, w.h, gFull);
    gCol = kInk;
    Content d;
    describe(w, ctx, d);
    // Photos and Drift fill the whole widget, edge to edge, at any size (a frame around in Boxes and Bento).
    if ((d.photo || d.scene) && (w.kind == WidgetKind::Photos || w.kind == WidgetKind::Drift)) {
        if (d.scene) driftScene(c, r, d.item);
        else drawAppPicture("Photos", d.item, c, ctx, r);
        float rad = gStyle == WallStyle::Bento ? 20.0f : gStyle == WallStyle::Boxes ? 13.0f : 0.0f;
        if (rad > 0) {  // round the corners, then the frame
            for (int y = r.y; y < r.bottom(); y++)
                for (int x = r.x; x < r.right(); x++)
                    if (!insideRound(x + 0.5f - r.x, y + 0.5f - r.y, (float)r.w, (float)r.h, rad) && c.clip().contains(x, y)) c.plot(x, y, kPaper);
            c.strokeRoundRect(r.x + 1.5f, r.y + 1.5f, r.w - 3.0f, r.h - 3.0f, rad - 0.5f, 3, kInk);
        }
        hit(r, d.app, -1, d.item);  // opens that photo, or Drift on that scene
        return;
    }
    Rect in = frame(c, r, w.kind);
    bool line = r.h < 90 && r.w > 200;  // a one-row strip
    // A narrow clock (one column): hours over minutes, so the time is never cut ("11:…").
    if (!line && w.kind == WidgetKind::Clock && w.opt == 0 && gStyle != WallStyle::Dials) {
        const Font& one = bigFont(d.big.c_str(), in.w, in.h);
        if (Canvas::measure(one, d.big.c_str(), trackOf(one)) > in.w || in.h > in.w * 13 / 10) {
            const Time& t = ctx.time();
            Rect body = in;
            if (in.h >= 150) { int ch = drawCaption(c, in, d.label.c_str()); body = Rect(in.x, in.y + ch, in.w, in.h - ch); }
            TextBuf<8> hh, mm; two(hh, t.hour); two(mm, t.minute);
            int gap = 6, rowH = (body.h - gap) / 2;
            const Font& f = bigFont("88", body.w, rowH - gap);
            int cap = f.ascent * 3 / 4;
            int top = body.y + (body.h - 2 * cap - gap * 2) / 2;
            if (top < body.y) top = body.y;
            c.text(f, body.x, top + cap, hh.c_str(), gCol, trackOf(f));
            c.text(f, body.x, top + 2 * cap + gap * 2, mm.c_str(), gCol, trackOf(f));
            hit(r, d.app);
            return;
        }
    }
    // The chosen looks of the Clock and Weather widgets (not as one-row strips).
    if (!line && w.opt > 0 && (w.kind == WidgetKind::Clock || w.kind == WidgetKind::Weather)) {
        const Time& t = ctx.time();
        bool small = r.w < 120 || r.h < 90;
        Rect body = in;
        if (!small && !(w.kind == WidgetKind::Clock && w.opt != 2)) {  // a caption, except on the analog face and date
            int ch = drawCaption(c, in, d.label.c_str());
            body = Rect(in.x, in.y + ch, in.w, in.h - ch);
        }
        if (w.kind == WidgetKind::Clock) {
            if (w.opt == 1) clockAnalog(c, in, t);
            else if (w.opt == 2) { TextBuf<64> words; timeInWords(t, words); wrappedBig(c, body, words.c_str()); }
            else clockDate(c, in, t);
        } else {
            const Forecast& f = weatherNow(t);
            if (w.opt == 1) weatherHours(c, body, f);
            else if (w.opt == 2) weatherIcon(c, small ? in : body, f);
            else weatherWords(c, body, f);
        }
        hit(r, d.app);
        return;
    }
    bool small = !line && (r.w < 120 || r.h < 90);
    char buf[128];
    const Font& body = bodyFont();
    int bodyLh = body.lineHeight + 4;

    if (gStyle == WallStyle::Dials && d.frac >= 0 && !line) {  // a ring with the number inside
        int labelH = small ? 0 : F13_6.lineHeight + 4;
        int size = in.w < in.h - labelH ? in.w : in.h - labelH;
        int cx = in.x + in.w / 2, cy = in.y + size / 2;
        int rr = size / 2 - 4;
        ring(c, cx, cy, rr, d.frac, size > 120 ? 14 : size > 70 ? 9 : 6);
        const Font& f = bigFont(d.big.c_str(), rr * 13 / 10, rr * 6 / 10);
        int cap = f.ascent * 3 / 4;
        textCentre(c, f, cx, cy + cap / 2 - (small || !d.lineCount ? 0 : 6), d.big.c_str(), gCol);
        if (!small && d.lineCount && w.kind != WidgetKind::Clock && rr > 60)
            textCentre(c, F13_4, cx, cy + cap / 2 + 18, fit(F13_4, d.lines[0].c_str(), rr * 3 / 2, buf, sizeof buf), gCol);
        if (!small) {
            int lw = Canvas::measure(F13_6, d.label.c_str(), 1.4f);
            caption(c, cx - lw / 2, in.y + size + F13_6.ascent + 2, d.label.c_str(), gCol);
        }
    } else if (line) {  // caption, the main thing and its first line, in one row
        int x = in.x;
        int cy = in.y + in.h / 2;
        if (gStyle == WallStyle::Terminal) { TextBuf<48> s; s.add("> "); lower(s, d.label.c_str()); x += c.text(M15_B, x, cy + 5, s.c_str(), gCol) + 12; }
        else x += caption(c, x, cy + 5, d.label.c_str(), gCol) + 12;
        TextBuf<160> s;
        s.add(d.big.c_str());
        if (d.lineCount) s.add(" · ").add(d.lines[0].c_str());
        const Font& f = family() == Family::Serif ? B22_B : family() == Family::Mono ? M15_B : F17_6;
        c.text(f, x, cy + f.ascent / 2 - 1, fit(f, s.c_str(), in.right() - x, buf, sizeof buf), gCol);
    } else {
        int y = in.y;
        if (!small) y += drawCaption(c, in, d.label.c_str());
        int room = in.bottom() - y;
        if (d.photo || d.scene || (d.game && !small && room > 150)) {  // a picture fills the rest
            int nameH = small ? 0 : bodyLh;
            Rect pic(in.x, y + 2, in.w, room - nameH - 4);
            if (d.game) { pic.h = room - 2 * bodyLh - 8; }
            if (d.scene) driftScene(c, pic, d.item);
            else if (pic.w > 8 && pic.h > 8) drawAppPicture(d.photo ? "Photos" : "Games", d.item, c, ctx, pic);
            if (!small) {
                int by = pic.bottom() + body.ascent + 4;
                c.text(body, in.x, by, fit(body, d.big.c_str(), in.w, buf, sizeof buf), gCol);
                if (d.game && d.lineCount) c.text(body, in.x, by + bodyLh, d.lines[0].c_str(), gCol);
            }
        } else if (d.todo && !small && store().listCount > 0) {  // the list, ticks and all
            const ListRec& l = store().lists[0];
            int order[kMaxListItems], n = 0;
            for (int i = 0; i < l.count; i++) if (!l.done[i]) order[n++] = i;
            for (int i = 0; i < l.count; i++) if (l.done[i]) order[n++] = i;
            int rowH = gStyle == WallStyle::Planner ? 32 : 28;
            const Font& f = gStyle == WallStyle::Planner ? L18_I : family() == Family::Mono ? M15_R : family() == Family::Serif ? L15_R : F16_4;
            for (int k = 0; k < n && y + rowH <= in.bottom() + 4; k++) {
                int i = order[k], base = y + rowH - 9;
                int tx = in.x + 26;
                if (gStyle == WallStyle::Terminal) tx = in.x + c.text(M15_R, in.x, base, l.done[i] ? "[x] " : "[ ] ", gCol);
                else checkbox(c, (float)in.x, (float)(base - 15), 18, l.done[i]);
                int tw = c.text(f, tx, base, fit(f, l.items[i], in.right() - tx, buf, sizeof buf), gCol);
                if (l.done[i]) c.fillRect(Rect(tx, base - f.ascent / 3, tw, 2), gCol);
                if (gStyle == WallStyle::Planner) c.fillRect(Rect(in.x, base + 8, in.w, 1), gCol);
                hit(Rect(r.x, y, r.w, rowH), "", i);
                y += rowH;
            }
        } else {
            // The Reader shows the book's cover beside the text when there is room.
            if (w.kind == WidgetKind::Reader && !small && library().count() > 0 && room >= 100 && in.w >= 190) {
                int ch = room, cw = ch * 2 / 3;
                if (cw > in.w * 2 / 5) { cw = in.w * 2 / 5; ch = cw * 3 / 2; }
                int b = d.item >= 0 ? d.item : 0;
                if (library().drawCover(b, c, in.x, y, cw, ch)) {
                    c.strokeRoundRect(in.x + 1.0f, y + 1.0f, cw - 2.0f, ch - 2.0f, 4, 2, gCol);
                    in.x += cw + 12;
                    in.w -= cw + 12;
                }
            }
            // The main thing as big as fits; the lines below it as room allows.
            int iconW = d.sky && !small ? 0 : 0;
            int wantLines = small ? 0 : (d.lineCount + (d.bar ? 1 : 0));
            int maxCap = small ? room * 6 / 10 : room - wantLines * bodyLh - 12;
            int capMax = small ? maxCap : (w.kind == WidgetKind::Clock ? room * 7 / 10 : room * 45 / 100);
            if (maxCap < capMax && maxCap > room / 4) capMax = maxCap;
            if (capMax < 10) capMax = 10;
            if (d.sky && !small) iconW = capMax + 10;
            const Font& f = bigFont(d.big.c_str(), in.w - iconW, capMax);
            int cap = f.ascent * 3 / 4;
            int base = y + cap + (small ? (room - cap) / 2 : 4);
            const char* bigText = fit(f, d.big.c_str(), in.w - iconW, buf, sizeof buf);
            int bw = c.text(f, in.x, base, bigText, gCol, trackOf(f));
            if (d.sky && !small) {
                float s = cap > 64 ? 64.0f : cap < 22 ? 22.0f : (float)cap;
                skyGlyph(c, d.skyKind, (float)(in.x + bw + 10), (float)(base - s), s);
            }
            y = base + 8;
            for (int k = 0; !small && k < d.lineCount; k++) {
                if (y + body.ascent > in.bottom()) break;
                c.text(body, in.x, y + body.ascent, fit(body, d.lines[k].c_str(), in.w, buf, sizeof buf), gCol);
                y += bodyLh;
            }
            if (!small && d.bar && d.frac >= 0 && y + 12 <= in.bottom() && gStyle != WallStyle::Terminal) {
                Rect b(in.x, y + 2, in.w, 10);
                c.strokeRoundRect(b.x + 1.0f, b.y + 1.0f, b.w - 2.0f, b.h - 2.0f, 4, 2, gCol);
                c.fillRect(Rect(b.x, b.y, (int)(b.w * (d.frac > 1 ? 1 : d.frac)), b.h), gCol);
            } else if (!small && d.bar && d.frac >= 0 && gStyle == WallStyle::Terminal && y + 10 <= in.bottom()) {
                TextBuf<32> s; s.add("[");
                for (int k = 0; k < 16; k++) s.add(k < (int)(d.frac * 16) ? "#" : "-");
                s.add("]");
                c.text(M15_R, in.x, y + M15_R.ascent, s.c_str(), gCol);
            }
        }
    }
    hit(r, w.kind == WidgetKind::Battery && gFull ? "@web" : d.app, -1, d.item);  // a book, a game: opens that one
}

// The dots that say which wall this is, from x.
void wallDots(Canvas& c, int x, int y, uint8_t col) {
    int n = walls().count;
    if (n < 2) return;
    for (int k = 0; k < n; k++) {
        float cx = x + k * 16 + 5;
        if (k == walls().current) c.disc(cx, (float)y, 5, col);
        else c.ring(cx, (float)y, 4, 2, col);
    }
}

// The top of the wall, above the grid: the name, in the style.
void header(Canvas& c, const WallRec& w, const Time& t) {
    char buf[96];
    switch (gStyle) {
        case WallStyle::Newspaper: {
            TextBuf<48> m;
            bool hasWall = false;
            for (const char* q = w.name; *q; q++) if ((*q == 'W' || *q == 'w') && q[1] == 'a' && q[2] == 'l' && q[3] == 'l') hasWall = true;
            m.add("The ").add(w.name);
            if (!hasWall) m.add(" Wall");
            const Font& f = Canvas::measure(L40_B, m.c_str()) <= 300 ? L40_B : Canvas::measure(L28_B, m.c_str()) <= 300 ? L28_B : L24_B;
            int x = 16 + c.text(f, 16, 50, fit(f, m.c_str(), 300, buf, sizeof buf), kInk, -0.5f) + 12;
            wallDots(c, x, 38, kInk);
            return;
        }
        case WallStyle::Terminal: {
            TextBuf<96> p;
            p.add("relax@sticky:~$ wall ");
            for (const char* q = w.name; *q; q++) { char ch[2] = {*q == ' ' ? '_' : (*q >= 'A' && *q <= 'Z') ? (char)(*q + 32) : *q, 0}; p.add(ch); }
            c.text(M15_R, 16, 44, fit(M15_R, p.c_str(), 300, buf, sizeof buf), kInk);
            return;
        }
        case WallStyle::Planner: {
            TextBuf<8> d; d.num(t.day);
            int dw = c.text(L64_B, 16, 62, d.c_str(), kInk, -2);
            c.text(B22_B, 16 + dw + 10, 40, dayName(t.weekday), kInk);
            c.text(L18_I, 16 + dw + 10, 62, monthName(t.month), kInk);
            wallDots(c, 16 + dw + 10 + Canvas::measure(B22_B, dayName(t.weekday)) + 12, 33, kInk);
            return;
        }
        default: {
            int x = 16 + c.text(F22_6, 16, 24 + F22_6.ascent, fit(F22_6, w.name, 230, buf, sizeof buf), kInk) + 14;
            wallDots(c, x, 24 + F22_6.ascent - 8, kInk);
            return;
        }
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
        if (w.widgets[i].kind == WidgetKind::Clock) return false;  // a clock on the wall: the pill shows the battery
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
    for (int i = 0; i < w.count; i++)
        hourly |= w.widgets[i].kind == WidgetKind::Weather || w.widgets[i].kind == WidgetKind::Calendar;
    if (!hourly) return false;
    // With a clock the wall wakes every minute: fetch only at the full hour.
    return updates() == 2 || shown.minute == 59;
}

void WallApp::draw(Canvas& c, Context& ctx) {
    const WallRec& w = wall();
    gHitCount = 0;
    gStyle = w.style;
    gFull = w.full;
    if (!gFull) header(c, w, ctx.time());
    if (w.count == 0)
        c.textWrapped(bodyFont(), 28, 200, kScreenW - 56, 28,
                      "This wall is empty. Add widgets in the setup app: tap the pill, then open relaxos.local and choose Wall.",
                      kInk);
    for (int i = 0; i < w.count; i++) drawWidget(c, w.widgets[i], ctx);
    if (gStyle == WallStyle::Terminal) invert(c, Rect(0, 0, kScreenW, kScreenH), 0);  // white on black
    gStyle = WallStyle::Boxes;
    gCol = kInk;
    gFull = false;
}

bool WallApp::hasDrift() const {
    const WallRec& w = wall();
    for (int i = 0; i < w.count; i++) if (w.widgets[i].kind == WidgetKind::Drift) return true;
    return false;
}

// Drift widgets move while the Sticky is awake: one small partial refresh every 1.5 s.
void WallApp::onIdle(Context& ctx) {
    if (!hasDrift()) return;
    uint32_t now = ctx.ms();
    if (now - lastDrift_ < 1500) return;
    lastDrift_ = now;
    gDriftFrame++;
    const WallRec& w = wall();
    for (int i = 0; i < w.count; i++)
        if (w.widgets[i].kind == WidgetKind::Drift) {
            const Widget& x = w.widgets[i];
            ctx.invalidate(wallCell(x.col, x.row, x.w, x.h, w.full), "drift widget frame");
        }
}

int WallApp::partialsBeforeFull() const { return hasDrift() ? 200 : 0; }

void WallApp::onMinute(Context& ctx) {
    const WallRec& w = wall();
    for (int i = 0; i < w.count; i++) {
        const Widget& x = w.widgets[i];
        int u = widgetInfo(x.kind).update;
        bool now = u == 1 || (u == 2 && ctx.time().minute == 0) || x.kind == WidgetKind::Calendar ||
                   (x.kind == WidgetKind::Photos && ctx.time().minute == 0);
        if (now) ctx.invalidate(wallCell(x.col, x.row, x.w, x.h, wall().full), "minute tick");
    }
    if (w.style == WallStyle::Planner && !w.full && ctx.time().hour == 0 && ctx.time().minute == 0)
        ctx.invalidate(Rect(0, 0, kScreenW, 70), "new day");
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
                        for (int i = 0; i < wall().count; i++)
                            if (wall().widgets[i].kind == WidgetKind::Todo) {
                                const Widget& x = wall().widgets[i];
                                ctx.invalidate(wallCell(x.col, x.row, x.w, x.h, wall().full), "to-do ticked");
                            }
                    }
                    return true;
                }
                if (h.app && h.app[0] == '@') ctx.openWeb();  // full screen: the Battery widget stands in for the pill
                else if (h.app && h.app[0] && h.item >= 0) ctx.openApp(h.app, h.item);
                else if (h.app && h.app[0]) ctx.openApp(h.app);
                return true;
            }
            return false;
        default: return false;
    }
}

}  // namespace relax
