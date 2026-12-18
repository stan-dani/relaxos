#include "gallery.h"
#include "../gen/fonts.h"

namespace relax {

namespace {
const Rect kScreen(0, 0, kScreenW, kScreenH);
// A card's area to redraw: its border stroke reaches a little past the card rect.
Rect cardArea(int slot) {
    Rect r = GalleryApp::cardRect(slot);
    return Rect(r.x - 4, r.y - 4, r.w + 8, r.h + 8);
}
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
    int n = itemCount();
    if (n <= 0) return;
    int before = focus_;
    focus_ = (focus_ + delta + n) % n;
    if (before / 4 != focus_ / 4) ctx.invalidate(kScreen, "next list page");
    else ctx.invalidate(cardArea(before % 4).unite(cardArea(focus_ % 4)), "move focus");
}

void GalleryApp::listPage(Context& ctx, int delta) {
    int pages = (itemCount() + 3) / 4;
    if (pages <= 1) return;
    focus_ = ((focus_ / 4 + delta + pages) % pages) * 4;
    ctx.invalidate(kScreen, delta > 0 ? "next list page" : "previous list page");
}

void GalleryApp::clampToCount() {
    int n = itemCount();
    if (n <= 0) { full_ = false; index_ = focus_ = 0; return; }
    if (index_ >= n) index_ = n - 1;
    if (focus_ >= n) focus_ = n - 1;
}

bool GalleryApp::onEvent(Context& ctx, const InputEvent& e) {
    clampToCount();
    if (itemCount() <= 0) return false;
    if (!full_) {
        switch (e.action) {
            case Action::Tap:
                for (int i = 0; i < pageItems(); i++)
                    if (cardRect(i).contains(e.x, e.y)) { open(ctx, pageStart() + i); return true; }
                return false;
            case Action::Next: moveFocus(ctx, +1); return true;
            case Action::SwipeLeft: listPage(ctx, +1); return true;
            case Action::SwipeRight: listPage(ctx, -1); return true;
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
        default: return onFullEvent(ctx, e);
    }
}

void GalleryApp::onMinute(Context& ctx) {
    clampToCount();
    if (full_) {
        if (itemShowsTime(index_)) ctx.invalidate(itemMinuteRegion(index_), "minute tick");
        return;
    }
    for (int i = 0; i < pageItems(); i++)
        if (itemShowsTime(pageStart() + i)) ctx.invalidate(cardArea(i), "minute tick (thumbnail)");
}

void GalleryApp::draw(Canvas& c, Context& ctx) {
    clampToCount();
    if (full_) drawItem(c, index_, ctx.time());
    else drawList(c, ctx);
}

void GalleryApp::drawList(Canvas& c, Context& ctx) {
    c.text(F34_7, 28, 24 + F34_7.ascent, name(), kInk, -0.02f * 34);
    c.text(F15_4, 28, 24 + F34_7.lineHeight + 4 + F15_4.ascent, subtitle(), kDim);
    if (itemCount() <= 0) {
        c.textWrapped(F22_6, 28, 180, kScreenW - 56, 32, emptyText(), kInk, 6);
        return;
    }
    int start = pageStart();
    for (int slot = 0; slot < pageItems(); slot++) {
        int i = start + slot;
        Rect r = cardRect(slot);
        if (cardArea(slot).intersect(c.clip()).empty()) continue;  // not being redrawn: skip the costly thumbnail
        bool focus = i == focus_;
        // The focused card (for the buttons) gets a 4 px border instead of 2.
        c.strokeRoundRect(r.x + 1.0f, r.y + 1.0f, r.w - 2.0f, r.h - 2.0f, 17, focus ? 4.0f : 2.0f, kInk);
        drawThumbnail(c, ctx, i, Rect(r.x + (r.w - kThumbW) / 2, r.y + 14, kThumbW, kThumbH));
        int base = r.y + 14 + kThumbH + 10 + F17_6.ascent;
        const char* meta = itemMeta(i);
        int mw = Canvas::measure(F13_4, meta);
        // A long name (a book title) is cut with "…" so it never runs into the meta text.
        int room = r.w - 28 - (mw ? mw + 10 : 0);
        const char* name = itemName(i);
        char cut[64];
        if (Canvas::measure(F17_6, name) > room) {
            int n = 0;
            while (name[n] && n < 56) { cut[n] = name[n]; n++; }
            cut[n] = 0;
            while (n > 0) {
                do { n--; } while (n > 0 && ((unsigned char)cut[n] & 0xC0) == 0x80);  // whole characters
                while (n > 0 && cut[n - 1] == ' ') n--;
                cut[n] = 0;
                char t[64];
                int k = 0;
                for (; k < n; k++) t[k] = cut[k];
                t[k++] = '\xE2'; t[k++] = '\x80'; t[k++] = '\xA6'; t[k] = 0;  // …
                if (Canvas::measure(F17_6, t) <= room) { for (int j = 0; j <= k; j++) cut[j] = t[j]; break; }
            }
            name = cut;
        }
        c.text(F17_6, r.x + 14, base, name, kInk);
        c.text(F13_4, r.right() - 14 - mw, base, meta, kDim);
    }
    int pages = (itemCount() + 3) / 4;
    if (pages > 1) {  // "Page 1 of 2 · swipe for more"
        char buf[40];
        int k = 0;
        const char* a = "Page ";
        while (*a) buf[k++] = *a++;
        buf[k++] = (char)('0' + start / 4 + 1);
        a = " of ";
        while (*a) buf[k++] = *a++;
        buf[k++] = (char)('0' + (pages > 9 ? 9 : pages));
        a = " · swipe for more";
        while (*a) buf[k++] = *a++;
        buf[k] = 0;
        c.text(F15_4, 28, 776, buf, kInk);
    }
}

void GalleryApp::openItem(Context& ctx, int i) {
    (void)ctx;
    if (i < 0 || i >= itemCount()) return;
    focus_ = index_ = i;
    full_ = true;
}

void GalleryApp::drawFilled(Canvas& c, Context& ctx, int i, const Rect& box) {
    Canvas& s = ctx.scratch();
    s.clear(kPaper);
    drawItem(s, i, ctx.time());
    // The part of the full picture with the box's shape, centred.
    int sw = kScreenW, sh = kScreenW * box.h / (box.w > 0 ? box.w : 1);
    if (sh > kScreenH) { sh = kScreenH; sw = kScreenH * box.w / (box.h > 0 ? box.h : 1); }
    int sx = (kScreenW - sw) / 2, sy = (kScreenH - sh) / 2;
    Rect clip = box.intersect(c.clip());
    for (int y = clip.y; y < clip.bottom(); y++)
        for (int x = clip.x; x < clip.right(); x++) {
            int px = sx + (x - box.x) * sw / box.w, py = sy + (y - box.y) * sh / box.h;
            c.plot(x, y, s.get(px, py) < 128 ? kInk : kPaper);
        }
}

// Draw the design full size into the scratch buffer, then shrink it 0.3x to black and white with a
// plain threshold. No dither and no dotted border: isolated single pixels made the Sticky's panel
// show thin vertical streaks above and below the thumbnails (phase 1 test on the device).
void GalleryApp::drawThumbnail(Canvas& c, Context& ctx, int i, const Rect& box) {
    Canvas& s = ctx.scratch();
    s.clear(kPaper);
    drawItem(s, i, ctx.time());
    for (int ty = 0; ty < box.h; ty++)
        for (int tx = 0; tx < box.w; tx++) {
            int sx0 = tx * kScreenW / box.w, sx1 = (tx + 1) * kScreenW / box.w;
            int sy0 = ty * kScreenH / box.h, sy1 = (ty + 1) * kScreenH / box.h;
            int sum = 0, n = 0;
            for (int y = sy0; y < sy1; y++)
                for (int x = sx0; x < sx1; x++) { sum += s.get(x, y); n++; }
            int avg = n ? sum / n : 255;
            c.plot(box.x + tx, box.y + ty, avg < 170 ? kInk : kPaper);
        }
    // Remove lone black pixels (no black neighbour at all): shrunk small text and icon details
    // leave single dots, which the panel streaks along.
    for (int y = box.y; y < box.bottom(); y++)
        for (int x = box.x; x < box.right(); x++) {
            if (c.get(x, y) != kInk) continue;
            bool alone = true;
            for (int dy = -1; dy <= 1 && alone; dy++)
                for (int dx = -1; dx <= 1; dx++) {
                    if (!dx && !dy) continue;
                    int nx = x + dx, ny = y + dy;
                    if (nx >= box.x && nx < box.right() && ny >= box.y && ny < box.bottom() && c.get(nx, ny) == kInk) { alone = false; break; }
                }
            if (alone) c.plot(x, y, kPaper);
        }
}

}  // namespace relax
