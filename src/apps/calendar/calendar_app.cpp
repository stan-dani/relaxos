#include "calendar_app.h"
#include "../ui.h"
#include "../../core/date.h"
#include "../../core/text.h"
#include "../../gen/fonts.h"

namespace relax {

namespace {
struct Event {
    int offset;          // days from today; ignored when month is set
    int month, day;      // fixed date (this year), 0 = use offset
    int hour, minute;    // hour < 0 = all day
    const char* title;
    const char* detail;
};
const Event kEvents[] = {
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
constexpr int kEventCount = sizeof(kEvents) / sizeof(kEvents[0]);

Date eventDate(const Event& e, const Date& today) {
    if (e.month) { Date d; d.day = e.day; d.month = e.month; d.year = today.year; d.weekday = weekdayOf(e.day, e.month, today.year); return d; }
    return addDays(today, e.offset);
}
int eventsOn(const Date& day, const Date& today, const Event** out, int cap) {
    int n = 0;
    for (int i = 0; i < kEventCount && n < cap; i++)
        if (sameDay(eventDate(kEvents[i], today), day)) out[n++] = &kEvents[i];
    return n;
}
void timeText(TextBuf<16>& b, const Event& e) {
    if (e.hour < 0) b.add("All day");
    else b.num(e.hour, 2).add(":").num(e.minute, 2);
}

void drawToday(Canvas& c, const Time& t) {
    Date today = dateOf(t);
    const Event* ev[8];
    int n = eventsOn(today, today, ev, 8);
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
        int n = eventsOn(d, today, ev, 4);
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
        if (eventsOn(day, today, ev, 1) && !isToday) c.disc(cx, cy + 14, 4, kInk);
    }
    const Event* ev[8];
    int n = eventsOn(today, today, ev, 8);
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
    caption(c, kMargin, kTop, "THIS WEEK");
    int y = 108;
    for (int k = 1; k <= 7; k++) {  // the coming 7 days
        Date d = addDays(today, k);
        const Event* ev[4];
        int n = eventsOn(d, today, ev, 4);
        for (int i = 0; i < n && y < 420; i++) y = upcomingRow(c, y, d, *ev[i]);
    }
    caption(c, kMargin, y + 30, "LATER");
    y += 44;
    for (int i = 0; i < kEventCount && y < 740; i++) {
        Date d = eventDate(kEvents[i], today);
        int ahead = daysBetween(today, d);
        if (ahead > 7 && ahead <= 60) y = upcomingRow(c, y, d, kEvents[i]);
    }
}
}  // namespace

const char* CalendarApp::itemName(int i) const {
    static const char* n[4] = {"Today", "Week", "Month", "Upcoming"};
    return n[i];
}

const char* CalendarApp::itemMeta(int i) const {
    static const char* m[4] = {"4 events", "7 days", "This month", "3 weeks"};
    return m[i];
}

void CalendarApp::drawItem(Canvas& c, int i, const Time& t) const {
    switch (i) {
        case 0: drawToday(c, t); break;
        case 1: drawWeek(c, t); break;
        case 2: drawMonth(c, t); break;
        default: drawUpcoming(c, t); break;
    }
}

}  // namespace relax
