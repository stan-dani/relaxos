// Battery log (phase 5, issue #2): a line in /battery.csv on flash every 15 minutes and around
// deep sleep, so battery life can be measured without a cable. Serial 'b' prints it, 'B' clears it;
// http://<ip>/api/battery serves it.
#pragma once
#include <Arduino.h>

namespace relax {
namespace battlog {

struct Reading {
    int percent = -1;     // state of charge
    int millivolts = -1;
    int milliamps = 0;    // average current; negative = discharging
    int remainingMah = -1;
};

// event: "boot", "wake", "tick" or "sleep"; wifi: radio on; wakes: light-sleep wakeups since the last line
void append(const char* event, const Reading& r, bool wifi, uint32_t wakes);
void print(Print& out);
void clear();
const char* path();

}  // namespace battlog
}  // namespace relax
