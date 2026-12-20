#include "drift_app.h"
#include "../ui.h"
#include "../../gen/fonts.h"
#include "../../core/text.h"

namespace relax {

namespace {

const uint32_t kFrameMs[3] = {0, 1500, 3000};  // fast: as soon as the last frame is on screen
const char* kSpeedNames[3] = {"fast", "every 1.5 s", "every 3 s"};
constexpr uint32_t kPlayMs = 180000;  // then rest
const int kFullEvery[3] = {100, 300, 30000};  // partial frames before a full refresh ("never")
const char* kFullNames[3] = {"full refresh every 100", "full refresh every 300", "no full refresh"};

constexpr int kScenes = 5;
const char* kNames[kScenes] = {"Lake", "Rain", "Snow", "Night", "Falls"};

// Ordered dithering on 2 x 2 blocks (single-pixel patterns streak on this panel): a 4 x 4 Bayer
// matrix scaled up, so greys become even dot patterns.
const uint8_t kBayer[4][4] = {{0, 8, 2, 10}, {12, 4, 14, 6}, {3, 11, 1, 9}, {15, 7, 13, 5}};
inline bool ink(int x, int y, int grey) {  // grey 0 black … 255 white
    int t = kBayer[(y >> 1) & 3][(x >> 1) & 3] * 16 + 8;
    return grey < t;
}

// Cheap smooth noise for ridges and clouds.
float hash(int n) {
    n = (n << 13) ^ n;
    return 1.0f - ((n * (n * n * 15731 + 789221) + 1376312589) & 0x7fffffff) / 1073741824.0f;
}
float smooth(float x) {
    int i = (int)(x < 0 ? x - 1 : x);
    float f = x - i, u = f * f * (3 - 2 * f);
    return hash(i) * (1 - u) + hash(i + 1) * u;
}
float ridge(float x, float scale, int seed) {
    return smooth(x / scale + seed * 17) * 0.6f + smooth(x / (scale * 0.37f) + seed * 31) * 0.3f +
           smooth(x / (scale * 0.13f) + seed * 7) * 0.1f;
}
// The ridges are the same every time: worked out once into a table (x or y 0..799), so building
// a scene's map is a look-up per pixel instead of six noise calls.
enum RidgeId { kLakeFar, kLakeNear, kRainHill, kSnowHill, kNightHill, kFallsLight, kFallsWallL, kFallsWallR, kFallsCanopy, kRidges };
const float kRidgeArgs[kRidges][2] = {{140, 1}, {90, 2}, {120, 3}, {150, 8}, {110, 5}, {60, 11}, {70, 12}, {70, 13}, {45, 14}};
int16_t gRidge[kRidges][800];
bool gRidgeReady = false;
float ridgeAt(int id, int v) {
    if (!gRidgeReady) {
        for (int i = 0; i < kRidges; i++)
            for (int k = 0; k < 800; k++) gRidge[i][k] = (int16_t)(ridge((float)k, kRidgeArgs[i][0], (int)kRidgeArgs[i][1]) * 1000);
        gRidgeReady = true;
    }
    return gRidge[id][v < 0 ? 0 : v > 799 ? 799 : v] / 1000.0f;
}

float sinf_(float x) {  // no libm in the wasm build: a small sine
    const float pi = 3.14159265f;
    x = x - (int)(x / (2 * pi)) * 2 * pi;
    if (x < -pi) x += 2 * pi;
    if (x > pi) x -= 2 * pi;
    float y = 1.27323954f * x - 0.405284735f * x * (x < 0 ? -x : x);
    return 0.225f * (y * (y < 0 ? -y : y) - y) + y;
}

// Where the cycling parts are, per scene (redrawn each frame).
const Rect kLakeWater(0, 520, 480, 170);
const Rect kRainArea(0, 70, 480, 630);
const Rect kNightSky(0, 60, 480, 400), kNightWater(0, 520, 480, 170);
const Rect kFallsArea(100, 90, 280, 610);

constexpr int kHorizon = 520;  // the water line

// Sun height from the real time: 0 at the horizon, 1 at the top, -1 at night.
float sunHeight(const Time& t) {
    float h = t.hour + t.minute / 60.0f;
    float d = (h - 6) / 12;  // 6:00 rise, 18:00 set
    return d < 0 || d > 1 ? -1 : sinf_(d * 3.14159265f);
}

// ---- Colour cycling, on a 1-bit screen ----
// Each scene is drawn once into a map with one byte per pixel: 0 black, 1 white, or a palette
// entry. Entry v >= 2: k = (v - 2) >> 1 is the place in the scene's cycle, bit 0 what the pixel
// shows when its entry is off (the dithered background: 0 black, 1 white). Each frame only the
// palette turns: palOn(k, frame) says which entries are lit (white). Drawing a frame is one table
// look-up per pixel; nothing of the scene is worked out again.
inline uint8_t cyc(int k, bool bgWhite) { return (uint8_t)(2 + (k << 1) + (bgWhite ? 1 : 0)); }
inline int wrap(int v, int m) { v %= m; return v < 0 ? v + m : v; }

// Rain: k 0..95 a streak's place along its track (lit: a 26 px streak, falling 28 px a frame);
// k 96..119 a puddle ring's radius (lit: a ring 2 px wide, growing 3 px a frame).
// Snow: k = 42 * g + p, p the place along a flake track, g how far off the track's centre (the
// flake's shape: 5, 5, 3 rows). 4 px a frame. Tracks lean with the wind, each its own way. Lake: k 0..63 a ripple's phase, 5 a frame.
// Night: k 0..7 a star's twinkle (5 of 8 frames lit), k 8..39 the moon's path on the water.
bool palOn(int scene, int k, int f) {
    switch (scene) {
        case 1:
            if (k < 96) return wrap(k - f * 28, 96) < 26;
            return wrap(k - 96 - f * 3, 24) < 2;
        case 2: {  // a round flake 5 px wide
            static const int len[3] = {5, 5, 3}, off[3] = {0, 0, 1};
            int g = k / 42, q = k % 42;
            return wrap(q - f * 4 - off[g], 42) < len[g];
        }
        case 3:
            if (k < 8) return (k + f) % 8 < 5;
            return wrap(k - 8 - f * 4, 32) < 14;
        case 4:  // Falls: k 0..47 water falling 12 px a frame, 48..79 pool ripples, 80..95 mist
            if (k < 48) return wrap(k - f * 12, 48) < 30;
            if (k < 80) return wrap(k - 48 - f * 3, 32) < 4;
            return (k - 80 + f * 3) % 16 < 4;
        default:
            return wrap(k - f * 5, 64) < 10;
    }
}

// The still picture: a grey (0 black … 255 white) for each pixel. `slow` moves clouds and stars a
// little every 10 minutes.
int lakeGrey(int x, int y, int slow, const Time& t) {
    float sun = sunHeight(t);
    bool night = sun < 0;
    if (y < kHorizon) {
        int g = night ? 70 + y / 10 : 205 + y * 40 / kHorizon;  // sky, lighter towards the horizon
        float h = t.hour + t.minute / 60.0f;
        float across = night ? ((h < 6 ? h + 24 : h) - 18) / 12 : (h - 6) / 12;
        float sx = 40 + across * 400, sy = 330 - (night ? sinf_(across * 3.14159265f) : sun) * 220;
        float dx = x - sx, dy = y - sy;
        if (dx * dx + dy * dy < 34 * 34) g = night ? 245 : 255;
        else if (!night && dx * dx + dy * dy < 46 * 46) g = 240;
        float shift = slow * 25.0f;
        for (int k = 0; k < 3; k++) {
            float cx = (float)(((int)(k * 190 + shift * (1 + k * 0.4f))) % 700) - 110, cy = 120.0f + k * 55;
            float ex = (x - cx) / (90 + k * 20), ey = (y - cy) / 30.0f;
            if (ex * ex + ey * ey * 0.8f >= 1) continue;  // far from this cloud
            float bump = 0.35f * smooth(x / 23.0f + k * 9);
            float r2 = ex * ex + ey * ey * (y < cy ? 1.6f - bump : 3.0f);
            if (r2 < 1) g = r2 > 0.8f || y > cy + 14 ? (night ? 120 : 175) : (night ? 150 : 250);
        }
        float far = 360 + ridgeAt(kLakeFar, x) * 70;
        float nearR = 430 + ridgeAt(kLakeNear, x) * 60;
        if (y > far) g = night ? 40 : 150;
        if (y > nearR) g = night ? 15 : 70;
        return g;
    }
    if (y < 690) return night ? 45 : 80;  // the water, dark enough for white ripples
    return night ? 0 : 25;
}

int rainGrey(int x, int y) {
    if (y < 420) return 95 + y / 12;
    if (y < 470 + (int)(ridgeAt(kRainHill, x) * 40)) return 55;
    if (y >= 690) return 30;
    return 120;
}

float pineAt(int k, float& px, float& hgt) {
    px = 30 + k * 70 + hash(k * 5) * 20;
    hgt = 110 + hash(k * 9) * 60;
    return 470 + ridgeAt(kSnowHill, (int)px) * 40 + 8;
}

int snowGrey(int x, int y) {
    int g = 70 + y / 10;  // darker than the flakes
    float hill = 470 + ridgeAt(kSnowHill, x) * 40;
    if (y > hill) g = 250;
    static float pxs[7], hgts[7], bases[7];
    static bool ready = false;
    if (!ready) { for (int k = 0; k < 7; k++) bases[k] = pineAt(k, pxs[k], hgts[k]); ready = true; }
    for (int k = 0; k < 7; k++) {
        float px = pxs[k], hgt = hgts[k], base = bases[k], half = hgt * 0.32f, dy = base - y;
        if (x < px - half - 6 || x > px + half + 6) continue;
        if (dy > 0 && dy < hgt) {
            float wdt = half * (1 - dy / hgt), teeth = ((int)dy % 22) / 22.0f;
            if (x > px - wdt * (0.7f + 0.3f * teeth) && x < px + wdt * (0.7f + 0.3f * teeth)) g = 35;
        }
        if (dy > -10 && dy <= 0 && x > px - 4 && x < px + 4) g = 35;
    }
    if (y >= 700) g = 240;
    return g;
}

int nightGrey(int x, int y) {
    if (y < kHorizon) {
        int g = 18 + y / 14;
        float mx = 340, my = 150, dx = x - mx, dy = y - my;
        if (dx * dx + dy * dy < 44 * 44) {
            float ox = dx - 20, oy = dy + 8;
            g = ox * ox + oy * oy < 40 * 40 ? 18 : 250;
        }
        if (y > 450 + ridgeAt(kNightHill, x) * 55) g = 0;
        return g;
    }
    return y < 690 ? 20 : 0;
}

// Falls: a waterfall in a jungle gorge. Original scene: rock walls, a canopy, hanging vines,
// big leaves in front; the water, the pool's ripples and the mist cycle.
constexpr int kFallTop = 130, kPool = 540;
float fallLeft(int y) { return 196 - (y - kFallTop) * 0.06f; }
float fallRight(int y) { return 284 + (y - kFallTop) * 0.06f; }

int fallsGrey(int x, int y) {
    int g;
    if (y < 150 + ridgeAt(kFallsLight, x) * 30) g = 215;  // light through the trees
    else g = 120;                                          // the far jungle
    // rock walls either side of the fall
    float lw = 175 + ridgeAt(kFallsWallL, y) * 30 - (y > 400 ? (y - 400) * 0.25f : 0);
    float rw = 305 - ridgeAt(kFallsWallR, y) * 30 + (y > 400 ? (y - 400) * 0.25f : 0);
    if (y > kFallTop - 10 && y < kPool && (x < lw || x > rw)) {
        g = 100;
        float crack = smooth(x * 0.08f + y * 0.015f) + smooth(y * 0.05f - x * 0.01f);
        if (crack > 0.9f) g = 45;
        else if (crack < -0.8f) g = 150;
    }
    else if (y > kFallTop - 10 && y < kPool) g = 135;  // wet rock behind the spray
    if (y >= kFallTop && y < kPool && x >= fallLeft(y) && x <= fallRight(y)) g = 110;  // the water
    if (y >= kPool && y < 700) g = 85;                                                  // the pool
    // the canopy along the top, and moss on the rim
    if (y < 70 + ridgeAt(kFallsCanopy, x) * 40) g = 20;
    // vines hanging from the canopy, with leaves
    static const int vx[5] = {40, 95, 150, 345, 430};
    static const int vend[5] = {420, 300, 220, 260, 480};
    for (int k = 0; k < 5; k++) {
        if (y > vend[k]) continue;
        float cx = vx[k] + sinf_(y * 0.02f + k) * 10;
        if (x > cx - 1.5f && x < cx + 1.5f) g = 0;
        int seg = y % 28;
        float side = (y / 28) % 2 ? 1.0f : -1.0f;
        float lx = cx + side * (seg * 0.5f + 3), ly = (float)(y - seg + 10);
        float ex = (x - lx) / 7.0f, ey = (y - ly) / 4.0f;
        if (ex * ex + ey * ey < 1) g = 0;
    }
    // big leaves in front: fans from the bottom corners
    static float leafC[2][6], leafS[2][6], leafLen[2][6];
    static bool leavesReady = false;
    if (!leavesReady) {
        for (int side = 0; side < 2; side++)
            for (int k = 0; k < 6; k++) {
                float a = side ? 3.3f + k * 0.27f : -0.15f - k * 0.27f;  // fanning up and inwards
                leafC[side][k] = sinf_(a + 1.5707963f);
                leafS[side][k] = sinf_(a);
                leafLen[side][k] = 150 + hash(k * 7 + side) * 70;
            }
        leavesReady = true;
    }
    for (int side = 0; side < 2 && y > 400; side++) {
        float ox = side ? 500.0f : -20.0f, oy = side ? 640.0f : 700.0f;
        for (int k = 0; k < 6; k++) {
            float ca = leafC[side][k], sa = leafS[side][k], len = leafLen[side][k];
            float dx = x - ox, dy = y - oy;
            float along = dx * ca + dy * sa, across = -dx * sa + dy * ca;
            if (along > 0 && along < len) {
                float wdt = 26 * sinf_(along / len * 3.14159265f);
                if (across > -wdt && across < wdt) g = (across > -1.5f && across < 1.5f) ? 200 : 0;  // a midrib
            }
        }
    }
    if (y >= 690) g = 15;
    return g;
}

// One pixel of the map: the still picture, dithered, or a palette entry where something cycles.
uint8_t cell(int scene, int x, int y, int slow, const Time& t, int ix, int iy) {
    switch (scene) {
        case 1: {  // Rain
            int g = rainGrey(x, y);
            bool bg = !ink(ix, iy, g);
            int fx = x + y / 4;
            if (y >= 70 && y < 700 && fx % 24 < 3) {
                int col = fx / 24;
                return cyc(wrap(y + (int)((hash(col * 7 + 3) + 1) * 300), 96), bg);
            }
            if (y > 600 && y < 700)
                for (int k = 0; k < 4; k++) {
                    float cx = 70 + k * 115 + hash(k) * 20, cy = 630 + (k % 2) * 30;
                    float dx = (x - cx) / 2.6f, dy = (float)(y - cy);
                    float d = __builtin_sqrtf(dx * dx + dy * dy);
                    if (d < 46) return cyc(96 + wrap((int)d + k * 7, 24), bg);
                }
            return bg ? 1 : 0;
        }
        case 2: {  // Snow
            int g = snowGrey(x, y);
            bool bg = !ink(ix, iy, g);
            float hill = 470 + ridgeAt(kSnowHill, x) * 40;
            if (y >= 60 && y < hill - 4) {
                // tracks 26 px apart, leaning: x moves 1 px for every 5 down (some 1 for 8)
                for (int lean = 0; lean < 2; lean++) {
                    int sx = x - y / (lean ? 8 : 5) + 400;
                    int j = sx / 26, cx = j * 26 + 13 + (int)(hash(j * 11 + lean * 97) * 8);
                    int dx = sx - cx;
                    if (dx >= -2 && dx <= 2 && hash(j * 17 + 1 + lean * 53) > 0.35f)
                        return cyc(42 * (dx < 0 ? -dx : dx) + wrap(y + (int)((hash(j * 29 + lean) + 1) * 300), 42), bg);
                }
            }
            return bg ? 1 : 0;
        }
        case 3: {  // Night
            int g = nightGrey(x, y);
            bool bg = !ink(ix, iy, g);
            if (y < kHorizon && y > 60) {
                int cell = (y / 24) * 40 + x / 24;
                if (hash(cell * 13 + 5 + slow * 0) > 0.55f) {
                    int sx = (cell % 40) * 24 + (int)((hash(cell) + 1) * 9), sy = (cell / 40) * 24 + (int)((hash(cell + 999) + 1) * 9);
                    int dx = x - sx, dy = y - sy;
                    bool hidden = y > 450 + ridgeAt(kNightHill, x) * 55;
                    if (!hidden && dx >= -1 && dx <= 1 && dy >= -1 && dy <= 1) return 1;  // the star
                    if (!hidden && ((dx == 0 && dy >= -4 && dy <= 4) || (dy == 0 && dx >= -4 && dx <= 4)))
                        return cyc(wrap(cell * 5, 8), bg);  // its rays twinkle
                }
            }
            if (y >= kHorizon && y < 690) {
                float ph = x * 0.06f + (y - kHorizon) * 1.1f;
                int k = wrap((int)(ph / 6.2831853f * 32), 32);
                int dx = x - 340;
                float width = 30 + (y - kHorizon) * 0.35f;
                if (dx > -width && dx < width) return cyc(8 + k, bg);
            }
            return bg ? 1 : 0;
        }
        case 4: {  // Falls
            int g = fallsGrey(x, y);
            bool bg = !ink(ix, iy, g);
            if (g == 110 && y >= kFallTop && y < kPool) {  // falling water: each column its own phase
                int col = x / 3;
                return cyc(wrap(y + (int)((hash(col * 13) + 1) * 200), 48), bg);
            }
            if (g == 85) {  // the pool: rings from where the water lands, mist just above it
                float dx = (x - 240) / 3.0f, dy = (float)(y - kPool);
                float d = __builtin_sqrtf(dx * dx + dy * dy);
                if (y < kPool + 40 && d < 34 && hash(x * 31 + y * 17) > 0.2f) return cyc(80 + wrap(x * 7 + y * 3, 16), bg);
                if (sinf_(x * 0.05f + y * 0.11f) > -0.5f) return cyc(48 + wrap((int)d, 32), bg);
            }
            return bg ? 1 : 0;
        }
        default: {  // Lake
            int g = lakeGrey(x, y, slow, t);
            bool bg = !ink(ix, iy, g);
            if (y >= kHorizon && y < 690) {
                float ph = x * 0.045f + (y - kHorizon) * 0.9f;
                float gate = sinf_(x * 0.013f + y * 0.2f + slow);
                if (gate > -0.4f) return cyc(wrap((int)(ph / 6.2831853f * 64), 64), bg);
            }
            return bg ? 1 : 0;
        }
    }
}

}  // namespace

// ---- The Drift widget on the Wall: the same scenes, colour cycled the same way ----
// Its own map (one byte per screen pixel, made once in PSRAM), so the app's map and the gallery's
// use of the scratch buffer don't clash. Each widget's part of the map is made when its scene,
// place or size changes (or the scene steps on every 10 minutes); a frame then only turns the
// palette. The scene is scaled to cover the widget (at least half size, so the rain and the
// water stay visible) and cut around where it moves.
extern "C" void* pz_alloc(int bytes);
namespace {
uint8_t* gWidgetMap = nullptr;
struct Built { Rect r; int scene = -1, slow = -1; };
Built gBuilt[8];
const int kFocus[kScenes][2] = {{240, 540}, {240, 560}, {240, 400}, {320, 400}, {240, 420}};
}

void drawDriftWidget(Canvas& c, const Rect& r, int scene, int frame, int slow, const Time& t) {
    if (scene < 0 || scene >= kScenes) scene = 0;
    if (!gWidgetMap) gWidgetMap = (uint8_t*)pz_alloc(kScreenW * kScreenH);
    if (!gWidgetMap || r.w <= 0 || r.h <= 0) return;
    int slot = -1, empty = -1;
    for (int i = 0; i < 8; i++) {
        if (gBuilt[i].r.x == r.x && gBuilt[i].r.y == r.y && gBuilt[i].r.w == r.w && gBuilt[i].r.h == r.h && gBuilt[i].scene >= 0) slot = i;
        if (empty < 0 && gBuilt[i].scene < 0) empty = i;
    }
    bool build = slot < 0 || gBuilt[slot].scene != scene || gBuilt[slot].slow != slow;
    if (build) {
        if (slot < 0) slot = empty >= 0 ? empty : 0;
        // Anything else built over this place is gone now.
        for (int i = 0; i < 8; i++)
            if (i != slot && !gBuilt[i].r.intersect(r).empty()) gBuilt[i].scene = -1;
        float sc = (float)r.w / kScreenW, sy = (float)r.h / 640;
        if (sy > sc) sc = sy;
        if (sc < 0.5f) sc = 0.5f;
        float vw = r.w / sc, vh = r.h / sc;  // the part of the scene shown
        float ox = kFocus[scene][0] - vw / 2, oy = kFocus[scene][1] - vh / 2;
        if (ox > kScreenW - vw) ox = kScreenW - vw;
        if (ox < 0) ox = 0;
        if (oy > 700 - vh) oy = 700 - vh;
        if (oy < 60) oy = 60;
        for (int y = 0; y < r.h; y++) {
            int Y = r.y + y;
            if (Y < 0 || Y >= kScreenH) continue;
            int syy = (int)(oy + y / sc);
            for (int x = 0; x < r.w; x++) {
                int X = r.x + x;
                if (X < 0 || X >= kScreenW) continue;
                gWidgetMap[Y * kScreenW + X] = cell(scene, (int)(ox + x / sc), syy, slow, t, X, Y);
            }
        }
        gBuilt[slot].r = r;
        gBuilt[slot].scene = scene;
        gBuilt[slot].slow = slow;
    }
    bool lit[127];
    for (int k = 0; k < 127; k++) lit[k] = palOn(scene, k, frame);
    Rect cl = r.intersect(c.clip());
    uint8_t* px = c.pixels();
    for (int y = cl.y; y < cl.bottom(); y++)
        for (int x = cl.x; x < cl.right(); x++) {
            uint8_t v = gWidgetMap[y * kScreenW + x];
            bool white = v < 2 ? v == 1 : (lit[(v - 2) >> 1] || (v & 1) == 1);
            px[y * c.width() + x] = white ? kPaper : kInk;
        }
}

void DriftApp::draw(Canvas& c, Context& ctx) {
    const Time& t = ctx.time();
    Rect r = c.clip();
    // The map lives in the scratch buffer (other apps use it too): made again on a full redraw
    // (opening Drift, a new scene, clearing ghosting) and when the scene steps on (10 minutes).
    Canvas& s = ctx.scratch();
    uint8_t* map = s.pixels();
    bool whole = r.x == 0 && r.y == 0 && r.w == kScreenW && r.h == kScreenH;
    if (whole || mapScene_ != scene_ || mapSlow_ != slow_) {
        for (int y = 0; y < 700; y++)
            for (int x = 0; x < kScreenW; x++) map[y * kScreenW + x] = cell(scene_, x, y, slow_, t, x, y);
        mapScene_ = scene_;
        mapSlow_ = slow_;
    }
    // Turn the palette: which entries are lit this frame.
    bool lit[127];
    for (int k = 0; k < 127; k++) lit[k] = palOn(scene_, k, frame_);
    uint8_t* px = c.pixels();
    int bottom = r.bottom() < 700 ? r.bottom() : 700;
    for (int y = r.y; y < bottom; y++)
        for (int x = r.x; x < r.right(); x++) {
            uint8_t v = map[y * kScreenW + x];
            bool white = v < 2 ? v == 1 : (lit[(v - 2) >> 1] || (v & 1) == 1);
            px[y * c.width() + x] = white ? kPaper : kInk;
        }
    // The name and what tapping does, on a white band at the bottom.
    Rect band(0, 700, kScreenW, 100);
    if (!r.intersect(band).empty()) {
        c.fillRect(band, kPaper);
        c.fillRect(Rect(0, 700, kScreenW, 3), kInk);
        c.text(F34_7, 24, 752, kNames[scene_], kInk);
        TextBuf<96> st;
        st.add(playing_ ? "Drifting " : "Resting, tap to play. ").add(kSpeedNames[speed_]).add(", ").add(kFullNames[fullEvery_]).add(".");
        c.text(F15_4, 24, 780, st.c_str(), kInk);
        for (int k = 0; k < kScenes; k++) {
            float cx = kScreenW - 128 + k * 22.0f;
            if (k == scene_) c.disc(cx, 750, 6, kInk);
            else c.ring(cx, 750, 5, 2, kInk);
        }
    }
}

void DriftApp::start(Context& ctx) {
    playing_ = true;
    startedAt_ = lastFrame_ = ctx.ms();
}

void DriftApp::step(Context& ctx) {
    frame_++;
    switch (scene_) {
        case 0: ctx.invalidate(kLakeWater, "drift frame"); break;
        case 1: case 2: ctx.invalidate(kRainArea, "drift frame"); break;
        case 3: ctx.invalidate(kNightSky, "drift frame"); ctx.invalidate(kNightWater, "drift frame"); break;
        default: ctx.invalidate(kFallsArea, "drift frame"); break;
    }
}

// Resting (and while the Sticky sleeps): one step every 10 minutes, with the sun and moon moved on.
int DriftApp::partialsBeforeFull() const { return playing_ ? kFullEvery[fullEvery_] : 0; }

void DriftApp::onMinute(Context& ctx) {
    if (playing_ || ctx.time().minute % 10 != 0) return;
    frame_++;
    slow_++;
    ctx.invalidate(Rect(0, 60, kScreenW, 640), "drift: ten minutes on");
}

void DriftApp::onIdle(Context& ctx) {
    if (!playing_) return;
    uint32_t now = ctx.ms();
    if (now - startedAt_ >= kPlayMs) {
        playing_ = false;
        ctx.invalidate(Rect(0, 700, kScreenW, 100), "drift rests");
        return;
    }
    if (now - lastFrame_ >= kFrameMs[speed_]) {
        lastFrame_ = now;
        step(ctx);
    }
}

bool DriftApp::onEvent(Context& ctx, const InputEvent& e) {
    switch (e.action) {
        case Action::Tap:
            if (playing_) playing_ = false; else start(ctx);
            ctx.invalidate(Rect(0, 700, kScreenW, 100), playing_ ? "drift plays" : "drift rests");
            return true;
        case Action::Back:  // hold button 3: how often a full refresh comes
            fullEvery_ = (fullEvery_ + 1) % 3;
            ctx.invalidate(Rect(0, 700, kScreenW, 100), "drift: full refresh setting");
            return true;
        case Action::Select:  // button 1: speed
            speed_ = (speed_ + 1) % 3;
            start(ctx);
            ctx.invalidate(Rect(0, 700, kScreenW, 100), "drift speed");
            return true;
        case Action::Next:
        case Action::SwipeLeft:
        case Action::SwipeRight:
            scene_ = (scene_ + (e.action == Action::SwipeRight ? kScenes - 1 : 1)) % kScenes;
            start(ctx);
            ctx.invalidate(Rect(0, 0, kScreenW, kScreenH), "drift: next scene");  // partial: no flash
            return true;
        default:
            return false;
    }
}

}  // namespace relax
