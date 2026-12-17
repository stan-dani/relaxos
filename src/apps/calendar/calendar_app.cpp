#include "calendar_app.h"
#include "../ui.h"
#include "../../core/date.h"
#include "../../core/env.h"
#include "../../core/store.h"
#include "../../core/text.h"
#include "../../gen/fonts.h"

namespace relax {

namespace {
// Sample events, placed around the real date; replaced by the ICS feed once the Sticky has one.
struct Sample {
    int offset;          // days from today; ignored when month is set
    int month, day;      // fixed date (this year), 0 = use offset
    int hour, minute;    // hour < 0 = all day
    const char* title;
    const char* detail;
};
const Sample kSamples[] = {
    {-1, 0, 0, 9, 0, "Dentist call", ""},
    {0, 0, 0, 9, 30, "Dentist call", ""},
    {0, 0, 0, 15, 30, "Pick up kids", ""},
    {0, 0, 0, 18, 0, "Call grandma", ""},
    {0, 0, 0, 19, 30, "Football training", ""},
    {2, 0, 0, -1, 0, "Bins out", ""},
    {3, 0, 0, 9, 30, "Dentist", "Dr. Novák"},
    {4, 0, 0, 19, 0, "Cinema", "family"},
    {5, 0, 0, 12, 0, "Lunch at grandma’s", ""},
    {0, 12, 24, -1, 0, "Christmas Eve", ""},
    {0, 12, 31, 20, 0, "New Year’s Eve party", ""},
};

// One event with a real date, from either source.
struct Event {
    Date date;
    int hour, minute;
    const char* title;
    const char* detail;
};
constexpr int kMaxEvents = CalendarFeed::kMax;
Event gEvents[kMaxEvents];
int gEventCount = 0;

void collect(const Date& today) {
    gEventCount = 0;
    const CalendarFeed& feed = calendarFeed();
    if (feed.valid) {
        for (int i = 0; i < feed.count && gEventCount < kMaxEvents; i++) {
            const CalEvent& e = feed.events[i];
            Event& out = gEvents[gEventCount++];
            out.date.day = e.day; out.date.month = e.month; out.date.year = e.year;
            out.date.weekday = weekdayOf(e.day, e.month, e.year);
            out.hour = e.hour; out.minute = e.minute; out.title = e.title; out.detail = e.detail;
        }
        return;
    }
    for (const Sample& s : kSamples) {
        Event& out = gEvents[gEventCount++];
        if (s.month) { out.date.day = s.day; out.date.month = s.month; out.date.year = today.year; out.date.weekday = weekdayOf(s.day, s.month, today.year); }
        else out.date = addDays(today, s.offset);
        out.hour = s.hour; out.minute = s.minute; out.title = s.title; out.detail = s.detail;
    }
}

int eventsOn(const Date& day, const Event** out, int cap) {
    int n = 0;
    for (int i = 0; i < gEventCount && n < cap; i++)
        if (sameDay(gEvents[i].date, day)) out[n++] = &gEvents[i];
    // All-day first, then by time.
    for (int i = 1; i < n; i++)
        for (int j = i; j > 0; j--) {
            int a = out[j - 1]->hour * 60 + out[j - 1]->minute, b = out[j]->hour * 60 + out[j]->minute;
            if (a <= b) break;
            const Event* t = out[j]; out[j] = out[j - 1]; out[j - 1] = t;
        }
    return n;
}
void timeText(TextBuf<16>& b, const Event& e) {
    if (e.hour < 0) b.add("All day");
    else b.num(e.hour, 2).add(":").num(e.minute, 2);
}

void drawToday(Canvas& c, const Time& t) {
    Date today = dateOf(t);
    collect(today);
    const Event* ev[8];
    int n = eventsOn(today, ev, 8);
    TextBuf<64> head;
    head.add(dayCaps(today.weekday)).add(" ").num(today.day).add(" ").add(monthCaps(today.month)).add(" · ").num(n).add(n == 1 ? " EVENT" : " EVENTS");
    caption(c, kMargin, kTop, head.c_str());
    int now = t.hour * 60 + t.minute, next = -1;
    for (int i = 0; i < n && next < 0; i++)
        if (ev[i]->hour >= 0 && ev[i]->hour * 60 + ev[i]->minute >= now) next = i;
    int y = 124;
    for (int i = 0; i < n; i++, y += 104) {
        TextBuf<16> tm;
        timeText(tm, *ev[i]);
        c.text(F30_7, kMargin, y + 46, tm.c_str(), kInk);
        c.text(F22_6, kMargin + 120, y + 44, ev[i]->title, kInk);
        if (i == next) badge(c, kMargin + 120, y + 80, "NEXT");
        else if (ev[i]->hour >= 0 && ev[i]->hour * 60 + ev[i]->minute < now) c.text(F20_4, kMargin + 120, y + 78, "Done", kInk);
        divider(c, kMargin, y + 102, kContentW);
    }
    if (!n) c.text(F30_7, kMargin, 200, "Nothing today", kInk);
}

void drawWeek(Canvas& c, const Time& t) {
    Date today = dateOf(t);
    collect(today);
    Date mon = addDays(today, -((today.weekday + 6) % 7));
    Date sun = addDays(mon, 6);
    TextBuf<48> head;
    head.num(mon.day);
    if (mon.month != sun.month) head.add(" ").add(monthCaps(mon.month));
    head.add(" – ").num(sun.day).add(" ").add(monthCaps(sun.month));
    caption(c, kMargin, kTop, head.c_str());
    for (int k = 0; k < 7; k++) {
        Date d = addDays(mon, k);
        int y = 116 + k * 90;
        bool isToday = sameDay(d, today);
        uint8_t fg = isToday ? kPaper : kInk;
        if (isToday) c.fillRoundRect(kMargin - 10.0f, (float)y, kContentW + 20.0f, 84, 16, kInk);
        caption(c, kMargin, y + 30, dayCaps3(d.weekday), fg);
        TextBuf<4> num;
        num.num(d.day);
        c.text(F34_7, kMargin, y + 70, num.c_str(), fg);
        const Event* ev[4];
        int n = eventsOn(d, ev, 4);
        TextBuf<64> line;
        for (int i = 0; i < n && i < 2; i++) {  // two at most, then "+N more"
            if (i) line.add(" · ");
            line.add(ev[i]->title);
            if (ev[i]->hour >= 0 && k > (today.weekday + 6) % 7) line.add(" ").num(ev[i]->hour).add(":").num(ev[i]->minute, 2);
        }
        if (n > 2) line.add(" +").num(n - 2);
        c.textWrapped(F22_6, kMargin + 90, y + 50, kContentW - 96, 28, n ? line.c_str() : "Free", fg, 2);
        if (!isToday && k < 6 && !sameDay(addDays(d, 1), today)) divider(c, kMargin + 90, y + 86, kContentW - 90);
    }
}

void drawMonth(Canvas& c, const Time& t) {
    Date today = dateOf(t);
    collect(today);
    TextBuf<24> title;
    title.add(monthName(today.month)).add(" ").num(today.year);
    c.text(F34_7, kMargin, 130, title.c_str(), kInk, -0.02f * 34);
    const char* heads[7] = {"M", "T", "W", "T", "F", "S", "S"};
    const float colW = kContentW / 7.0f;
    for (int k = 0; k < 7; k++) textCentre(c, F13_6, (int)(kMargin + colW * (k + 0.5f)), 178, heads[k]);
    divider(c, kMargin, 192, kContentW);
    int first = (weekdayOf(1, today.month, today.year) + 6) % 7;  // Monday = 0
    int days = daysInMonth(today.month, today.year);
    for (int d = 1; d <= days; d++) {
        int cell = first + d - 1, col = cell % 7, row = cell / 7;
        float cx = kMargin + colW * (col + 0.5f), cy = 232.0f + row * 70;
        TextBuf<4> num;
        num.num(d);
        bool isToday = d == today.day;
        if (isToday) c.disc(cx, cy - 8, 26, kInk);
        textCentre(c, F22_6, (int)cx, (int)cy, num.c_str(), isToday ? kPaper : kInk);
        Date day = today;
        day.day = d;
        const Event* ev[1];
        if (eventsOn(day, ev, 1) && !isToday) c.disc(cx, cy + 14, 4, kInk);
    }
    const Event* ev[8];
    int n = eventsOn(today, ev, 8);
    TextBuf<120> foot;
    foot.add("Today: ");
    int now = t.hour * 60 + t.minute, shown = 0;
    for (int i = 0; i < n; i++) {
        if (ev[i]->hour >= 0 && ev[i]->hour * 60 + ev[i]->minute < now) continue;
        if (shown++) foot.add(" · ");
        TextBuf<16> tm;
        timeText(tm, *ev[i]);
        foot.add(ev[i]->title).add(" ").add(tm.c_str());
    }
    if (!shown) foot.add("nothing left");
    divider(c, kMargin, 660, kContentW);
    c.textWrapped(F20_4, kMargin, 700, kContentW, 30, foot.c_str(), kInk, 3);
}

int upcomingRow(Canvas& c, int y, const Date& d, const Event& e) {
    caption(c, kMargin, y + 26, dayCaps3(d.weekday));
    TextBuf<4> num;
    num.num(d.day);
    c.text(F34_7, kMargin, y + 66, num.c_str(), kInk);
    c.text(F22_6, kMargin + 90, y + 34, e.title, kInk);
    TextBuf<48> detail;
    if (e.hour < 0) detail.add("All day");
    else detail.num(e.hour).add(":").num(e.minute, 2);
    if (e.detail[0]) detail.add(" · ").add(e.detail);
    c.text(F20_4, kMargin + 90, y + 66, detail.c_str(), kInk);
    divider(c, kMargin + 90, y + 84, kContentW - 90);
    return y + 92;
}

void drawUpcoming(Canvas& c, const Time& t) {
    Date today = dateOf(t);
    collect(today);
    caption(c, kMargin, kTop, "THIS WEEK");
    int y = 108;
    for (int k = 1; k <= 7; k++) {  // the coming 7 days
        Date d = addDays(today, k);
        const Event* ev[4];
        int n = eventsOn(d, ev, 4);
        for (int i = 0; i < n && y < 420; i++) y = upcomingRow(c, y, d, *ev[i]);
    }
    caption(c, kMargin, y + 30, "LATER");
    y += 44;
    for (int i = 0; i < gEventCount && y < 740; i++) {
        int ahead = daysBetween(today, gEvents[i].date);
        if (ahead > 7 && ahead <= 60) y = upcomingRow(c, y, gEvents[i].date, gEvents[i]);
    }
}
}  // namespace

const char* CalendarApp::itemName(int i) const {
    static const char* n[4] = {"Today", "Week", "Month", "Upcoming"};
    return n[i];
}

const char* CalendarApp::itemMeta(int i) const {
    static char buf[24];
    if (i == 0) {
        Date today = dateOf(lastTime_);
        collect(today);
        const Event* ev[16];
        int n = eventsOn(today, ev, 16);
        TextBuf<24> m;
        if (n) m.num(n).add(n == 1 ? " event" : " events");
        else m.add("Free day");
        copyText(buf, sizeof buf, m.c_str());
        return buf;
    }
    static const char* m[4] = {"", "7 days", "This month", "Next 60 days"};
    return m[i];
}

const char* CalendarApp::subtitle() const {
    return calendarFeed().valid ? "Today, week, month, upcoming" : "Sample events · add your calendar link";
}

void CalendarApp::drawItem(Canvas& c, int i, const Time& t) const {
    lastTime_ = t;
    switch (i) {
        case 0: drawToday(c, t); break;
        case 1: drawWeek(c, t); break;
        case 2: drawMonth(c, t); break;
        default: drawUpcoming(c, t); break;
    }
}

int calendarUpcoming(const Time& now, UpcomingEvent* out, int cap) {
    Date today;
    today.day = now.day; today.month = now.month; today.year = now.year;
    today.weekday = weekdayOf(now.day, now.month, now.year);
    collect(today);
    int n = 0;
    for (int k = 0; k < 60 && n < cap; k++) {
        Date d = addDays(today, k);
        const Event* ev[16];
        int m = eventsOn(d, ev, 16);
        for (int j = 0; j < m && n < cap; j++) {
            const Event& e = *ev[j];
            if (k == 0 && e.hour >= 0 && e.hour * 60 + e.minute < now.hour * 60 + now.minute) continue;  // over
            out[n].date = d; out[n].hour = e.hour; out[n].minute = e.minute;
            out[n].title = e.title; out[n].detail = e.detail;
            out[n].daysAway = k;
            n++;
        }
    }
    return n;
}

}  // namespace relax
