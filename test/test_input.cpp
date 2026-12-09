// Unit tests for gestures and the three-button scheme. Run with ./run-tests.sh.
#include <stdio.h>
#include "../src/os/input.h"

using namespace relax;

static int failures = 0;
#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) { printf("FAIL %s:%d  %s\n", __FILE__, __LINE__, #cond); failures++; } \
    } while (0)

static Action touch(int x0, int y0, int x1, int y1) {
    InputManager in; InputEvent e;
    in.touchDown(x0, y0, 0);
    in.touchMove((x0 + x1) / 2, (y0 + y1) / 2, 50);
    return in.touchUp(x1, y1, 120, e) ? e.action : Action::None;
}

static void gestures() {
    CHECK(touch(200, 300, 205, 304) == Action::Tap);
    CHECK(touch(400, 400, 100, 410) == Action::SwipeLeft);
    CHECK(touch(100, 400, 400, 410) == Action::SwipeRight);
    CHECK(touch(240, 500, 245, 100) == Action::SwipeUp);
    CHECK(touch(240, 100, 245, 500) == Action::None);  // swipe down is not used
    CHECK(touch(5, 400, 300, 400) == Action::EdgeSwipe);
    CHECK(touch(200, 300, 240, 340) == Action::None);  // too far for a tap, too short for a swipe
}

static Action press(Button b, uint32_t holdMs) {
    InputManager in; InputEvent e;
    in.buttonDown(b, 0);
    for (uint32_t t = 50; t <= holdMs; t += 50)
        if (in.tick(t, e)) return e.action;  // a long press fires while the button is still held
    return in.buttonUp(b, holdMs, e) ? e.action : Action::None;
}

static void buttonScheme() {
    CHECK(press(Button::One, 100) == Action::Select);
    CHECK(press(Button::One, 800) == Action::Voice);
    CHECK(press(Button::Two, 100) == Action::DockNext);
    CHECK(press(Button::Three, 100) == Action::Next);
    CHECK(press(Button::Three, 800) == Action::Back);
}

int main() {
    gestures();
    buttonScheme();
    printf(failures ? "%d failure(s)\n" : "all input tests passed\n", failures);
    return failures ? 1 : 0;
}
