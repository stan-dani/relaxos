#if defined(ARDUINO)
#include "net.h"
#include <ArduinoJson.h>
#include <DNSServer.h>
#include <HTTPClient.h>
#include <WiFiClientSecure.h>
#include <ESPmDNS.h>
#include <LittleFS.h>
#include <WebServer.h>
#include <WiFi.h>
#include <time.h>
#include <esp_sntp.h>
#include <esp_timer.h>
#include <sys/time.h>
#include "settings_page.h"
#include "content_page.h"
#include "wall_page.h"
#include "app_page.h"
#include "../../core/wall.h"
#include "storage.h"
#include "battery_log.h"
#include "reader/epub_library.h"
#include "../../core/env.h"
#include "../../core/date.h"
#include "../../core/store.h"
#include "../../core/ics.h"

namespace relax {
namespace net {

namespace {
constexpr const char* kApName = "RelaxOS-Setup";
constexpr const char* kSettingsFile = "/settings.json";
constexpr uint32_t kJoinTimeoutMs = 30000;  // then the setup network opens as well

Settings gSettings;
WebServer gServer(80);
DNSServer gDns;
HardwareSerial* gLog = nullptr;
System* gSystem = nullptr;
bool gFsOk = false, gApOn = false, gServerOn = false, gConnected = false, gTimeStarted = false;

// The clock in deep sleep runs on the chip's slow RC oscillator, which drifts (15 Dec: badly). Each
// internet time sync measures how far it was off over the time spent asleep, learns the rate, and
// every wake corrects the time by it. Kept in RTC memory, which deep sleep keeps.
RTC_DATA_ATTR int64_t rSleepAtUs = 0;  // the time when deep sleep began
RTC_DATA_ATTR int64_t rSleptUs = 0;    // time asleep since the last sync
RTC_DATA_ATTR int32_t rDriftPpm = 0;   // learnt: + = the clock runs slow while asleep
// The saved Wi-Fi was joined, or its setup network shown, since the battery went in: kept through
// deep sleep, so a sync wake that cannot join (router off) just waits instead of covering the
// screen with the setup notice again every 30 minutes.
RTC_DATA_ATTR bool rJoinedOnce = false;
int64_t gPredUs = 0, gPredTimer = 0;   // the time at a moment of esp_timer, to judge a sync by
volatile bool gTimeFresh = false;      // an internet time arrived since Wi-Fi joined
volatile int32_t gSyncErrMs = 0;
volatile bool gSyncErrNew = false;
uint32_t gTimeWaitUntil = 0;           // Wi-Fi stays on until the time arrives, or this
int64_t nowUs() {
    timeval tv;
    gettimeofday(&tv, nullptr);
    return (int64_t)tv.tv_sec * 1000000 + tv.tv_usec;
}
void notePrediction() { gPredUs = nowUs(); gPredTimer = esp_timer_get_time(); }
void onTimeSync(timeval* tv) {
    int64_t got = (int64_t)tv->tv_sec * 1000000 + tv->tv_usec;
    if (gPredUs > 1700000000LL * 1000000) {
        int64_t err = got - (gPredUs + (esp_timer_get_time() - gPredTimer));
        if (rSleptUs > 20LL * 60 * 1000000) {  // enough sleep to judge the rate by
            int64_t ppm = (int64_t)rDriftPpm + err * 1000000 / rSleptUs;
            rDriftPpm = (int32_t)(ppm > 80000 ? 80000 : ppm < -80000 ? -80000 : ppm);
        }
        gSyncErrMs = (int32_t)(err / 1000);
        gSyncErrNew = true;
    }
    rSleptUs = 0;
    gTimeFresh = true;
    gPredUs = got;
    gPredTimer = esp_timer_get_time();
}
uint32_t gJoinStarted = 0;
// Wi-Fi only when needed (phase 5): on for the sync every 30 min and for 3 min after the Sticky or
// its web page is used; off otherwise, so the chip can sleep.
bool gRadioOn = false, gEverConnected = false, gSyncing = false, gLowBattery = false;
uint32_t gAwakeUntil = 0, gNextSync = 0;
bool gWebOn = false;  // the user asked for the web pages (a tap on the pill)
int gSyncs = 0;       // syncs done since start (a timer wake waits for one)
constexpr uint32_t kAwakeAfterUseMs = 5UL * 60 * 1000;  // the web pages, after a tap on the pill or a visit
constexpr uint32_t kSyncEveryMs = 30UL * 60 * 1000, kSyncEveryLowMs = 120UL * 60 * 1000, kSyncRetryMs = 5UL * 60 * 1000;
bool gRestartAt = false;
uint32_t gRestartMs = 0;
String gNoticeBody;
uint32_t gNextWeather = 0;  // millis() of the next forecast fetch; 0 = none planned
constexpr uint32_t kWeatherEveryMs = 30UL * 60 * 1000, kWeatherRetryMs = 5UL * 60 * 1000;
uint32_t gNextCalendar = 0;  // millis() of the next calendar fetch; 0 = none planned
constexpr uint32_t kCalendarEveryMs = 20UL * 60 * 1000, kCalendarRetryMs = 5UL * 60 * 1000;

void utcToLocal(int& y, int& mo, int& d, int& h, int& mi) {
    // The UTC epoch by hand (mktime would read the time as local), then to local time.
    long days = dayNumber(y, mo, d);
    time_t epoch = (time_t)days * 86400 + h * 3600 + mi * 60;
    struct tm local;
    localtime_r(&epoch, &local);
    y = local.tm_year + 1900; mo = local.tm_mon + 1; d = local.tm_mday; h = local.tm_hour; mi = local.tm_min;
}

// The ICS link: streamed through the reader, never held whole (a calendar can be megabytes).
bool fetchCalendar() {
    String url = gSettings.calendarUrl;
    url.trim();
    if (!url.length()) return true;  // nothing to fetch
    if (url.startsWith("webcal://")) url = "https://" + url.substring(9);
    Time now;
    if (!localTime(now)) return false;  // needs the date for its window
    static IcsReader reader;            // big: keep it off the stack
    static CalendarFeed incoming;
    WiFiClientSecure secure;
    secure.setInsecure();  // calendar links are secret URLs; the certificate is not checked
    WiFiClient plain;
    HTTPClient http;
    http.setTimeout(15000);
    http.useHTTP10(true);
    http.setFollowRedirects(HTTPC_STRICT_FOLLOW_REDIRECTS);
    bool ok = url.startsWith("https") ? http.begin(secure, url) : http.begin(plain, url);
    if (!ok) return false;
    int code = http.GET();
    if (code != 200) {
        if (gLog) gLog->printf("[net] calendar: HTTP %d\n", code);
        http.end();
        return false;
    }
    Date today;
    today.day = now.day; today.month = now.month; today.year = now.year; today.weekday = now.weekday;
    reader.begin(incoming, today, 7, 60, utcToLocal);
    WiFiClient* stream = http.getStreamPtr();
    uint8_t buf[512];
    size_t total = 0;
    uint32_t last = millis();
    while (http.connected() || stream->available()) {
        int n = stream->available();
        if (n <= 0) {
            if (millis() - last > 15000) break;
            delay(5);
            continue;
        }
        n = stream->readBytes(buf, n > (int)sizeof buf ? (int)sizeof buf : n);
        reader.feed((const char*)buf, n);
        total += n;
        last = millis();
    }
    http.end();
    reader.end();
    calendarFeed() = incoming;
    if (gLog) gLog->printf("[net] calendar: %u bytes, %d events read, %d kept\n", (unsigned)total, reader.eventsSeen(), incoming.count);
    return true;
}

// Open-Meteo: free, no key. Current conditions, the next 9 hours and 5 days, in local time.
bool fetchWeather() {
    String url = "http://api.open-meteo.com/v1/forecast?latitude=" + String(gSettings.latitude, 4) +
                 "&longitude=" + String(gSettings.longitude, 4) +
                 "&current=temperature_2m,apparent_temperature,weather_code,wind_speed_10m"
                 "&hourly=temperature_2m,weather_code,precipitation_probability"
                 "&daily=weather_code,temperature_2m_max,temperature_2m_min,precipitation_probability_max"
                 "&timezone=auto&forecast_days=5&forecast_hours=9";
    HTTPClient http;
    http.setTimeout(8000);
    http.useHTTP10(true);  // a plain (not chunked) reply, so the JSON can be read straight from the stream
    if (!http.begin(url)) return false;
    int code = http.GET();
    if (code != 200) {
        if (gLog) gLog->printf("[net] weather: HTTP %d\n", code);
        http.end();
        return false;
    }
    JsonDocument doc;
    DeserializationError err = deserializeJson(doc, http.getStream());
    http.end();
    if (err) {
        if (gLog) gLog->printf("[net] weather: bad reply (%s)\n", err.c_str());
        return false;
    }
    Forecast f;
    snprintf(f.city, sizeof f.city, "%s", gSettings.city.c_str());
    JsonObject cur = doc["current"];
    f.temperature = cur["temperature_2m"] | 0.0f;
    f.feelsLike = cur["apparent_temperature"] | 0.0f;
    f.windKmh = cur["wind_speed_10m"] | 0.0f;
    f.code = cur["weather_code"] | 3;
    JsonObject hourly = doc["hourly"];
    for (int k = 0; k < 8; k++) {  // entry 0 is the current hour; show the 8 after it
        const char* t = hourly["time"][k + 1] | "0000-00-00T00:00";
        f.hours[k].hour = atoi(t + 11);
        f.hours[k].temperature = (int)lroundf(hourly["temperature_2m"][k + 1] | 0.0f);
        f.hours[k].code = hourly["weather_code"][k + 1] | 3;
        f.hours[k].rainChance = hourly["precipitation_probability"][k + 1] | 0;
    }
    JsonObject daily = doc["daily"];
    for (int k = 0; k < 5; k++) {
        const char* d = daily["time"][k] | "2026-01-01";
        int y = atoi(d), m = atoi(d + 5), day = atoi(d + 8);
        f.days[k].weekday = weekdayOf(day, m, y);
        f.days[k].high = (int)lroundf(daily["temperature_2m_max"][k] | 0.0f);
        f.days[k].low = (int)lroundf(daily["temperature_2m_min"][k] | 0.0f);
        f.days[k].code = daily["weather_code"][k] | 3;
        f.days[k].rainChance = daily["precipitation_probability_max"][k] | 0;
    }
    f.high = f.days[0].high;
    f.low = f.days[0].low;
    f.rainChance = f.days[0].rainChance;
    Time now;
    if (localTime(now)) f.updatedAt = now.hour * 60 + now.minute;
    f.valid = true;
    forecast() = f;
    if (gLog) gLog->printf("[net] weather: %s %.1f C, code %d\n", f.city, f.temperature, f.code);
    return true;
}

void loadSettings() {
    if (!gFsOk || !LittleFS.exists(kSettingsFile)) return;
    File f = LittleFS.open(kSettingsFile, "r");
    JsonDocument doc;
    if (deserializeJson(doc, f)) { f.close(); return; }
    f.close();
    gSettings.ssid = doc["ssid"] | "";
    gSettings.password = doc["password"] | "";
    gSettings.tz = doc["tz"] | gSettings.tz.c_str();
    gSettings.tzName = doc["tzName"] | gSettings.tzName.c_str();
    gSettings.city = doc["city"] | gSettings.city.c_str();
    gSettings.latitude = doc["lat"] | gSettings.latitude;
    gSettings.longitude = doc["lon"] | gSettings.longitude;
    gSettings.calendarUrl = doc["ics"] | "";
    gSettings.sleepMinutes = doc["sleep"] | gSettings.sleepMinutes;
    if (!doc["sleep2"].is<int>() && gSettings.sleepMinutes == 10) gSettings.sleepMinutes = 3;  // the old default
}

bool saveSettings() {
    if (!gFsOk) return false;
    JsonDocument doc;
    doc["ssid"] = gSettings.ssid;
    doc["password"] = gSettings.password;
    doc["tz"] = gSettings.tz;
    doc["tzName"] = gSettings.tzName;
    doc["city"] = gSettings.city;
    doc["lat"] = gSettings.latitude;
    doc["lon"] = gSettings.longitude;
    doc["ics"] = gSettings.calendarUrl;
    doc["sleep"] = gSettings.sleepMinutes;
    doc["sleep2"] = 1;  // saved since the default became 3 minutes
    File f = LittleFS.open(kSettingsFile, "w");
    if (!f) return false;
    serializeJson(doc, f);
    f.close();
    return true;
}

String htmlEscape(const String& s) {
    String o;
    for (size_t i = 0; i < s.length(); i++) {
        char c = s[i];
        if (c == '&') o += "&amp;";
        else if (c == '<') o += "&lt;";
        else if (c == '>') o += "&gt;";
        else if (c == '"') o += "&quot;";
        else o += c;
    }
    return o;
}

String networkOptions() {
    String o;
    int n = WiFi.scanComplete();
    if (n == WIFI_SCAN_FAILED || n == WIFI_SCAN_RUNNING) n = 0;
    for (int i = 0; i < n; i++) {
        String name = WiFi.SSID(i);
        if (!name.length() || o.indexOf("value=\"" + htmlEscape(name) + "\"") >= 0) continue;
        o += "<option value=\"" + htmlEscape(name) + "\"" + (name == gSettings.ssid ? " selected" : "") + ">" +
             htmlEscape(name) + " (" + String(WiFi.RSSI(i)) + " dBm)</option>";
    }
    if (n > 0) WiFi.scanDelete();
    WiFi.scanNetworks(true);  // fresh list for the next page load
    return o;
}

uint32_t gLastWebUse = 0;
void keepAwake() {
    gAwakeUntil = millis() + kAwakeAfterUseMs;
    gLastWebUse = millis();
}

void logRequest() {
    keepAwake();
    if (gLog) gLog->printf("[net] request %s %s from %s\n", gServer.method() == HTTP_POST ? "POST" : "GET",
                           gServer.uri().c_str(), gServer.client().remoteIP().toString().c_str());
}

void handleRoot() {
    logRequest();
    String page = FPSTR(kSettingsPage);
    page.replace("%NETWORKS%", networkOptions());
    page.replace("%SSID%", htmlEscape(gSettings.ssid));
    page.replace("%CITY%", htmlEscape(gSettings.city));
    page.replace("%LAT%", String(gSettings.latitude, 4));
    page.replace("%LON%", String(gSettings.longitude, 4));
    page.replace("%TZNAME%", htmlEscape(gSettings.tzName));
    page.replace("%ICS%", htmlEscape(gSettings.calendarUrl));
    page.replace("%SLEEP%", String(gSettings.sleepMinutes));
    page.replace("%STATUS%", gConnected ? "Connected to " + htmlEscape(WiFi.SSID()) + " · " + WiFi.localIP().toString()
                                        : String("Not connected to Wi-Fi"));
    gServer.send(200, "text/html; charset=utf-8", page);
}

void handleSave() {
    logRequest();
    String ssid = gServer.arg("ssid_manual").length() ? gServer.arg("ssid_manual") : gServer.arg("ssid");
    bool wifiChanged = ssid != gSettings.ssid || gServer.arg("password").length();
    gSettings.ssid = ssid;
    if (gServer.arg("password").length()) gSettings.password = gServer.arg("password");
    if (gServer.arg("city").length()) gSettings.city = gServer.arg("city");
    if (gServer.arg("lat").length()) gSettings.latitude = gServer.arg("lat").toFloat();
    if (gServer.arg("lon").length()) gSettings.longitude = gServer.arg("lon").toFloat();
    if (gServer.arg("tz").length()) {
        // "Europe/Prague|CET-1CEST,M3.5.0,M10.5.0/3"
        String v = gServer.arg("tz");
        int bar = v.indexOf('|');
        if (bar > 0) { gSettings.tzName = v.substring(0, bar); gSettings.tz = v.substring(bar + 1); }
    }
    gSettings.calendarUrl = gServer.arg("ics");
    if (gServer.hasArg("sleep")) gSettings.sleepMinutes = gServer.arg("sleep").toInt();
    bool ok = saveSettings();
    gNextWeather = millis() + 1000;  // the city may have changed
    gNextCalendar = millis() + 3000;  // and the calendar link
    String msg = ok ? (wifiChanged ? "Saved. The Sticky restarts and joins the Wi-Fi network. "
                                     "Then open <b>http://relaxos.local</b> to come back here."
                                   : "Saved.")
                    : "Could not save: the Sticky's storage is not available.";
    gServer.send(200, "text/html; charset=utf-8",
                 "<!doctype html><meta name=viewport content='width=device-width'><body style='font:18px "
                 "system-ui;margin:24px'><h2>RelaxOS</h2><p>" + msg + "</p><p><a href='/'>Back</a></p>");
    if (ok) {
        setenv("TZ", gSettings.tz.c_str(), 1);
        tzset();
        if (wifiChanged) { gRestartAt = true; gRestartMs = millis() + 1500; }
    }
}

// ---- Content API: notes, lists, photos ----
File gUpload;
int gUploadId = -1;
size_t gUploadBytes = 0;
String gBookPath;  // the book being uploaded
bool gBookOk = false;

bool readBodyArray(JsonDocument& doc) {
    if (deserializeJson(doc, gServer.arg("plain")) || !doc.is<JsonArray>()) {
        gServer.send(400, "text/plain", "Expected a JSON list");
        return false;
    }
    return true;
}

// ---- The setup app (app_page.h): status, settings and actions as JSON ----
void handleApp() {
    logRequest();
    gServer.sendHeader("Cache-Control", "no-cache");
    gServer.send_P(200, "text/html; charset=utf-8", kAppPage);
}

void handleStatus() {
    keepAwake();
    JsonDocument d;
    if (gSystem) {
        d["battery"] = gSystem->battery();
        d["app"] = gSystem->currentAppName();
    }
    const Walls& ws = walls();
    if (ws.count > 0) {
        const WallRec& w = ws.walls[ws.current < ws.count ? ws.current : 0];
        d["wall"] = w.name;
        d["wallStyle"] = wallStyleInfo(w.style).label;
    }
    d["online"] = gConnected;
    d["setupNetwork"] = gApOn;
    d["ssid"] = gConnected ? WiFi.SSID() : gSettings.ssid;
    d["ip"] = gConnected ? WiFi.localIP().toString() : (gApOn ? WiFi.softAPIP().toString() : String(""));
    int32_t left = (int32_t)(gAwakeUntil - millis());
    d["awakeMin"] = left > 0 ? (left + 59999) / 60000 : 0;
    const Forecast& f = forecast();
    if (f.updatedAt >= 0) {
        char t[8];
        snprintf(t, sizeof t, "%02ld:%02ld", f.updatedAt / 60, f.updatedAt % 60);
        d["lastSync"] = t;
        d["temp"] = f.temperature;
    }
    Time now;
    if (localTime(now)) {
        char t[8];
        snprintf(t, sizeof t, "%02d:%02d", now.hour, now.minute);
        d["time"] = t;
        d["hour"] = now.hour;
    }
    d["city"] = gSettings.city;
    d["version"] = "RelaxOS · built " __DATE__;
    String out;
    serializeJson(d, out);
    gServer.send(200, "application/json", out);
}

void handleSettingsGet() {
    keepAwake();
    JsonDocument d;
    d["ssid"] = gSettings.ssid;
    d["hasPassword"] = gSettings.password.length() > 0;
    d["city"] = gSettings.city;
    d["lat"] = gSettings.latitude;
    d["lon"] = gSettings.longitude;
    d["tzName"] = gSettings.tzName;
    d["ics"] = gSettings.calendarUrl;
    d["sleep"] = gSettings.sleepMinutes;
    JsonArray nets = d["networks"].to<JsonArray>();
    int n = WiFi.scanComplete();
    for (int i = 0; i < n; i++) {
        String name = WiFi.SSID(i);
        bool dup = !name.length();
        for (JsonVariant v : nets) dup |= v["ssid"].as<String>() == name;
        if (dup) continue;
        JsonObject o = nets.add<JsonObject>();
        o["ssid"] = name;
        o["rssi"] = WiFi.RSSI(i);
    }
    if (n > 0) WiFi.scanDelete();
    if (n != WIFI_SCAN_RUNNING) WiFi.scanNetworks(true);  // a fresh list for the next look
    String out;
    serializeJson(d, out);
    gServer.send(200, "application/json", out);
}

void handleSettingsPost() {
    logRequest();
    JsonDocument d;
    if (deserializeJson(d, gServer.arg("plain")) || !d.is<JsonObject>()) {
        gServer.send(400, "text/plain", "Expected the settings");
        return;
    }
    String ssid = d["ssid"].is<const char*>() ? d["ssid"].as<String>() : gSettings.ssid;
    String pass = d["password"] | "";
    bool wifiChanged = ssid != gSettings.ssid || pass.length();
    gSettings.ssid = ssid;
    if (pass.length()) gSettings.password = pass;
    if (d["city"].is<const char*>()) gSettings.city = d["city"].as<String>();
    if (d["lat"].is<float>()) gSettings.latitude = d["lat"];
    if (d["lon"].is<float>()) gSettings.longitude = d["lon"];
    if (d["tz"].is<const char*>()) {  // "Europe/Prague|CET-1CEST,M3.5.0,M10.5.0/3"
        String v = d["tz"].as<String>();
        int bar = v.indexOf('|');
        if (bar > 0) { gSettings.tzName = v.substring(0, bar); gSettings.tz = v.substring(bar + 1); }
    }
    if (d["ics"].is<const char*>()) gSettings.calendarUrl = d["ics"].as<String>();
    if (d["sleep"].is<int>()) gSettings.sleepMinutes = d["sleep"];
    bool ok = saveSettings();
    gNextWeather = millis() + 1000;
    gNextCalendar = millis() + 3000;
    if (ok) {
        setenv("TZ", gSettings.tz.c_str(), 1);
        tzset();
        if (wifiChanged) { gRestartAt = true; gRestartMs = millis() + 1500; }
    }
    gServer.send(ok ? 200 : 500, "application/json",
                 ok ? (wifiChanged ? "{\"restart\":true}" : "{\"restart\":false}") : "{\"error\":\"storage\"}");
}

// The setup app's quick buttons.
void handleDo() {
    logRequest();
    String what = gServer.arg("what");
    if (what == "refresh") {
        if (gSystem) gSystem->requestFull("from the setup app");
    } else if (what == "sync") {
        gNextWeather = millis() + 300;
        gNextCalendar = millis() + 1500;
    } else if (what == "awake") {
        gAwakeUntil = millis() + 15UL * 60 * 1000;
        gWebOn = true;
    } else if (what == "sleep") {
        if (gSystem) gSystem->requestSleep();
    } else if (what == "open") {
        if (gSystem) gSystem->openApp(gServer.arg("app").c_str());
    } else {
        gServer.send(400, "text/plain", "Unknown action");
        return;
    }
    gServer.send(200, "text/plain", "ok");
}

void startServer() {
    if (gServerOn) return;
    gServer.on("/", HTTP_GET, handleApp);
    gServer.on("/settings", HTTP_GET, handleRoot);  // the old one-page settings form
    gServer.on("/api/status", HTTP_GET, handleStatus);
    gServer.on("/api/settings", HTTP_GET, handleSettingsGet);
    gServer.on("/api/settings", HTTP_POST, handleSettingsPost);
    gServer.on("/api/do", HTTP_POST, handleDo);
    gServer.on("/save", HTTP_POST, handleSave);
    gServer.on("/content", HTTP_GET, []() {
        logRequest();
        gServer.send_P(200, "text/html; charset=utf-8", kContentPage);
    });
    gServer.on("/api/battery", HTTP_GET, []() {  // the battery log (battery_log.h)
        keepAwake();
        File f = LittleFS.open(battlog::path(), FILE_READ);
        if (!f) { gServer.send(200, "text/plain", "empty\n"); return; }
        gServer.streamFile(f, "text/csv");
        f.close();
    });
    gServer.on("/api/data", HTTP_GET, []() {
        keepAwake();
        String out;
        storage::contentJson(out);
        gServer.send(200, "application/json", out);
    });
    gServer.on("/api/notes", HTTP_POST, []() {
        logRequest();
        JsonDocument doc;
        if (!readBodyArray(doc)) return;
        storage::setNotes(doc.as<JsonArrayConst>());
        storage::saveNotes();
        if (gSystem) gSystem->appDataChanged("Notes");
        gServer.send(200, "text/plain", "ok");
    });
    gServer.on("/wall", HTTP_GET, []() {
        logRequest();
        gServer.send_P(200, "text/html; charset=utf-8", kWallPage);
    });
    gServer.on("/api/walls", HTTP_GET, []() {
        keepAwake();
        String out;
        storage::wallsJson(out, true);
        gServer.send(200, "application/json", out);
    });
    gServer.on("/api/walls", HTTP_POST, []() {
        logRequest();
        JsonDocument doc;
        if (deserializeJson(doc, gServer.arg("plain")) || !doc.is<JsonObject>() ||
            !storage::setWalls(doc.as<JsonObjectConst>())) {
            gServer.send(400, "text/plain", "Expected the walls");
            return;
        }
        storage::saveWalls();
        if (gSystem) {
            gSystem->openApp("Wall");          // show it: "Preview on Sticky" and Save both land here
            gSystem->appDataChanged("Wall");
        }
        gServer.send(200, "text/plain", "ok");
    });
    gServer.on("/api/lists", HTTP_POST, []() {
        logRequest();
        JsonDocument doc;
        if (!readBodyArray(doc)) return;
        storage::setLists(doc.as<JsonArrayConst>());
        storage::saveLists();
        if (gSystem) gSystem->appDataChanged("To-do");
        gServer.send(200, "text/plain", "ok");
    });
    gServer.on("/api/photos", HTTP_POST, []() {
        logRequest();
        JsonDocument doc;
        if (!readBodyArray(doc)) return;
        storage::setPhotos(doc.as<JsonArrayConst>());
        storage::savePhotos();
        if (gSystem) gSystem->appDataChanged("Photos");
        gServer.send(200, "text/plain", "ok");
    });
    gServer.on(
        "/api/photo", HTTP_POST,
        []() {  // after the upload
            logRequest();
            if (gUploadId < 0 || gUploadBytes != (size_t)kPhotoBytes) {
                if (gUploadId >= 0) LittleFS.remove(storage::photoPath(gUploadId));
                gServer.send(400, "text/plain", "The picture must be 480 x 800 at 1 bit (48000 bytes).");
            } else if (!storage::addPhoto(gUploadId, gServer.arg("name").c_str())) {
                LittleFS.remove(storage::photoPath(gUploadId));
                gServer.send(400, "text/plain", "12 photos at most: delete one first.");
            } else {
                if (gSystem) gSystem->appDataChanged("Photos");
                gServer.send(200, "text/plain", "ok");
            }
            gUploadId = -1;
        },
        []() {  // the file, in pieces
            HTTPUpload& up = gServer.upload();
            if (up.status == UPLOAD_FILE_START) {
                gUploadId = storage::newPhotoId();
                gUploadBytes = 0;
                gUpload = LittleFS.open(storage::photoPath(gUploadId), "w");
            } else if (up.status == UPLOAD_FILE_WRITE && gUpload) {
                gUploadBytes += gUpload.write(up.buf, up.currentSize);
            } else if (up.status == UPLOAD_FILE_END && gUpload) {
                gUpload.close();
            }
        });
    // Books for the Reader (reader/epub_library.h): list, upload, delete.
    gServer.on("/api/books", HTTP_GET, []() {
        keepAwake();
        String out;
        reader::listJson(out);
        gServer.send(200, "application/json", out);
    });
    gServer.on("/api/cover", HTTP_GET, []() {  // a book's cover, as the Reader keeps it
        keepAwake();
        String path = reader::coverFile(gServer.arg("name"));
        File f = path.length() ? reader::files().open(path, "r") : File();
        if (!f) { gServer.send(404, "text/plain", "No cover"); return; }
        gServer.sendHeader("Cache-Control", "max-age=86400");
        gServer.streamFile(f, "application/octet-stream");
        f.close();
    });
    gServer.on("/api/book/delete", HTTP_POST, []() {
        logRequest();
        bool ok = reader::remove(gServer.arg("name"));
        if (gSystem) gSystem->appDataChanged("Reader");
        gServer.send(ok ? 200 : 404, "text/plain", ok ? "ok" : "No such book.");
    });
    gServer.on(
        "/api/book", HTTP_POST,
        []() {  // after the upload
            logRequest();
            if (!gBookPath.length()) {
                gServer.send(400, "text/plain", "Only .epub books and .rlx manga can be added.");
            } else if (!gBookOk) {
                reader::files().remove(gBookPath);
                gServer.send(400, "text/plain", "Not enough space: delete a book first (or put a memory card in the Sticky).");
            } else {
                reader::refresh();
                if (gSystem) gSystem->appDataChanged("Reader");
                gServer.send(200, "text/plain", "ok");
            }
            gBookPath = "";
        },
        []() {  // the file, in pieces
            HTTPUpload& up = gServer.upload();
            if (up.status == UPLOAD_FILE_START) {
                gBookPath = reader::bookPath(up.filename);
                gBookOk = gBookPath.length() > 0;
                if (gBookOk) gUpload = reader::files().open(gBookPath, "w");
                gBookOk = gBookOk && gUpload;
            } else if (up.status == UPLOAD_FILE_WRITE && gUpload) {
                if (gUpload.write(up.buf, up.currentSize) != up.currentSize) gBookOk = false;
            } else if ((up.status == UPLOAD_FILE_END || up.status == UPLOAD_FILE_ABORTED) && gUpload) {
                gUpload.close();
                if (up.status == UPLOAD_FILE_ABORTED) gBookOk = false;
            }
        });
    // Captive portal: phones probe a few URLs; send everything to the settings page.
    gServer.onNotFound([]() {
        logRequest();
        gServer.sendHeader("Location", String("http://") + (gApOn ? WiFi.softAPIP().toString() : "relaxos.local") + "/");
        gServer.send(302, "text/plain", "");
    });
    gServer.begin();
    gServerOn = true;
}

uint32_t gApSince = 0;

void startSetupNetwork(System& system) {
    if (gApOn) return;
    gApSince = millis();
    WiFi.mode(gSettings.ssid.length() ? WIFI_AP_STA : WIFI_AP);
    WiFi.softAP(kApName);
    gDns.start(53, "*", WiFi.softAPIP());
    gApOn = true;
    startServer();
    WiFi.scanNetworks(true);
    gNoticeBody = String("On your phone, join the Wi-Fi network \"") + kApName +
                  "\". The settings page opens by itself (or go to http://192.168.4.1). Pick your home Wi-Fi, "
                  "enter its password and save.";
    if (gSettings.ssid.length()) gNoticeBody = "Could not join \"" + gSettings.ssid + "\". " + gNoticeBody;
    system.showNotice("Set up Wi-Fi", gNoticeBody.c_str());
    if (gLog) gLog->printf("[net] setup network \"%s\" at %s\n", kApName, WiFi.softAPIP().toString().c_str());
}

void stopSetupNetwork(System& system) {
    if (!gApOn) return;
    gDns.stop();
    WiFi.softAPdisconnect(true);
    WiFi.mode(WIFI_STA);
    gApOn = false;
    if (system.noticeShown()) system.clearNotice();
}
void radioOn(const char* why) {
    if (gRadioOn || !gSettings.ssid.length()) return;
    WiFi.mode(WIFI_STA);
    WiFi.setSleep(true);  // modem sleep between beacons while connected
    WiFi.begin(gSettings.ssid.c_str(), gSettings.password.c_str());
    gRadioOn = true;
    gJoinStarted = millis();
    if (gLog) gLog->printf("[net] Wi-Fi on (%s)\n", why);
}

void radioOff() {
    if (!gRadioOn || gApOn) return;
    MDNS.end();
    WiFi.disconnect(true);
    WiFi.mode(WIFI_OFF);
    gRadioOn = false;
    gConnected = false;
    if (gSystem) gSystem->setOnline(false);  // the pill shows Wi-Fi as off again
    if (gLog) gLog->println("[net] Wi-Fi off");
}
}  // namespace

void poke() {
    keepAwake();
    if (!gRadioOn && !gApOn) radioOn("in use");
}
bool radioActive() { return gRadioOn || gApOn; }
bool webOpen() {
    if (gWebOn && (int32_t)(millis() - gAwakeUntil) > 0) gWebOn = false;
    return gWebOn;
}
void openWeb() {
    gWebOn = true;
    keepAwake();
    if (!gRadioOn && !gApOn) radioOn("web pages");
}
bool busy() { return gApOn || gSyncing || webOpen(); }
bool connected() { return gConnected; }
int syncs() { return gSyncs; }
bool timeSynced() { return gTimeFresh; }
void noteSleep() { rSleepAtUs = nowUs(); }
void applyDrift() {
    if (rSleepAtUs <= 0) return;
    int64_t now = nowUs(), slept = now - rSleepAtUs;
    rSleepAtUs = 0;
    if (slept <= 0) return;
    rSleptUs += slept;
    if (rDriftPpm && now > 1700000000LL * 1000000) {
        int64_t t = now + slept * rDriftPpm / 1000000;
        timeval tv = {(time_t)(t / 1000000), (suseconds_t)(t % 1000000)};
        settimeofday(&tv, nullptr);
    }
}
bool takeSyncError(int32_t& ms, int32_t& ppm) {
    if (!gSyncErrNew) return false;
    gSyncErrNew = false;
    ms = gSyncErrMs;
    ppm = rDriftPpm;
    return true;
}
void setLowBattery(bool low) { gLowBattery = low; }

Settings& settings() { return gSettings; }

void printSettings(HardwareSerial& log) {
    log.println("=== RELAXOS SETTINGS ===");
    log.printf("wifi: \"%s\" (password %u characters)\n", gSettings.ssid.c_str(), (unsigned)gSettings.password.length());
    log.printf("connected: %s %s\n", gConnected ? "yes" : "no", gConnected ? WiFi.localIP().toString().c_str() : "");
    log.printf("city: %s %.4f, %.4f\n", gSettings.city.c_str(), gSettings.latitude, gSettings.longitude);
    log.printf("time zone: %s (%s)\n", gSettings.tzName.c_str(), gSettings.tz.c_str());
    log.printf("calendar: %s\n", gSettings.calendarUrl.length() ? gSettings.calendarUrl.c_str() : "(none)");
    log.println("=== END ===");
}
bool online() { return gConnected; }

void begin(System& system, HardwareSerial& log, bool radio) {
    gLog = &log;
    gSystem = &system;
    notePrediction();  // after applyDrift: a sync is judged against the time from here on
    gFsOk = LittleFS.begin(true);  // format on first use
    log.printf("[net] storage: %s\n", gFsOk ? "ok" : "FAILED");
    loadSettings();
    if (gFsOk) storage::load();
    setenv("TZ", gSettings.tz.c_str(), 1);
    tzset();
    WiFi.persistent(false);
    WiFi.setHostname("relaxos");
    if (!radio) return;  // a wake from deep sleep that only redraws the clock: no Wi-Fi at all
    if (!gSettings.ssid.length()) { startSetupNetwork(system); return; }
    WiFi.setAutoReconnect(true);
    log.printf("[net] joining \"%s\"\n", gSettings.ssid.c_str());
    gNextSync = millis();  // sync as soon as connected; Wi-Fi goes off again after it
    radioOn("start");
}

void loop(System& system) {
    static uint32_t dirtySince = 0;
    if (walls().dirty) storage::saveWalls();  // a different wall shown on the device
    if (store().listsDirty || store().notesDirty) {  // changed on the device: save a moment later, once
        if (!dirtySince) dirtySince = millis();
        if (millis() - dirtySince > 2000) {
            if (store().listsDirty) storage::saveLists();
            if (store().notesDirty) storage::saveNotes();
            dirtySince = 0;
        }
    }
    if (gApOn) gDns.processNextRequest();
    if (gServerOn) gServer.handleClient();
    if (gRestartAt && (int32_t)(millis() - gRestartMs) > 0) ESP.restart();

    bool connected = gRadioOn && WiFi.status() == WL_CONNECTED;
    if (connected && !gConnected) {
        gConnected = true;
        gEverConnected = true;
        rJoinedOnce = true;
        system.setOnline(true);
        if (gLog) gLog->printf("[net] connected %s\n", WiFi.localIP().toString().c_str());
        char* addr = netAddress();
        String ip = WiFi.localIP().toString();
        if (strcmp(addr, ip.c_str()) != 0) {  // the Clock list shows the address: redraw it only if new
            snprintf(addr, 24, "%s", ip.c_str());
            system.appDataChanged("Clock");
        }
        // Internet time on every join (the clock drifts in deep sleep); Wi-Fi stays on for it.
        gTimeFresh = false;
        gTimeWaitUntil = millis() + 20000;
        if (!gTimeStarted) {
            sntp_set_time_sync_notification_cb(onTimeSync);
            configTzTime(gSettings.tz.c_str(), "pool.ntp.org", "time.google.com");
            gTimeStarted = true;
        } else {
            sntp_restart();
        }
        MDNS.begin("relaxos");
        MDNS.addService("http", "tcp", 80);
        startServer();
        if (gLog) gLog->printf("[net] settings page: http://%s/ (and http://relaxos.local/)\n", ip.c_str());
        stopSetupNetwork(system);
    } else if (!connected && gConnected && gRadioOn) {
        gConnected = false;
        if (gLog) gLog->println("[net] connection lost");
    }

    // The sync: weather, then calendar, once connected. Also after the settings change.
    if (gNextWeather && gNextWeather < gNextSync) gNextSync = gNextWeather;
    if (gNextCalendar && gNextCalendar < gNextSync) gNextSync = gNextCalendar;
    gNextWeather = gNextCalendar = 0;
    bool syncDue = gNextSync && (int32_t)(millis() - gNextSync) >= 0;
    if (syncDue && !gRadioOn && !gApOn) radioOn("sync");
    if (syncDue && gConnected) {
        // Time first: the calendar window needs today's date.
        Time t;
        uint32_t waitStart = millis();
        while (!localTime(t) && millis() - waitStart < 5000) delay(50);
        bool okW = fetchWeather();
        if (okW) system.appDataChanged("Weather");
        bool okC = fetchCalendar();
        if (okC) system.appDataChanged("Calendar");
        gNextSync = millis() + (okW && okC ? (gLowBattery ? kSyncEveryLowMs : kSyncEveryMs) : kSyncRetryMs);
        gSyncs++;
    }

    // Could not join.
    if (gRadioOn && !gConnected && millis() - gJoinStarted > kJoinTimeoutMs) {
        if (!gEverConnected && !rJoinedOnce && !gApOn) { rJoinedOnce = true; startSetupNetwork(system); }  // never worked: help set it up
        else if (gEverConnected || rJoinedOnce) {                               // worked before: try again later
            system.setOnline(false);
            radioOff();
            if ((int32_t)(gNextSync - millis()) < (int32_t)kSyncRetryMs) gNextSync = millis() + kSyncRetryMs;
        }
    }

    // The setup network for a saved Wi-Fi that could not be joined (moved house, router off): it
    // goes away once the notice is closed, or after 10 minutes, unless a phone has joined it; the
    // Sticky then goes on as normal and tries the saved Wi-Fi again later. (It used to stay on and
    // keep the Sticky awake.) With no Wi-Fi saved at all it stays, as there is nothing else to do.
    if (gApOn && gSettings.ssid.length() && WiFi.softAPgetStationNum() == 0 &&
        (!system.noticeShown() || millis() - gApSince > 10UL * 60000UL)) {
        if (gLog) gLog->println("[net] setup network closed; trying the saved Wi-Fi again later");
        stopSetupNetwork(system);
        radioOff();
        gEverConnected = true;  // from here on, a failed join just waits and tries again
        if ((int32_t)(gNextSync - millis()) < (int32_t)kSyncRetryMs) gNextSync = millis() + kSyncRetryMs;
    }

    // Nothing to do: Wi-Fi off, so the chip can sleep.
    bool saving = store().listsDirty || store().notesDirty;
    bool timeWait = !gTimeFresh && (int32_t)(millis() - gTimeWaitUntil) < 0;
    if (gRadioOn && gConnected && !gApOn && !saving && !syncDue && !timeWait && (int32_t)(millis() - gAwakeUntil) > 0)
        radioOff();
}

bool localTime(Time& out) {
    time_t now = time(nullptr);
    if (now < 1700000000) return false;  // not synced yet
    struct tm tm;
    localtime_r(&now, &tm);
    out.hour = tm.tm_hour;
    out.minute = tm.tm_min;
    out.second = tm.tm_sec;
    out.weekday = tm.tm_wday;
    out.day = tm.tm_mday;
    out.month = tm.tm_mon + 1;
    out.year = tm.tm_year + 1900;
    return true;
}

}  // namespace net
}  // namespace relax
#endif
