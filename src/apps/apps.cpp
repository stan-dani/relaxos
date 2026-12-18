#include "apps.h"
#include "wall/wall_app.h"
#include "clock/clock_app.h"
#include "photos/photos_app.h"
#include "notes/notes_app.h"
#include "todo/todo_app.h"
#include "calendar/calendar_app.h"
#include "weather/weather_app.h"
#include "reader/reader_app.h"
#include "games/games_app.h"
#include "drift/drift_app.h"
#include "../os/gallery.h"

namespace relax {

namespace {
WallApp gWall;
ClockApp gClock;
PhotosApp gPhotos;
NotesApp gNotes;
TodoApp gTodo;
CalendarApp gCalendar;
WeatherApp gWeather;
ReaderApp gReader;
GamesApp gGames;
DriftApp gDrift;
}  // namespace

namespace {
GalleryApp* gallery(const char* app) {
    if (!app) return nullptr;
    if (app[0] == 'P') return &gPhotos;
    if (app[0] == 'G') return &gGames;
    return nullptr;
}
}  // namespace

void drawAppPicture(const char* app, int item, Canvas& c, Context& ctx, const Rect& box) {
    GalleryApp* g = gallery(app);
    if (g && item >= 0 && item < g->items()) g->drawFilled(c, ctx, item, box);
}

const char* appItemMeta(const char* app, int item) {
    GalleryApp* g = gallery(app);
    return g && item >= 0 && item < g->items() ? g->metaOf(item) : "";
}

const char* appItemName(const char* app, int item) {
    GalleryApp* g = gallery(app);
    return g && item >= 0 && item < g->items() ? g->nameOf(item) : "";
}

int appItemCount(const char* app) {
    GalleryApp* g = gallery(app);
    return g ? g->items() : 0;
}

void registerApps(System& s) {
    s.addApp(gWall);
    s.addApp(gClock);
    s.addApp(gPhotos);
    s.addApp(gNotes);
    s.addApp(gTodo);
    s.addApp(gCalendar);
    s.addApp(gWeather);
    s.addApp(gReader);
    s.addApp(gGames);
    s.addApp(gDrift);
}

}  // namespace relax
