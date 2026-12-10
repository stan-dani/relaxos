// Browser simulator entry point. Built with clang for wasm32 (see build-web.sh), no libc.
// The page (web/simulator.html) calls these exports, reads the framebuffer, and plays back each
// refresh event with e-ink timing, flashing and ghosting.
#include "../../os/system.h"
#include "../../apps/apps.h"
#include "../../core/env.h"

extern "C" {
void* memset(void* d, int c, unsigned long n) {
    unsigned char* p = (unsigned char*)d;
    while (n--) *p++ = (unsigned char)c;
    return d;
}
void* memcpy(void* d, const void* s, unsigned long n) {
    unsigned char* a = (unsigned char*)d;
    const unsigned char* b = (const unsigned char*)s;
    while (n--) *a++ = *b++;
    return d;
}
void* memmove(void* d, const void* s, unsigned long n) {
    unsigned char* a = (unsigned char*)d;
    const unsigned char* b = (const unsigned char*)s;
    if (a < b) while (n--) *a++ = *b++;
    else { a += n; b += n; while (n--) *--a = *--b; }
    return d;
}
void __cxa_pure_virtual() {}
}

namespace relax {
namespace {

// One refresh as the page sees it: 8 int32 fields, read directly from JS.
struct WebEvent {
    int32_t x, y, w, h;
    int32_t mode;          // 0 partial, 1 full black-and-white, 2 full grey
    const char* reason;    // NUL-terminated, in wasm memory
    int32_t ghostPermille; // RefreshManager ghost estimate after this refresh, ‰ of the budget
    int32_t partialsSinceFull;
};

constexpr int kMaxEvents = 64;
WebEvent gEvents[kMaxEvents];
int gEventCount = 0;

class WebDisplay : public DisplayDriver {
public:
    int width() const override { return kScreenW; }
    int height() const override { return kScreenH; }
    void flush(const uint8_t*, const Rect& r, RefreshMode mode, const char* reason) override {
        if (gEventCount >= kMaxEvents) return;  // the page drains the queue after every call
        WebEvent& e = gEvents[gEventCount++];
        e.x = r.x; e.y = r.y; e.w = r.w; e.h = r.h;
        e.mode = (int32_t)mode;
        e.reason = reason;
        e.ghostPermille = 0;
        e.partialsSinceFull = 0;
    }
};

WebDisplay gDisplay;
System gSystem;
uint8_t gFramebuffer[kScreenW * kScreenH];  // zero-initialised, so they cost nothing in the binary
uint8_t gScratch[kScreenW * kScreenH];

void stampStats() {
    const RefreshManager& rm = gSystem.refresh();
    for (int i = 0; i < gEventCount; i++) {
        gEvents[i].ghostPermille = (int32_t)(rm.ghost() / rm.ghostBudget() * 1000);
        gEvents[i].partialsSinceFull = rm.partialsSinceFull();
    }
}

}  // namespace
}  // namespace relax

using namespace relax;

// Hold button 2 to "sleep": the simulator shows the sleeping pill until the next input.
char gAsleepSince[8];
void wakeIfAsleep() { if (gSystem.sleepBanner()) gSystem.setSleepBanner(nullptr); }

#define EXPORT(name) extern "C" __attribute__((export_name(#name)))

EXPORT(relax_init) void relax_init() {
    gSystem.begin(gDisplay, gFramebuffer, gScratch);
    registerApps(gSystem);
    gSystem.setOnline(true);  // the simulator plays a connected Sticky
    // The simulator has no sensor: a fixed indoor reading, as in the design.
    indoor().valid = true;
    indoor().temperature = 22.1f;
    indoor().humidity = 41;
}

EXPORT(relax_set_time) void relax_set_time(int h, int m, int s, int weekday, int day, int month, int year) {
    Time t;
    t.hour = h; t.minute = m; t.second = s; t.weekday = weekday; t.day = day; t.month = month; t.year = year;
    gSystem.setTime(t);
}

EXPORT(relax_set_indoor) void relax_set_indoor(int tenthsC, int humidity, int minuteOfDay) {
    indoor().valid = true;
    indoor().temperature = tenthsC / 10.0f;
    indoor().humidity = (float)humidity;
    indoor().updatedAt = minuteOfDay;
}

EXPORT(relax_set_battery) void relax_set_battery(int percent) { gSystem.setBattery(percent / 100.0f); }
EXPORT(relax_force_full) void relax_force_full() { gSystem.forceFull("forced from the simulator"); }

// kind: 1 down, 2 move, 3 up. ms: the page's monotonic clock.
EXPORT(relax_touch) void relax_touch(int kind, int x, int y, uint32_t ms) {
    if (kind == 1 && gSystem.sleepBanner()) { wakeIfAsleep(); return; }
    if (kind == 1) gSystem.touchDown(x, y, ms);
    else if (kind == 2) gSystem.touchMove(x, y, ms);
    else gSystem.touchUp(x, y, ms);
}
// button: 0, 1, 2 = buttons 1, 2, 3 (top to bottom on the right edge).
EXPORT(relax_button) void relax_button(int button, int down, uint32_t ms) {
    if (button < 0 || button > 2) return;
    if (down && gSystem.sleepBanner()) { wakeIfAsleep(); return; }
    if (down) gSystem.buttonDown((Button)button, ms);
    else gSystem.buttonUp((Button)button, ms);
}
EXPORT(relax_tick) void relax_tick(uint32_t ms) {
    gSystem.tick(ms);
    if (gSystem.takeSleepRequest()) {
        Time t = gSystem.time();
        gAsleepSince[0] = (char)('0' + t.hour / 10); gAsleepSince[1] = (char)('0' + t.hour % 10); gAsleepSince[2] = ':';
        gAsleepSince[3] = (char)('0' + t.minute / 10); gAsleepSince[4] = (char)('0' + t.minute % 10); gAsleepSince[5] = 0;
        gSystem.setSleepBanner(gAsleepSince);
    }
}

// Draws and commits; returns the number of refresh events now waiting in the queue.
EXPORT(relax_step) int relax_step() {
    gSystem.step();
    stampStats();
    return gEventCount;
}

EXPORT(relax_events) const WebEvent* relax_events() { return gEvents; }
EXPORT(relax_events_clear) void relax_events_clear() { gEventCount = 0; }
EXPORT(relax_framebuffer) const uint8_t* relax_framebuffer() { return gSystem.framebuffer(); }
EXPORT(relax_width) int relax_width() { return kScreenW; }
EXPORT(relax_height) int relax_height() { return kScreenH; }
EXPORT(relax_last_action) const char* relax_last_action() { return gSystem.lastAction(); }
EXPORT(relax_dock_open) int relax_dock_open() { return gSystem.dockOpen() ? 1 : 0; }
EXPORT(relax_ghost_permille) int relax_ghost_permille() {
    return (int)(gSystem.refresh().ghost() / gSystem.refresh().ghostBudget() * 1000);
}
EXPORT(relax_partials_since_full) int relax_partials_since_full() { return gSystem.refresh().partialsSinceFull(); }
EXPORT(relax_partial_limit) int relax_partial_limit() { return gSystem.refresh().policy().maxPartialsBeforeFull; }
EXPORT(relax_full_count) int relax_full_count() { return gSystem.refresh().fullCount(); }
EXPORT(relax_partial_count) int relax_partial_count() { return gSystem.refresh().partialCount(); }
