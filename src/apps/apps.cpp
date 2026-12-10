#include "apps.h"
#include "clock/clock_app.h"
#include "photos/photos_app.h"
#include "notes/notes_app.h"
#include "todo/todo_app.h"
#include "calendar/calendar_app.h"
#include "weather/weather_app.h"
#include "reader/reader_app.h"
#include "games/games_app.h"

namespace relax {

namespace {
ClockApp gClock;
PhotosApp gPhotos;
NotesApp gNotes;
TodoApp gTodo;
CalendarApp gCalendar;
WeatherApp gWeather;
ReaderApp gReader;
GamesApp gGames;
}  // namespace

void registerApps(System& s) {
    s.addApp(gClock);
    s.addApp(gPhotos);
    s.addApp(gNotes);
    s.addApp(gTodo);
    s.addApp(gCalendar);
    s.addApp(gWeather);
    s.addApp(gReader);
    s.addApp(gGames);
}

}  // namespace relax
