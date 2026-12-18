// GalleryApp: the pattern every RelaxOS app shares.
//   List view  - title, subtitle, a 2 x 2 grid of cards, each a live 0.3-scale thumbnail of a design;
//                more than four designs go on further list pages (swipe, or button 3 past the last card)
//   Full view  - one design fills the screen; swipe or buttons page through the designs
// An app only says how many designs it has, their names, and how to draw each one full screen.
#pragma once
#include "app.h"

namespace relax {

class GalleryApp : public App {
public:
    bool onEvent(Context& ctx, const InputEvent& e) override;
    void draw(Canvas& c, Context& ctx) override;
    void onMinute(Context& ctx) override;
    int saveState() const override { return (full_ ? 1 << 16 : 0) | (index_ & 0xFF) << 8 | (focus_ & 0xFF); }
    void restoreState(int s) override { full_ = (s >> 16) & 1; index_ = (s >> 8) & 0xFF; focus_ = s & 0xFF; }

    bool isFull() const { return full_; }
    int current() const { return index_; }
    int focused() const { return focus_; }

    // Layout, shared with tests and the system.
    static constexpr int kCardW = 204, kCardH = 298, kGap = 16, kLeft = 28, kGridTop = 116;
    static Rect cardRect(int i) {
        return Rect(kLeft + (i % 2) * (kCardW + kGap), kGridTop + (i / 2) * (kCardH + kGap), kCardW, kCardH);
    }

    // For the Wall's widgets: how many items, one's status line, and one drawn to fill `box`
    // (cropped to its shape, black and white; drawn full size in the scratch buffer first).
    int items() const { return itemCount(); }
    const char* metaOf(int i) const { return itemMeta(i); }
    const char* nameOf(int i) const { return itemName(i); }
    void drawFilled(Canvas& c, Context& ctx, int i, const Rect& box);
    // Opens item i full screen (a Wall widget was tapped).
    void openItem(Context& ctx, int i) override;

protected:
    virtual const char* subtitle() const = 0;
    virtual int itemCount() const = 0;
    virtual const char* itemName(int i) const = 0;
    virtual const char* itemMeta(int i) const { (void)i; return ""; }
    virtual void drawItem(Canvas& c, int i, const Time& t) const = 0;
    // Designs that show the time get redrawn every minute, only inside this region (full view).
    virtual bool itemShowsTime(int i) const { (void)i; return false; }
    virtual Rect itemMinuteRegion(int i) const { (void)i; return Rect(0, 0, kScreenW, kScreenH); }
    // Input in the full view that paging and back did not use (a tap on a to-do item, say).
    virtual bool onFullEvent(Context& ctx, const InputEvent& e) { (void)ctx; (void)e; return false; }
    // Shown in the list when there are no designs (no notes yet, say).
    virtual const char* emptyText() const { return "Nothing here yet."; }

    bool full_ = false;
    int index_ = 0;  // the design shown full screen
    int focus_ = 0;  // the card the buttons point at in the list

private:
    void open(Context& ctx, int i);
    void page(Context& ctx, int delta);
    void moveFocus(Context& ctx, int delta);
    void listPage(Context& ctx, int delta);
    void clampToCount();  // the content can shrink (edited on the web page)
    int pageStart() const { return focus_ / 4 * 4; }  // first item on the list page shown
    int pageItems() const { int n = itemCount() - pageStart(); return n < 4 ? n : 4; }
    void drawList(Canvas& c, Context& ctx);
    void drawThumbnail(Canvas& c, Context& ctx, int i, const Rect& box);
};

}  // namespace relax
