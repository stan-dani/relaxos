// Wi-Fi, internet time, saved settings and the Sticky's own web page (phase 4).
//
// First start (no Wi-Fi saved): the Sticky opens an open network "RelaxOS-Setup". Join it on a
// phone; the settings page opens by itself (captive portal), or go to http://192.168.4.1.
// Once on Wi-Fi: time from the internet, and the same page at http://relaxos.local.
#pragma once
#if defined(ARDUINO)
#include <Arduino.h>
#include "../../os/system.h"

namespace relax {
namespace net {

struct Settings {
    String ssid, password;
    String tz = "CET-1CEST,M3.5.0,M10.5.0/3";  // POSIX time zone: Europe/Prague
    String tzName = "Europe/Prague";
    String city = "Prague";
    float latitude = 50.08f, longitude = 14.42f;
    String calendarUrl;                         // ICS link (step 4)
};

Settings& settings();
void printSettings(HardwareSerial& log);  // serial command 's'
void begin(System& system, HardwareSerial& log);
void loop(System& system);
bool online();
// Local time from the internet clock; false until it has synced once.
bool localTime(Time& out);

}  // namespace net
}  // namespace relax
#endif
