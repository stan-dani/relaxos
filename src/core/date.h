// Calendar arithmetic and names, no libc.
#pragma once
#include "types.h"

namespace relax {

struct Date {
    int day = 1, month = 1, year = 2026;
    int weekday = 0;  // 0 = Sunday
};

inline int daysInMonth(int m, int y) {
    static const int d[12] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    return m == 2 && ((y % 4 == 0 && y % 100 != 0) || y % 400 == 0) ? 29 : d[(m + 11) % 12];
}
inline int weekdayOf(int d, int m, int y) {  // Sakamoto, 0 = Sunday
    static const int t[12] = {0, 3, 2, 5, 0, 3, 5, 1, 4, 6, 2, 4};
    if (m < 3) y -= 1;
    return (y + y / 4 - y / 100 + y / 400 + t[(m + 11) % 12] + d) % 7;
}
inline Date dateOf(const Time& t) {
    Date d;
    d.day = t.day; d.month = t.month; d.year = t.year;
    d.weekday = weekdayOf(t.day, t.month, t.year);
    return d;
}
inline Date addDays(Date d, int n) {
    while (n > 0) {
        if (++d.day > daysInMonth(d.month, d.year)) { d.day = 1; if (++d.month > 12) { d.month = 1; d.year++; } }
        n--;
    }
    while (n < 0) {
        if (--d.day < 1) { if (--d.month < 1) { d.month = 12; d.year--; } d.day = daysInMonth(d.month, d.year); }
        n++;
    }
    d.weekday = weekdayOf(d.day, d.month, d.year);
    return d;
}
inline bool sameDay(const Date& a, const Date& b) { return a.day == b.day && a.month == b.month && a.year == b.year; }
// Days from a to b (b - a), for dates close together.
inline int daysBetween(Date a, const Date& b) {
    for (int n = 0; n < 400; n++, a = addDays(a, 1))
        if (sameDay(a, b)) return n;
    return 400;
}
// Index 1..12 for months; index 0..6 (Sunday first) for days.
inline const char* dayName(int wd) {
    static const char* n[7] = {"Sunday", "Monday", "Tuesday", "Wednesday", "Thursday", "Friday", "Saturday"};
    return n[(wd % 7 + 7) % 7];
}
inline const char* dayShort(int wd) {
    static const char* n[7] = {"Sun", "Mon", "Tue", "Wed", "Thu", "Fri", "Sat"};
    return n[(wd % 7 + 7) % 7];
}
inline const char* dayCaps(int wd) {
    static const char* n[7] = {"SUNDAY", "MONDAY", "TUESDAY", "WEDNESDAY", "THURSDAY", "FRIDAY", "SATURDAY"};
    return n[(wd % 7 + 7) % 7];
}
inline const char* dayCaps3(int wd) {
    static const char* n[7] = {"SUN", "MON", "TUE", "WED", "THU", "FRI", "SAT"};
    return n[(wd % 7 + 7) % 7];
}
inline const char* monthName(int m) {
    static const char* n[12] = {"January", "February", "March", "April", "May", "June",
                                "July", "August", "September", "October", "November", "December"};
    return n[(m + 11) % 12];
}
inline const char* monthCaps(int m) {
    static const char* n[12] = {"JANUARY", "FEBRUARY", "MARCH", "APRIL", "MAY", "JUNE",
                                "JULY", "AUGUST", "SEPTEMBER", "OCTOBER", "NOVEMBER", "DECEMBER"};
    return n[(m + 11) % 12];
}

}  // namespace relax
