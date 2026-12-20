// Walls: pages of widgets from the other apps, laid out on a 4 x 8 grid (design "RelaxOS Wall",
// 17 Dec). The Wall app draws them; the Sticky's web page edits them (/wall); the platform saves
// them (/walls.json on the Sticky).
#pragma once
#include "types.h"

namespace relax {

constexpr int kWallCols = 4, kWallRows = 8;
constexpr int kMaxWalls = 6, kMaxWidgets = 16;

// One widget per app (design "RelaxOS Wall widgets", 18 Dec). Every one works at every size on the
// grid, from one cell to the whole screen: small shows the key number, bigger shows more.
enum class WidgetKind : uint8_t {
    Clock, Weather, Calendar, Todo, Reader, Notes, Photos, Games, Drift, Day, Battery, Indoor,
    Count
};

struct WidgetInfo {
    const char* id;     // in walls.json and the editor: "clock"
    const char* app;    // the app a tap opens ("" = none)
    const char* label;  // for the editor: "Clock"
    uint8_t minW, minH, defW, defH;
    int8_t update;      // while asleep: 0 never, 1 every minute, 2 every hour (with Wi-Fi)
};
const WidgetInfo& widgetInfo(WidgetKind k);
// The kind with this id (older ids such as "clock-large" too); false when there is none.
bool widgetKind(const char* id, WidgetKind& out);

struct Widget {
    WidgetKind kind = WidgetKind::Clock;
    uint8_t col = 0, row = 0, w = 4, h = 2;
    // Which picture: Photos, Games, Reader, Drift: 0 = automatic (Photos changes every hour, the
    // Reader shows the book being read), n = item n - 1 (a photo, a game, a book, a Drift scene).
    // Clock and Weather: their look (0 = the plain one; see the setup app).
    uint8_t opt = 0;
    // Reader: the chosen book's file ("Moby_Dick.epub"); kept by name, as the shelf's order changes
    // when books are added or their real titles are read.
    char pick[32] = {0};
    // Drift: how fast it moves. 0 every 1.5 s, 1 fast (a new frame as soon as the last is on
    // screen, about one a second), 2 every 3 s.
    uint8_t speed = 0;
};

// How a wall looks. You arrange the widgets; the style changes how every one of them is drawn.
enum class WallStyle : uint8_t {
    Boxes, Bento, Newspaper, Terminal, Poster, Planner, Timeline, Dials,
    Count
};
struct WallStyleInfo {
    const char* id;     // in walls.json: "bento"
    const char* label;  // for the editor
};
const WallStyleInfo& wallStyleInfo(WallStyle s);
bool wallStyle(const char* id, WallStyle& out);

struct WallRec {
    char name[24] = {0};
    WallStyle style = WallStyle::Boxes;
    bool full = false;  // full screen: no status pill or name, the grid's rows taller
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
// Keeps a widget on the grid (any size from 1 x 1 to the whole grid).
bool fitWidget(Widget& w);

// On the Sticky: where a grid cell is. Full screen (no pill or name above), the rows are taller.
inline Rect wallCell(int col, int row, int w, int h, bool full = false) {
    return full ? Rect(16 + col * 115, 16 + row * 97, w * 115 - 12, h * 97 - 10)
                : Rect(16 + col * 115, 72 + row * 90, w * 115 - 12, h * 90 - 10);
}

}  // namespace relax
