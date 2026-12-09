/**
 * RelaxOS screen check for the reTerminal Sticky (phase 0, second part).
 *
 * Two questions, asked on the Sticky's own screen, answered with the buttons:
 *   TOP button (OK, GPIO4) = YES      BOTTOM button (DOWN, GPIO6) = NO
 *   1. Is the screen the right way up (text upright, buttons on the right edge)?
 *   2. After a small fast ("partial") update elsewhere, do grey stripes stay grey?
 * The answers stay on the screen at the end, and are also printed to the serial port.
 *
 * Build: bash setup-mac.sh screen
 */
#include <Seeed_GFX.h>

constexpr int PIN_POWER_HOLD = 45, PIN_POWER_LOCK = 46;
constexpr int PIN_YES = 4, PIN_NO = 6;  // top and bottom buttons, active LOW
constexpr int SERIAL_RX = 44, SERIAL_TX = 43;

Seeed_GFX display(Seeed_Product::reTerminal_Sticky);
HardwareSerial& out = Serial1;

// Waits for YES (true) or NO (false).
bool askYesNo() {
    while (digitalRead(PIN_YES) == LOW || digitalRead(PIN_NO) == LOW) delay(10);  // no carry-over
    delay(300);
    for (;;) {
        if (digitalRead(PIN_YES) == LOW) { while (digitalRead(PIN_YES) == LOW) delay(5); delay(200); return true; }
        if (digitalRead(PIN_NO) == LOW) { while (digitalRead(PIN_NO) == LOW) delay(5); delay(200); return false; }
        delay(10);
    }
}

// A full black-and-white screen of large text. Lines are drawn top to bottom.
void page(const char* const* lines, int count) {
    display.fillScreen(TFT_WHITE);
    display.setTextColor(TFT_BLACK);
    int y = 40;
    for (int i = 0; i < count; i++) {
        bool title = i == 0;
        display.setTextSize(title ? 4 : 3);
        if (lines[i][0]) display.drawString(lines[i], 24, y);
        y += title ? 70 : 40;
    }
    display.refresh();
}

void answerHint(int y) {
    display.setTextSize(3);
    display.drawString("TOP button    = YES", 24, y);
    display.drawString("BOTTOM button = NO", 24, y + 40);
}

int rotation = 1;
bool upright = false;
const char* grey = "not checked";

void checkOrientation() {
    const int tries[2] = {1, 3};  // the two portrait rotations
    for (int t = 0; t < 2; t++) {
        display.setRotation(tries[t]);
        display.fillScreen(TFT_WHITE);
        display.setTextColor(TFT_BLACK);
        display.setTextSize(4);
        display.drawString("Question 1", 24, 40);
        display.setTextSize(3);
        display.drawString("Hold it like a phone,", 24, 130);
        display.drawString("buttons on the right.", 24, 170);
        display.drawString("Is this text the", 24, 250);
        display.drawString("right way up?", 24, 290);
        answerHint(400);
        display.refresh();
        out.printf("[check] question 1, rotation %d: is the text upright?\n", tries[t]);
        if (askYesNo()) { rotation = tries[t]; upright = true; return; }
    }
}

void checkGrey() {
    display.setRotation(rotation);
    const char* intro[] = {"Question 2", "", "You will see 4 stripes.", "Look at the 2 grey ones.",
                           "Take your time.", "", "Then press TOP.", "", "Press TOP to start."};
    page(intro, 9);
    askYesNo();

    // Four stripes in the middle of the screen, white everywhere else. The packed 4-bit image is in
    // the panel's native 800 x 480 order; the stripes span native x 200..600.
    uint8_t* img = (uint8_t*)ps_malloc(800 * 480 / 2);
    if (!img || !display.panel().configure(PanelMode::Gray4)) {
        grey = "grey mode not available";
        free(img);
        return;
    }
    display.setRotation(0);
    for (int y = 0; y < 480; y++)
        for (int x = 0; x < 800; x += 2) {
            uint8_t level = (x < 200 || x >= 600) ? 3 : (uint8_t)((x - 200) / 100);  // 0 black .. 3 white
            img[(y * 800 + x) / 2] = (uint8_t)(level << 4 | level);
        }
    display.pushImage4BPP(0, 0, 800, 480, img, true);
    display.refresh();
    free(img);
    out.println("[check] stripes shown; waiting for TOP");
    askYesNo();  // the user has looked

    // A fast partial update in the white area at the top: the question itself.
    display.panel().configure(PanelMode::Native);
    display.setRotation(rotation);
    display.fillRect(0, 0, display.width(), 150, TFT_WHITE);
    display.setTextColor(TFT_BLACK);
    display.setTextSize(3);
    display.drawString("Grey stripes still", 16, 14);
    display.drawString("the same as before?", 16, 50);
    display.drawString("TOP=YES  BOTTOM=NO", 16, 100);
    display.refreshPartial(0, 0, display.width(), 150);
    out.println("[check] question 2: do the grey stripes look the same after the partial update?");
    grey = askYesNo() ? "grey kept" : "grey changed";
}

void setup() {
    out.begin(115200, SERIAL_8N1, SERIAL_RX, SERIAL_TX);
    pinMode(PIN_POWER_HOLD, OUTPUT); digitalWrite(PIN_POWER_HOLD, HIGH);
    pinMode(PIN_POWER_LOCK, OUTPUT); digitalWrite(PIN_POWER_LOCK, HIGH);
    pinMode(PIN_YES, INPUT_PULLUP);
    pinMode(PIN_NO, INPUT_PULLUP);
    if (!display.begin()) { out.printf("[check] display.begin failed: %s\n", display.lastResult().message); return; }

    checkOrientation();
    checkGrey();

    char l1[40], l2[40], l3[40];
    snprintf(l1, sizeof l1, "Upright: %s", upright ? "yes" : "NO (neither)");
    snprintf(l2, sizeof l2, "Rotation: %d", rotation);
    snprintf(l3, sizeof l3, "Grey: %s", grey);
    const char* done[] = {"Done, thank you", "", l1, l2, l3, "", "Send these 3 lines", "to Claude."};
    display.setRotation(rotation);
    page(done, 8);

    out.println("\n=== RELAXOS SCREEN CHECK ===");
    out.printf("upright: %s\nrotation: %d\ngrey after partial: %s\n", upright ? "yes" : "no", rotation, grey);
    out.println("=== END ===");
}

void loop() { delay(1000); }
