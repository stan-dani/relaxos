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
