#include "books.h"
#include "text.h"
#include "../gen/fonts.h"

namespace relax {

int& currentBook() {
    static int value = -1;
    return value;
}

namespace {

// The sample book: a short guide, laid out with the same reading fonts as real books.
// '#' starts a heading paragraph.
const char* const kSample[] = {
    "#Welcome to the Reader",
    "This is a sample book. It shows how pages look on the Sticky, and how to move around in a book.",
    "#Turning pages",
    "Tap the right half of the page, swipe left, or press button 3 to go forward. Tap the left half "
    "or swipe right to go back. Button 1 also turns forward, so the book can be read with one hand.",
    "Swipe up, or hold button 3, to go back to your shelf. The Reader remembers where you stopped in "
    "every book, also through deep sleep.",
    "#Adding books",
    "Tap the status pill at the top right to switch Wi-Fi on; the bottom line shows the address. "
    "Open it in a browser on the same Wi-Fi, go to the content page and add EPUB "
    "files under Books. Books without copy protection work, such as those from Project Gutenberg or "
    "Standard Ebooks.",
    "With a memory card in the Sticky, books are kept on the card, with room for a whole library. "
    "You can also copy EPUB files straight into a folder called books on the card. Without a card, "
    "the Sticky has room for two or three books.",
    "#What is shown",
    "Text is laid out in Literata, a typeface made for reading on screens. Headings, bold and italic "
    "text are kept. Pictures inside books are not shown yet, and neither are tables.",
    "Every few pages the screen does a full refresh to clear the faint traces that e-paper keeps of "
    "earlier pages. That short flash is normal.",
    "#Thanks",
    "The book engine comes from the open-source DIY ePub reader by Chris Greening (atomic14), which "
    "also inspired the CrossPoint reader. Enjoy reading.",
};
constexpr int kParas = sizeof(kSample) / sizeof(kSample[0]);
constexpr int kMaxPages = 32;

struct Pos { int para = 0, word = 0; };

const Font& fontFor(const char* para) { return para[0] == '#' ? B22_B : B22_R; }
const char* body(const char* para) { return para[0] == '#' ? para + 1 : para; }

// The n-th word of a paragraph (start and length); false past the end.
bool word(const char* s, int n, const char*& start, int& len) {
    int i = 0;
    while (*s) {
        while (*s == ' ') s++;
        if (!*s) break;
        const char* w = s;
        while (*s && *s != ' ') s++;
        if (i++ == n) { start = w; len = (int)(s - w); return true; }
    }
    return false;
}

int wordWidth(const Font& f, const char* w, int len) {
    char buf[64];
    int n = len < 63 ? len : 63;
    for (int i = 0; i < n; i++) buf[i] = w[i];
    buf[n] = 0;
    return Canvas::measure(f, buf);
}

class Sample : public Library {
public:
    int count() override { return 1; }
    const char* title(int) override { return "Welcome to the Reader"; }
    int sections(int) override { return 1; }
    int pages(int, int section) override {
        if (section != 0) return 0;
        if (pageCount_ == 0) paginate();
        return pageCount_;
    }
    void drawPage(Canvas& c, int, int section, int page) override {
        if (section != 0 || page < 0 || page >= pages(0, 0)) return;
        layout(&c, starts_[page], page + 1 < pageCount_ ? &starts_[page + 1] : nullptr);
    }
    // Remembered while running (the simulator, or the Sticky before any book is added).
    bool position(int, int& section, int& page) override {
        if (permille_ < 0) return false;
        section = 0; page = page_;
        return true;
    }
    void setPosition(int, int, int page, int permille) override { page_ = page; permille_ = permille; }
    void info(int, BookInfo& out) override {
        out = BookInfo();
        out.author = "RelaxOS";
        out.chapters = 1;
        out.permille = permille_;
    }

private:
    // Lays out from `from`; draws when c is given; stops at `until` or when the page is full.
    // Returns where the next page starts.
    Pos layout(Canvas* c, Pos from, const Pos* until) {
        int y = 0;
        Pos p = from;
        while (p.para < kParas) {
            const char* para = kSample[p.para];
            const Font& f = fontFor(para);
            const char* text = body(para);
            int line = f.lineHeight + 4;
            bool heading = para[0] == '#';
            if (heading && p.word == 0 && y > 0) {
                y += line / 2;  // room above a heading
                if (y + 3 * line > kPageH) return p;  // a heading never ends a page: keep it with its text
            }
            while (true) {
                if (until && p.para == until->para && p.word == until->word) return p;
                if (y + line > kPageH) return p;
                // One line: words while they fit.
                int x = 0, n = 0;
                const char* w; int len;
                int k = p.word;
                while (word(text, k, w, len)) {
                    int ww = wordWidth(f, w, len), space = n ? Canvas::measure(f, " ") : 0;
                    if (n && x + space + ww > kPageW) break;
                    if (c) {
                        char buf[64];
                        int m = len < 63 ? len : 63;
                        for (int i = 0; i < m; i++) buf[i] = w[i];
                        buf[m] = 0;
                        c->text(f, kPageLeft + x + space, kPageTop + y + f.ascent, buf, kInk);
                    }
                    x += space + ww;
                    n++;
                    k++;
                }
                p.word = k;
                y += line;
                const char* dummy; int dl;
                if (!word(text, k, dummy, dl)) break;  // paragraph done
            }
            p.para++;
            p.word = 0;
            y += (f.lineHeight + 4) / 2;  // paragraph gap
        }
        return p;
    }
    void paginate() {
        Pos p;
        while (p.para < kParas && pageCount_ < kMaxPages) {
            starts_[pageCount_++] = p;
            Pos next = layout(nullptr, p, nullptr);
            if (next.para == p.para && next.word == p.word) break;  // nothing fitted
            p = next;
        }
    }
    Pos starts_[kMaxPages];
    int pageCount_ = 0;
    int page_ = 0, permille_ = -1;
};

Sample gSample;
Library* gLibrary = &gSample;

}  // namespace

Library& library() { return *gLibrary; }
void setLibrary(Library& lib) { gLibrary = &lib; }
Library& sampleLibrary() { return gSample; }

}  // namespace relax
