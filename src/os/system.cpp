#include "system.h"
#include "status_pill.h"
#include "../apps/clock/classic_face.h"
#include "../core/text.h"

namespace relax {

void System::begin(DisplayDriver& display, uint8_t* framebuffer) {
    display_ = &display;
    fb_ = framebuffer;
    canvas_ = Canvas(fb_, kScreenW, kScreenH);
    refresh_.begin(kScreenW, kScreenH);
    refresh_.requestFull("boot");
}

void System::setTime(const Time& t) {
    if (hasTime_) {
        if (t.hour != now_.hour || t.minute != now_.minute)
            refresh_.invalidate(ClassicFace::minuteRegion(), RefreshMode::Quality, "minute tick");
        if (t.day != now_.day || t.month != now_.month || t.weekday != now_.weekday)
            refresh_.invalidate(ClassicFace::dayRegion(), RefreshMode::Quality, "new day");
    }
    now_ = t;
    hasTime_ = true;
}

void System::setBattery(float level) {
    // The pill shows whole percents; only a change in that number needs a refresh.
    int before = (int)(battery_ * 100 + 0.5f), after = (int)(level * 100 + 0.5f);
    battery_ = level;
    if (before != after) refresh_.invalidate(StatusPill::bounds(kScreenW), RefreshMode::Fast, "battery level");
}

void System::forceFull(const char* reason) { refresh_.requestFull(reason); }

void System::onInput(InputKind kind, int x, int y) {
    lastInput_.kind = kind;
    lastInput_.x = x;
    lastInput_.y = y;
}

void System::render() {
    canvas_.clear(kPaper);
    ClassicFace::draw(canvas_, now_);
    Rect pill = StatusPill::bounds(kScreenW);
    TextBuf<8> pct;  // in Clock the pill shows the battery %, because the face already shows the time
    pct.num((int)(battery_ * 100 + 0.5f)).add("%");
    StatusPill::draw(canvas_, pill.x, pill.y, pct.c_str(), battery_);
}

bool System::step() {
    if (!display_ || !refresh_.pending()) return false;
    render();
    return refresh_.commit(*display_, fb_);
}

}  // namespace relax
