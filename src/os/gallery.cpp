#include "gallery.h"
#include "../gen/fonts.h"

namespace relax {

namespace {
const Rect kScreen(0, 0, kScreenW, kScreenH);
// Thumbnail: the 480 x 800 design at 0.3 scale (144 x 240), centred in the card's picture area.
constexpr int kThumbW = 144, kThumbH = 240;
}  // namespace

void GalleryApp::open(Context& ctx, int i) {
    index_ = focus_ = i;
    full_ = true;
    ctx.invalidate(kScreen, "open design");
}

void GalleryApp::page(Context& ctx, int delta) {
    int n = itemCount();
    index_ = (index_ + delta + n) % n;
    focus_ = index_;
    ctx.invalidate(kScreen, delta > 0 ? "next design" : "previous design");
}

void GalleryApp::moveFocus(Context& ctx, int delta) {
    int n = itemCount() < 4 ? itemCount() : 4;
    int before = focus_;
    focus_ = (focus_ + delta + n) % n;
    ctx.invalidate(cardRect(before).unite(cardRect(focus_)), "move focus");
}

bool GalleryApp::onEvent(Context& ctx, const InputEvent& e) {
    if (!full_) {
        switch (e.action) {
            case Action::Tap:
                for (int i = 0; i < itemCount() && i < 4; i++)
                    if (cardRect(i).contains(e.x, e.y)) { open(ctx, i); return true; }
                return false;
            case Action::Next: moveFocus(ctx, +1); return true;
            case Action::Select: open(ctx, focus_); return true;
            default: return false;
        }
    }
    switch (e.action) {
        case Action::SwipeLeft:
        case Action::Next: page(ctx, +1); return true;
        case Action::SwipeRight: page(ctx, -1); return true;
        case Action::SwipeUp:
        case Action::Back:
            full_ = false;
            ctx.invalidate(kScreen, "back to the list");
            return true;
        default: return false;
    }
}

void GalleryApp::onMinute(Context& ctx) {
    if (full_) {
        if (itemShowsTime(index_)) ctx.invalidate(itemMinuteRegion(index_), "minute tick");
        return;
    }
    for (int i = 0; i < itemCount() && i < 4; i++)
        if (itemShowsTime(i)) ctx.invalidate(cardRect(i), "minute tick (thumbnail)");
}

void GalleryApp::draw(Canvas& c, Context& ctx) {
    if (full_) drawItem(c, index_, ctx.time());
    else drawList(c, ctx);
}

void GalleryApp::drawList(Canvas& c, Context& ctx) {
    c.text(F34_7, 28, 24 + F34_7.ascent, name(), kInk, -0.02f * 34);
    c.text(F15_4, 28, 24 + F34_7.lineHeight + 4 + F15_4.ascent, subtitle(), kDim);
    for (int i = 0; i < itemCount() && i < 4; i++) {
        Rect r = cardRect(i);
        bool focus = i == focus_;
        // The focused card (for the buttons) gets a 4 px border instead of 2.
        c.strokeRoundRect(r.x + 1.0f, r.y + 1.0f, r.w - 2.0f, r.h - 2.0f, 17, focus ? 4.0f : 2.0f, kInk);
        drawThumbnail(c, ctx, i, Rect(r.x + (r.w - kThumbW) / 2, r.y + 14, kThumbW, kThumbH));
        int base = r.y + 14 + kThumbH + 10 + F17_6.ascent;
        c.text(F17_6, r.x + 14, base, itemName(i), kInk);
        const char* meta = itemMeta(i);
        int mw = Canvas::measure(F13_4, meta);
        c.text(F13_4, r.right() - 14 - mw, base, meta, kDim);
    }
}

// Draw the design full size into the scratch buffer, then shrink it 0.3x with an ordered 4x4 dither
// to black and white, so the thumbnail survives the panel's fast black-and-white refresh.
void GalleryApp::drawThumbnail(Canvas& c, Context& ctx, int i, const Rect& box) {
    Canvas& s = ctx.scratch();
    s.clear(kPaper);
    drawItem(s, i, ctx.time());
    static const uint8_t bayer[16] = {0, 8, 2, 10, 12, 4, 14, 6, 3, 11, 1, 9, 15, 7, 13, 5};
    for (int ty = 0; ty < box.h; ty++)
        for (int tx = 0; tx < box.w; tx++) {
            int sx0 = tx * kScreenW / box.w, sx1 = (tx + 1) * kScreenW / box.w;
            int sy0 = ty * kScreenH / box.h, sy1 = (ty + 1) * kScreenH / box.h;
            int sum = 0, n = 0;
            for (int y = sy0; y < sy1; y++)
                for (int x = sx0; x < sx1; x++) { sum += s.get(x, y); n++; }
            int avg = n ? sum / n : 255;
            int threshold = bayer[(ty & 3) * 4 + (tx & 3)] * 16 + 8;
            c.plot(box.x + tx, box.y + ty, avg < threshold ? kInk : kPaper);
        }
    c.strokeRoundRect(box.x - 0.5f, box.y - 0.5f, box.w + 1.0f, box.h + 1.0f, 10, 1.5f, kSoft);
}

}  // namespace relax
