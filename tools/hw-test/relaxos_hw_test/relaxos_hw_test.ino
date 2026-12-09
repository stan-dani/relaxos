/**
 * RelaxOS hardware test for the reTerminal Sticky (phase 0).
 *
 * Measures what the OS design depends on and prints one results block to copy back:
 *   1. which display controller this unit has (SSD1677 or SSD2677)
 *   2. full refresh time (black and white)
 *   3. partial refresh time, for the status pill (112 x 34) and for the whole screen
 *   4. 4-level grey full refresh time, and whether grey survives a later partial refresh
 *   5. 60 seconds of input: every button press and touch, with durations and swipe distances
 *
 * Needs (Arduino IDE): ESP32 boards by Espressif, board "ESP32S3 Dev Module",
 * Tools > PSRAM > "OPI PSRAM"; libraries Seeed_GFX2 (from Seeed's GitHub) and
 * bb_captouch by Larry Bank (Library Manager).
 * Serial Monitor: the CH343P port, 115200 baud.
 *
 * Pins are from Seeed's Sticky guides (Arduino Interaction and Low Power).
 * This sketch has not been compiled or run by its author: please report any build error.
 */
#include <Seeed_GFX.h>
#include <bb_captouch.h>
#include <Wire.h>

// ---- Pins (Seeed's Sticky documentation) ----
constexpr int PIN_POWER_HOLD = 45, PIN_POWER_LOCK = 46;   // keep the device powered
constexpr int PIN_BTN_UP = 5, PIN_BTN_OK = 4, PIN_BTN_DOWN = 6;  // active LOW
constexpr int PIN_TOUCH_POWER = 42, PIN_TOUCH_RST = 41, PIN_TOUCH_INT = 21;
constexpr int PIN_TOUCH_SDA = 3, PIN_TOUCH_SCL = 2;
constexpr int SERIAL_RX = 44, SERIAL_TX = 43;

Seeed_GFX display(Seeed_Product::reTerminal_Sticky);
BBCapTouch touch;
HardwareSerial& out = Serial1;

// ---- Results collected for the final block ----
struct Results {
    const char* driver = "?";
    int chipId = -1;
    unsigned long fullMs = 0, partialPillMs = 0, partialScreenMs = 0, grayFullMs = 0;
    const char* grayAfterPartial = "not answered";
    bool touchOk = false;
    int presses[3] = {0, 0, 0};
    int taps = 0, swipes = 0;
} R;

const char* kButtonNames[3] = {"UP", "OK", "DOWN"};
const int kButtonPins[3] = {PIN_BTN_UP, PIN_BTN_OK, PIN_BTN_DOWN};

unsigned long timed(GfxResult (*fn)()) {
    unsigned long t0 = millis();
    GfxResult r = fn();
    unsigned long dt = millis() - t0;
    if (!r) out.printf("  refresh failed: %s\n", r.message);
    return dt;
}

void headline(const char* title, const char* line) {
    display.fillScreen(TFT_WHITE);
    display.setTextColor(TFT_BLACK);
    display.setTextSize(3);
    display.drawString(title, 24, 40);
    display.setTextSize(2);
    display.drawString(line, 24, 90);
}

// Waits until the TOP button (OK, GPIO4) is pressed and released: every step goes on only then.
void next() {
    out.println("[relaxos] press the TOP button for the next step");
    while (digitalRead(PIN_BTN_OK) == LOW) delay(10);
    delay(300);
    while (digitalRead(PIN_BTN_OK) == HIGH) delay(10);
    while (digitalRead(PIN_BTN_OK) == LOW) delay(10);
    delay(300);
}

void footer() {
    display.setTextSize(3);
    display.drawString("TOP button: next step", 24, display.height() - 60);
}

// Waits for one button press (returns 0/1/2) or -1 after `ms`.
int waitButton(unsigned long ms) {
    unsigned long t0 = millis();
    while (millis() - t0 < ms) {
        for (int i = 0; i < 3; i++)
            if (digitalRead(kButtonPins[i]) == LOW) {
                while (digitalRead(kButtonPins[i]) == LOW) delay(5);
                return i;
            }
        delay(10);
    }
    return -1;
}

void setup() {
    out.begin(115200, SERIAL_8N1, SERIAL_RX, SERIAL_TX);
    delay(1500);
    out.println("\n[relaxos] hardware test starting");

    pinMode(PIN_POWER_HOLD, OUTPUT); digitalWrite(PIN_POWER_HOLD, HIGH);
    pinMode(PIN_POWER_LOCK, OUTPUT); digitalWrite(PIN_POWER_LOCK, HIGH);
    for (int i = 0; i < 3; i++) pinMode(kButtonPins[i], INPUT_PULLUP);

    if (!display.begin()) {
        out.printf("[relaxos] display.begin failed: %s\n", display.lastResult().message);
        return;
    }
    R.driver = display.driverPtr()->name();
    R.chipId = display.driverPtr()->probedChipId();
    out.printf("[relaxos] display driver %s, chip id 0x%02X\n", R.driver, R.chipId);

    // ---- 1 + 2: orientation screen, full black-and-white refresh ----
    display.setRotation(1);  // portrait; the screen says whether this is the right way up
    headline("RelaxOS test", "Buttons should be on the");
    display.drawString("RIGHT edge, near the TOP.", 24, 120);
    display.drawString("Watch the serial monitor.", 24, 170);
    display.fillRect(display.width() - 30, 20, 20, 60, TFT_BLACK);  // marks the button side
    footer();
    R.fullMs = timed([]() { return display.refresh(); });
    out.printf("[relaxos] full refresh (black and white): %lu ms\n", R.fullMs);
    next();

    // ---- 3: partial refreshes ----
    unsigned long sum = 0;
    for (int i = 0; i < 5; i++) {
        display.fillRect(display.width() - 140, 22, 112, 34, i % 2 ? TFT_WHITE : TFT_BLACK);
        unsigned long t0 = millis();
        GfxResult r = display.refreshPartial(display.width() - 140, 22, 112, 34);
        sum += millis() - t0;
        if (!r) out.printf("  partial failed: %s\n", r.message);
        delay(300);
    }
    R.partialPillMs = sum / 5;
    out.printf("[relaxos] partial refresh 112 x 34 (average of 5): %lu ms\n", R.partialPillMs);

    headline("Partial, whole screen", "Was this update smooth or did it flash?");
    footer();
    {
        unsigned long t0 = millis();
        display.refreshPartial(0, 0, display.width(), display.height());
        R.partialScreenMs = millis() - t0;
    }
    out.printf("[relaxos] partial refresh, whole screen: %lu ms\n", R.partialScreenMs);
    next();

    // ---- 4: grey levels, then a partial refresh elsewhere ----
    uint8_t* gray = (uint8_t*)ps_malloc(800 * 480 / 2);
    if (gray && display.panel().configure(PanelMode::Gray4)) {
        display.setRotation(0);  // the packed grey image is in the panel's native 800 x 480 order
        for (int y = 0; y < 480; y++)
            for (int x = 0; x < 800; x += 2) {
                uint8_t level = (uint8_t)(x * 4 / 800);  // four vertical bands: black .. white
                gray[(y * 800 + x) / 2] = (uint8_t)(level << 4 | level);
            }
        display.pushImage4BPP(0, 0, 800, 480, gray, true);
        R.grayFullMs = timed([]() { return display.refresh(); });
        out.printf("[relaxos] 4-grey full refresh: %lu ms\n", R.grayFullMs);
        out.println("[relaxos] Look at the two grey bands, then press TOP: a small black box comes next.");
        next();

        display.panel().configure(PanelMode::Native);
        display.setRotation(1);
        display.fillRect(20, 20, 112, 34, TFT_BLACK);
        display.refreshPartial(20, 20, 112, 34);
        out.println("[relaxos] QUESTION: do the two grey bands look the same as before the black box?");
        out.println("           Press UP = yes, the same   DOWN = no, they changed");
        int b = waitButton(60000);
        R.grayAfterPartial = b == 0 ? "grey kept" : b == 2 ? "grey changed" : "not answered";
        out.printf("[relaxos] answer: %s\n", R.grayAfterPartial);
    } else {
        out.println("[relaxos] 4-grey mode not available (or no PSRAM): skipped");
    }
    free(gray);

    // ---- 5: input log ----
    pinMode(PIN_TOUCH_POWER, OUTPUT); digitalWrite(PIN_TOUCH_POWER, HIGH);
    delay(250);
    R.touchOk = touch.init(PIN_TOUCH_SDA, PIN_TOUCH_SCL, PIN_TOUCH_RST, PIN_TOUCH_INT, 400000, &Wire) == CT_SUCCESS
                && touch.sensorType() == CT_TYPE_GT911;
    out.printf("[relaxos] touch GT911: %s\n", R.touchOk ? "ok" : "NOT FOUND");

    display.setRotation(1);
    headline("Input test, 60 s", "Press each button, tap, and swipe");
    display.drawString("left, right, up, and in", 24, 120);
    display.drawString("from the left edge.", 24, 150);
    display.refresh();
    out.println("[relaxos] input test: 60 seconds. Press each button (short and long), tap, swipe.");
}

void loop() {
    static unsigned long start = millis();
    static bool done = false;
    static unsigned long downAt[3] = {0, 0, 0};
    static bool touching = false;
    static int tx0, ty0, tx1, ty1;
    static unsigned long touchAt;

    if (done) { delay(1000); return; }

    for (int i = 0; i < 3; i++) {
        bool down = digitalRead(kButtonPins[i]) == LOW;
        if (down && !downAt[i]) downAt[i] = millis();
        if (!down && downAt[i]) {
            out.printf("[input] button %s held %lu ms\n", kButtonNames[i], millis() - downAt[i]);
            R.presses[i]++;
            downAt[i] = 0;
        }
    }

    if (R.touchOk) {
        TOUCHINFO ti;
        if (touch.getSamples(&ti) && ti.count > 0) {
            if (!touching) { touching = true; tx0 = ti.x[0]; ty0 = ti.y[0]; touchAt = millis(); }
            tx1 = ti.x[0]; ty1 = ti.y[0];
        } else if (touching) {
            touching = false;
            int dx = tx1 - tx0, dy = ty1 - ty0;
            bool moved = abs(dx) > 12 || abs(dy) > 12;
            out.printf("[input] touch from %d,%d to %d,%d (dx %d, dy %d) in %lu ms -> %s\n",
                       tx0, ty0, tx1, ty1, dx, dy, millis() - touchAt, moved ? "swipe" : "tap");
            if (moved) R.swipes++; else R.taps++;
        }
    }

    if (millis() - start > 60000) {
        done = true;
        out.println("\n=== RELAXOS HW TEST RESULTS (copy everything to the next ===) ===");
        out.printf("driver: %s  chip id: 0x%02X\n", R.driver, R.chipId);
        out.printf("full refresh, black and white: %lu ms\n", R.fullMs);
        out.printf("partial refresh 112x34: %lu ms\n", R.partialPillMs);
        out.printf("partial refresh whole screen: %lu ms\n", R.partialScreenMs);
        out.printf("4-grey full refresh: %lu ms\n", R.grayFullMs);
        out.printf("grey after a partial refresh: %s\n", R.grayAfterPartial);
        out.printf("touch: %s  taps %d  swipes %d\n", R.touchOk ? "GT911 ok" : "not found", R.taps, R.swipes);
        out.printf("button presses: UP %d  OK %d  DOWN %d\n", R.presses[0], R.presses[1], R.presses[2]);
        out.println("Also tell me: was the first screen upright with the buttons on the right edge?");
        out.println("=== END ===");
    }
    delay(10);
}
