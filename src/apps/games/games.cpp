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

// ---------------------------------------------------------------- Minesweeper
namespace {
constexpr int kMineX = (kScreenW - Minesweeper::kCols * Minesweeper::kCell) / 2, kMineY = 124;
Rect modeRect(int k) { return Rect(28 + k * 216, 676, 208, 72); }  // 0 dig, 1 flag
}

Rect Minesweeper::cellRect(int i) { return Rect(kMineX + (i % kCols) * kCell, kMineY + (i / kCols) * kCell, kCell, kCell); }

const char* Minesweeper::meta() const {
    TextBuf<24> m;
    if (won_) m.add("Cleared");
    else if (lost_) m.add("Boom");
    else m.num(kMines).add(" mines");
    copyText(meta_, sizeof meta_, m.c_str());
    return meta_;
}

void Minesweeper::newGame(uint32_t seed) {
    rng_.seed(seed);
    for (int i = 0; i < kCols * kRows; i++) mine_[i] = open_[i] = flag_[i] = false;
    placed_ = lost_ = won_ = flagMode_ = false;
    boom_ = -1;
}

// Mines go in after the first tap, never on or next to it: the first tap always opens an area.
void Minesweeper::placeMines(int safe) {
    int sx = safe % kCols, sy = safe / kCols, n = 0;
    while (n < kMines) {
        int i = rng_.below(kCols * kRows), x = i % kCols, y = i / kCols;
        if (mine_[i] || (x - sx <= 1 && sx - x <= 1 && y - sy <= 1 && sy - y <= 1)) continue;
        mine_[i] = true;
        n++;
    }
    placed_ = true;
}

int Minesweeper::around(int i) const {
    int x = i % kCols, y = i / kCols, n = 0;
    for (int dy = -1; dy <= 1; dy++)
        for (int dx = -1; dx <= 1; dx++) {
            int nx = x + dx, ny = y + dy;
            if ((dx || dy) && nx >= 0 && nx < kCols && ny >= 0 && ny < kRows && mine_[ny * kCols + nx]) n++;
        }
    return n;
}

void Minesweeper::reveal(int start) {
    int stack[kCols * kRows], top = 0;
    stack[top++] = start;
    while (top) {
        int i = stack[--top];
        if (open_[i] || flag_[i]) continue;
        open_[i] = true;
        if (around(i)) continue;
        int x = i % kCols, y = i / kCols;
        for (int dy = -1; dy <= 1; dy++)
            for (int dx = -1; dx <= 1; dx++) {
                int nx = x + dx, ny = y + dy;
                if (nx >= 0 && nx < kCols && ny >= 0 && ny < kRows && !open_[ny * kCols + nx] && top < kCols * kRows)
                    stack[top++] = ny * kCols + nx;
            }
    }
}

void Minesweeper::draw(Canvas& c) const {
    int flags = 0;
    for (int i = 0; i < kCols * kRows; i++) flags += flag_[i];
    TextBuf<40> head;
    if (won_) head.add("Cleared! well done");
    else if (lost_) head.add("Boom · try again");
    else head.num(kMines - flags).add(" mines left");
    drawHeader(c, head.c_str());
    for (int i = 0; i < kCols * kRows; i++) {
        Rect r = cellRect(i);
        Rect in(r.x + 3, r.y + 3, r.w - 6, r.h - 6);
        bool showMine = mine_[i] && (lost_ || won_);
        if (!open_[i] && !showMine) {
            c.fillRoundRect((float)in.x, (float)in.y, (float)in.w, (float)in.h, 8, kInk);
            if (flag_[i]) {  // a white flag
                float fx = in.x + in.w * 0.38f, fy = in.y + in.h * 0.22f;
                c.fillRect(Rect((int)fx, (int)fy, 4, (int)(in.h * 0.58f)), kPaper);
                const float tri[] = {fx + 4, fy, fx + 4 + in.w * 0.34f, fy + in.h * 0.16f, fx + 4, fy + in.h * 0.32f};
                c.fillPolygon(tri, 3, kPaper);
            }
            continue;
        }
        c.strokeRoundRect(in.x + 1.0f, in.y + 1.0f, in.w - 2.0f, in.h - 2.0f, 7, 2, kInk);
        if (mine_[i]) {
            if (i == boom_) c.fillRoundRect((float)in.x, (float)in.y, (float)in.w, (float)in.h, 8, kInk);
            c.disc(in.x + in.w / 2.0f, in.y + in.h / 2.0f, in.w * 0.22f, i == boom_ ? kPaper : kInk);
            continue;
        }
        int n = around(i);
        if (n) {
            char t[2] = {(char)('0' + n), 0};
            centred(c, in, F30_7, t, kInk);
        }
    }
    button(c, modeRect(0), "Dig", !flagMode_);
    button(c, modeRect(1), "Flag", flagMode_);
}

bool Minesweeper::onEvent(Context& ctx, const InputEvent& e) {
    const Rect board(kMineX, kMineY, kCols * kCell, kRows * kCell);
    const Rect header(0, 60, kScreenW, 52);
    if (e.action == Action::Select) {  // button 1 switches between dig and flag
        flagMode_ = !flagMode_;
        ctx.invalidate(modeRect(0).unite(modeRect(1)), "flag mode");
        return true;
    }
    if (e.action != Action::Tap) return false;
    if (newButton().contains(e.x, e.y)) {
        newGame(rng_.next());
        ctx.invalidate(Rect(0, 60, kScreenW, kScreenH - 60), "new game");
        return true;
    }
    for (int k = 0; k < 2; k++)
        if (modeRect(k).contains(e.x, e.y)) {
            flagMode_ = k == 1;
            ctx.invalidate(modeRect(0).unite(modeRect(1)), "flag mode");
            return true;
        }
    if (!board.contains(e.x, e.y)) return false;
    if (lost_ || won_) return true;
    int i = (e.y - kMineY) / kCell * kCols + (e.x - kMineX) / kCell;
    if (open_[i]) return true;
    if (flagMode_) {
        flag_[i] = !flag_[i];
        ctx.invalidate(cellRect(i).unite(header), "flag");
        return true;
    }
    if (flag_[i]) return true;
    if (!placed_) placeMines(i);
    if (mine_[i]) {
        lost_ = true;
        boom_ = i;
    } else {
        reveal(i);
        int closed = 0;
        for (int k = 0; k < kCols * kRows; k++) closed += !open_[k];
        if (closed == kMines) won_ = true;
    }
    ctx.invalidate(board.unite(header), "dig");
    return true;
}

// ---------------------------------------------------------------- Sudoku
namespace {
constexpr int kSudX = (kScreenW - 9 * Sudoku::kCell) / 2, kSudY = 124;

int candidates(const uint8_t* g, int i) {  // bit d set: digit d is allowed
    int r = i / 9, c = i % 9, used = 0;
    for (int k = 0; k < 9; k++) {
        used |= 1 << g[r * 9 + k];
        used |= 1 << g[k * 9 + c];
        used |= 1 << g[(r / 3 * 3 + k / 3) * 9 + c / 3 * 3 + k % 3];
    }
    return ~used & 0x3FE;
}

int bits(int m) { int n = 0; while (m) { n += m & 1; m >>= 1; } return n; }

// Counts solutions up to `limit` (the emptiest-first search keeps it quick).
int countSolutions(uint8_t* g, int limit) {
    int best = -1, bestMask = 0, bestN = 10;
    for (int i = 0; i < 81; i++) {
        if (g[i]) continue;
        int m = candidates(g, i), n = bits(m);
        if (n == 0) return 0;
        if (n < bestN) { best = i; bestMask = m; bestN = n; }
    }
    if (best < 0) return 1;
    int found = 0;
    for (int d = 1; d <= 9 && found < limit; d++) {
        if (!(bestMask & (1 << d))) continue;
        g[best] = (uint8_t)d;
        found += countSolutions(g, limit - found);
        g[best] = 0;
    }
    return found;
}

bool fill(uint8_t* g, Rng& rng) {
    int i = 0;
    while (i < 81 && g[i]) i++;
    if (i == 81) return true;
    int m = candidates(g, i);
    uint8_t order[9];  // small: this recurses up to 81 deep
    for (int k = 0; k < 9; k++) order[k] = (uint8_t)(k + 1);
    for (int k = 8; k > 0; k--) { int j = rng.below(k + 1); uint8_t t = order[k]; order[k] = order[j]; order[j] = t; }
    for (int k = 0; k < 9; k++) {
        if (!(m & (1 << order[k]))) continue;
        g[i] = (uint8_t)order[k];
        if (fill(g, rng)) return true;
    }
    g[i] = 0;
    return false;
}
}  // namespace

Rect Sudoku::cellRect(int i) { return Rect(kSudX + (i % 9) * kCell, kSudY + (i / 9) * kCell, kCell, kCell); }
Rect Sudoku::padRect(int k) {
    int row = k / 5, col = k % 5;
    return Rect(28 + col * 86, 566 + row * 92, 80, 80);
}

const char* Sudoku::meta() const {
    int filled = 0;
    for (int i = 0; i < 81; i++) filled += value_[i] != 0;
    TextBuf<24> m;
    if (solved()) m.add("Solved");
    else m.num(81 - filled).add(" to go");
    copyText(meta_, sizeof meta_, m.c_str());
    return meta_;
}

void Sudoku::newGame(uint32_t seed) {
    rng_.seed(seed);
    uint8_t g[81] = {};
    fill(g, rng_);
    // Take digits away in a random order while the puzzle keeps exactly one solution.
    int order[81];
    for (int i = 0; i < 81; i++) order[i] = i;
    for (int k = 80; k > 0; k--) { int j = rng_.below(k + 1), t = order[k]; order[k] = order[j]; order[j] = t; }
    int removed = 0;
    for (int k = 0; k < 81 && removed < 50; k++) {
        int i = order[k];
        uint8_t keep = g[i];
        g[i] = 0;
        uint8_t copy[81];
        for (int j = 0; j < 81; j++) copy[j] = g[j];
        if (countSolutions(copy, 2) != 1) g[i] = keep;
        else removed++;
    }
    for (int i = 0; i < 81; i++) given_[i] = value_[i] = g[i];
    sel_ = -1;
}

bool Sudoku::conflict(int i) const {
    uint8_t v = value_[i];
    if (!v) return false;
    int r = i / 9, c = i % 9;
    for (int k = 0; k < 9; k++) {
        int a = r * 9 + k, b = k * 9 + c, x = (r / 3 * 3 + k / 3) * 9 + c / 3 * 3 + k % 3;
        if ((a != i && value_[a] == v) || (b != i && value_[b] == v) || (x != i && value_[x] == v)) return true;
    }
    return false;
}

bool Sudoku::solved() const {
    for (int i = 0; i < 81; i++) if (!value_[i] || conflict(i)) return false;
    return true;
}

void Sudoku::draw(Canvas& c) const {
    drawHeader(c, solved() ? "Solved! well done" : "Tap a square, then a number");
    for (int i = 0; i < 81; i++) {
        Rect r = cellRect(i);
        bool on = i == sel_;
        if (on) c.fillRect(Rect(r.x + 2, r.y + 2, r.w - 3, r.h - 3), kInk);
        if (!value_[i]) continue;
        char t[2] = {(char)('0' + value_[i]), 0};
        uint8_t col = on ? kPaper : kInk;
        centred(c, r, given_[i] ? F30_7 : F28_4, t, col);
        if (!given_[i] && conflict(i)) c.fillRect(Rect(r.x + 12, r.bottom() - 8, r.w - 24, 3), col);  // clashes
    }
    for (int k = 0; k <= 9; k++) {  // grid: 2 px lines, 4 px around the boxes
        int w = k % 3 ? 2 : 4;
        c.fillRect(Rect(kSudX + k * kCell - w / 2, kSudY - 2, w, 9 * kCell + 4), kInk);
        c.fillRect(Rect(kSudX - 2, kSudY + k * kCell - w / 2, 9 * kCell + 4, w), kInk);
    }
    for (int k = 0; k < 10; k++) {
        char t[2] = {(char)('1' + k), 0};
        button(c, padRect(k), k < 9 ? t : "×", false, true);
    }
}

bool Sudoku::onEvent(Context& ctx, const InputEvent& e) {
    const Rect board(kSudX - 3, kSudY - 3, 9 * kCell + 6, 9 * kCell + 6);
    const Rect header(0, 60, kScreenW, 52);
    if (e.action != Action::Tap) return false;
    if (newButton().contains(e.x, e.y)) {
        newGame(rng_.next());
        ctx.invalidate(Rect(0, 60, kScreenW, kScreenH - 60), "new game");
        return true;
    }
    if (board.contains(e.x, e.y)) {
        int cx = (e.x - kSudX) / kCell, cy = (e.y - kSudY) / kCell;
        if (cx < 0 || cx > 8 || cy < 0 || cy > 8) return true;
        int i = cy * 9 + cx;
        if (given_[i]) return true;
        Rect dirty = cellRect(i);
        if (sel_ >= 0) dirty = dirty.unite(cellRect(sel_));
        sel_ = sel_ == i ? -1 : i;
        ctx.invalidate(Rect(dirty.x - 3, dirty.y - 3, dirty.w + 6, dirty.h + 6), "select square");
        return true;
    }
    for (int k = 0; k < 10; k++) {
        if (!padRect(k).contains(e.x, e.y)) continue;
        if (sel_ < 0) return true;
        value_[sel_] = k < 9 ? (uint8_t)(k + 1) : 0;
        // A digit can change clash marks anywhere in its row, column and box: redraw the board.
        ctx.invalidate(board.unite(header), "enter digit");
        return true;
    }
    return false;
}

}  // namespace relax
