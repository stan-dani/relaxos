// The Reader's books. The platform supplies them: EPUB files on the Sticky (hal/sticky/reader, built
// on atomic14's diy-esp32-epub-reader), a built-in sample book in the simulator and before any
// book is added. A book is a list of sections (chapters); each section is laid out into pages.
#pragma once
#include "../gfx/canvas.h"

namespace relax {

// The text area of a page: below the status pill, above the page footer.
constexpr int kPageLeft = 32, kPageTop = 84, kPageW = kScreenW - 2 * 32, kPageH = 668;

// What the Reader's carousel shows about a book. Days are core/date.h day numbers, 0 = unknown.
struct BookInfo {
    const char* author = "";
    int chapters = 0;
    int permille = -1;  // how far in (0..1000), -1 = not started
    long lastRead = 0;  // the day it was last read
    long added = 0;     // the day it was added
};

// The book last opened in the Reader (the Wall's "continue reading"); -1 none yet.
int& currentBook();

class Library {
public:
    virtual int count() = 0;
    virtual const char* title(int book) = 0;
    // What names a book for good (its file); the widgets keep this, not the shelf position.
    virtual const char* key(int book) { return title(book); }
    // The Reader opened this book: kept (on the Sticky in a file), so the Wall still shows it
    // after the Sticky has slept.
    virtual void setReading(int book) { currentBook() = book; }
    int find(const char* k) {
        if (!k || !k[0]) return -1;
        for (int i = 0; i < count(); i++) {
            const char* a = key(i);
            int j = 0;
            while (a[j] && a[j] == k[j]) j++;
            if (!a[j] && !k[j]) return i;
        }
        return -1;
    }
    virtual int sections(int book) = 0;
    // Lays out `section` of `book` if it is not already; returns its page count (0: empty or failed).
    virtual int pages(int book, int section) = 0;
    // Draws one page into the text area (kPageLeft, kPageTop, kPageW x kPageH).
    virtual void drawPage(Canvas& c, int book, int section, int page) = 0;
    // The last problem, for the reader to show ("Could not open this book"), or nullptr.
    virtual const char* error() { return nullptr; }
    // The remembered reading position of a book (kept on flash on the Sticky).
    virtual bool position(int book, int& section, int& page) { (void)book; (void)section; (void)page; return false; }
    // Also remembers how far into the book that is (permille) and the day it was read.
    virtual void setPosition(int book, int section, int page, int permille) {
        (void)book; (void)section; (void)page; (void)permille;
    }
    // Author, chapters, progress and dates, for the carousel (the author may need the book opened
    // once; it is remembered after that).
    virtual void info(int book, BookInfo& out) { out = BookInfo(); out.chapters = sections(book); }
    // A manga: its pages are pictures that fill the screen below the status pill (no page footer);
    // sections are the comic's pages, a section's pages its panels.
    virtual bool fullScreen(int book) { (void)book; return false; }
    // The book's own cover picture (black and white), scaled into the rectangle. False when the
    // book has none: the Reader then draws a pattern cover.
    virtual bool drawCover(int book, Canvas& c, int x, int y, int w, int h) {
        (void)book; (void)c; (void)x; (void)y; (void)w; (void)h;
        return false;
    }
};

Library& library();
void setLibrary(Library& lib);
Library& sampleLibrary();  // the built-in sample book

}  // namespace relax
