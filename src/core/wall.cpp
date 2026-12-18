#include "wall.h"
#include "store.h"

namespace relax {

namespace {
const WidgetInfo kInfo[(int)WidgetKind::Count] = {
    {"clock", "Clock", "Clock", 1, 1, 4, 2, 1},
    {"weather", "Weather", "Weather", 1, 1, 2, 2, 2},
    {"calendar", "Calendar", "Calendar", 1, 1, 2, 2, 2},
    {"todo", "To-do", "To-do", 1, 1, 2, 3, 0},
    {"reader", "Reader", "Reader", 1, 1, 2, 2, 0},
    {"notes", "Notes", "Notes", 1, 1, 4, 1, 0},
    {"photos", "Photos", "Photos", 1, 1, 2, 2, 0},
    {"games", "Games", "Games", 1, 1, 2, 2, 0},
    {"drift", "Drift", "Drift", 1, 1, 1, 1, 0},
    {"day", "Clock", "Day", 1, 1, 2, 2, 1},
    {"battery", "", "Battery", 1, 1, 1, 1, 2},
    {"indoor", "", "Indoor", 1, 1, 2, 1, 0},
};

// Ids from walls saved before every app had one widget.
struct Alias { const char* id; WidgetKind kind; };
const Alias kAliases[] = {
    {"clock-large", WidgetKind::Clock}, {"clock-small", WidgetKind::Clock}, {"clock-line", WidgetKind::Clock},
    {"weather-now", WidgetKind::Weather}, {"weather-hours", WidgetKind::Weather}, {"weather-line", WidgetKind::Weather},
    {"calendar-next", WidgetKind::Calendar}, {"calendar-one", WidgetKind::Calendar},
    {"note", WidgetKind::Notes}, {"status", WidgetKind::Battery},
};

const WallStyleInfo kStyles[(int)WallStyle::Count] = {
    {"boxes", "Boxes"}, {"bento", "Bento"}, {"newspaper", "Newspaper"}, {"terminal", "Terminal"},
    {"poster", "Poster"}, {"planner", "Planner"}, {"timeline", "Timeline"}, {"dials", "Dials"},
};

bool same(const char* a, const char* b) {
    while (*a && *a == *b) { a++; b++; }
    return *a == *b;
}

void add(WallRec& w, WidgetKind k, int col, int row, int ww, int hh, int opt = 0) {
    if (w.count >= kMaxWidgets) return;
    Widget& x = w.widgets[w.count++];
    x.kind = k; x.col = (uint8_t)col; x.row = (uint8_t)row; x.w = (uint8_t)ww; x.h = (uint8_t)hh; x.opt = (uint8_t)opt;
}
}  // namespace

const WidgetInfo& widgetInfo(WidgetKind k) {
    int i = (int)k;
    return kInfo[i >= 0 && i < (int)WidgetKind::Count ? i : 0];
}

const WallStyleInfo& wallStyleInfo(WallStyle s) {
    int i = (int)s;
    return kStyles[i >= 0 && i < (int)WallStyle::Count ? i : 0];
}

bool wallStyle(const char* id, WallStyle& out) {
    for (int i = 0; i < (int)WallStyle::Count; i++)
        if (same(kStyles[i].id, id)) { out = (WallStyle)i; return true; }
    return false;
}

bool widgetKind(const char* id, WidgetKind& out) {
    for (int i = 0; i < (int)WidgetKind::Count; i++)
        if (same(kInfo[i].id, id)) { out = (WidgetKind)i; return true; }
    for (const Alias& a : kAliases)
        if (same(a.id, id)) { out = a.kind; return true; }
    return false;
}

bool fitWidget(Widget& w) {
    if (w.w < 1) w.w = 1;
    if (w.h < 1) w.h = 1;
    if (w.w > kWallCols) w.w = kWallCols;
    if (w.h > kWallRows) w.h = kWallRows;
    if (w.col + w.w > kWallCols) w.col = (uint8_t)(kWallCols - w.w);
    if (w.row + w.h > kWallRows) w.row = (uint8_t)(kWallRows - w.h);
    return true;
}

Walls& walls() {
    static Walls value;
    return value;
}

void seedWalls(Walls& s) {
    s = Walls();
    s.count = 3;
    WallRec& m = s.walls[0];  // the design's example wall
    copyText(m.name, sizeof m.name, "Morning");
    m.style = WallStyle::Bento;
    add(m, WidgetKind::Clock, 0, 0, 4, 2);
    add(m, WidgetKind::Weather, 0, 2, 2, 2);
    add(m, WidgetKind::Calendar, 2, 2, 2, 2);
    add(m, WidgetKind::Todo, 0, 4, 2, 3);
    add(m, WidgetKind::Reader, 2, 4, 2, 2);
    add(m, WidgetKind::Battery, 2, 6, 1, 1);
    add(m, WidgetKind::Drift, 3, 6, 1, 1);
    add(m, WidgetKind::Notes, 0, 7, 4, 1);
    WallRec& r = s.walls[1];
    copyText(r.name, sizeof r.name, "Reading");
    r.style = WallStyle::Planner;
    add(r, WidgetKind::Reader, 0, 0, 4, 3);
    add(r, WidgetKind::Clock, 0, 3, 2, 2);
    add(r, WidgetKind::Indoor, 2, 3, 2, 2);
    add(r, WidgetKind::Notes, 0, 5, 4, 2);
    add(r, WidgetKind::Calendar, 0, 7, 4, 1);
    WallRec& c = s.walls[2];
    copyText(c.name, sizeof c.name, "Calm");
    c.style = WallStyle::Poster;
    add(c, WidgetKind::Clock, 0, 0, 4, 4);
    add(c, WidgetKind::Weather, 0, 4, 4, 2);
    add(c, WidgetKind::Calendar, 0, 6, 4, 2);
}

}  // namespace relax
