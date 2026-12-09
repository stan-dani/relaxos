#include "apps.h"
#include "clock/clock_app.h"
#include "planned_app.h"

namespace relax {

namespace {
ClockApp gClock;
// Names and lists from the canvas designs; contents arrive in phase 3.
PlannedApp gPhotos({"Photos", Icon::Photos, "4 photos · sample images", 4,
                    {"Mountains", "Sea", "Forest", "City at night"}, {"Sample", "Sample", "Sample", "Sample"}});
PlannedApp gNotes({"Notes", Icon::Notes, "3 notes · 2 new from family", 3,
                   {"Call grandma", "Shopping", "Dentist", ""}, {"Mum · 10:12", "Dad · 08:40", "Me · Mon", ""}});
PlannedApp gTodo({"To-do", Icon::Todo, "3 lists · 5 things left", 3,
                  {"Groceries", "Weekend", "Kids’ chores", ""}, {"2 of 5", "1 of 4", "2 of 3", ""}});
PlannedApp gCalendar({"Calendar", Icon::Calendar, "Today, week, month, upcoming", 4,
                      {"Today", "Week", "Month", "Upcoming"}, {"4 events", "7 days", "December", "3 weeks"}});
PlannedApp gWeather({"Weather", Icon::Weather, "Prague · 4° cloudy", 4,
                     {"Now", "Hourly", "5 days", "Indoor"}, {"4°", "8 hours", "Thu rain", "22.1°"}});
}  // namespace

void registerApps(System& s) {
    s.addApp(gClock);
    s.addApp(gPhotos);
    s.addApp(gNotes);
    s.addApp(gTodo);
    s.addApp(gCalendar);
    s.addApp(gWeather);
}

}  // namespace relax
