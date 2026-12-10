#include "reader_app.h"
#include "../ui.h"
#include "../../core/books.h"
#include "../../core/store.h"
#include "../../core/text.h"
#include "../../gen/fonts.h"

namespace relax {

namespace {
const Rect kScreen(0, 0, kScreenW, kScreenH);
}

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
    section_ = page_ = 0;
    pages_ = -1;
    int s = 0, p = 0;
    if (library().position(index_, s, p) && s >= 0 && s < library().sections(index_)) { section_ = s; page_ = p; }
}

bool ReaderApp::onEvent(Context& ctx, const InputEvent& e) {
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
    lib.setPosition(index_, section_, page_);
    ctx.invalidate(kScreen, delta > 0 ? "next page" : "previous page");
}

void ReaderApp::draw(Canvas& c, Context& ctx) {
    if (!full_ || itemCount() <= 0) { GalleryApp::draw(c, ctx); return; }
    Library& lib = library();
    if (pages_ < 0) pages_ = lib.pages(index_, section_);
    if (pages_ <= 0 && section_ == 0) {  // nothing in the first section: find the first with pages
        int n = lib.sections(index_);
        for (int s = 1; s < n; s++) if ((pages_ = lib.pages(index_, s)) > 0) { section_ = s; break; }
    }
    if (page_ >= pages_) page_ = pages_ > 0 ? pages_ - 1 : 0;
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
