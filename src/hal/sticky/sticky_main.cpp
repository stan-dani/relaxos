// reTerminal Sticky entry point (Arduino on ESP32-S3).
//
// Wires the portable RelaxOS core to the hardware, using what the phase 0 test confirmed:
//   display  Seeed_GFX2, SSD1677, rotation 1 = portrait with the buttons on the right edge
//   refresh  partial (black and white) ~0.85-1.1 s, full black and white ~2.2 s
//   touch    GT911 via bb_captouch, 480x800 portrait with the y axis flipped
//   buttons  from the top: GPIO 4 (button 1), 5 (button 2), 6 (button 3), active low
//
// Wi-Fi, internet time and the settings page: net.cpp. Not yet: deep sleep (phase 5).
#if defined(ARDUINO)
#include <Arduino.h>
#include <Seeed_GFX.h>
#include <panel/Panel_EPaper.h>
#include <LittleFS.h>
#include <bus/Bus_SPI.h>
#include <SD.h>
#include <Wire.h>
#include <bb_captouch.h>
#include <driver/gpio.h>
#include <esp_sleep.h>
#include <driver/rtc_io.h>
#include <WiFi.h>
#include <string.h>
#include "../../os/system.h"
#include "../../os/status_pill.h"
#include "../../apps/apps.h"
#include "../../core/env.h"
#include "net.h"
#include "battery_log.h"
#include "reader/epub_library.h"

namespace relax {
namespace {

constexpr int PIN_POWER_HOLD = 45, PIN_POWER_LOCK = 46;
constexpr int kButtonPins[3] = {4, 5, 6};  // Button::One, Two, Three (top to bottom)
constexpr int PIN_TOUCH_POWER = 42, PIN_TOUCH_RST = 41, PIN_TOUCH_INT = 21, PIN_TOUCH_SDA = 3, PIN_TOUCH_SCL = 2;
constexpr int PIN_SENSOR_SDA = 1, PIN_SENSOR_SCL = 0;  // battery gauge, clock, sensors
constexpr uint8_t kBatteryGauge = 0x55;                // BQ27220
constexpr uint8_t kClimateSensor = 0x44;               // SHT40 temperature and humidity
constexpr int SERIAL_RX = 44, SERIAL_TX = 43;          // the USB serial port (CH343P)

Seeed_GFX gDisplay(Seeed_Product::reTerminal_Sticky);
BBCapTouch gTouch;
HardwareSerial& gLog = Serial1;

unsigned long gPanelMs = 0;  // time in flush() (copy + panel refresh), to tell drawing time apart

// Copies the framebuffer region into Seeed_GFX2's buffer and refreshes the panel.
bool gErased = false;
uint8_t* gFramebuffer = nullptr;  // the next flush's region was already refreshed to white
void eraseRegion(const Rect& r, int passes);

class StickyDisplay : public DisplayDriver {
public:
    int width() const override { return kScreenW; }
    int height() const override { return kScreenH; }
    void flush(const uint8_t* fb, const Rect& r, RefreshMode mode, const char* reason) override {
        // A new minute: a fast refresh alone leaves the old digit faintly visible (it takes two
        // more to fade, 10 Dec). Refresh the region to white first, then draw the new time.
        if (mode == RefreshMode::Partial && strncmp(reason, "minute tick", 11) == 0 && !gErased) eraseRegion(r, 2);
        gErased = false;
        unsigned long c0 = millis();
        // One address window for the whole region, then the pixels row by row: much faster than
        // drawPixel(), which sets a window per pixel.
        IPanel& panel = gDisplay.panel();
        panel.setAddrWindow(r.x, r.y, r.right() - 1, r.bottom() - 1);
        for (int y = r.y; y < r.bottom(); y++) {
            const uint8_t* row = fb + y * kScreenW;
            for (int x = r.x; x < r.right(); x++) panel.writePixel(row[x] < 128 ? 0x0000 : 0xFFFF);
        }
        unsigned long t0 = millis();
        unsigned long copyMs = t0 - c0;
        // The UI is black and white, so a grey full refresh is drawn as black and white too (v1).
        GfxResult res = mode == RefreshMode::Partial ? gDisplay.refreshPartial(r.x, r.y, r.w, r.h) : gDisplay.refresh();
        gPanelMs += millis() - c0;
        gLog.printf("[refresh] %s %dx%d at %d,%d (%s) %lu ms, copy %lu ms%s%s\n", refreshModeName(mode), r.w, r.h, r.x,
                    r.y, reason, millis() - t0, copyMs, res ? "" : " FAILED: ", res ? "" : res.message);
    }
};

StickyDisplay gDriver;

// One fast refresh only partly whitens old black pixels (10 Dec: old digits stayed grey), so the
// region is driven white `passes` times before the new content is drawn.
void eraseRegion(const Rect& r, int passes) {
    IPanel& panel = gDisplay.panel();
    for (int p = 0; p < passes; p++) {
        panel.setAddrWindow(r.x, r.y, r.right() - 1, r.bottom() - 1);
        for (int i = 0; i < r.w * r.h; i++) panel.writePixel(0xFFFF);
        gDisplay.refreshPartial(r.x, r.y, r.w, r.h);
    }
}

// After deep sleep: put the framebuffer into the display library as what the panel already shows.
// Diagnostics for timer wakes (10 Dec: old minute digits stayed black): one line per wake in
// /diag.txt. Serial `d` prints it, `D` clears it.
char gDiag[200];
void diagAppend(const char* line) {
    File f = LittleFS.open("/diag.txt", FILE_APPEND, true);
    if (!f) return;
    if (f.size() < 16000) f.println(line);
    f.close();
}
long inkPixels(const uint8_t* fb) {
    long n = 0;
    for (int i = 0; i < kScreenW * kScreenH; i++) n += fb[i] < 128;
    return n;
}

bool seedPanel(const uint8_t* fb) {
    IPanel& panel = gDisplay.panel();
    panel.setAddrWindow(0, 0, kScreenW - 1, kScreenH - 1);
    for (int i = 0; i < kScreenW * kScreenH; i++) panel.writePixel(fb[i] < 128 ? 0x0000 : 0xFFFF);
    return static_cast<Panel_EPaper&>(panel).relaxSeedOld();
}
System gSystem;
bool gTouchOk = false;
bool gTouching = false;
int gTouchX = 0, gTouchY = 0;
bool gButtonDown[3] = {false, false, false};
uint32_t gButtonChangedAt[3] = {0, 0, 0};

// Buttons are read by interrupt: every edge goes into a small queue with its time, so presses made
// while the panel is refreshing (~1 s, blocking) are not lost. Three quick clicks on button 2 move
// the dock three apps, shown in one refresh.
struct ButtonEdge { uint8_t button; bool down; uint32_t ms; };
constexpr int kEdgeQueue = 64;
volatile ButtonEdge gEdges[kEdgeQueue];
volatile uint32_t gEdgeHead = 0;  // written by the interrupts
uint32_t gEdgeTail = 0;           // read by loop()
void IRAM_ATTR pushEdge(uint8_t b) {
    uint32_t h = gEdgeHead;
    if (h - gEdgeTail >= kEdgeQueue) return;  // full: drop
    volatile ButtonEdge& e = gEdges[h % kEdgeQueue];
    e.button = b;
    e.down = digitalRead(kButtonPins[b]) == LOW;
    e.ms = millis();
    gEdgeHead = h + 1;
}
void IRAM_ATTR onButton0() { pushEdge(0); }
void IRAM_ATTR onButton1() { pushEdge(1); }
void IRAM_ATTR onButton2() { pushEdge(2); }

// ---- Time: starts at the build moment, then counts with millis() (Wi-Fi time comes in phase 4) ----
int gBaseSeconds = 0;  // seconds since midnight at build time
int gBaseDay = 1, gBaseMonth = 1, gBaseYear = 2026;

int monthFromName(const char* m) {
    static const char* names = "JanFebMarAprMayJunJulAugSepOctNovDec";
    for (int i = 0; i < 12; i++)
        if (strncmp(m, names + i * 3, 3) == 0) return i + 1;
    return 1;
}
int daysInMonth(int m, int y) {
    static const int d[12] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    return m == 2 && ((y % 4 == 0 && y % 100 != 0) || y % 400 == 0) ? 29 : d[m - 1];
}
int weekday(int d, int m, int y) {  // 0 = Sunday (Sakamoto's method)
    static const int t[12] = {0, 3, 2, 5, 0, 3, 5, 1, 4, 6, 2, 4};
    if (m < 3) y -= 1;
    return (y + y / 4 - y / 100 + y / 400 + t[m - 1] + d) % 7;
}
void initClock() {
    const char* date = __DATE__;  // "Dec  9 2026"
    const char* time = __TIME__;  // "16:40:12"
    gBaseMonth = monthFromName(date);
    gBaseDay = atoi(date + 4);
    gBaseYear = atoi(date + 7);
    gBaseSeconds = atoi(time) * 3600 + atoi(time + 3) * 60 + atoi(time + 6);
}
Time now() {
    Time internet;
    if (net::localTime(internet)) return internet;  // once Wi-Fi has synced the clock
    uint32_t total = (uint32_t)gBaseSeconds + millis() / 1000;
    int days = (int)(total / 86400);
    int s = (int)(total % 86400);
    Time t;
    t.day = gBaseDay; t.month = gBaseMonth; t.year = gBaseYear;
    while (days-- > 0) {
        if (++t.day > daysInMonth(t.month, t.year)) { t.day = 1; if (++t.month > 12) { t.month = 1; t.year++; } }
    }
    t.hour = s / 3600; t.minute = s / 60 % 60; t.second = s % 60;
    t.weekday = weekday(t.day, t.month, t.year);
    return t;
}

// ---- Battery: BQ27220 state of charge (register 0x2C, percent) ----
int readBatteryPercent() {
    Wire1.beginTransmission(kBatteryGauge);
    Wire1.write(0x2C);
    if (Wire1.endTransmission(false) != 0) return -1;
    if (Wire1.requestFrom((int)kBatteryGauge, 2) != 2) return -1;
    int lo = Wire1.read(), hi = Wire1.read();
    int pct = lo | hi << 8;
    return pct >= 0 && pct <= 100 ? pct : -1;
}

// Voltage (0x08, mV), average current (0x14, mA, signed) and remaining capacity (0x10, mAh).
int readGaugeWord(uint8_t reg) {
    Wire1.beginTransmission(kBatteryGauge);
    Wire1.write(reg);
    if (Wire1.endTransmission(false) != 0) return INT32_MIN;
    if (Wire1.requestFrom((int)kBatteryGauge, 2) != 2) return INT32_MIN;
    int lo = Wire1.read(), hi = Wire1.read();
    return (int16_t)(lo | hi << 8);
}
uint32_t gLightWakes = 0;  // light-sleep wakeups since the last battery log line
void logBattery(const char* event) {
    battlog::Reading r;
    r.percent = readBatteryPercent();
    int v = readGaugeWord(0x08), a = readGaugeWord(0x14), c = readGaugeWord(0x10);
    if (v != INT32_MIN) r.millivolts = (uint16_t)v;
    if (a != INT32_MIN) r.milliamps = a;
    if (c != INT32_MIN) r.remainingMah = (uint16_t)c;
    battlog::append(event, r, net::radioActive(), gLightWakes);
    gLog.printf("[battery] %s: %d%%, %d mV, %d mA, %d mAh left, %lu wakeups\n", event, r.percent,
                r.millivolts, r.milliamps, r.remainingMah, (unsigned long)gLightWakes);
    gLightWakes = 0;
}

// ---- Indoor climate: SHT40, high-precision single shot (command 0xFD, 6 bytes back) ----
bool readClimate(float& tempC, float& humidity) {
    Wire1.beginTransmission(kClimateSensor);
    Wire1.write(0xFD);
    if (Wire1.endTransmission() != 0) return false;
    delay(10);
    if (Wire1.requestFrom((int)kClimateSensor, 6) != 6) return false;
    uint8_t b[6];
    for (int i = 0; i < 6; i++) b[i] = Wire1.read();
    uint16_t rawT = b[0] << 8 | b[1], rawH = b[3] << 8 | b[4];
    tempC = -45.0f + 175.0f * rawT / 65535.0f;
    humidity = -6.0f + 125.0f * rawH / 65535.0f;
    if (humidity < 0) humidity = 0;
    if (humidity > 100) humidity = 100;
    return true;
}
void updateClimate() {
    float t, h;
    if (!readClimate(t, h)) return;
    Time n = now();
    Indoor& in = indoor();
    in.valid = true;
    in.temperature = t;
    in.humidity = h;
    in.updatedAt = n.hour * 60 + n.minute;
}

constexpr uint32_t kDebounceMs = 30;

uint32_t gLastUse = 0;  // millis() of the last touch or button: the deep-sleep timer

void applyButton(int i, bool down, uint32_t ms) {
    gLastUse = ms;
    gButtonDown[i] = down;
    gButtonChangedAt[i] = ms;
    if (down) gSystem.buttonDown((Button)i, ms);
    else gSystem.buttonUp((Button)i, ms);
    gLog.printf("[input] button %d %s -> %s\n", i + 1, down ? "down" : "up", gSystem.lastAction());
}

void pollButtons(uint32_t ms) {
    // Edges in the order they happened, with their own times; bounces inside kDebounceMs are ignored.
    while (gEdgeTail != gEdgeHead) {
        ButtonEdge e;
        e.button = gEdges[gEdgeTail % kEdgeQueue].button;
        e.down = gEdges[gEdgeTail % kEdgeQueue].down;
        e.ms = gEdges[gEdgeTail % kEdgeQueue].ms;
        gEdgeTail++;
        int i = e.button;
        if (e.down == gButtonDown[i] || e.ms - gButtonChangedAt[i] < kDebounceMs) continue;
        applyButton(i, e.down, e.ms);
    }
    // If the last bounce was ignored, settle on the level the pin shows now.
    for (int i = 0; i < 3; i++) {
        bool down = digitalRead(kButtonPins[i]) == LOW;
        if (down != gButtonDown[i] && ms - gButtonChangedAt[i] >= kDebounceMs) applyButton(i, down, ms);
    }
}

// bb_captouch returns 0 both when the finger is lifted and when the GT911 simply has no new sample
// yet (it reports ~100 times a second while touched). So a touch ends only after kTouchReleaseMs
// without any sample; ending it on the first 0 split one tap into several touches.
constexpr uint32_t kTouchReleaseMs = 80;
uint32_t gLastTouchSample = 0;

void pollTouch(uint32_t ms) {
    if (!gTouchOk) return;
    TOUCHINFO ti;
    if (gTouch.getSamples(&ti) && ti.count > 0) {
        gLastTouchSample = ms;
        // The GT911's y axis runs bottom to top relative to the display at rotation 1 (found on the
        // device: taps on the dock landed on the mirrored app), so flip it.
        int x = ti.x[0], y = kScreenH - 1 - ti.y[0];
        if (x < 0) x = 0;
        if (x >= kScreenW) x = kScreenW - 1;
        if (y < 0) y = 0;
        if (y >= kScreenH) y = kScreenH - 1;
        gLastUse = ms;
        if (!gTouching) {
            gSystem.touchDown(x, y, ms);
            gLog.printf("[input] touch down at %d,%d (raw %d,%d)\n", x, y, ti.x[0], ti.y[0]);
        }
        else gSystem.touchMove(x, y, ms);
        gTouching = true;
        gTouchX = x; gTouchY = y;
    } else if (gTouching && ms - gLastTouchSample > kTouchReleaseMs) {
        gTouching = false;
        gSystem.touchUp(gTouchX, gTouchY, ms);
        gLog.printf("[input] touch up at %d,%d -> %s\n", gTouchX, gTouchY, gSystem.lastAction());
    }
}

// ---- Light sleep (phase 5) ----
// With nothing to do and Wi-Fi off, the chip sleeps until the next minute, a button or a touch.
// RAM and the screen stay as they are; waking takes a few milliseconds.
void attachButtonInterrupts() {
    attachInterrupt(digitalPinToInterrupt(kButtonPins[0]), onButton0, CHANGE);
    attachInterrupt(digitalPinToInterrupt(kButtonPins[1]), onButton1, CHANGE);
    attachInterrupt(digitalPinToInterrupt(kButtonPins[2]), onButton2, CHANGE);
}

void lightSleep() {
    static_cast<Panel_EPaper&>(gDisplay.panel()).relaxSleep();  // the display controller first
    Time t = now();
    uint32_t sleepMs = (uint32_t)(60 - t.second) * 1000 + 200;  // just past the next minute
    if (sleepMs > 61000) sleepMs = 61000;
    gLog.flush();
    for (int pin : kButtonPins) {
        detachInterrupt(digitalPinToInterrupt(pin));
        gpio_wakeup_enable((gpio_num_t)pin, GPIO_INTR_LOW_LEVEL);
    }
    // Touch: wake on the opposite of the interrupt line's resting level.
    int touchIdle = digitalRead(PIN_TOUCH_INT);
    if (gTouchOk) gpio_wakeup_enable((gpio_num_t)PIN_TOUCH_INT, touchIdle ? GPIO_INTR_LOW_LEVEL : GPIO_INTR_HIGH_LEVEL);
    esp_sleep_enable_gpio_wakeup();
    esp_sleep_enable_timer_wakeup((uint64_t)sleepMs * 1000);
    esp_light_sleep_start();
    gLightWakes++;
    for (int pin : kButtonPins) gpio_wakeup_disable((gpio_num_t)pin);
    if (gTouchOk) gpio_wakeup_disable((gpio_num_t)PIN_TOUCH_INT);
    attachButtonInterrupts();
    // A button that woke us is still down: the next pollButtons() sees it held.
}

// ---- microSD card: books for the Reader ----
// The slot shares SCK 13 / MOSI 14 / MISO 12 with the panel, so the card uses the panel's SPI bus
// object (transactions keep the two apart). CS = GPIO8, power enable = GPIO10 (HIGH = on),
// card detect = GPIO11 (LOW = a card is in). Pins from Seeed's Sticky peripherals guide.
constexpr int PIN_SD_CS = 8, PIN_SD_POWER = 10, PIN_SD_DETECT = 11;
bool mountCard() {
    pinMode(PIN_SD_DETECT, INPUT_PULLUP);
    if (digitalRead(PIN_SD_DETECT) != LOW) { gLog.println("[sd] no memory card"); return false; }
    pinMode(PIN_SD_POWER, OUTPUT);
    digitalWrite(PIN_SD_POWER, HIGH);
    delay(100);
    SPIClass* spi = static_cast<Bus_SPI&>(gDisplay.panel().driver().bus()).spiInstance();
    if (!spi) { gLog.println("[sd] no SPI bus"); return false; }
    if (!SD.begin(PIN_SD_CS, *spi, 20000000, "/sd", 5)) { gLog.println("[sd] card found but it did not mount (FAT32?)"); return false; }
    gLog.printf("[sd] memory card: %llu MB, %llu MB free\n", SD.totalBytes() >> 20, (SD.totalBytes() - SD.usedBytes()) >> 20);
    return true;
}

// ---- Deep sleep (phase 5) ----
// After the set time without use: the screen keeps its picture with an "Asleep" bar, everything
// else switches off, and any button wakes the chip (it restarts, then comes back to the same screen).
RTC_DATA_ATTR int gSavedMagic = 0, gSavedApp = 0, gSavedAppState = 0;
// What the panel shows while asleep, so a timer wake can draw the same frame again (the library
// and the framebuffer start empty) and then change only the minute.
RTC_DATA_ATTR Time gShownTime;
RTC_DATA_ATTR int gShownBattery = -1, gPartials = 0, gWakeCount = 0;
RTC_DATA_ATTR float gGhost = 0;
RTC_DATA_ATTR bool gTimeLive = false;
RTC_DATA_ATTR char gBannerSaved[64];
// How far deepSleep() got, kept through a reset: the next start logs it ("boot r4 s3" = reset
// reason 4, stopped after step 3), to find where going to sleep fails.
RTC_NOINIT_ATTR int gSleepStage;
constexpr int kSavedMagic = 0x52454C58;  // "RELX"
char gBanner[64];
bool gTimerWake = false;
char gWebLine[64] = "Web pages";  // this start is a timer wake: redraw, then straight back to sleep
bool gSleepNow = false;  // button 2 was held: sleep as soon as it is let go

void deepSleep() {
    gSleepStage = 1;
    Time t = now();
    gSystem.setTime(t);
    // When to wake by itself: the Clock every minute, Weather and Calendar every hour, the rest
    // never (they do not change). Without an internet time the clock would drift: no timer then.
    int wake = net::localTime(t) ? gSystem.wakeIn() : -1;
    bool timeLive = wake >= 0 && wake <= 61;
    if (!gSystem.sleepBanner())  // (a timer wake already shows it) the pill: asleep since
        StatusPill::formatAsleep(gBanner, t);
    gSystem.setOnline(false);  // Wi-Fi goes off below: the pill should not show it as on
    gSystem.setSleepBanner(gBanner, timeLive);
    uint32_t drawStart = millis();
    gSystem.step();
    if (wake >= 0) wake -= (int)((millis() - drawStart) / 1000);  // the refresh took a moment
    gShownTime = t;
    gShownBattery = (int)(gSystem.battery() * 100 + 0.5f);
    gTimeLive = timeLive;
    gPartials = gSystem.partialsSinceFull();
    gGhost = gSystem.ghost();
    snprintf(gBannerSaved, sizeof gBannerSaved, "%s", gBanner);
    gSleepStage = 2;
    System::Snapshot snap = gSystem.snapshot();
    gSavedMagic = kSavedMagic;
    gSavedApp = snap.app;
    gSavedAppState = snap.appState;
    if (!gTimerWake || gWakeCount % 30 == 0) logBattery(gTimerWake ? "sleep again" : "sleep");  // not every minute
    gSleepStage = 3;
    gLog.println("[relaxos] deep sleep: press a button to wake");
    gLog.flush();
    static_cast<Panel_EPaper&>(gDisplay.panel()).relaxSleep();
    gSleepStage = 4;
    WiFi.disconnect(true);
    WiFi.mode(WIFI_OFF);
    digitalWrite(PIN_TOUCH_POWER, LOW);  // touch off
    gSleepStage = 5;
    SD.end();
    digitalWrite(PIN_SD_POWER, LOW);     // memory card off
    gSleepStage = 6;
    // Light sleep left a timer (the next minute) and GPIO wake-ups armed; they would wake deep sleep
    // within a minute (the "it woke by itself" of 10 Dec). Only the buttons may wake it.
    esp_sleep_disable_wakeup_source(ESP_SLEEP_WAKEUP_ALL);
    uint64_t mask = 0;
    for (int pin : kButtonPins) {
        mask |= 1ULL << pin;
        rtc_gpio_pullup_en((gpio_num_t)pin);
        rtc_gpio_pulldown_dis((gpio_num_t)pin);
    }
    // The RTC pull-ups only work while the RTC peripherals stay powered; without them the button
    // lines can float low and wake the chip at once.
    esp_sleep_pd_config(ESP_PD_DOMAIN_RTC_PERIPH, ESP_PD_OPTION_ON);
    esp_sleep_enable_ext1_wakeup(mask, ESP_EXT1_WAKEUP_ANY_LOW);
    if (wake >= 0) {
        if (wake < 1) wake = 1;
        esp_sleep_enable_timer_wakeup((uint64_t)wake * 1000000ULL);
    }
    // Keep the power-hold lines high through deep sleep, or the Sticky switches itself off.
    gpio_hold_en((gpio_num_t)PIN_POWER_HOLD);
    gpio_hold_en((gpio_num_t)PIN_POWER_LOCK);
    gpio_deep_sleep_hold_en();
    gSleepStage = 7;  // asleep: a reset from here on happened during deep sleep
    esp_deep_sleep_start();
}

// Diagnostic (type d + Enter in the serial monitor): compares the RelaxOS framebuffer with what
// Seeed_GFX2 holds, and prints the lower half of the framebuffer as run lengths, so a stray mark can
// be traced to the core (in the framebuffer) or to the copy into the display library.
void dumpScreen() {
    const uint8_t* fb = gSystem.framebuffer();
    int mismatches = 0;
    gLog.println("=== RELAXOS DUMP ===");
    for (int y = 0; y < kScreenH; y++)
        for (int x = 0; x < kScreenW; x++) {
            bool fbBlack = fb[y * kScreenW + x] < 128;
            bool gfxBlack = gDisplay.readPixel(x, y) == TFT_BLACK;
            if (fbBlack != gfxBlack) {
                if (mismatches < 100) gLog.printf("mismatch %d,%d fb=%d gfx=%d\n", x, y, fbBlack, gfxBlack);
                mismatches++;
            }
        }
    gLog.printf("mismatches: %d\n", mismatches);
    for (int y = 0; y < kScreenH; y++) {  // rows: run lengths, starting with white
        gLog.printf("r%d:", y);
        bool black = false;
        int run = 0;
        for (int x = 0; x < kScreenW; x++) {
            bool b = fb[y * kScreenW + x] < 128;
            if (b == black) { run++; continue; }
            gLog.printf("%d,", run);
            black = b;
            run = 1;
        }
        gLog.printf("%d\n", run);
    }
    gLog.println("=== END DUMP ===");
}

// Deep clean (type c + Enter in the serial monitor): full refreshes to black and white, three
// times, to shake loose ink particles that leave marks a normal refresh does not clear.
void deepClean() {
    gLog.println("[relaxos] deep clean: 6 full refreshes");
    for (int i = 0; i < 6; i++) {
        gDisplay.fillScreen(i % 2 ? TFT_WHITE : TFT_BLACK);
        gDisplay.refresh();
    }
    gSystem.forceFull("after deep clean");
}

}  // namespace
}  // namespace relax

using namespace relax;

// The main loop's stack: 32 KB instead of Arduino's 8 KB. Sudoku's puzzle generator searches
// recursively and the book engine lays out long chapters; 8 KB made the Sticky restart (10 Dec).
SET_LOOP_TASK_STACK_SIZE(32 * 1024);

// A wake by the timer while asleep. The panel still shows the last frame; draw that same frame
// (saved time, battery, banner) into the framebuffer and hand it to the display library as the
// previous frame, then move to now: only what changed gets a fast refresh. Weather and Calendar
// sync first and redraw fully (their data changes); the Clock syncs its time once an hour.
void timerWake() {
    bool syncData = gSystem.wakeNeedsNetwork();
    bool syncTime = gShownTime.minute == 59;  // the clock drifts in deep sleep: correct it hourly
    net::begin(gSystem, gLog, syncData || syncTime);
    strncpy(gBanner, gBannerSaved, sizeof gBanner - 1);
    gSystem.setBattery(gShownBattery >= 0 ? gShownBattery / 100.0f : 1.0f);
    gSystem.setTime(gShownTime);
    gSystem.setSleepBanner(gBanner, gTimeLive);
    if (syncData) {
        gSystem.forceFull("hourly update");
    } else {
        gSystem.renderWithoutRefresh();
        Panel_EPaper& ep = static_cast<Panel_EPaper&>(gDisplay.panel());
        long b0 = ep.relaxInk(0), b1 = ep.relaxInk(1);
        bool ok = seedPanel(gSystem.framebuffer());
        snprintf(gDiag, sizeof gDiag, "%02d:%02d fbInk=%ld before old=%ld drv=%ld seed=%d old=%ld drv=%ld",
                 gShownTime.hour, gShownTime.minute, inkPixels(gSystem.framebuffer()), b0, b1, ok,
                 ep.relaxInk(0), ep.relaxInk(1));
        gSystem.restoreRefreshCounters(gPartials, gGhost);
    }
    if (syncData || syncTime) {  // Wi-Fi: wait for the sync (at most 20 s)
        uint32_t t0 = millis();
        while (millis() - t0 < 20000 && (syncData ? net::syncs() == 0 : !net::timeSynced())) {
            net::loop(gSystem);
            delay(20);
        }
    }
    Time t = now();
    if (gTimeLive && t.hour == gShownTime.hour && t.minute == gShownTime.minute && t.second > 45) {
        delay((60 - t.second) * 1000 + 100);  // woke a little early: wait for the new minute
        t = now();
    }
    gSystem.setTime(t);
    int battery = readBatteryPercent();
    if (battery >= 0) gSystem.setBattery(battery / 100.0f);
    if (!syncData && gSystem.pendingRegion().w > 0) {
        // The controller compares its old and new picture over the whole panel on every refresh,
        // and its memory is empty after deep sleep, so the first refresh sends the whole screen
        // (10 Dec: sending only the time turned the rest to noise). In that pass, what is about to
        // change is white: the old minute is erased cleanly, then the new one drawn.
        Rect d = gSystem.pendingRegion();
        uint8_t* px = gFramebuffer;
        for (int y = d.y; y < d.bottom(); y++)
            for (int x = d.x; x < d.right(); x++) px[y * kScreenW + x] = kPaper;
        IPanel& panel = gDisplay.panel();
        panel.setAddrWindow(0, 0, kScreenW - 1, kScreenH - 1);
        for (int i = 0; i < kScreenW * kScreenH; i++) panel.writePixel(px[i] < 128 ? 0x0000 : 0xFFFF);
        GfxResult er = gDisplay.refreshPartial(0, 0, kScreenW, kScreenH);
        eraseRegion(d, 1);  // a second white pass: one leaves the old digits grey
        gErased = true;
        Panel_EPaper& ep = static_cast<Panel_EPaper&>(gDisplay.panel());
        size_t n = strlen(gDiag);
        snprintf(gDiag + n, sizeof gDiag - n, " | erase %d,%d %dx%d %s old=%ld drv=%ld", d.x, d.y, d.w, d.h,
                 er ? "ok" : er.message, ep.relaxInk(0), ep.relaxInk(1));
    }
    if (!syncData) diagAppend(gDiag);
    gSystem.step();
    gWakeCount++;
    deepSleep();
}

void setup() {
    gLog.begin(115200, SERIAL_8N1, SERIAL_RX, SERIAL_TX);
    gpio_hold_dis((gpio_num_t)PIN_POWER_HOLD);  // held through deep sleep (see deepSleep)
    gpio_hold_dis((gpio_num_t)PIN_POWER_LOCK);
    pinMode(PIN_POWER_HOLD, OUTPUT); digitalWrite(PIN_POWER_HOLD, HIGH);
    pinMode(PIN_POWER_LOCK, OUTPUT); digitalWrite(PIN_POWER_LOCK, HIGH);
    // Any wake from deep sleep comes back to the same screen: a button (EXT1), but also e.g. the
    // USB cable being plugged in, which wakes the chip with another cause (10 Dec).
    int wakeCause = (int)esp_sleep_get_wakeup_cause();
    bool wokeFromSleep = esp_reset_reason() == ESP_RST_DEEPSLEEP || wakeCause == ESP_SLEEP_WAKEUP_EXT1;
    gLog.printf("[relaxos] start: %s (reset reason %d, wake cause %d)\n",
                wokeFromSleep ? "woken from deep sleep" : "power on or reset", (int)esp_reset_reason(), wakeCause);
    for (int pin : kButtonPins) rtc_gpio_deinit((gpio_num_t)pin);  // back to normal GPIOs
    for (int pin : kButtonPins) pinMode(pin, INPUT_PULLUP);
    attachButtonInterrupts();
    // A timer wake while asleep (the Clock's minute, Weather's hour): redraw what changed and sleep
    // again at once, with as little started as possible. A button already down makes it a real wake.
    gTimerWake = wakeCause == ESP_SLEEP_WAKEUP_TIMER && gSavedMagic == kSavedMagic;
    for (int pin : kButtonPins) if (digitalRead(pin) == LOW) gTimerWake = false;
    gLog.println("\n[relaxos] starting");

    if (!gDisplay.begin()) {
        gLog.printf("[relaxos] display failed: %s\n", gDisplay.lastResult().message);
        return;
    }
    gDisplay.setRotation(1);  // portrait, buttons on the right edge (phase 0)
    // Patched Seeed_GFX2: the controller stays awake between fast refreshes while the Sticky is in
    // use (saves its reset and a 100 ms sleep per refresh); lightSleep() puts it to sleep.
    // Off: keeping the controller awake leaves old content on screen (issue #4). Serial 'k' tries it.
    static_cast<Panel_EPaper&>(gDisplay.panel()).relaxKeepAwake = false;

    pinMode(PIN_TOUCH_POWER, OUTPUT);
    if (!gTimerWake) {
        digitalWrite(PIN_TOUCH_POWER, HIGH);
        delay(250);
        gTouchOk = gTouch.init(PIN_TOUCH_SDA, PIN_TOUCH_SCL, PIN_TOUCH_RST, PIN_TOUCH_INT, 400000, &Wire) == CT_SUCCESS;
        gLog.printf("[relaxos] touch: %s\n", gTouchOk ? "ok" : "NOT FOUND");
    } else {
        digitalWrite(PIN_TOUCH_POWER, LOW);
    }

    Wire1.begin(PIN_SENSOR_SDA, PIN_SENSOR_SCL, 100000);
    int battery = readBatteryPercent();
    gLog.printf("[relaxos] battery: %d%%\n", battery);
    initClock();
    updateClimate();
    gLog.printf("[relaxos] indoor: %s %.1f C %.0f%%\n", indoor().valid ? "ok" : "NOT FOUND", indoor().temperature, indoor().humidity);

    // 384 KB each, in PSRAM: the framebuffer and a scratch buffer for gallery thumbnails.
    uint8_t* fb = (uint8_t*)ps_malloc(kScreenW * kScreenH);
    gFramebuffer = fb;
    uint8_t* scratch = (uint8_t*)ps_malloc(kScreenW * kScreenH);
    if (!fb || !scratch) { gLog.println("[relaxos] no PSRAM: enable OPI PSRAM"); return; }

    gSystem.begin(gDriver, fb, scratch);
    registerApps(gSystem);
    if (wokeFromSleep && gSavedMagic == kSavedMagic) {
        System::Snapshot snap;
        snap.app = gSavedApp;
        snap.appState = gSavedAppState;
        gSystem.restore(snap);
        gLog.println(gTimerWake ? "[relaxos] timer wake: redraw, then sleep again" : "[relaxos] woke from deep sleep");
    }
    if (gTimerWake) { timerWake(); return; }  // (does not return: back to deep sleep)
    gSavedMagic = 0;
    gWakeCount = 0;
    if (battery >= 0) gSystem.setBattery(battery / 100.0f);
    net::begin(gSystem, gLog);
    reader::begin(mountCard());  // the Reader's books: on the memory card if there is one, else on flash
    gSystem.setTime(now());
    {
        char ev[32];
        snprintf(ev, sizeof ev, "%s r%d c%d s%d", wokeFromSleep ? "wake" : "boot", (int)esp_reset_reason(), wakeCause,
                 gSleepStage >= 0 && gSleepStage <= 7 ? gSleepStage : 0);
        gSleepStage = 0;
        logBattery(ev);
    }
    gLastUse = millis();
    gSystem.step();  // first screen: full refresh
    gLog.println("[relaxos] ready");
}

void loop() {
    static uint32_t lastSecond = 0, lastBattery = 0, lastBatteryLog = 0;
    uint32_t ms = millis();
    pollButtons(ms);
    pollTouch(ms);
    net::loop(gSystem);
    gSystem.tick(ms);
    if (ms - lastSecond >= 1000) { lastSecond = ms; gSystem.setTime(now()); }
    if (ms - lastBattery >= 60000) {
        lastBattery = ms;
        updateClimate();  // every minute, with the battery
        int battery = readBatteryPercent();
        if (battery >= 0) {
            gSystem.setBattery(battery / 100.0f);
            net::setLowBattery(battery < 15);
        }
    }
    if (ms - lastBatteryLog >= 15UL * 60000UL) {
        if (lastBatteryLog != 0 || ms >= 15UL * 60000UL) logBattery("tick");
        lastBatteryLog = ms;
    }
    {
        unsigned long s0 = millis();
        gPanelMs = 0;
        if (gSystem.step()) {  // draws and refreshes only when something changed
            unsigned long total = millis() - s0;
            gLog.printf("[timing] %lu ms in all: drawing %lu ms, panel %lu ms\n", total, total - gPanelMs, gPanelMs);
        }
    }
    while (gLog.available()) {
        int ch = gLog.read();
        if (ch == 'd') dumpScreen();
        if (ch == 'c') deepClean();
        if (ch == 's') net::printSettings(gLog);
        if (ch == 'b') battlog::print(gLog);
        if (ch == 'd') {
            File f = LittleFS.open("/diag.txt", FILE_READ);
            gLog.println("[diag]");
            while (f && f.available()) gLog.write(f.read());
            if (f) f.close();
            gLog.println("[diag end]");
        }
        if (ch == 'D') { LittleFS.remove("/diag.txt"); gLog.println("[diag] cleared"); }
        if (ch == 'B') { battlog::clear(); gLog.println("[battery log] cleared"); logBattery("start"); }
        if (ch == 'k') {  // keep-awake test: faster fast refreshes, broke the dock once (10 Dec)
            Panel_EPaper& p = static_cast<Panel_EPaper&>(gDisplay.panel());
            p.relaxKeepAwake = !p.relaxKeepAwake;
            if (!p.relaxKeepAwake) p.relaxSleep();
            gLog.printf("[relaxos] keep display controller awake: %s\n", p.relaxKeepAwake ? "ON" : "off");
        }
    }
    bool buttonHeld = gButtonDown[0] || gButtonDown[1] || gButtonDown[2];
    int sleepMin = net::settings().sleepMinutes;
    // Button 2 held: sleep now, once the button is let go (a held button would wake it at once).
    if (gSystem.takeSleepRequest()) gSleepNow = true;
    // A tap on the status pill: Wi-Fi on for the web pages; the bottom line says where they are.
    if (gSystem.takeWebRequest()) { net::openWeb(); gLastUse = millis(); }
    if (net::webOpen() && net::connected() && strstr(gWebLine, netAddress()) == nullptr)
        snprintf(gWebLine, sizeof gWebLine, "Web pages: http://%s", netAddress());
    gSystem.setInfoBanner(!net::webOpen() ? nullptr
                          : net::connected() ? gWebLine : "Wi-Fi on · connecting…");
    if (gSleepNow && !buttonHeld) deepSleep();
    // Wi-Fi does not hold sleep off (deepSleep switches it off); a sync, the setup network or the
    // web pages in use do.
    if (sleepMin > 0 && gSystem.idle() && !gTouching && !buttonHeld && !net::busy() &&
        millis() - gLastUse > (uint32_t)sleepMin * 60000UL)
        deepSleep();
    if (gSystem.idle() && !net::radioActive() && !gTouching && !buttonHeld && !gLog.available()) lightSleep();
    else delay(10);
}
#endif
