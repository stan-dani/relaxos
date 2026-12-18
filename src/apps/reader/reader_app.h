// Reader: books on the Sticky. The shelf is a carousel: one book's cover large in the middle, the
// previous and next turned in at the sides, and under it the title, progress and a row of facts.
// Opening a book continues where it was left. The pages come from core/books.h (EPUB files on the
// Sticky).
#pragma once
#include "../../os/gallery.h"

namespace relax {

class ReaderApp : public GalleryApp {
public:
    const char* name() const override { return "Reader"; }
    Icon icon() const override { return Icon::Book; }
    bool onEvent(Context& ctx, const InputEvent& e) override;
    void draw(Canvas& c, Context& ctx) override;
    int saveState() const override;
    void restoreState(int s) override;

protected:
    const char* subtitle() const override;
    int itemCount() const override;
    const char* itemName(int i) const override;
    const char* itemMeta(int i) const override;
    void drawItem(Canvas& c, int i, const Time& t) const override;  // the cover
    const char* emptyText() const override { return "No books yet. Add EPUB files on the Sticky's web page."; }

public:
    void openItem(Context& ctx, int i) override {  // a Wall widget: open that book where it was left
        GalleryApp::openItem(ctx, i);
        if (full_) openBook();
    }

private:
    void openBook();
    void drawShelf(Canvas& c, Context& ctx);
    void moveShelf(Context& ctx, int delta);
    void turn(Context& ctx, int delta);
    int section_ = 0, page_ = 0;
    int pages_ = -1;  // pages in section_, -1 until laid out
    mutable char subtitle_[40] = {0};
    mutable char meta_[4][24] = {};
};

}  // namespace relax
