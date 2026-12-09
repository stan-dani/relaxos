#include "../../core/env.h"
#include "clock_app.h"
#include "classic_face.h"
#include "../../core/fmath.h"
#include "../../core/text.h"
#include "../../gen/fonts.h"

namespace relax {

namespace {
const char* kNames[] = {"Classic", "Analog", "Words", "Pixel"};
const char* kWeekday3[] = {"SUN", "MON", "TUE", "WED", "THU", "FRI", "SAT"};
const char* kMonth3[] = {"JAN", "FEB", "MAR", "APR", "MAY", "JUN", "JUL", "AUG", "SEP", "OCT", "NOV", "DEC"};
const char* kHours[] = {"twelve", "one", "two", "three", "four", "five", "six",
                        "seven", "eight", "nine", "ten", "eleven"};

// Analog face: a 340 px dial (200-unit design) centred above the date, column centred in 760.
constexpr int kDial = 340;
constexpr int kDialTop = (760 - (kDial + 28 + 22)) / 2;

void drawAnalog(Canvas& c, const Time& t) {
    float s = kDial / 200.0f, cx = kScreenW / 2.0f, cy = kDialTop + kDial / 2.0f;
    c.ring(cx, cy, 97 * s, 3 * s, kInk);
    for (int k = 0; k < 12; k++) {
        float a = deg(k * 30.0f - 90);
        bool major = k % 3 == 0;
        float r1 = (major ? 78 : 84) * s, r2 = 92 * s;
        c.line(cx + r1 * fcos(a), cy + r1 * fsin(a), cx + r2 * fcos(a), cy + r2 * fsin(a), (major ? 5 : 3) * s, kInk);
    }
    float ha = deg(((t.hour % 12) + t.minute / 60.0f) * 30 - 90), ma = deg(t.minute * 6.0f - 90);
    c.line(cx, cy, cx + 50 * s * fcos(ha), cy + 50 * s * fsin(ha), 9 * s, kInk);
    c.line(cx, cy, cx + 76 * s * fcos(ma), cy + 76 * s * fsin(ma), 5 * s, kInk);
    c.disc(cx, cy, 6 * s, kInk);

    TextBuf<16> d;
    d.add(kWeekday3[t.weekday % 7]).add(" ").num(t.day).add(" ").add(kMonth3[(t.month + 11) % 12]);
    float tracking = 0.14f * 18;
    int w = Canvas::measure(F18_6, d.c_str(), tracking);
    c.text(F18_6, (kScreenW - w) / 2, kDialTop + kDial + 28 + F18_6.ascent, d.c_str(), kDim, tracking);
}

// Words face: "It's about" / "half past" / "two" / "in the afternoon", rounded to 5 minutes.
void drawWords(Canvas& c, const Time& t) {
    int m5 = (t.minute + 2) / 5 * 5, h = t.hour;
    if (m5 == 60) { m5 = 0; h++; }
    const char* phrase = nullptr;  // minutes phrase, nullptr = "o'clock"
    switch (m5) {
        case 5: phrase = "five past"; break;
        case 10: phrase = "ten past"; break;
        case 15: phrase = "quarter past"; break;
        case 20: phrase = "twenty past"; break;
        case 25: phrase = "twenty-five past"; break;
        case 30: phrase = "half past"; break;
        case 35: phrase = "twenty-five to"; break;
        case 40: phrase = "twenty to"; break;
        case 45: phrase = "quarter to"; break;
        case 50: phrase = "ten to"; break;
        case 55: phrase = "five to"; break;
        default: break;
    }
    if (m5 > 30) h++;
    const char* hour = kHours[h % 12];
    const char* part = (h % 24) < 5 ? "at night" : (h % 24) < 12 ? "in the morning" : (h % 24) < 18 ? "in the afternoon" : "in the evening";

    // Lines of the big text; a phrase wider than the screen breaks at its space.
    const char* lines[4];
    char a[24], b[24];
    int n = 0;
    if (phrase) {
        if (Canvas::measure(F78_7, phrase) <= kScreenW - 72) lines[n++] = phrase;
        else {
            int k = 0, j = 0;
            while (phrase[k] && phrase[k] != ' ') { a[k] = phrase[k]; k++; }
            a[k] = 0;
            if (phrase[k]) k++;
            while (phrase[k]) b[j++] = phrase[k++];
            b[j] = 0;
            lines[n++] = a;
            lines[n++] = b;
        }
        lines[n++] = hour;
    } else {
        lines[n++] = hour;
        lines[n++] = "o’clock";
    }
    int lineH = 78, block = 34 + 10 + n * lineH + 10 + 27;
    int y = (760 - block) / 2;
    c.text(F28_4, 36, y + F28_4.ascent, "It’s about", kDim);
    y += 34 + 10;
    for (int i = 0; i < n; i++, y += lineH) c.text(F78_7, 36, y + 62, lines[i], kInk, -0.03f * 78);
    c.text(F22_4, 36, y + 8 + F22_4.ascent, part, kDim);
}
// Pixel face: 5 x 7 block digits, the clock's own pixel style. Blocks are 14 px with 2 px gaps,
// so nothing is a single pixel. 4 digits + colon = 432 px.
constexpr int kCell = 16, kBlock = 14, kPixTop = 290;
const uint8_t kDigits[10][7] = {
    {0x0E, 0x11, 0x13, 0x15, 0x19, 0x11, 0x0E}, {0x04, 0x0C, 0x04, 0x04, 0x04, 0x04, 0x0E},
    {0x0E, 0x11, 0x01, 0x02, 0x04, 0x08, 0x1F}, {0x1F, 0x02, 0x04, 0x02, 0x01, 0x11, 0x0E},
    {0x02, 0x06, 0x0A, 0x12, 0x1F, 0x02, 0x02}, {0x1F, 0x10, 0x1E, 0x01, 0x01, 0x11, 0x0E},
    {0x06, 0x08, 0x10, 0x1E, 0x11, 0x11, 0x0E}, {0x1F, 0x01, 0x02, 0x04, 0x08, 0x08, 0x08},
    {0x0E, 0x11, 0x11, 0x0E, 0x11, 0x11, 0x0E}, {0x0E, 0x11, 0x11, 0x0F, 0x01, 0x02, 0x0C},
};
void pixelDigit(Canvas& c, int x, int y, int d) {
    for (int r = 0; r < 7; r++)
        for (int col = 0; col < 5; col++)
            if (kDigits[d][r] & (0x10 >> col)) c.fillRect(Rect(x + col * kCell, y + r * kCell, kBlock, kBlock), kInk);
}
void drawPixel(Canvas& c, const Time& t) {
    int x = 24;
    pixelDigit(c, x, kPixTop, t.hour / 10); x += 5 * kCell + kCell;
    pixelDigit(c, x, kPixTop, t.hour % 10); x += 5 * kCell;
    c.fillRect(Rect(x + kCell, kPixTop + 2 * kCell, kBlock, kBlock), kInk);
    c.fillRect(Rect(x + kCell, kPixTop + 4 * kCell, kBlock, kBlock), kInk);
    x += 3 * kCell;
    pixelDigit(c, x, kPixTop, t.minute / 10); x += 5 * kCell + kCell;
    pixelDigit(c, x, kPixTop, t.minute % 10);
    TextBuf<16> d;
    d.add(kWeekday3[t.weekday % 7]).add(" ").num(t.day, 2).add(" ").add(kMonth3[(t.month + 11) % 12]);
    float tracking = 0.3f * 18;
    int w = Canvas::measure(F18_6, d.c_str(), tracking);
    c.text(F18_6, (kScreenW - w) / 2, kPixTop + 7 * kCell + 56, d.c_str(), kInk, tracking);
}
}  // namespace

const char* ClockApp::subtitle() const {
    // Once on Wi-Fi, the list shows where the settings page is.
    static char buf[48];
    const char* addr = netAddress();
    if (!addr[0]) return "4 faces · tap one to use";
    TextBuf<48> t;
    t.add("Settings: http://").add(addr);
    for (int i = 0; i < 47; i++) { buf[i] = t.c_str()[i]; if (!buf[i]) break; }
    buf[47] = 0;
    return buf;
}

const char* ClockApp::itemName(int i) const { return kNames[i]; }

void ClockApp::drawItem(Canvas& c, int i, const Time& t) const {
    if (i == 0) ClassicFace::draw(c, t);
    else if (i == 1) drawAnalog(c, t);
    else if (i == 2) drawWords(c, t);
    else drawPixel(c, t);
}

Rect ClockApp::itemMinuteRegion(int i) const {
    if (i == 0) return ClassicFace::minuteRegion();
    if (i == 1) return Rect((kScreenW - kDial) / 2 - 8, kDialTop - 8, kDial + 16, kDial + 16);
    if (i == 3) return Rect(16, kPixTop - 8, kScreenW - 32, 7 * kCell + 16);
    return Rect(0, 0, kScreenW, 760);  // the words reflow
}

}  // namespace relax
