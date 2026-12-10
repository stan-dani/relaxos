#include "ics.h"

namespace relax {

namespace {
bool startsWith(const char* s, const char* p) {
    while (*p) if (*s++ != *p++) return false;
    return true;
}
bool contains(const char* s, const char* p) {
    for (; *s; s++) if (startsWith(s, p)) return true;
    return false;
}
int digits(const char* s, int n) {
    int v = 0;
    for (int i = 0; i < n; i++) {
        if (s[i] < '0' || s[i] > '9') return -1;
        v = v * 10 + (s[i] - '0');
    }
    return v;
}
unsigned hash(const char* s) {
    unsigned h = 2166136261u;
    for (; *s; s++) h = (h ^ (unsigned char)*s) * 16777619u;
    return h;
}
// Copy an ICS text value, undoing \\, \; \, \n escapes.
void copyValue(char* dst, int cap, const char* src) {
    int k = 0;
    for (int i = 0; src[i] && k < cap - 1; i++) {
        char c = src[i];
        if (c == '\\' && src[i + 1]) {
            char n = src[++i];
            c = (n == 'n' || n == 'N') ? ' ' : n;
        }
        dst[k++] = c;
    }
    // Do not end in the middle of a UTF-8 character.
    while (k > 0 && ((unsigned char)dst[k - 1] & 0xC0) == 0x80) k--;
    if (k > 0 && ((unsigned char)dst[k - 1] & 0xC0) == 0xC0) k--;
    dst[k] = 0;
}
int weekdayCode(const char* s) {  // "MO" -> 1 ... "SU" -> 0
    static const char* codes[7] = {"SU", "MO", "TU", "WE", "TH", "FR", "SA"};
    for (int i = 0; i < 7; i++) if (s[0] == codes[i][0] && s[1] == codes[i][1]) return i;
    return -1;
}
}  // namespace

void IcsReader::begin(CalendarFeed& out, const Date& today, int daysBack, int daysAhead, ToLocal toLocal) {
    out_ = &out;
    out.count = 0;
    toLocal_ = toLocal;
    long t = dayNumber(today.year, today.month, today.day);
    from_ = t - daysBack;
    to_ = t + daysAhead;
    len_ = 0;
    atLineStart_ = false;
    cur_.active = false;
    seen_ = 0;
    ovCount_ = 0;
}

void IcsReader::feed(const char* data, int n) {
    for (int i = 0; i < n; i++) {
        char c = data[i];
        if (c == '\r') continue;
        if (atLineStart_) {
            atLineStart_ = false;
            if (c == ' ' || c == '\t') continue;  // folded line: carries on
            processLine();
            len_ = 0;
        }
        if (c == '\n') { atLineStart_ = true; continue; }
        if (len_ < (int)sizeof line_ - 1) line_[len_++] = c;
    }
}

void IcsReader::end() {
    if (len_) { processLine(); len_ = 0; }
    CalendarFeed& f = *out_;
    // Moved instances replace the repeat they came from.
    for (int o = 0; o < ovCount_; o++)
        for (int i = 0; i < f.count; i++)
            if (fromRule_[i] && uids_[i] == ovUid_[o] && days_[i] == ovDay_[o]) {
                f.events[i] = f.events[f.count - 1];
                uids_[i] = uids_[f.count - 1]; fromRule_[i] = fromRule_[f.count - 1]; days_[i] = days_[f.count - 1];
                f.count--;
                i--;
            }
    // Sort by day, then time (all day first).
    for (int i = 1; i < f.count; i++)
        for (int j = i; j > 0; j--) {
            long a = days_[j - 1] * 1440 + f.events[j - 1].hour * 60 + f.events[j - 1].minute;
            long b = days_[j] * 1440 + f.events[j].hour * 60 + f.events[j].minute;
            if (a <= b) break;
            CalEvent t = f.events[j]; f.events[j] = f.events[j - 1]; f.events[j - 1] = t;
            long d = days_[j]; days_[j] = days_[j - 1]; days_[j - 1] = d;
            unsigned u = uids_[j]; uids_[j] = uids_[j - 1]; uids_[j - 1] = u;
            bool r = fromRule_[j]; fromRule_[j] = fromRule_[j - 1]; fromRule_[j - 1] = r;
        }
    f.valid = true;
}

bool IcsReader::parseDateTime(const char* params, const char* v, long& day, int& hour, int& minute, bool& allDay) {
    int y = digits(v, 4), mo = digits(v + 4, 2), d = digits(v + 6, 2);
    if (y < 0 || mo < 1 || d < 1) return false;
    allDay = contains(params, "VALUE=DATE") && !contains(params, "VALUE=DATE-TIME");
    if (v[8] != 'T') allDay = true;
    hour = minute = 0;
    if (!allDay) {
        hour = digits(v + 9, 2);
        minute = digits(v + 11, 2);
        if (hour < 0 || minute < 0) return false;
        if (v[15] == 'Z' && toLocal_) toLocal_(y, mo, d, hour, minute);
    }
    day = dayNumber(y, mo, d);
    return true;
}

void IcsReader::startEvent() {
    Pending& p = cur_;
    p.active = true;
    p.allDay = p.cancelled = p.hasRule = p.isOverride = false;
    p.startDay = 0; p.hour = p.minute = 0;
    p.title[0] = p.detail[0] = 0;
    p.uid = 0; p.overrideDay = 0;
    p.freq = 0; p.interval = 1; p.count = 0; p.untilDay = 0; p.byDay = 0;
    p.exCount = 0;
}

void IcsReader::add(long day, int hour, int minute, bool fromRule) {
    for (int i = 0; i < cur_.exCount; i++) if (cur_.exdates[i] == day) return;
    if (day < from_ || day > to_) return;
    CalendarFeed& f = *out_;
    int slot = f.count;
    if (f.count >= CalendarFeed::kMax) {
        // Full: replace the latest event if this one is earlier.
        int last = 0;
        for (int i = 1; i < f.count; i++) if (days_[i] > days_[last]) last = i;
        if (days_[last] <= day) return;
        slot = last;
    } else f.count++;
    Date d = fromDayNumber(day);
    CalEvent& e = f.events[slot];
    e.year = d.year; e.month = d.month; e.day = d.day;
    e.hour = cur_.allDay ? -1 : hour;
    e.minute = cur_.allDay ? 0 : minute;
    copyValue(e.title, sizeof e.title, cur_.title[0] ? cur_.title : "(no title)");
    copyValue(e.detail, sizeof e.detail, cur_.detail);
    uids_[slot] = cur_.uid; fromRule_[slot] = fromRule; days_[slot] = day;
}

void IcsReader::finishEvent() {
    Pending& p = cur_;
    p.active = false;
    if (!p.startDay || p.cancelled) return;
    seen_++;
    if (p.isOverride && ovCount_ < kMaxOverrides) { ovUid_[ovCount_] = p.uid; ovDay_[ovCount_++] = p.overrideDay; }
    if (!p.hasRule) { add(p.startDay, p.hour, p.minute, false); return; }
    long until = p.untilDay ? p.untilDay : to_;
    if (until > to_) until = to_;
    int made = 0, guard = 0;
    Date start = fromDayNumber(p.startDay);
    if (p.freq == 'D' || (p.freq == 'W' && !p.byDay)) {
        long step = (p.freq == 'D' ? 1 : 7) * (long)p.interval;
        long day = p.startDay;
        if (day < from_ && !p.count) day += (from_ - day) / step * step;  // jump ahead when unbounded
        for (; day <= until && guard++ < 1000; day += step) {
            if (p.count && made >= p.count) break;
            add(day, p.hour, p.minute, true);
            made++;
        }
    } else if (p.freq == 'W') {
        long weekStart = p.startDay - start.weekday;  // that week's Sunday
        for (long w = weekStart; w <= until && guard++ < 1000; w += 7L * p.interval) {
            for (int wd = 0; wd < 7; wd++) {
                if (!(p.byDay & (1 << wd))) continue;
                long day = w + wd;
                if (day < p.startDay || day > until) continue;
                if (p.count && made >= p.count) break;
                add(day, p.hour, p.minute, true);
                made++;
            }
            if (p.count && made >= p.count) break;
        }
    } else if (p.freq == 'M' || p.freq == 'Y') {
        int y = start.year, m = start.month;
        while (guard++ < 600) {
            if (start.day <= daysInMonth(m, y)) {
                long day = dayNumber(y, m, start.day);
                if (day > until || (p.count && made >= p.count)) break;
                add(day, p.hour, p.minute, true);
                made++;
            }
            if (p.freq == 'Y') y += p.interval;
            else { m += p.interval; while (m > 12) { m -= 12; y++; } }
            if (dayNumber(y, m, 1) > until) break;
        }
    } else add(p.startDay, p.hour, p.minute, false);
}

void IcsReader::processLine() {
    line_[len_] = 0;
    char* l = line_;
    // NAME[;PARAMS]:VALUE
    char* colon = nullptr;
    bool quoted = false;
    for (char* q = l; *q; q++) {
        if (*q == '"') quoted = !quoted;
        if (*q == ':' && !quoted) { colon = q; break; }
    }
    if (!colon) return;
    *colon = 0;
    const char* value = colon + 1;
    char* semi = l;
    while (*semi && *semi != ';') semi++;
    const char* params = "";
    if (*semi) { *semi = 0; params = semi + 1; }
    const char* name = l;

    if (startsWith(name, "BEGIN") && startsWith(value, "VEVENT")) { startEvent(); return; }
    if (!cur_.active) return;
    Pending& p = cur_;
    if (startsWith(name, "END") && startsWith(value, "VEVENT")) { finishEvent(); return; }
    if (startsWith(name, "DTSTART")) {
        bool allDay;
        if (parseDateTime(params, value, p.startDay, p.hour, p.minute, allDay)) p.allDay = allDay;
    } else if (startsWith(name, "SUMMARY")) {
        copyValue(p.title, sizeof p.title, value);
    } else if (startsWith(name, "LOCATION")) {
        copyValue(p.detail, sizeof p.detail, value);
    } else if (startsWith(name, "UID")) {
        p.uid = hash(value);
    } else if (startsWith(name, "STATUS")) {
        p.cancelled = startsWith(value, "CANCELLED");
    } else if (startsWith(name, "RECURRENCE-ID")) {
        int h, mi; bool ad;
        p.isOverride = parseDateTime(params, value, p.overrideDay, h, mi, ad);
    } else if (startsWith(name, "EXDATE")) {
        // One or more dates, comma separated.
        const char* v = value;
        while (*v && p.exCount < 8) {
            long day; int h, mi; bool ad;
            if (parseDateTime(params, v, day, h, mi, ad)) p.exdates[p.exCount++] = day;
            while (*v && *v != ',') v++;
            if (*v == ',') v++;
        }
    } else if (startsWith(name, "RRULE")) {
        p.hasRule = true;
        const char* v = value;
        while (*v) {
            if (startsWith(v, "FREQ=")) {
                v += 5;
                p.freq = startsWith(v, "DAILY") ? 'D' : startsWith(v, "WEEKLY") ? 'W' : startsWith(v, "MONTHLY") ? 'M'
                       : startsWith(v, "YEARLY") ? 'Y' : 0;
            } else if (startsWith(v, "INTERVAL=")) {
                int n = 0;
                for (v += 9; *v >= '0' && *v <= '9'; v++) n = n * 10 + (*v - '0');
                p.interval = n > 0 ? n : 1;
            } else if (startsWith(v, "COUNT=")) {
                int n = 0;
                for (v += 6; *v >= '0' && *v <= '9'; v++) n = n * 10 + (*v - '0');
                p.count = n;
            } else if (startsWith(v, "UNTIL=")) {
                long day; int h, mi; bool ad;
                if (parseDateTime("", v + 6, day, h, mi, ad)) p.untilDay = day;
            } else if (startsWith(v, "BYDAY=")) {
                v += 6;
                while (*v && *v != ';') {
                    while (*v == '+' || *v == '-' || (*v >= '0' && *v <= '9')) v++;  // "1MO": treated as every MO
                    int wd = weekdayCode(v);
                    if (wd >= 0) p.byDay |= (unsigned char)(1 << wd);
                    while (*v && *v != ',' && *v != ';') v++;
                    if (*v == ',') v++;
                }
            }
            while (*v && *v != ';') v++;
            if (*v == ';') v++;
        }
        if (!p.freq) p.hasRule = false;
    }
}

}  // namespace relax
