#if defined(ARDUINO)
#include "net.h"
#include <ArduinoJson.h>
#include <DNSServer.h>
#include <ESPmDNS.h>
#include <LittleFS.h>
#include <WebServer.h>
#include <WiFi.h>
#include <time.h>
#include "settings_page.h"
#include "../../core/env.h"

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
bool gFsOk = false, gApOn = false, gServerOn = false, gConnected = false, gTimeStarted = false;
uint32_t gJoinStarted = 0;
bool gRestartAt = false;
uint32_t gRestartMs = 0;
String gNoticeBody;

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

void logRequest() {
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
    bool ok = saveSettings();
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

void startServer() {
    if (gServerOn) return;
    gServer.on("/", HTTP_GET, handleRoot);
    gServer.on("/save", HTTP_POST, handleSave);
    // Captive portal: phones probe a few URLs; send everything to the settings page.
    gServer.onNotFound([]() {
        logRequest();
        gServer.sendHeader("Location", String("http://") + (gApOn ? WiFi.softAPIP().toString() : "relaxos.local") + "/");
        gServer.send(302, "text/plain", "");
    });
    gServer.begin();
    gServerOn = true;
}

void startSetupNetwork(System& system) {
    if (gApOn) return;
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
}  // namespace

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

void begin(System& system, HardwareSerial& log) {
    gLog = &log;
    gFsOk = LittleFS.begin(true);  // format on first use
    log.printf("[net] storage: %s\n", gFsOk ? "ok" : "FAILED");
    loadSettings();
    setenv("TZ", gSettings.tz.c_str(), 1);
    tzset();
    WiFi.persistent(false);
    WiFi.setHostname("relaxos");
    if (!gSettings.ssid.length()) { startSetupNetwork(system); return; }
    WiFi.mode(WIFI_STA);
    WiFi.setAutoReconnect(true);
    WiFi.begin(gSettings.ssid.c_str(), gSettings.password.c_str());
    gJoinStarted = millis();
    log.printf("[net] joining \"%s\"\n", gSettings.ssid.c_str());
}

void loop(System& system) {
    if (gApOn) gDns.processNextRequest();
    if (gServerOn) gServer.handleClient();
    if (gRestartAt && (int32_t)(millis() - gRestartMs) > 0) ESP.restart();

    bool connected = WiFi.status() == WL_CONNECTED;
    if (connected != gConnected) {
        gConnected = connected;
        system.setOnline(connected);
        if (gLog) gLog->printf("[net] %s %s\n", connected ? "connected" : "disconnected",
                               connected ? WiFi.localIP().toString().c_str() : "");
        char* addr = netAddress();
        if (connected) snprintf(addr, 24, "%s", WiFi.localIP().toString().c_str());
        else addr[0] = 0;
        system.forceFull(connected ? "online: address" : "offline");  // the Clock list shows the address
        if (connected) {
            if (!gTimeStarted) {
                configTzTime(gSettings.tz.c_str(), "pool.ntp.org", "time.google.com");
                gTimeStarted = true;
            }
            MDNS.begin("relaxos");
            MDNS.addService("http", "tcp", 80);
            startServer();
            if (gLog) gLog->printf("[net] settings page: http://%s/ (and http://relaxos.local/)\n", WiFi.localIP().toString().c_str());
            stopSetupNetwork(system);
        }
    }
    if (!gConnected && !gApOn && gSettings.ssid.length() && millis() - gJoinStarted > kJoinTimeoutMs)
        startSetupNetwork(system);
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
