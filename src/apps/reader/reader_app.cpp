#include "reader_app.h"
#include "../ui.h"
#include "../../core/books.h"
#include "../../core/date.h"
#include "../../core/store.h"
#include "../../core/text.h"
#include "../../gen/fonts.h"

namespace relax {

namespace {
const Rect kScreen(0, 0, kScreenW, kScreenH);

// The carousel (design "RelaxOS Reader", option D, 17 Dec).
constexpr int kCoverW = 280, kCoverH = 420, kCoverX = (kScreenW - kCoverW) / 2, kCoverY = 118;
constexpr int kSideW = 240, kSideH = 360, kSideY = 148;   // a side cover, before it is turned
constexpr int kLeftHinge = 90, kRightHinge = 390;          // the edge nearest the middle
constexpr float kTurnCos = 0.5299f, kTurnSin = 0.8480f;    // turned 58 degrees
constexpr float kDistance = 700;                           // the eye, for the perspective
const Rect kShelfArea(0, 104, kScreenW, kScreenH - 104);   // what changes when the book changes

// A generated cover: a pattern picked from the title, then a label with the title and author.
unsigned titleHash(const char* s) {
    unsigned h = 2166136261u;
    while (*s) h = (h ^ (unsigned char)*s++) * 16777619u;
    return h;
}
bool patternInk(int kind, int x, int y, int w, int h) {
    switch (kind) {
        case 0: return (x + y) % 13 < 4;                                   // diagonal stripes
        case 1: return y % 14 < 6;                                         // bands
        case 2: { int dx = x % 14 - 7, dy = y % 14 - 7; return dx * dx + dy * dy <= 10; }  // dots
        case 3: return true;                                               // solid
        case 4: return ((x / 12) + (y / 12)) & 1;                          // checks
        default: {                                                         // rings
            float dx = x - w * 0.5f, dy = y - h * 1.3f;
            int d = (int)__builtin_sqrtf(dx * dx + dy * dy);
            return d % 11 < 3;
        }
    }
}
// Cuts text with "…" to fit `room` px.
const char* fit(const Font& f, const char* text, int room, char* buf, int size) {
    if (Canvas::measure(f, text) <= room) return text;
    int n = 0;
    while (text[n] && n < size - 4) { buf[n] = text[n]; n++; }
    while (n > 0) {
        do { n--; } while (n > 0 && ((unsigned char)buf[n] & 0xC0) == 0x80);
        while (n > 0 && buf[n - 1] == ' ') n--;
        buf[n] = '\xE2'; buf[n + 1] = '\x80'; buf[n + 2] = '\xA6'; buf[n + 3] = 0;
        if (Canvas::measure(f, buf) <= room) return buf;
    }
    return "";
}
void drawCover(Canvas& c, int x, int y, int w, int h, int labelH, const char* title, const char* author,
               const Font& tf, int tLine, const Font& af, int book = -1) {
    c.fillRoundRect((float)x, (float)y, (float)w, (float)h, 6, kInk);
    if (book >= 0 && library().drawCover(book, c, x + 3, y + 3, w - 6, h - 6)) return;  // its own cover
    int px = x + 3, py = y + 3, pw = w - 6, ph = h - 6 - labelH - 3;
    int kind = (int)(titleHash(title) % 6);
    for (int yy = 0; yy < ph; yy++)
        for (int xx = 0; xx < pw; xx++)
            if (!patternInk(kind, xx, yy, pw, ph)) c.plot(px + xx, py + yy, kPaper);
    int ly = py + ph + 3, pad = w / 14;
    c.fillRect(Rect(px, ly, pw, labelH), kPaper);
    c.textWrapped(tf, px + pad, ly + pad + tf.ascent, pw - 2 * pad, tLine, title, kInk, 2);
    char buf[64];
    c.text(af, px + pad, y + h - 3 - pad, fit(af, author, pw - 2 * pad, buf, sizeof buf), kInk);
}
// A side cover: drawn flat into the scratch canvas, then onto the screen turned on its inner edge,
// the outer edge nearer (design D).
void drawSide(Canvas& c, Canvas& img, int book, const char* title, const char* author, bool left) {
    img.setClip(Rect(0, 0, kSideW, kSideH));
    img.fillRect(Rect(0, 0, kSideW, kSideH), kPaper);
    drawCover(img, 0, 0, kSideW, kSideH, 120, title, author, B22_B, 28, F16_4, book);
    img.resetClip();
    float cy = kSideY + kSideH / 2.0f;
    int lastX = -100000;
    for (int i = 0; i < kSideW * 2; i++) {
        float d = i * 0.5f;  // px from the hinge, on the cover
        // The outer edge comes towards the eye (design D): it grows, the hinge keeps its size.
        float f = kDistance / (kDistance - d * kTurnSin);
        float dx = d * kTurnCos * f;
        int x = left ? (int)(kLeftHinge - dx + 0.5f) : (int)(kRightHinge + dx + 0.5f);
        if (x == lastX) continue;
        lastX = x;
        if (x < 0 || x >= kScreenW) break;  // the rest is off the screen
        int u = left ? kSideW - 1 - (int)d : (int)d;
        float hh = kSideH * f, top = cy - hh / 2;
        for (int y = (int)top; y < (int)(top + hh); y++) {
            int v = (int)((y - top) / hh * kSideH);
            if (v < 0 || v >= kSideH) continue;
            c.plot(x, y, img.get(u, v) < 128 ? kInk : kPaper);
        }
    }
}
void dayText(TextBuf<24>& out, long day, long today, const char* none) {
    if (day <= 0) { out.add(none); return; }
    if (day == today) { out.add("Today"); return; }
    if (day == today - 1) { out.add("Yesterday"); return; }
    Date d = fromDayNumber(day);
    char m[4] = {0};
    const char* full = monthName(d.month);
    for (int i = 0; i < 3 && full[i]; i++) m[i] = full[i];
    out.num(d.day).add(" ").add(m);
}
}  // namespace

int ReaderApp::itemCount() const { return library().count(); }
const char* ReaderApp::itemName(int i) const { return library().title(i); }

const char* ReaderApp::subtitle() const {
    TextBuf<40> s;
    int n = library().count();
    s.num(n).add(n == 1 ? " book" : " books").add(" · tap one to read");
    copyText(subtitle_, sizeof subtitle_, s.c_str());
    return subtitle_;
}

const char* ReaderApp::itemMeta(int i) const {
    int section = 0, page = 0;
    TextBuf<24> m;
    if (library().position(i, section, page) && (section || page)) m.add("Chapter ").num(section + 1);
    else m.add("New");
    char* out = meta_[i % 4];
    copyText(out, 24, m.c_str());
    return out;
}

// The cover: a framed title, big enough to read on the shelf thumbnail.
void ReaderApp::drawItem(Canvas& c, int i, const Time&) const {
    c.fillRect(Rect(36, 60, kScreenW - 72, 680), kInk);
    c.fillRect(Rect(56, 80, kScreenW - 112, 640), kPaper);
    c.fillRect(Rect(56, 200, kScreenW - 112, 8), kInk);
    c.textWrapped(F38_7, 84, 300, kScreenW - 168, 54, library().title(i), kInk, 7);
    c.fillRect(Rect(56, 620, kScreenW - 112, 8), kInk);
}

void ReaderApp::openBook() {
    library().setReading(index_);
    section_ = page_ = 0;
    pages_ = -1;
    int s = 0, p = 0;
    if (library().position(index_, s, p) && s >= 0 && s < library().sections(index_)) { section_ = s; page_ = p; }
}

void ReaderApp::moveShelf(Context& ctx, int delta) {
    int n = itemCount();
    if (n <= 1) return;
    focus_ = index_ = (focus_ + delta + n) % n;
    ctx.invalidate(kShelfArea, delta > 0 ? "next book" : "previous book");
    ctx.invalidate(Rect(0, 0, 330, 104), "shelf position");  // the "2 of 6" line
}

void ReaderApp::drawShelf(Canvas& c, Context& ctx) {
    Library& lib = library();
    int n = lib.count(), i = focus_;
    TextBuf<48> sub;
    sub.num(i + 1).add(" of ").num(n).add(n > 1 ? " · swipe, or button 3" : " · tap the cover to read");
    c.text(F34_7, 28, 24 + F34_7.ascent, "Reader", kInk, -0.02f * 34);
    c.text(F15_4, 28, 24 + F34_7.lineHeight + 4 + F15_4.ascent, sub.c_str(), kDim);
    // The neighbours, turned in at the sides (with two books, the other one on its side only).
    BookInfo info;
    if (n >= 3 || (n == 2 && i == 1)) {
        int p = (i - 1 + n) % n;
        lib.info(p, info);
        drawSide(c, ctx.scratch(), p, lib.title(p), info.author, true);
    }
    if (n >= 3 || (n == 2 && i == 0)) {
        int q = (i + 1) % n;
        lib.info(q, info);
        drawSide(c, ctx.scratch(), q, lib.title(q), info.author, false);
    }
    lib.info(i, info);
    const char* title = lib.title(i);
    drawCover(c, kCoverX, kCoverY, kCoverW, kCoverH, 140, title, info.author, L28_B, 34, F20_4, i);
    // Title, author, progress.
    char buf[96];
    const Font& tf = Canvas::measure(L28_B, title) <= kContentW ? L28_B : B22_B;
    textCentre(c, tf, kScreenW / 2, 592, fit(tf, title, kContentW, buf, sizeof buf), kInk);
    if (info.author[0]) textCentre(c, F16_4, kScreenW / 2, 620, fit(F16_4, info.author, kContentW, buf, sizeof buf), kInk);
    int section = 0, page = 0;
    bool started = lib.position(i, section, page) && info.permille >= 0;
    if (started && info.permille >= 995) {
        textCentre(c, F15_6, kScreenW / 2, 660, "Finished", kInk);
    } else if (started) {
        int pct = info.permille / 10;
        const int barX = 90, barW = 256;
        c.strokeRoundRect(barX + 1.0f, 645.0f, barW - 2.0f, 8.0f, 4, 2, kInk);
        c.fillRoundRect((float)barX, 644.0f, (float)(barW * info.permille / 1000 < 8 ? 8 : barW * info.permille / 1000), 10.0f, 5, kInk);
        TextBuf<8> p;
        p.num(pct).add("%");
        c.text(F15_6, barX + barW + 10, 654, p.c_str(), kInk);
        TextBuf<40> ch;
        ch.add(lib.fullScreen(i) ? "Page " : "Chapter ").num(section + 1);
        if (info.chapters > 0) ch.add(" of ").num(info.chapters);
        textCentre(c, F15_4, kScreenW / 2, 682, ch.c_str(), kInk);
    } else {
        TextBuf<40> s;
        s.add("Not started");
        if (info.chapters > 0)
            s.add(" · ").num(info.chapters).add(lib.fullScreen(i) ? (info.chapters == 1 ? " page" : " pages")
                                                                  : (info.chapters == 1 ? " chapter" : " chapters"));
        textCentre(c, F15_4, kScreenW / 2, 660, s.c_str(), kInk);
    }
    // A row of facts.
    const int rowY = 696, rowH = 56, colW = kContentW / 3;
    c.fillRect(Rect(kMargin, rowY, kContentW, 2), kInk);
    c.fillRect(Rect(kMargin, rowY + rowH, kContentW, 2), kInk);
    c.fillRect(Rect(kMargin + colW, rowY, 2, rowH), kInk);
    c.fillRect(Rect(kMargin + 2 * colW, rowY, 2, rowH), kInk);
    const Time& t = ctx.time();
    long today = dayNumber(t.year, t.month, t.day);
    TextBuf<24> v[3];
    dayText(v[0], info.lastRead, today, "Not yet");
    if (info.chapters > 0) v[1].num(info.chapters); else v[1].add("–");
    dayText(v[2], info.added, today, "–");
    const char* label[3] = {"last read", lib.fullScreen(i) ? "pages" : "chapters", "added"};
    for (int k = 0; k < 3; k++) {
        int cx = kMargin + k * colW + colW / 2;
        textCentre(c, F17_6, cx, rowY + 26, v[k].c_str(), kInk);
        textCentre(c, F13_4, cx, rowY + 45, label[k], kInk);
    }
    // Where in the shelf: dots, or "3 / 14" for a long shelf.
    if (n > 1 && n <= 10) {
        float x0 = kScreenW / 2.0f - (n * 22 - 10) / 2.0f;
        for (int k = 0; k < n; k++) {
            float cx = x0 + k * 22 + 6;
            if (k == i) c.disc(cx, 778, 6, kInk);
            else c.ring(cx, 778, 5, 2, kInk);
        }
    } else if (n > 10) {
        TextBuf<16> s;
        s.num(i + 1).add(" / ").num(n);
        textCentre(c, F13_6, kScreenW / 2, 784, s.c_str(), kInk);
    }
}

bool ReaderApp::onEvent(Context& ctx, const InputEvent& e) {
    if (!full_ && itemCount() > 0) {  // the shelf
        if (focus_ >= itemCount()) focus_ = index_ = 0;
        switch (e.action) {
            case Action::Tap:
                if (e.y < kCoverY - 10 || e.y > kCoverY + kCoverH + 10) return false;
                if (e.x < kCoverX - 4) { moveShelf(ctx, -1); return true; }
                if (e.x > kCoverX + kCoverW + 4) { moveShelf(ctx, +1); return true; }
                [[fallthrough]];  // the cover opens the book
            case Action::Select:
                index_ = focus_;
                full_ = true;
                openBook();
                ctx.invalidate(kScreen, "open book");
                return true;
            case Action::Next:
            case Action::SwipeLeft: moveShelf(ctx, +1); return true;
            case Action::SwipeRight: moveShelf(ctx, -1); return true;
            default: return false;
        }
    }
    if (full_ && itemCount() > 0) {
        switch (e.action) {
            case Action::Next:
            case Action::Select:
            case Action::SwipeLeft: turn(ctx, +1); return true;
            case Action::SwipeRight: turn(ctx, -1); return true;
            case Action::Tap: turn(ctx, e.x >= kScreenW / 2 ? +1 : -1); return true;
            default: break;  // back to the shelf: the gallery handles it
        }
    }
    bool wasFull = full_;
    bool used = GalleryApp::onEvent(ctx, e);
    if (!wasFull && full_) openBook();
    return used;
}

void ReaderApp::turn(Context& ctx, int delta) {
    Library& lib = library();
    if (pages_ < 0) pages_ = lib.pages(index_, section_);
    int section = section_, page = page_ + delta;
    if (page >= pages_) {  // on to the next chapter with pages
        int n = lib.sections(index_), s = section_ + 1, count = 0;
        while (s < n && (count = lib.pages(index_, s)) <= 0) s++;
        if (s >= n) return;  // the end of the book
        section = s; page = 0; pages_ = count;
    } else if (page < 0) {  // back to the last page of the previous chapter
        int s = section_ - 1, count = 0;
        while (s >= 0 && (count = lib.pages(index_, s)) <= 0) s--;
        if (s < 0) return;  // the start of the book
        section = s; page = count - 1; pages_ = count;
    }
    section_ = section;
    page_ = page;
    int chapters = lib.sections(index_);
    int permille = chapters > 0 && pages_ > 0 ? (int)(((section_ + (page_ + 1) / (float)pages_) / chapters) * 1000) : 0;
    lib.setPosition(index_, section_, page_, permille > 1000 ? 1000 : permille);
    ctx.invalidate(kScreen, delta > 0 ? "next page" : "previous page");
}

void ReaderApp::draw(Canvas& c, Context& ctx) {
    if (itemCount() <= 0) { GalleryApp::draw(c, ctx); return; }
    if (!full_) {
        if (focus_ >= itemCount()) focus_ = index_ = 0;
        drawShelf(c, ctx);
        return;
    }
    Library& lib = library();
    if (pages_ < 0) pages_ = lib.pages(index_, section_);
    if (pages_ <= 0 && section_ == 0) {  // nothing in the first section: find the first with pages
        int n = lib.sections(index_);
        for (int s = 1; s < n; s++) if ((pages_ = lib.pages(index_, s)) > 0) { section_ = s; break; }
    }
    if (page_ >= pages_) page_ = pages_ > 0 ? pages_ - 1 : 0;
    if (lib.fullScreen(index_)) {  // a manga: one panel on the whole screen, where we are on top
        if (pages_ > 0) lib.drawPage(c, index_, section_, page_);
        TextBuf<40> where;
        where.add("Page ").num(section_ + 1).add(" of ").num(lib.sections(index_));
        if (pages_ > 1) where.add(" · ").num(page_ + 1).add("/").num(pages_);
        c.text(F15_4, 20, 44, where.c_str(), kInk);
        return;
    }
    if (pages_ > 0) {
        lib.drawPage(c, index_, section_, page_);
    } else {
        const char* err = lib.error();
        c.textWrapped(F22_6, kMargin, 200, kContentW, 32, err ? err : "This book has no text to show.", kInk, 6);
    }
    divider(c, kPageLeft, kPageTop + kPageH + 4, kPageW);
    TextBuf<32> left, right;
    left.add("Chapter ").num(section_ + 1).add(" of ").num(lib.sections(index_));
    right.num(page_ + 1).add(" / ").num(pages_ > 0 ? pages_ : 1);
    c.text(F15_4, kPageLeft, 784, left.c_str(), kInk);
    textRight(c, F15_4, kPageLeft + kPageW, 784, right.c_str(), kInk);
}

int ReaderApp::saveState() const {
    return (full_ ? 1 << 30 : 0) | (index_ & 0x7F) << 23 | (section_ & 0x7FF) << 12 | (page_ & 0xFFF);
}

void ReaderApp::restoreState(int s) {
    full_ = (s >> 30) & 1;
    index_ = focus_ = (s >> 23) & 0x7F;
    section_ = (s >> 12) & 0x7FF;
    page_ = s & 0xFFF;
    pages_ = -1;
}

}  // namespace relax
