#include "input.h"

namespace relax {

const char* actionName(Action a) {
    switch (a) {
        case Action::Tap: return "tap";
        case Action::SwipeLeft: return "swipe left";
        case Action::SwipeRight: return "swipe right";
        case Action::SwipeUp: return "swipe up";
        case Action::EdgeSwipe: return "swipe in from the left edge";
        case Action::Select: return "select";
        case Action::Voice: return "voice assistant";
        case Action::DockNext: return "dock: next app";
        case Action::Next: return "app: next";
        case Action::Back: return "back";
        case Action::Sleep: return "sleep now";
        default: return "none";
    }
}

//            click                         hold
// 1          select                        voice assistant
// 2          dock: next app (loops)        sleep now (held 1.5 s)
// 3          app: next (loops)             back
Action InputManager::mapButton(Button b, bool longPress) {
    switch (b) {
        case Button::One: return longPress ? Action::Voice : Action::Select;
        case Button::Two: return longPress ? Action::Sleep : Action::DockNext;
        case Button::Three: return longPress ? Action::Back : Action::Next;
    }
    return Action::None;
}

void InputManager::touchDown(int x, int y, uint32_t) {
    touching_ = true;
    x0_ = x1_ = x;
    y0_ = y1_ = y;
}

void InputManager::touchMove(int x, int y, uint32_t) {
    if (!touching_) return;
    x1_ = x;
    y1_ = y;
}

bool InputManager::touchUp(int x, int y, uint32_t, InputEvent& out) {
    if (!touching_) return false;
    touching_ = false;
    x1_ = x;
    y1_ = y;
    int dx = x1_ - x0_, dy = y1_ - y0_;
    int adx = dx < 0 ? -dx : dx, ady = dy < 0 ? -dy : dy;
    out.x = x0_;
    out.y = y0_;
    if (adx <= cfg_.tapSlop && ady <= cfg_.tapSlop) { out.action = Action::Tap; return true; }
    // A swipe has to be clearly horizontal or clearly vertical (twice as much one way as the other).
    if (adx >= cfg_.swipeMin && adx > 2 * ady) {
        if (dx > 0 && x0_ <= cfg_.edgeWidth) out.action = Action::EdgeSwipe;
        else out.action = dx < 0 ? Action::SwipeLeft : Action::SwipeRight;
        return true;
    }
    if (-dy >= cfg_.swipeMin && ady > 2 * adx) { out.action = Action::SwipeUp; return true; }
    return false;  // an ambiguous drag does nothing
}

void InputManager::buttonDown(Button b, uint32_t ms) {
    int i = (int)b;
    if (held_[i]) return;
    held_[i] = true;
    longFired_[i] = false;
    downAt_[i] = ms;
}

bool InputManager::buttonUp(Button b, uint32_t ms, InputEvent& out) {
    int i = (int)b;
    if (!held_[i]) return false;
    held_[i] = false;
    if (longFired_[i]) return false;  // the long press already acted
    if (ms - downAt_[i] >= holdMs(b)) {
        out.action = mapButton(b, true);  // released before a tick noticed it
        return out.action != Action::None;
    }
    out.action = mapButton(b, false);
    return out.action != Action::None;
}

bool InputManager::tick(uint32_t ms, InputEvent& out) {
    for (int i = 0; i < 3; i++) {
        if (held_[i] && !longFired_[i] && ms - downAt_[i] >= holdMs((Button)i)) {
            longFired_[i] = true;
            out.action = mapButton((Button)i, true);
            if (out.action != Action::None) return true;
        }
    }
    return false;
}

}  // namespace relax
