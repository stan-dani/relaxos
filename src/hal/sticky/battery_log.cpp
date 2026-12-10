#include "battery_log.h"
#include <LittleFS.h>
#include <time.h>

namespace relax {
namespace battlog {
namespace {
constexpr const char* kPath = "/battery.csv";
constexpr size_t kMaxBytes = 256 * 1024;  // ~3000 lines: months at one line per 15 minutes
constexpr const char* kHeader = "utc,local,uptime_s,event,percent,mV,mA_avg,mAh_left,wifi,wakes\n";
}

const char* path() { return kPath; }

void append(const char* event, const Reading& r, bool wifi, uint32_t wakes) {
    bool fresh = !LittleFS.exists(kPath);  // (size() reads 0 on a file opened for appending)
    File f = LittleFS.open(kPath, FILE_APPEND, true);
    if (!f) return;
    if (!fresh && LittleFS.open(kPath, FILE_READ).size() >= kMaxBytes) { f.close(); return; }  // full
    if (fresh) f.print(kHeader);
    time_t now = time(nullptr);
    char local[20] = "";
    if (now > 1700000000) {
        struct tm tm;
        localtime_r(&now, &tm);
        strftime(local, sizeof local, "%Y-%m-%d %H:%M", &tm);
    } else {
        now = 0;  // clock not set yet
    }
    f.printf("%ld,%s,%lu,%s,%d,%d,%d,%d,%d,%lu\n", (long)now, local, (unsigned long)(millis() / 1000),
             event, r.percent, r.millivolts, r.milliamps, r.remainingMah, wifi ? 1 : 0, (unsigned long)wakes);
    f.close();
}

void print(Print& out) {
    File f = LittleFS.open(kPath, FILE_READ);
    if (!f) { out.println("[battery log] empty"); return; }
    out.println("[battery log] begin");
    while (f.available()) out.write(f.read());
    out.println("[battery log] end");
    f.close();
}

void clear() { LittleFS.remove(kPath); }

}  // namespace battlog
}  // namespace relax
