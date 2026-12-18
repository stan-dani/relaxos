#include "wall.h"
#include "store.h"

namespace relax {

namespace {
const WidgetInfo kInfo[(int)WidgetKind::Count] = {
    {"clock-large", "Clock", "Clock · Large", 2, 2, 4, 2, 1},
    {"clock-small", "Clock", "Clock · Small", 2, 1, 2, 2, 1},
    {"clock-line", "Clock", "Clock · Time and date line", 2, 1, 4, 1, 1},
    {"weather-now", "Weather", "Weather · Now", 2, 2, 2, 2, 2},
    {"weather-hours", "Weather", "Weather · Next hours", 2, 2, 2, 2, 2},
    {"weather-line", "Weather", "Weather · One line", 3, 1, 4, 1, 2},
    {"calendar-next", "Calendar", "Calendar · Next events", 2, 2, 4, 2, 2},
    {"calendar-one", "Calendar", "Calendar · Next one", 2, 1, 4, 2, 2},
    {"todo", "To-do", "To-do · Top items", 2, 2, 4, 2, 0},
    {"reader", "Reader", "Reader · Continue reading", 2, 2, 4, 3, 0},
    {"note", "Notes", "Notes · Latest note", 2, 2, 4, 2, 0},
    {"indoor", "", "Status · Indoor", 2, 1, 2, 2, 0},
    {"status", "", "Status · Battery and Wi-Fi", 2, 1, 2, 1, 0},
};

const WallStyleInfo kStyles[(int)WallStyle::Count] = {
    {"boxes", "Boxes", false, 0},
    {"bento", "Bento", true, kPartTime | kPartWeather | kPartBattery | kPartEvents | kPartTodo | kPartReading},
    {"newspaper", "Newspaper", true, kPartTime | kPartWeather | kPartEvents | kPartTodo | kPartReading},
    {"terminal", "Terminal", true, kPartTime | kPartWeather | kPartEvents | kPartTodo | kPartReading},
    {"poster", "Poster", true, kPartTime | kPartWeather | kPartEvents},
    {"planner", "Planner", true, kPartWeather | kPartEvents | kPartTodo | kPartReading},
    {"timeline", "Timeline", true, kPartWeather | kPartEvents},
    {"dials", "Dials", true, kPartTime | kPartWeather | kPartEvents | kPartTodo | kPartReading | kPartBattery | kPartDay},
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

const char* wallPartLabel(int bit) {
    switch (bit) {
        case kPartTime: return "Time";
        case kPartWeather: return "Weather";
        case kPartEvents: return "Events";
        case kPartTodo: return "To-do";
        case kPartReading: return "Reading";
        case kPartBattery: return "Battery";
        case kPartDay: return "Day";
        default: return "";
    }
}

bool widgetKind(const char* id, WidgetKind& out) {
    for (int i = 0; i < (int)WidgetKind::Count; i++)
        if (same(kInfo[i].id, id)) { out = (WidgetKind)i; return true; }
    return false;
}

bool fitWidget(Widget& w) {
    const WidgetInfo& in = widgetInfo(w.kind);
    if (w.w < in.minW) w.w = in.minW;
    if (w.h < in.minH) w.h = in.minH;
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
    WallRec& m = s.walls[0];
    copyText(m.name, sizeof m.name, "Morning");
    add(m, WidgetKind::ClockLarge, 0, 0, 4, 2);
    add(m, WidgetKind::WeatherNow, 0, 2, 2, 2);
    add(m, WidgetKind::WeatherHours, 2, 2, 2, 2);
    add(m, WidgetKind::CalendarNext, 0, 4, 4, 2, 3);
    add(m, WidgetKind::Todo, 0, 6, 4, 2, 3);
    WallRec& r = s.walls[1];
    copyText(r.name, sizeof r.name, "Reading");
    add(r, WidgetKind::Reader, 0, 0, 4, 3);
    add(r, WidgetKind::ClockSmall, 0, 3, 2, 2);
    add(r, WidgetKind::Indoor, 2, 3, 2, 2);
    add(r, WidgetKind::Note, 0, 5, 4, 2);
    add(r, WidgetKind::CalendarOne, 0, 7, 4, 1);
    WallRec& c = s.walls[2];
    copyText(c.name, sizeof c.name, "Calm");
    add(c, WidgetKind::ClockLarge, 0, 0, 4, 5);
    add(c, WidgetKind::WeatherLine, 0, 5, 4, 1);
    add(c, WidgetKind::CalendarOne, 0, 6, 4, 2);
}

}  // namespace relax
