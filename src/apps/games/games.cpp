#include "games.h"
#include "../ui.h"
#include "../../core/text.h"
#include "../../core/store.h"
#include "../../gen/fonts.h"

namespace relax {

namespace {
int baselineIn(const Rect& r, const Font& f) { return r.y + (r.h - f.lineHeight) / 2 + f.ascent; }
void centred(Canvas& c, const Rect& r, const Font& f, const char* s, uint8_t color) {
    textCentre(c, f, r.x + r.w / 2, baselineIn(r, f), s, color);
}
}  // namespace

void Game::button(Canvas& c, const Rect& r, const char* label, bool on, bool big) {
    if (on) c.fillRoundRect((float)r.x, (float)r.y, (float)r.w, (float)r.h, 14, kInk);
    else c.strokeRoundRect(r.x + 1.5f, r.y + 1.5f, r.w - 3.0f, r.h - 3.0f, 13, 3, kInk);
    centred(c, r, big ? F30_7 : F22_6, label, on ? kPaper : kInk);
}

void Game::drawHeader(Canvas& c, const char* text) {
    caption(c, kMargin, kHeaderBaseline, text);
    button(c, newButton(), "New game", false);
}

// ---------------------------------------------------------------- 2048
namespace {
constexpr int k2048Cell = 96, k2048Gap = 8, k2048X = 28, k2048Y = 124;
Rect tileRect(int i) {
    return Rect(k2048X + k2048Gap + (i % 4) * (k2048Cell + k2048Gap), k2048Y + k2048Gap + (i / 4) * (k2048Cell + k2048Gap),
                k2048Cell, k2048Cell);
}
const Rect kBoard2048(k2048X, k2048Y, 424, 424);
// The arrow pad under the board.
Rect arrowRect(int dir) {  // 0 left, 1 right, 2 up, 3 down
    const int w = 120, h = 84, cx = kScreenW / 2, top = 572;
    switch (dir) {
        case 2: return Rect(cx - w / 2, top, w, h);
        case 0: return Rect(cx - w / 2 - w - 10, top + h / 2 + 5, w, h);
        case 1: return Rect(cx + w / 2 + 10, top + h / 2 + 5, w, h);
        default: return Rect(cx - w / 2, top + h + 10, w, h);
    }
}
void arrow(Canvas& c, const Rect& r, int dir) {
    c.strokeRoundRect(r.x + 1.5f, r.y + 1.5f, r.w - 3.0f, r.h - 3.0f, 16, 3, kInk);
    float cx = r.x + r.w / 2.0f, cy = r.y + r.h / 2.0f, s = 16;
    float p[6];
    switch (dir) {
        case 0: { float q[] = {cx - s, cy, cx + s * 0.8f, cy - s, cx + s * 0.8f, cy + s}; for (int i = 0; i < 6; i++) p[i] = q[i]; break; }
        case 1: { float q[] = {cx + s, cy, cx - s * 0.8f, cy - s, cx - s * 0.8f, cy + s}; for (int i = 0; i < 6; i++) p[i] = q[i]; break; }
        case 2: { float q[] = {cx, cy - s, cx - s, cy + s * 0.8f, cx + s, cy + s * 0.8f}; for (int i = 0; i < 6; i++) p[i] = q[i]; break; }
        default: { float q[] = {cx, cy + s, cx - s, cy - s * 0.8f, cx + s, cy - s * 0.8f}; for (int i = 0; i < 6; i++) p[i] = q[i]; break; }
    }
    c.fillPolygon(p, 3, kInk);
}
}  // namespace

const char* Game2048::meta() const {
    TextBuf<24> m;
    m.add("Score ").num(score_);
    copyText(meta_, sizeof meta_, m.c_str());
    return meta_;
}

void Game2048::newGame(uint32_t seed) {
    rng_.seed(seed);
    for (auto& v : v_) v = 0;
    score_ = 0;
    won_ = over_ = false;
    spawn();
    spawn();
}

void Game2048::spawn() {
    int free[16], n = 0;
    for (int i = 0; i < 16; i++) if (!v_[i]) free[n++] = i;
    if (n) v_[free[rng_.below(n)]] = rng_.below(10) ? 1 : 2;
}

bool Game2048::move(int dir) {
    bool moved = false;
    for (int line = 0; line < 4; line++) {
        int idx[4];
        for (int k = 0; k < 4; k++) {
            switch (dir) {
                case 0: idx[k] = line * 4 + k; break;
                case 1: idx[k] = line * 4 + 3 - k; break;
                case 2: idx[k] = k * 4 + line; break;
                default: idx[k] = (3 - k) * 4 + line; break;
            }
        }
        uint8_t out[4] = {};
        int n = 0;
        bool merged = false;
        for (int k = 0; k < 4; k++) {
            uint8_t t = v_[idx[k]];
            if (!t) continue;
            if (n && out[n - 1] == t && !merged) {
                out[n - 1]++;
                score_ += 1 << out[n - 1];
                if (out[n - 1] == 11) won_ = true;
                merged = true;
            } else {
                out[n++] = t;
                merged = false;
            }
        }
        for (int k = 0; k < 4; k++) {
            if (v_[idx[k]] != out[k]) moved = true;
            v_[idx[k]] = out[k];
        }
    }
    return moved;
}

bool Game2048::canMove() const {
    for (int i = 0; i < 16; i++) {
        if (!v_[i]) return true;
        if (i % 4 < 3 && v_[i] == v_[i + 1]) return true;
        if (i < 12 && v_[i] == v_[i + 4]) return true;
    }
    return false;
}

void Game2048::draw(Canvas& c) const {
    TextBuf<40> head;
    head.add("Score ").num(score_);
    if (won_) head.add(" · 2048!");
    if (over_) head.add(" · no moves left");
    drawHeader(c, head.c_str());
    for (int i = 0; i < 16; i++) {
        Rect r = tileRect(i);
        if (!v_[i]) { c.strokeRoundRect(r.x + 1.0f, r.y + 1.0f, r.w - 2.0f, r.h - 2.0f, 12, 2, kInk); continue; }
        bool dark = v_[i] >= 3;  // 8 and up: black tiles
        if (dark) c.fillRoundRect((float)r.x, (float)r.y, (float)r.w, (float)r.h, 12, kInk);
        else c.strokeRoundRect(r.x + 2.0f, r.y + 2.0f, r.w - 4.0f, r.h - 4.0f, 11, 4, kInk);
        TextBuf<8> t;
        t.num(1 << v_[i]);
        const Font& f = t.len <= 2 ? F38_7 : t.len == 3 ? F30_7 : F22_6;
        centred(c, r, f, t.c_str(), dark ? kPaper : kInk);
    }
    for (int d = 0; d < 4; d++) arrow(c, arrowRect(d), d);
}

bool Game2048::onEvent(Context& ctx, const InputEvent& e) {
    int dir = -1;
    if (e.action == Action::SwipeLeft) dir = 0;
    else if (e.action == Action::SwipeRight) dir = 1;
    else if (e.action == Action::Tap) {
        if (newButton().contains(e.x, e.y)) {
            newGame(rng_.next() ^ (uint32_t)score_);
            ctx.invalidate(Rect(0, 60, kScreenW, kScreenH - 60), "new game");
            return true;
        }
        for (int d = 0; d < 4; d++) if (arrowRect(d).contains(e.x, e.y)) dir = d;
    }
    if (dir < 0) return false;
    if (over_) return true;
    if (move(dir)) {
        spawn();
        if (!canMove()) over_ = true;
        ctx.invalidate(kBoard2048.unite(Rect(0, 60, kScreenW, 50)), "move");
    }
    return true;
}

}  // namespace relax
