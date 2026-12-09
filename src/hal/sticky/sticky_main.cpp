// reTerminal Sticky entry point (Arduino on ESP-IDF, see platformio.ini).
//
// NOT YET WORKING: phase 0 has to identify the display controller, touch controller and button
// GPIOs first. Until then the display driver below only logs what it would send, so the rest of
// the system can be built and checked on the serial monitor.
#if defined(ARDUINO)
#include <Arduino.h>
#include <time.h>
#include "../../os/system.h"
#include "../../apps/apps.h"

namespace relax {

class StickyDisplay : public DisplayDriver {
public:
    int width() const override { return kScreenW; }
    int height() const override { return kScreenH; }
    void flush(const uint8_t* fb, const Rect& r, RefreshMode mode, const char* reason) override {
        // TODO(phase 0): pack `fb` inside `r` to the controller's format (portrait 480x800 -> panel
        // 800x480, rotated) and start a partial or full update with the matching waveform.
        (void)fb;
        Serial.printf("[refresh] %s %dx%d at %d,%d (%s)\n", refreshModeName(mode), r.w, r.h, r.x, r.y, reason);
    }
};

}  // namespace relax

static relax::StickyDisplay gDisplay;
static relax::System gSystem;

void setup() {
    Serial.begin(115200);
    // 384 KB each: keep them in PSRAM. The scratch buffer is for drawing gallery thumbnails.
    uint8_t* fb = (uint8_t*)ps_malloc(relax::kScreenW * relax::kScreenH);
    uint8_t* scratch = (uint8_t*)ps_malloc(relax::kScreenW * relax::kScreenH);
    gSystem.begin(gDisplay, fb, scratch);
    relax::registerApps(gSystem);
    // TODO(phase 2 on hardware): GT911 touch and the three buttons into gSystem.touch*/button*,
    // with gSystem.tick(millis()) every ~50 ms.
}

void loop() {
    // TODO(phase 4): NTP; until then the time starts at the build moment's 00:00.
    time_t now = time(nullptr);
    struct tm lt;
    localtime_r(&now, &lt);
    relax::Time t;
    t.hour = lt.tm_hour; t.minute = lt.tm_min; t.second = lt.tm_sec;
    t.weekday = lt.tm_wday; t.day = lt.tm_mday; t.month = lt.tm_mon + 1; t.year = lt.tm_year + 1900;
    gSystem.setTime(t);
    gSystem.step();
    delay(1000);  // TODO(phase 5): light/deep sleep until the next minute instead
}
#endif
