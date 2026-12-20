// Wall: a page of widgets from the other apps (clock, weather, events, to-dos, the book being
// read, a note, indoor), laid out on a 4 x 8 grid. Several walls; swipe or button 3 for the next.
// A tap on a widget opens its app; to-dos tick on the wall itself. Laid out on the Sticky's web
// page (/wall). Design "RelaxOS Wall", 17 Dec.
#pragma once
#include "../../os/app.h"
#include "../../core/wall.h"

namespace relax {

class WallApp : public App {
public:
    const char* name() const override { return "Wall"; }
    Icon icon() const override { return Icon::Wall; }
    bool onEvent(Context& ctx, const InputEvent& e) override;
    void draw(Canvas& c, Context& ctx) override;
    void onMinute(Context& ctx) override;
    void onIdle(Context& ctx) override;           // moves the Drift widgets
    int partialsBeforeFull() const override;
    int idleIn(uint32_t nowMs) const override;
    // A large clock on the wall shows the time: the pill shows the battery then.
    bool pillShowsTime() const override;
    bool showsPill() const override { return !wall().full; }
    int saveState() const override { return walls().current; }
    void restoreState(int s) override { if (s >= 0 && s < walls().count) walls().current = s; }
    // Asleep: every minute with a clock, every hour with weather or events, else never.
    int wakeIn(const Time& t) const override;
    bool wakeNeedsNetwork(const Time& shown) const override;

private:
    const WallRec& wall() const;
    int updates() const;
    bool hasDrift() const;
    uint32_t lastDrift_ = 0;  // the most frequent: 0 never, 1 minute, 2 hour
    void move(Context& ctx, int delta);
};

}  // namespace relax
