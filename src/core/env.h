// Readings from the Sticky's own sensors, filled in by the platform (hal/), read by apps.
#pragma once

namespace relax {

struct Indoor {
    bool valid = false;
    float temperature = 0;  // °C
    float humidity = 0;     // % relative humidity
    long updatedAt = -1;    // minutes since midnight of the reading (for "updated 2 minutes ago")
};

// The Sticky's address on the Wi-Fi network ("10.0.1.15"), empty when offline.
inline char* netAddress() {
    static char value[24] = {0};
    return value;
}

// Weather forecast, filled in by the platform from Open-Meteo (phase 4). Codes are WMO weather codes.
struct Forecast {
    bool valid = false;
    char city[32] = {0};
    float temperature = 0, feelsLike = 0, windKmh = 0;
    int code = 3;                      // current WMO weather code
    int high = 0, low = 0, rainChance = 0;
    struct Hour { int hour, temperature, code, rainChance; } hours[8] = {};
    struct Day { int weekday, low, high, code, rainChance; } days[5] = {};
    long updatedAt = -1;               // minutes since midnight of the fetch
};

inline Forecast& forecast() {
    static Forecast value;
    return value;
}

// Calendar events from the ICS link, filled in by the platform (phase 4), sorted by start.
struct CalEvent {
    int year, month, day;
    int hour, minute;   // hour < 0 = all day
    char title[48];
    char detail[40];    // location
};
struct CalendarFeed {
    static constexpr int kMax = 80;
    bool valid = false;  // false: the Calendar app shows its sample events
    int count = 0;
    CalEvent events[kMax];
};
inline CalendarFeed& calendarFeed() {
    static CalendarFeed value;
    return value;
}

inline Indoor& indoor() {
    static Indoor value;
    return value;
}

}  // namespace relax
