// Streaming iCalendar (RFC 5545) reader for calendar links: fed raw bytes in any pieces, keeps the
// VEVENTs that fall in a window around today, no heap. Handles line folding, all-day and UTC times,
// simple repeats (RRULE DAILY / WEEKLY with BYDAY / MONTHLY / YEARLY, INTERVAL, COUNT, UNTIL),
// EXDATE, cancelled events and moved instances (RECURRENCE-ID).
#pragma once
#include "date.h"
#include "env.h"

namespace relax {

class IcsReader {
public:
    // Converts a UTC wall time to local in place (the platform knows the time zone).
    using ToLocal = void (*)(int& year, int& month, int& day, int& hour, int& minute);

    void begin(CalendarFeed& out, const Date& today, int daysBack, int daysAhead, ToLocal toLocal);
    void feed(const char* data, int len);
    void end();  // sorts the events and marks the feed valid
    int eventsSeen() const { return seen_; }

private:
    struct Pending {
        bool active, allDay, cancelled, hasRule, isOverride;
        long startDay; int hour, minute;
        char title[48], detail[40];
        unsigned uid;
        long overrideDay;
        char freq;  // 'D' 'W' 'M' 'Y' or 0
        int interval, count; long untilDay;
        unsigned char byDay;  // bit per weekday, Sunday = bit 0
        long exdates[8]; int exCount;
    };
    void processLine();
    void startEvent();
    void finishEvent();
    void add(long day, int hour, int minute, bool fromRule);
    bool parseDateTime(const char* params, const char* value, long& day, int& hour, int& minute, bool& allDay);

    CalendarFeed* out_ = nullptr;
    ToLocal toLocal_ = nullptr;
    long from_ = 0, to_ = 0;
    char line_[640];
    int len_ = 0;
    bool atLineStart_ = false;
    Pending cur_;
    int seen_ = 0;
    // Per kept event: which repeating event it came from, so moved instances can replace it.
    unsigned uids_[CalendarFeed::kMax];
    bool fromRule_[CalendarFeed::kMax];
    long days_[CalendarFeed::kMax];
    static constexpr int kMaxOverrides = 32;
    unsigned ovUid_[kMaxOverrides];
    long ovDay_[kMaxOverrides];
    int ovCount_ = 0;
};

}  // namespace relax
