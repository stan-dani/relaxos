// Wi-Fi, internet time, saved settings and the Sticky's own web page (phase 4).
//
// First start (no Wi-Fi saved): the Sticky opens an open network "RelaxOS-Setup". Join it on a
// phone; the settings page opens by itself (captive portal), or go to http://192.168.4.1.
// Once on Wi-Fi: time from the internet, and the same page at http://relaxos.local.
// To save battery, Wi-Fi is on only for the sync every 30 minutes and for 3 minutes after the
// Sticky is used: touch it (or press a button) before opening the page.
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
    int sleepMinutes = 3;                       // deep sleep after this long without use; 0 = never
};

Settings& settings();
void printSettings(HardwareSerial& log);  // serial command 's'
// radio = false: settings and time zone only, no Wi-Fi (a wake from deep sleep that just redraws).
void begin(System& system, HardwareSerial& log, bool radio = true);
void loop(System& system);
// Wi-Fi is only on when needed (phase 5): for syncs, and the web pages (openWeb). poke(): on for a while.
void poke();
bool radioActive();          // Wi-Fi on (or the setup network): the chip must not light-sleep
bool busy();                 // setup network, a sync, or the web pages switched on: no deep sleep
// Wi-Fi is off while the Sticky is used; a tap on the status pill switches it on for the web pages
// for 5 minutes (each visit to a page extends that).
void openWeb();
bool webOpen();
bool connected();
int syncs();                 // syncs done since start
bool timeSynced();  // an internet time arrived since Wi-Fi last joined
// Deep-sleep clock drift: noteSleep() as deep sleep begins, applyDrift() first thing on a wake
// (it corrects the time by the rate learnt from earlier syncs). takeSyncError: after a sync, how
// far the clock was off (ms, + = it was behind) and the learnt rate (ppm).
void noteSleep();
void applyDrift();
bool takeSyncError(int32_t& ms, int32_t& ppm);           // the clock was set from the internet since start
void setLowBattery(bool low);  // below 15%: sync every 2 hours instead of 30 minutes
bool online();
// Local time from the internet clock; false until it has synced once.
bool localTime(Time& out);

}  // namespace net
}  // namespace relax
#endif
