#include "classic_face.h"
#include "../../core/text.h"
#include "../../gfx/icons.h"
#include "../../gen/fonts.h"

namespace relax {

namespace {
const char* kWeekdays[] = {"Sunday", "Monday", "Tuesday", "Wednesday", "Thursday", "Friday", "Saturday"};
const char* kMonths[] = {"January", "February", "March", "April", "May", "June",
                         "July", "August", "September", "October", "November", "December"};

// Layout from the design: a column centred in 480 x 760 (40 px bottom padding), 32 px side padding.
//   time 148/700, line-height 0.9, tracking -0.05em  ·  gap 10  ·  date 26/500  ·  gap 10 + 28  ·  alarm 18/400
constexpr int kLeft = 32;
constexpr int kTimeBox = 133;   // 148 * 0.9
constexpr int kDateBox = 31;
constexpr int kAlarmBox = 22;
constexpr int kColumn = kTimeBox + 10 + kDateBox + 10 + 28 + kAlarmBox;
constexpr int kTop = (760 - kColumn) / 2;
constexpr int kDateTop = kTop + kTimeBox + 10;
constexpr int kAlarmTop = kDateTop + kDateBox + 10 + 28;
constexpr float kTracking = -0.05f * 148;

int timeBaseline() { return kTop + (kTimeBox - F148_7.lineHeight) / 2 + F148_7.ascent; }
}  // namespace

Rect ClassicFace::minuteRegion() { return Rect(kLeft - 8, kTop - 4, 480 - 2 * (kLeft - 8), kTimeBox + 8); }
Rect ClassicFace::dayRegion() { return Rect(kLeft - 8, kDateTop - 2, 480 - 2 * (kLeft - 8), kDateBox + 4); }

void ClassicFace::draw(Canvas& c, const Time& t) {
    TextBuf<8> hm;
    hm.num(t.hour, 2).add(":").num(t.minute, 2);
    c.text(F148_7, kLeft, timeBaseline(), hm.c_str(), kInk, kTracking);

    TextBuf<40> date;
    date.add(kWeekdays[t.weekday % 7]).add(", ").num(t.day).add(" ").add(kMonths[(t.month + 11) % 12]);
    c.text(F26_5, kLeft, kDateTop + F26_5.ascent, date.c_str(), kInk);

    drawIcon(c, Icon::Bell, kLeft, kAlarmTop + 1, 20, 2, kDim);
    c.text(F18_4, kLeft + 20 + 10, kAlarmTop + F18_4.ascent, "Alarm 07:00", kDim);
}

}  // namespace relax
