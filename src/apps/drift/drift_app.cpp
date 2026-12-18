#include "drift_app.h"
#include "../ui.h"
#include "../../gen/fonts.h"

namespace relax {

namespace {

constexpr int kFrameSeconds = 3;    // a new frame
constexpr int kPlaySeconds = 180;   // then rest
constexpr int kFullEvery = 40;      // a full refresh now and then clears ghosting

const char* kNames[3] = {"Lake", "Rain", "Night"};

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
float sinf_(float x) {  // no libm in the wasm build: a small sine
    const float pi = 3.14159265f;
    x = x - (int)(x / (2 * pi)) * 2 * pi;
    if (x < -pi) x += 2 * pi;
    if (x > pi) x -= 2 * pi;
    float y = 1.27323954f * x - 0.405284735f * x * (x < 0 ? -x : x);
    return 0.225f * (y * (y < 0 ? -y : y) - y) + y;
}

// Where the moving parts are, per scene (redrawn each frame).
const Rect kLakeClouds(0, 70, 480, 230), kLakeWater(0, 520, 480, 170);
const Rect kRainArea(0, 70, 480, 620);
const Rect kNightSky(0, 60, 480, 340), kNightWater(0, 560, 480, 130);

constexpr int kHorizon = 520;  // the water line

// Sun or moon height from the real time: 0 at the horizon, 1 at the top.
float sunHeight(const Time& t) {
    float h = t.hour + t.minute / 60.0f;
    float d = (h - 6) / 12;  // 6:00 rise, 18:00 set
    return d < 0 || d > 1 ? -1 : sinf_(d * 3.14159265f);
}

int lakeGrey(int x, int y, int frame, const Time& t) {
    float sun = sunHeight(t);
    bool night = sun < 0;
    if (y < kHorizon) {
        int g = night ? 70 + y / 10 : 205 + y * 40 / kHorizon;  // sky, lighter towards the horizon
        // the sun (or moon) on an arc
        float h = t.hour + t.minute / 60.0f;
        float across = night ? ((h < 6 ? h + 24 : h) - 18) / 12 : (h - 6) / 12;
        float sx = 40 + across * 400, sy = 330 - (night ? sinf_(across * 3.14159265f) : sun) * 220;
        float dx = x - sx, dy = y - sy;
        if (dx * dx + dy * dy < 34 * 34) g = night ? 245 : 255;
        else if (!night && dx * dx + dy * dy < 46 * 46) g = 240;
        // clouds: soft blobs drifting right
        float shift = frame * 5.0f;
        for (int k = 0; k < 3; k++) {
            float cx = (float)(((int)(k * 190 + shift * (1 + k * 0.4f))) % 700) - 110, cy = 120.0f + k * 55;
            float ex = (x - cx) / (90 + k * 20), ey = (y - cy) / 30.0f;
            float bump = 0.35f * smooth(x / 23.0f + k * 9);
            float r2 = ex * ex + ey * ey * (y < cy ? 1.6f - bump : 3.0f);
            if (r2 < 1) g = r2 > 0.8f || y > cy + 14 ? (night ? 120 : 175) : (night ? 150 : 250);
        }
        // mountains: far, then near
        float far = 360 + ridge((float)x, 140, 1) * 70;
        float nearR = 430 + ridge((float)x, 90, 2) * 60;
        if (y > far) g = night ? 40 : 150;
        if (y > nearR) g = night ? 15 : 70;
        return g;
    }
    if (y < 690) {  // water: the sky darker, with ripples that move
        int g = night ? 45 : 140;
        float s = sinf_(x * 0.045f + (y - kHorizon) * 0.9f - frame * 0.8f) + sinf_(x * 0.013f - frame * 0.35f + y * 0.2f);
        if (s > 1.35f - (y - kHorizon) * 0.002f) g = night ? 200 : 245;
        else if (s < -1.2f) g = night ? 10 : 80;
        return g;
    }
    return night ? 0 : 25;  // the near shore
}

int rainGrey(int x, int y, int frame, const Time& t) {
    (void)t;
    int g;
    if (y < 420) g = 95 + y / 12;  // low sky
    else if (y < 470 + (int)(ridge((float)x, 120, 3) * 40)) g = 55;  // a dark hill line
    else g = 120;                  // wet ground
    // streaks: slanted lines falling 46 px a frame
    int fx = x + y / 4;            // slant
    int col = fx / 23;
    float r = hash(col * 7 + 3);
    int len = 26, phase = (int)((r + 1) * 400);
    int pos = (y - frame * 46 - phase) % 230;
    if (pos < 0) pos += 230;
    if (fx % 23 < 2 && pos < len && y < 700) g = 255;
    // puddles: rings that grow
    if (y > 600 && y < 700) {
        for (int k = 0; k < 4; k++) {
            float cx = 70 + k * 115 + hash(k) * 20, cy = 630 + (k % 2) * 30;
            float rad = (float)(((frame + k * 3) % 6) * 7 + 6);
            float dx = (x - cx) / 2.6f, dy = (float)(y - cy);
            float d2 = dx * dx + dy * dy;
            if (d2 > (rad - 1.5f) * (rad - 1.5f) && d2 < (rad + 1.5f) * (rad + 1.5f)) g = 245;
        }
    }
    if (y >= 690) g = 30;
    return g;
}

int nightGrey(int x, int y, int frame, const Time& t) {
    (void)t;
    if (y < kHorizon) {
        int g = 18 + y / 14;
        // stars: fixed places, some twinkle (bigger / smaller) each frame
        int cell = (y / 24) * 40 + x / 24;
        float r = hash(cell * 13 + 5);
        if (r > 0.55f) {
            int sx = (cell % 40) * 24 + (int)((hash(cell) + 1) * 9), sy = (cell / 40) * 24 + (int)((hash(cell + 999) + 1) * 9);
            bool bright = hash(cell * 3 + frame) > 0.2f;
            int dx = x - sx, dy = y - sy;
            if ((dx >= -1 && dx <= 1 && dy >= -1 && dy <= 1) ||
                (bright && ((dx == 0 && dy >= -4 && dy <= 4) || (dy == 0 && dx >= -4 && dx <= 4))))
                g = 255;
        }
        // the moon, a crescent
        float mx = 340, my = 150, dx = x - mx, dy = y - my;
        if (dx * dx + dy * dy < 44 * 44) {
            float ox = dx - 20, oy = dy + 8;
            g = ox * ox + oy * oy < 40 * 40 ? 18 : 250;
        }
        float hill = 450 + ridge((float)x, 110, 5) * 55;
        if (y > hill) g = 0;
        return g;
    }
    if (y < 690) {  // water with the moon's path shimmering
        int g = 20;
        float s = sinf_(x * 0.06f + (y - kHorizon) * 1.1f - frame * 0.9f);
        int dx = x - 340;
        float width = 30 + (y - kHorizon) * 0.35f;
        if (dx > -width && dx < width && s > 0.2f) g = 230;
        else if (s > 0.92f) g = 90;
        return g;
    }
    return 0;
}

}  // namespace

void DriftApp::draw(Canvas& c, Context& ctx) {
    const Time& t = ctx.time();
    Rect r = c.clip();
    for (int y = r.y; y < r.bottom(); y++)
        for (int x = r.x; x < r.right(); x++) {
            int g = scene_ == 0 ? lakeGrey(x, y, frame_, t) : scene_ == 1 ? rainGrey(x, y, frame_, t) : nightGrey(x, y, frame_, t);
            c.plot(x, y, ink(x, y, g) ? kInk : kPaper);
        }
    // The name and what tapping does, on a white band at the bottom.
    Rect band(0, 700, kScreenW, 100);
    if (!r.intersect(band).empty()) {
        c.fillRect(band, kPaper);
        c.fillRect(Rect(0, 700, kScreenW, 3), kInk);
        c.text(F34_7, 24, 752, kNames[scene_], kInk);
        c.text(F15_4, 24, 780, playing_ ? "Drifting. Tap to rest." : "Resting. Tap to play.", kInk);
        for (int k = 0; k < 3; k++) {
            float cx = kScreenW - 84 + k * 22.0f;
            if (k == scene_) c.disc(cx, 750, 6, kInk);
            else c.ring(cx, 750, 5, 2, kInk);
        }
    }
}

void DriftApp::start(Context& ctx) {
    const Time& t = ctx.time();
    playing_ = true;
    startedAt_ = lastFrame_ = t.hour * 3600L + t.minute * 60 + t.second;
}

void DriftApp::step(Context& ctx) {
    frame_++;
    if (++sinceFull_ >= kFullEvery) {
        sinceFull_ = 0;
        ctx.requestFull("drift: clear ghosting");
        return;
    }
    switch (scene_) {
        case 0: ctx.invalidate(kLakeClouds, "drift frame"); ctx.invalidate(kLakeWater, "drift frame"); break;
        case 1: ctx.invalidate(kRainArea, "drift frame"); break;
        default: ctx.invalidate(kNightSky, "drift frame"); ctx.invalidate(kNightWater, "drift frame"); break;
    }
}

// Resting (and while the Sticky sleeps): one step every 10 minutes, with the sun and moon moved on.
void DriftApp::onMinute(Context& ctx) {
    if (playing_ || ctx.time().minute % 10 != 0) return;
    frame_++;
    ctx.invalidate(Rect(0, 60, kScreenW, 640), "drift: ten minutes on");
}

void DriftApp::onIdle(Context& ctx) {
    if (!playing_) return;
    const Time& t = ctx.time();
    long now = t.hour * 3600L + t.minute * 60 + t.second;
    if (now < lastFrame_) lastFrame_ = startedAt_ = now;  // past midnight
    if (now - startedAt_ >= kPlaySeconds) {
        playing_ = false;
        ctx.invalidate(Rect(0, 700, kScreenW, 100), "drift rests");
        return;
    }
    if (now - lastFrame_ >= kFrameSeconds) {
        lastFrame_ = now;
        step(ctx);
    }
}

bool DriftApp::onEvent(Context& ctx, const InputEvent& e) {
    switch (e.action) {
        case Action::Tap:
        case Action::Select:
            if (playing_) playing_ = false; else start(ctx);
            ctx.invalidate(Rect(0, 700, kScreenW, 100), playing_ ? "drift plays" : "drift rests");
            return true;
        case Action::Next:
        case Action::SwipeLeft:
        case Action::SwipeRight:
            scene_ = (scene_ + (e.action == Action::SwipeRight ? 2 : 1)) % 3;
            sinceFull_ = 0;
            start(ctx);
            ctx.requestFull("drift: next scene");
            return true;
        default:
            return false;
    }
}

}  // namespace relax
