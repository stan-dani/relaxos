#include "tatham_game.h"
#include "../ui.h"
#include "../../core/store.h"
#include "../../core/text.h"
#include "../../gen/fonts.h"

namespace relax {

namespace {
TathamGame* gPz[PZ_COUNT] = {};
constexpr int kAreaTop = 122;

// Bold interface fonts by size, for the puzzles' numbers and letters.
const Font* fontFor(int size) {
    static const Font* const kFonts[] = {&F13_6, &F15_6, &F17_6, &F18_6, &F22_6, &F26_5, &F30_7, &F34_7, &F38_7};
    const Font* best = kFonts[0];
    for (const Font* f : kFonts) if (f->size <= size) best = f;
    return best;
}
}  // namespace

TathamGame::TathamGame(int id, const char* title, const char* params, const char* tapLabel, const char* markLabel)
    : id_(id), title_(title), params_(params), tapLabel_(tapLabel), markLabel_(markLabel) {
    gPz[id] = this;
}

const char* TathamGame::meta() const {
    TextBuf<24> m;
    int s = started_ ? pz_status(id_) : 0;
    m.add(!started_ ? "New" : s > 0 ? "Solved" : s < 0 ? "Lost" : "Playing");
    copyText(meta_, sizeof meta_, m.c_str());
    return meta_;
}

Rect TathamGame::area() const {
    int maxH = markLabel_ ? 676 - 16 - kAreaTop : 572 - 12 - kAreaTop;
    return Rect((kScreenW - w_) / 2, kAreaTop + (maxH - h_) / 2, w_, h_);
}
Rect TathamGame::padRect(int k) const { return Rect(28 + (k % 5) * 86, 584 + (k / 5) * 92, 80, 80); }
Rect TathamGame::modeRect(int k) const { return Rect(28 + k * 216, 676, 208, 72); }

void TathamGame::newGame(uint32_t seed) {
    pz_seed(seed);
    if (started_) {
        pz_new_game(id_);
        off_.clear(kPaper);
        pz_force_redraw(id_);
        dirty_ = Rect();
    }
    fromX_ = fromY_ = -1;
}

void TathamGame::start() {
    int maxW = kScreenW - 32, maxH = markLabel_ ? 676 - 16 - kAreaTop : 572 - 12 - kAreaTop;
    int w = 0, h = 0;
    pz_start(id_, params_, maxW, maxH, &w, &h);
    if (!px_) px_ = static_cast<uint8_t*>(pz_alloc(maxW * maxH));
    w_ = w; h_ = h;
    off_ = Canvas(px_, w_, h_);
    off_.clear(kPaper);
    // The puzzle's colours in black and white: dark = black, light = white, the greys between =
    // stripes (3 px, so the panel shows them cleanly).
    const float* rgb = nullptr;
    int n = pz_colours(id_, &rgb);
    for (int i = 0; i < n && i < kMaxColours; i++) {
        float l = 0.3f * rgb[3 * i] + 0.59f * rgb[3 * i + 1] + 0.11f * rgb[3 * i + 2];
        tones_[i] = l < 0.45f ? kBlack : l > 0.78f ? kWhite : kStripes;
    }
    // Per puzzle, where the plain rule loses meaning (the colour numbers are each puzzle's COL_*).
    auto set = [&](int i, Tone t) { if (i < kMaxColours) tones_[i] = t; };
    switch (id_) {
        case PZ_MINES:    // covered squares black with white flags, opened ones white
            set(0, kBlack); set(1, kWhite); set(17, kWhite); set(18, kWhite); set(19, kWhite);
            set(20, kWhite); set(21, kBlack); set(22, kBlack); set(24, kWhite);
            break;
        case PZ_SOLO:     // the selected square striped
            set(1, kWhite); set(5, kStripes);
            break;
        case PZ_LIGHTUP:  // lit squares striped, unlit white
            set(1, kBlack); set(4, kStripes); set(6, kBlack);
            break;
        case PZ_BRIDGES:  // white water, black islands' edges
            set(0, kWhite); set(2, kWhite); set(3, kBlack);
            break;
        case PZ_NET:      // powered wires striped, the rest black
            set(2, kBlack); set(4, kBlack); set(5, kStripes);
            break;
        default: break;
    }
    started_ = true;
    pz_force_redraw(id_);
    dirty_ = Rect();
}

void TathamGame::fill(const Rect& r0, Tone t) {
    Rect r = r0.intersect(off_.clip());
    if (r.w <= 0 || r.h <= 0) return;
    if (t != kStripes) { off_.fillRect(r, t == kBlack ? kInk : kPaper); return; }
    uint8_t* p = off_.pixels();
    for (int y = r.y; y < r.bottom(); y++)
        for (int x = r.x; x < r.right(); x++) p[y * w_ + x] = ((x + y) & 7) < 3 ? kInk : kPaper;
}

void TathamGame::fill_span(int y, int x0, int x1, Tone t) { fill(Rect(x0, y, x1 - x0, 1), t); }

void TathamGame::rect(int x, int y, int w, int h, int colour) { fill(Rect(x, y, w, h), tone(colour)); }

void TathamGame::line(float x1, float y1, float x2, float y2, float width, int colour) {
    uint8_t c = ink(colour);
    float wd = width < 2 ? 2 : width;  // no 1 px lines on the panel
    off_.line(x1 + 0.5f, y1 + 0.5f, x2 + 0.5f, y2 + 0.5f, wd, c);
}

void TathamGame::polygon(const int* xy, int n, int fill, int outline) {
    if (n < 2) return;
    if (fill >= 0) {
        // Scanline fill at pixel centres (even-odd), so a striped colour stays striped.
        int y0 = h_, y1 = 0;
        for (int i = 0; i < n; i++) { int y = xy[2 * i + 1]; if (y < y0) y0 = y; if (y > y1) y1 = y; }
        Rect cl = off_.clip();
        if (y0 < cl.y) y0 = cl.y;
        if (y1 > cl.bottom() - 1) y1 = cl.bottom() - 1;
        Tone t = tone(fill);
        for (int y = y0; y <= y1; y++) {
            float cy = y + 0.5f, xs[32];
            int k = 0;
            for (int i = 0; i < n && k < 32; i++) {
                int j = (i + 1) % n;
                float ax = xy[2 * i], ay = xy[2 * i + 1], bx = xy[2 * j], by = xy[2 * j + 1];
                if ((ay <= cy && by > cy) || (by <= cy && ay > cy)) xs[k++] = ax + (cy - ay) * (bx - ax) / (by - ay);
            }
            for (int a = 1; a < k; a++) for (int b = a; b > 0 && xs[b] < xs[b - 1]; b--) { float tmp = xs[b]; xs[b] = xs[b - 1]; xs[b - 1] = tmp; }
            for (int a = 0; a + 1 < k; a += 2) {
                int xa = (int)(xs[a] + 0.5f), xb = (int)(xs[a + 1] + 0.5f);
                if (xb > xa) fill_span(y, xa, xb, t);
            }
        }
    }
    if (outline >= 0)
        for (int i = 0; i < n; i++) {
            int j = (i + 1) % n;
            line((float)xy[2 * i], (float)xy[2 * i + 1], (float)xy[2 * j], (float)xy[2 * j + 1], 2, outline);
        }
}

void TathamGame::circle(int cx, int cy, int r, int fill, int outline) {
    if (fill >= 0) off_.disc(cx + 0.5f, cy + 0.5f, (float)r, ink(fill));
    if (outline >= 0) off_.ring(cx + 0.5f, cy + 0.5f, (float)r - 1, 2, ink(outline));
}

void TathamGame::text(int x, int y, int size, int align, int colour, const char* s) {
    const Font& f = *fontFor(size);
    int w = Canvas::measure(f, s);
    if (align & PZ_ALIGN_HCENTRE) x -= w / 2;
    else if (align & PZ_ALIGN_HRIGHT) x -= w;
    int base = y;
    if (align & PZ_ALIGN_VCENTRE) {  // centre on the digits' height
        const Glyph* g = f.find('8');
        base = g ? y - (g->top + g->h / 2) : y + f.ascent / 3;
    }
    off_.text(f, x, base, s, ink(colour));
}

void TathamGame::status(const char* s) {
    if (s[0] == '[') {  // drop a running clock ("[0:42] Marked: 0 / 10"): it would redraw every second
        const char* e = s;
        while (*e && *e != ']') e++;
        if (*e) s = e + 1;
        while (*s == ' ') s++;
    }
    copyText(status_, sizeof status_, s);
}

void TathamGame::blit(uint8_t* buf, int x, int y, int w, int h, bool save) {
    for (int j = 0; j < h; j++)
        for (int i = 0; i < w; i++) {
            int px = x + i, py = y + j;
            if (px < 0 || py < 0 || px >= w_ || py >= h_) continue;
            if (save) buf[j * w + i] = px_[py * w_ + px];
            else px_[py * w_ + px] = buf[j * w + i];
        }
}

void TathamGame::draw(Canvas& c) const {
    TathamGame* self = const_cast<TathamGame*>(this);
    // Header: the puzzle's status line (or its name), Undo, New game.
    TextBuf<48> head;
    int s = started_ ? pz_status(id_) : 0;
    if (s > 0) head.add("Solved! well done");
    else if (s < 0) head.add("Lost · try again");
    else head.add(status_[0] ? status_ : title_);
    if (head.len > 22) { head.len = 22; head.buf[22] = 0; }
    caption(c, kMargin, kHeaderBaseline, head.c_str());
    button(c, undoRect(), "Undo", false);
    button(c, newButton(), "New game", false);
    if (!started_) {  // not generated yet: the list thumbnail, or the moment before the first tap
        Rect a((kScreenW - 360) / 2, 200, 360, 300);
        c.strokeRoundRect(a.x + 2.0f, a.y + 2.0f, a.w - 4.0f, a.h - 4.0f, 20, 4, kInk);
        textCentre(c, F38_7, kScreenW / 2, a.y + 150, title_, kInk);
        textCentre(c, F22_6, kScreenW / 2, a.y + 200, "Tap to start", kInk);
    } else {
        // The puzzle's picture, inside the canvas's clip.
        Rect a = area();
        Rect r = a.intersect(c.clip());
        uint8_t* dst = c.pixels();
        for (int y = r.y; y < r.bottom(); y++) {
            const uint8_t* src = self->px_ + (y - a.y) * w_ + (r.x - a.x);
            uint8_t* d = dst + y * c.width() + r.x;
            for (int x = 0; x < r.w; x++) d[x] = src[x];
        }
    }
    if (markLabel_) {
        button(c, modeRect(0), tapLabel_, !mark_);
        button(c, modeRect(1), markLabel_, mark_);
    } else {
        for (int k = 0; k < 10; k++) {
            char t[2] = {(char)('1' + k), 0};
            button(c, padRect(k), k < 9 ? t : "×", false, true);
        }
    }
}

void TathamGame::afterInput(Context& ctx) {
    pz_redraw(id_);  // the midend has mostly drawn already, inside the key call
    Rect a = area();
    if (dirty_.w > 0) ctx.invalidate(Rect(a.x + dirty_.x, a.y + dirty_.y, dirty_.w, dirty_.h), "puzzle move");
    ctx.invalidate(Rect(0, 60, kScreenW - 28 - 150 - 10 - 110 - 10, 52), "puzzle status");
}

bool TathamGame::onEvent(Context& ctx, const InputEvent& e) {
    if (e.action != Action::Tap) return false;
    dirty_ = Rect();  // collects what the puzzle redraws from here on
    const Rect all(0, 60, kScreenW, kScreenH - 60);
    if (!started_) {
        start();
        ctx.invalidate(all, "start puzzle");
        return true;
    }
    if (newButton().contains(e.x, e.y)) {
        pz_new_game(id_);
        off_.clear(kPaper);
        pz_force_redraw(id_);
        fromX_ = fromY_ = -1;
        ctx.invalidate(all, "new game");
        return true;
    }
    if (undoRect().contains(e.x, e.y)) {
        pz_undo(id_);
        afterInput(ctx);
        return true;
    }
    if (markLabel_) {
        for (int k = 0; k < 2; k++)
            if (modeRect(k).contains(e.x, e.y)) {
                mark_ = k == 1;
                ctx.invalidate(modeRect(0).unite(modeRect(1)), "tap mode");
                return true;
            }
    } else {
        for (int k = 0; k < 10; k++)
            if (padRect(k).contains(e.x, e.y)) {
                pz_key(id_, k < 9 ? '1' + k : '\b');
                afterInput(ctx);
                return true;
            }
    }
    Rect a = area();
    if (!a.contains(e.x, e.y)) return false;
    int x = e.x - a.x, y = e.y - a.y;
    if (id_ == PZ_BRIDGES) {
        // A bridge is a drag from island to island: tap the first island, then the second.
        if (fromX_ < 0) {
            pz_mouse(id_, x, y, PZ_PRESS, mark_);
            fromX_ = x; fromY_ = y;
        } else {
            pz_mouse(id_, x, y, PZ_DRAG, mark_);
            pz_mouse(id_, x, y, PZ_RELEASE, mark_);
            fromX_ = fromY_ = -1;
        }
    } else {
        pz_tap(id_, x, y, mark_);
    }
    afterInput(ctx);
    return true;
}

}  // namespace relax

// ---- The puzzle's drawing calls (pz_api.h) ----
using relax::gPz;
extern "C" {
void rpz_rect(int g, int x, int y, int w, int h, int colour) { gPz[g]->rect(x, y, w, h, colour); }
void rpz_line(int g, float x1, float y1, float x2, float y2, float width, int colour) { gPz[g]->line(x1, y1, x2, y2, width, colour); }
void rpz_polygon(int g, const int* coords, int n, int fill, int outline) { gPz[g]->polygon(coords, n, fill, outline); }
void rpz_circle(int g, int cx, int cy, int r, int fill, int outline) { gPz[g]->circle(cx, cy, r, fill, outline); }
void rpz_text(int g, int x, int y, int size, int align, int colour, const char* text) { gPz[g]->text(x, y, size, align, colour, text); }
void rpz_update(int g, int x, int y, int w, int h) { gPz[g]->update(x, y, w, h); }
void rpz_clip(int g, int x, int y, int w, int h) { gPz[g]->clip(x, y, w, h); }
void rpz_unclip(int g) { gPz[g]->unclip(); }
void rpz_status_bar(int g, const char* text) { gPz[g]->status(text); }
void rpz_blit(int g, void* buf, int x, int y, int w, int h, int save) { gPz[g]->blit(static_cast<uint8_t*>(buf), x, y, w, h, save != 0); }
}
