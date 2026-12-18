// Walls: pages of widgets from the other apps, laid out on a 4 x 8 grid (design "RelaxOS Wall",
// 17 Dec). The Wall app draws them; the Sticky's web page edits them (/wall); the platform saves
// them (/walls.json on the Sticky).
#pragma once
#include "types.h"

namespace relax {

constexpr int kWallCols = 4, kWallRows = 8;
constexpr int kMaxWalls = 6, kMaxWidgets = 16;

enum class WidgetKind : uint8_t {
    ClockLarge, ClockSmall, ClockLine,
    WeatherNow, WeatherHours, WeatherLine,
    CalendarNext, CalendarOne,
    Todo, Reader, Note, Indoor, Status,
    Count
};

struct WidgetInfo {
    const char* id;     // in walls.json and the editor: "clock-large"
    const char* app;    // the app a tap opens ("" = none)
    const char* label;  // for the editor: "Clock · Large"
    uint8_t minW, minH, defW, defH;
    int8_t update;      // while asleep: 0 never, 1 every minute, 2 every hour (with Wi-Fi)
};
const WidgetInfo& widgetInfo(WidgetKind k);
// The kind with this id; false when there is none.
bool widgetKind(const char* id, WidgetKind& out);

struct Widget {
    WidgetKind kind = WidgetKind::ClockLarge;
    uint8_t col = 0, row = 0, w = 4, h = 2;
    uint8_t opt = 0;  // To-do / Calendar: how many (0 = as many as fit)
};

// How a wall looks (design "RelaxOS Wall", Wall styles). Boxes: the widgets you place on the grid.
// The others are layouts drawn after the mockups: a fixed arrangement showing the parts ticked in `show`.
enum class WallStyle : uint8_t {
    Boxes,                                                          // your own grid
    Bento, Newspaper, Terminal, Poster, Planner, Timeline, Dials,  // layouts
    Count
};
enum WallPart : uint8_t {
    kPartTime = 1, kPartWeather = 2, kPartEvents = 4, kPartTodo = 8,
    kPartReading = 16, kPartBattery = 32, kPartDay = 64,
};
struct WallStyleInfo {
    const char* id;     // in walls.json: "bento"
    const char* label;  // for the editor
    bool layout;        // a fixed arrangement (no grid)
    uint8_t parts;      // a layout's parts that can be ticked
};
const WallStyleInfo& wallStyleInfo(WallStyle s);
bool wallStyle(const char* id, WallStyle& out);
const char* wallPartLabel(int bit);  // "Time", "Weather", …

struct WallRec {
    char name[24] = {0};
    WallStyle style = WallStyle::Boxes;
    uint8_t show = 0x7F;  // a layout's parts (WallPart bits)
    int count = 0;
    Widget widgets[kMaxWidgets];
};

struct Walls {
    int count = 0;
    WallRec walls[kMaxWalls];
    int current = 0;     // the wall shown
    bool dirty = false;  // changed on the device (a different wall shown): the platform saves it
};

Walls& walls();
void seedWalls(Walls& w);  // Morning, Reading, Calm
// Keeps a widget on the grid and at least its smallest size; false if it cannot fit at all.
bool fitWidget(Widget& w);

// On the Sticky: where a grid cell is.
inline Rect wallCell(int col, int row, int w, int h) {
    return Rect(16 + col * 115, 72 + row * 90, w * 115 - 12, h * 90 - 10);
}

}  // namespace relax
