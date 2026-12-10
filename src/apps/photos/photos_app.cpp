#include "photos_app.h"
#include "../../core/store.h"
#include "../../core/text.h"
#include "../../gen/fonts.h"

namespace relax {

namespace {

// Small deterministic pseudo-random numbers, so a picture looks the same every time.
struct Rand {
    unsigned s;
    explicit Rand(unsigned seed) : s(seed) {}
    int next(int n) { s = s * 1103515245u + 12345u; return (int)((s >> 16) % (unsigned)n); }
};

void polyline(Canvas& c, const float* xy, int n, float w) {
    for (int i = 0; i + 1 < n; i++) c.line(xy[i * 2], xy[i * 2 + 1], xy[i * 2 + 2], xy[i * 2 + 3], w, kInk);
}

void mountains(Canvas& c) {
    c.ring(372, 190, 38, 5, kInk);  // sun
    const float back[] = {0, 470, 70, 380, 120, 420, 230, 260, 300, 360, 360, 320, 480, 430, 480, 800, 0, 800};
    c.fillPolygon(back, 9, kInk);
    // Snow caps: a zigzag a fifth of the way down each slope.
    auto cap = [&](float px, float py, float lx, float ly, float rx, float ry) {
        float f = 0.36f, ax = px + (lx - px) * f, ay = py + (ly - py) * f, bx = px + (rx - px) * f, by = py + (ry - py) * f;
        float mx = (ax + bx) / 2, my = (ay + by) / 2;
        const float pts[] = {px, py, bx, by, (bx + mx) / 2, my + 14, mx, my, (ax + mx) / 2, my + 14, ax, ay};
        c.fillPolygon(pts, 6, kPaper);
    };
    cap(230, 260, 120, 420, 300, 360);
    cap(70, 380, 0, 470, 120, 420);
    cap(360, 320, 300, 360, 480, 430);
    // Outline the ridge so the white caps read against the white sky.
    const float ridge[] = {0, 470, 70, 380, 120, 420, 230, 260, 300, 360, 360, 320, 480, 430};
    polyline(c, ridge, 7, 5);
    // Front hills in white with a black edge, over the dark range.
    const float front[] = {0, 600, 110, 540, 220, 590, 330, 520, 480, 580, 480, 800, 0, 800};
    c.fillPolygon(front, 7, kPaper);
    const float edge[] = {0, 600, 110, 540, 220, 590, 330, 520, 480, 580};
    polyline(c, edge, 5, 5);
    // A path winding down, and two birds.
    c.line(250, 800, 300, 700, 6, kInk);
    c.line(300, 700, 270, 640, 5, kInk);
    c.line(270, 640, 300, 590, 4, kInk);
    for (int b = 0; b < 2; b++) {
        float bx = 110 + b * 46, by = 200 + b * 22;
        c.line(bx - 14, by - 8, bx, by, 4, kInk);
        c.line(bx, by, bx + 14, by - 8, 4, kInk);
    }
}

void sea(Canvas& c) {
    const int horizon = 430;
    c.disc(240, horizon, 74, kInk);  // sun on the horizon
    c.fillRect(Rect(0, horizon, kScreenW, kScreenH - horizon), kInk);
    // Reflection: white bars narrowing towards the viewer.
    for (int k = 0; k < 7; k++) {
        int w = 150 - k * 18, y = horizon + 18 + k * 26;
        c.fillRect(Rect(240 - w / 2, y, w, 6), kPaper);
    }
    // Waves, larger and further apart nearer the bottom.
    Rand r(7);
    for (int row = 0; row < 9; row++) {
        int y = horizon + 40 + row * row * 5 + row * 22;
        float len = 18 + row * 6, w = 3 + row * 0.4f;
        for (int k = 0; k < 4 + row / 2; k++) {
            float x = (float)r.next(kScreenW);
            if (x > 150 && x < 330 && row < 7) continue;  // keep the reflection clear
            c.arc(x, (float)y + len * 0.6f, len, 220, 320, w, kPaper);
        }
    }
    // Two gulls.
    c.arc(120, 250, 16, 200, 340, 4, kInk);
    c.arc(150, 250, 16, 200, 340, 4, kInk);
    c.arc(330, 200, 12, 200, 340, 4, kInk);
    c.arc(352, 200, 12, 200, 340, 4, kInk);
}

void pine(Canvas& c, float x, float base, float h) {
    float w = h * 0.42f;
    c.fillRect(Rect((int)(x - h * 0.03f), (int)(base - h * 0.14f), (int)(h * 0.06f) + 2, (int)(h * 0.14f)), kInk);
    for (int t = 0; t < 3; t++) {
        float top = base - h + t * h * 0.24f, bot = base - h * 0.12f - (2 - t) * h * 0.2f;
        float ww = w * (0.55f + t * 0.22f);
        const float tri[] = {x, top, x - ww, bot, x + ww, bot};
        c.fillPolygon(tri, 3, kInk);
    }
}

void forest(Canvas& c) {
    // Two clouds outlined, a far row of small trees, a few big near trees, dark ground.
    for (int k = 0; k < 2; k++) {
        float cx = 120 + k * 210, cy = 150 + k * 60;
        c.fillRoundRect(cx - 60, cy, 120, 36, 18, kInk);
        c.disc(cx - 18, cy, 26, kInk);
        c.disc(cx + 16, cy - 6, 32, kInk);
        c.fillRoundRect(cx - 56, cy + 4, 112, 28, 14, kPaper);
        c.disc(cx - 18, cy, 22, kPaper);
        c.disc(cx + 16, cy - 6, 28, kPaper);
    }
    // One row of pines of different heights: a solid forest edge on dark ground.
    const float xs[8] = {30, 95, 160, 225, 290, 350, 410, 465}, hs[8] = {230, 300, 200, 340, 260, 310, 220, 280};
    for (int k = 0; k < 8; k++) pine(c, xs[k], 660, hs[k]);
    c.fillRect(Rect(0, 610, kScreenW, kScreenH - 610), kInk);
    // A path through the meadow.
    const float path[] = {200, 800, 280, 800, 252, 700, 236, 700};
    c.fillPolygon(path, 4, kPaper);
}

void city(Canvas& c) {
    c.clear(kInk);
    // Crescent moon and stars (3 x 3 px, never single pixels).
    c.disc(360, 150, 44, kPaper);
    c.disc(378, 136, 40, kInk);
    Rand r(11);
    for (int k = 0; k < 40; k++) {
        int x = r.next(kScreenW), y = r.next(380);
        if (x > 300 && x < 420 && y > 90 && y < 210) continue;
        c.fillRect(Rect(x, y, 3, 3), kPaper);
    }
    // Buildings: white outlines with lit windows.
    int x = 0;
    while (x < kScreenW) {
        int w = 60 + r.next(50), h = 220 + r.next(260), top = 800 - h;
        c.strokeRoundRect((float)x + 2, (float)top, (float)w - 4, (float)h + 10, 2, 3, kPaper);
        for (int wy = top + 18; wy < 790; wy += 28)
            for (int wx = x + 14; wx + 12 < x + w - 8; wx += 22)
                if (r.next(10) < 4) c.fillRect(Rect(wx, wy, 10, 14), kPaper);
        if (r.next(3) == 0) c.line(x + w / 2.0f, (float)top, x + w / 2.0f, top - 30.0f, 3, kPaper);  // antenna
        x += w;
    }
}
}  // namespace

int PhotosApp::itemCount() const { return store().photoCount; }
const char* PhotosApp::itemName(int i) const { return store().photos[i].name; }
const char* PhotosApp::itemMeta(int i) const { return store().photos[i].scene >= 0 ? "Sample" : "Yours"; }

const char* PhotosApp::subtitle() const {
    int n = store().photoCount, mine = 0;
    for (int i = 0; i < n; i++) mine += store().photos[i].scene < 0 ? 1 : 0;
    TextBuf<40> s;
    s.num(n).add(n == 1 ? " photo" : " photos");
    if (mine) s.add(" · ").num(mine).add(" yours");
    else s.add(" · sample images");
    copyText(subtitle_, sizeof subtitle_, s.c_str());
    return subtitle_;
}

void PhotosApp::drawItem(Canvas& c, int i, const Time&) const {
    const PhotoRec& p = store().photos[i];
    switch (p.scene) {
        case 0: mountains(c); return;
        case 1: sea(c); return;
        case 2: forest(c); return;
        case 3: city(c); return;
        default: break;
    }
    // An uploaded picture, 1 bit per pixel, read from flash by the platform.
    static uint8_t bits[kPhotoBytes];
    PhotoLoader load = photoLoader();
    if (!load || !load(p.fileId, bits)) {
        c.text(F22_6, 28, 400, "This photo could not be read.", kInk);
        return;
    }
    for (int y = 0; y < kScreenH; y++) {
        const uint8_t* row = bits + y * (kScreenW / 8);
        for (int x = 0; x < kScreenW; x++)
            if (row[x >> 3] & (0x80 >> (x & 7))) c.plot(x, y, kInk);
    }
}

}  // namespace relax
