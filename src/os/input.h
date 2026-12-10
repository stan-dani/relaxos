// InputManager: turns raw touches and button presses into the few actions RelaxOS uses.
// Gestures: tap, swipe left/right/up, swipe in from the left edge (dock).
// Buttons (right edge, phone position, numbered top to bottom):
//   1  click: select (in the dock if it was used in the last 2 s, otherwise in the app)
//      hold:  voice assistant
//   2  click: dock, forward in a loop (the first click opens it)
//   3  click: the open app, forward in a loop      hold: back (full screen -> list)
#pragma once
#include "../core/types.h"

namespace relax {

enum class Action : uint8_t {
    None, Tap, SwipeLeft, SwipeRight, SwipeUp, EdgeSwipe,  // touch
    Select, Voice, DockNext, Next, Back, Sleep               // buttons
};

// Physical buttons, top to bottom in phone position (confirmed by the phase 0 hardware test):
//   One = Seeed's OK/AI, GPIO4 (the only documented deep-sleep wake source)
//   Two = UP, GPIO5     Three = DOWN, GPIO6     (all active low)
enum class Button : uint8_t { One = 0, Two = 1, Three = 2 };

struct InputEvent {
    Action action = Action::None;
    int x = 0, y = 0;  // for Tap: where; for swipes: where the finger started
};

const char* actionName(Action a);

class InputManager {
public:
    struct Config {
        int tapSlop = 12;        // px a tap may drift
        int swipeMin = 80;       // px of travel for a swipe
        int edgeWidth = 24;      // a swipe starting this close to the left edge opens the dock
        uint32_t longPressMs = 600;
        uint32_t sleepHoldMs = 1500;  // button 2 held this long: sleep now
    };

    InputManager() {}
    explicit InputManager(const Config& c) : cfg_(c) {}

    void touchDown(int x, int y, uint32_t ms);
    void touchMove(int x, int y, uint32_t ms);
    bool touchUp(int x, int y, uint32_t ms, InputEvent& out);

    void buttonDown(Button b, uint32_t ms);
    bool buttonUp(Button b, uint32_t ms, InputEvent& out);
    // Call regularly (every ~50 ms): a held button becomes a long press once it passes the threshold.
    bool tick(uint32_t ms, InputEvent& out);

    // The button map: one table, easy to change.
    static Action mapButton(Button b, bool longPress);
    uint32_t holdMs(Button b) const { return b == Button::Two ? cfg_.sleepHoldMs : cfg_.longPressMs; }
    // A finger is down or a button is held (a long press may still fire): not a time to sleep.
    bool active() const { return touching_ || held_[0] || held_[1] || held_[2]; }

private:
    Config cfg_;
    bool touching_ = false;
    int x0_ = 0, y0_ = 0, x1_ = 0, y1_ = 0;
    uint32_t downAt_[3] = {0, 0, 0};
    bool held_[3] = {false, false, false};
    bool longFired_[3] = {false, false, false};
};

}  // namespace relax
