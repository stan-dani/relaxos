// The Reader's books. The platform supplies them: EPUB files on the Sticky (hal/sticky/reader, built
// on atomic14's diy-esp32-epub-reader), a built-in sample book in the simulator and before any
// book is added. A book is a list of sections (chapters); each section is laid out into pages.
#pragma once
#include "../gfx/canvas.h"

namespace relax {

// The text area of a page: below the status pill, above the page footer.
constexpr int kPageLeft = 32, kPageTop = 84, kPageW = kScreenW - 2 * 32, kPageH = 668;

class Library {
public:
    virtual int count() = 0;
    virtual const char* title(int book) = 0;
    virtual int sections(int book) = 0;
    // Lays out `section` of `book` if it is not already; returns its page count (0: empty or failed).
    virtual int pages(int book, int section) = 0;
    // Draws one page into the text area (kPageLeft, kPageTop, kPageW x kPageH).
    virtual void drawPage(Canvas& c, int book, int section, int page) = 0;
    // The last problem, for the reader to show ("Could not open this book"), or nullptr.
    virtual const char* error() { return nullptr; }
    // The remembered reading position of a book (kept on flash on the Sticky).
    virtual bool position(int book, int& section, int& page) { (void)book; (void)section; (void)page; return false; }
    virtual void setPosition(int book, int section, int page) { (void)book; (void)section; (void)page; }
};

Library& library();
void setLibrary(Library& lib);
Library& sampleLibrary();  // the built-in sample book

}  // namespace relax
