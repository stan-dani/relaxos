// Unit tests for the iCalendar reader. Run with ./run-tests.sh.
#include <stdio.h>
#include <string.h>
#include "../src/core/ics.h"

using namespace relax;

static int failures = 0;
#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) { printf("FAIL %s:%d  %s\n", __FILE__, __LINE__, #cond); failures++; } \
    } while (0)

static void plusOneHour(int& y, int& mo, int& d, int& h, int& mi) {
    (void)y; (void)mo; (void)d; (void)mi;
    h += 1;  // CET in winter; the test keeps to times that do not cross midnight
}

static CalendarFeed feed;

static void read(const char* ics, int chunk) {
    Date today; today.day = 10; today.month = 12; today.year = 2026; today.weekday = 4;
    IcsReader r;
    r.begin(feed, today, 7, 60, plusOneHour);
    int n = (int)strlen(ics);
    for (int i = 0; i < n; i += chunk) r.feed(ics + i, i + chunk > n ? n - i : chunk);
    r.end();
}

static int find(const char* title, int day, int month) {
    for (int i = 0; i < feed.count; i++)
        if (!strcmp(feed.events[i].title, title) && feed.events[i].day == day && feed.events[i].month == month) return i;
    return -1;
}

static const char* kIcs =
    "BEGIN:VCALENDAR\r\nVERSION:2.0\r\n"
    // A plain timed event, local time.
    "BEGIN:VEVENT\r\nUID:a\r\nDTSTART;TZID=Europe/Prague:20261211T093000\r\nSUMMARY:Dentist\r\nLOCATION:Dr. Nov\xc3\xa1k\r\nEND:VEVENT\r\n"
    // UTC time, converted to local.
    "BEGIN:VEVENT\r\nUID:b\r\nDTSTART:20261212T180000Z\r\nSUMMARY:Cinema\r\nEND:VEVENT\r\n"
    // All day, with a folded summary and an escaped comma.
    "BEGIN:VEVENT\r\nUID:c\r\nDTSTART;VALUE=DATE:20261224\r\nSUMMARY:Christmas\r\n  Eve\\, at home\r\nEND:VEVENT\r\n"
    // Cancelled: dropped.
    "BEGIN:VEVENT\r\nUID:d\r\nDTSTART:20261215T100000\r\nSTATUS:CANCELLED\r\nSUMMARY:Gone\r\nEND:VEVENT\r\n"
    // Outside the window: dropped.
    "BEGIN:VEVENT\r\nUID:e\r\nDTSTART:20250101T100000\r\nSUMMARY:Old\r\nEND:VEVENT\r\n"
    // Weekly on Tuesday and Thursday since November, one date excepted, one instance moved.
    "BEGIN:VEVENT\r\nUID:f\r\nDTSTART:20261103T193000\r\nRRULE:FREQ=WEEKLY;BYDAY=TU,TH;UNTIL=20261231T000000Z\r\n"
    "EXDATE:20261217T193000\r\nSUMMARY:Football\r\nEND:VEVENT\r\n"
    "BEGIN:VEVENT\r\nUID:f\r\nRECURRENCE-ID:20261222T193000\r\nDTSTART:20261223T180000\r\nSUMMARY:Football\r\nEND:VEVENT\r\n"
    // Yearly birthday from long ago.
    "BEGIN:VEVENT\r\nUID:g\r\nDTSTART;VALUE=DATE:19800105\r\nRRULE:FREQ=YEARLY\r\nSUMMARY:Grandma's birthday\r\nEND:VEVENT\r\n"
    // Daily, 3 times.
    "BEGIN:VEVENT\r\nUID:h\r\nDTSTART:20261210T070000\r\nRRULE:FREQ=DAILY;COUNT=3\r\nSUMMARY:Pills\r\nEND:VEVENT\r\n"
    "END:VCALENDAR\r\n";

static void basics(int chunk) {
    read(kIcs, chunk);
    CHECK(feed.valid);
    int i = find("Dentist", 11, 12);
    CHECK(i >= 0 && feed.events[i].hour == 9 && feed.events[i].minute == 30);
    CHECK(i >= 0 && !strcmp(feed.events[i].detail, "Dr. Nov\xc3\xa1k"));
    i = find("Cinema", 12, 12);
    CHECK(i >= 0 && feed.events[i].hour == 19);
    i = find("Christmas Eve, at home", 24, 12);
    CHECK(i >= 0 && feed.events[i].hour < 0);
    CHECK(find("Gone", 15, 12) < 0);
    CHECK(find("Old", 1, 1) < 0);
    CHECK(find("Football", 3, 12) >= 0);   // window starts 7 days back: 3 Dec is in
    CHECK(find("Football", 15, 12) >= 0);
    CHECK(find("Football", 17, 12) < 0);   // EXDATE
    CHECK(find("Football", 22, 12) < 0);   // moved ...
    CHECK(find("Football", 23, 12) >= 0);  // ... to the 23rd
    CHECK(find("Football", 29, 12) >= 0);
    CHECK(find("Grandma's birthday", 5, 1) >= 0);
    CHECK(find("Pills", 12, 12) >= 0 && find("Pills", 13, 12) < 0);
    for (int k = 1; k < feed.count; k++) {  // sorted
        const CalEvent &a = feed.events[k - 1], &b = feed.events[k];
        long da = dayNumber(a.year, a.month, a.day) * 1440 + a.hour * 60 + a.minute;
        long db = dayNumber(b.year, b.month, b.day) * 1440 + b.hour * 60 + b.minute;
        CHECK(da <= db);
    }
}

static void dates() {
    for (long n = dayNumber(1999, 12, 25); n < dayNumber(2031, 3, 1); n += 37) {
        Date d = fromDayNumber(n);
        CHECK(dayNumber(d.year, d.month, d.day) == n);
        CHECK(d.weekday == weekdayOf(d.day, d.month, d.year));
    }
}

int main() {
    dates();
    basics(4096);  // all at once
    basics(7);     // in small pieces, as from the network
    printf(failures ? "%d failure(s)\n" : "all ics tests passed\n", failures);
    return failures ? 1 : 0;
}
