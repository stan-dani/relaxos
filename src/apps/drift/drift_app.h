// Drift: a slow ambient scene, the e-paper answer to colour cycling. Three dithered scenes (Lake,
// Rain, Night) where one part moves: clouds drift and the water ripples, rain falls, stars
// twinkle. A new frame every few seconds, redrawing only the part that moves. It plays for a few
// minutes after you open it or tap, then rests (so the Sticky can sleep); while asleep the scene
// still changes every 10 minutes (the sun and moon follow the real time).
// Tap: play / pause. Button 3 or swipe: next scene.
#pragma once
#include "../../os/app.h"

namespace relax {

class DriftApp : public App {
public:
    const char* name() const override { return "Drift"; }
    Icon icon() const override { return Icon::Drift; }
    bool onEvent(Context& ctx, const InputEvent& e) override;
    void draw(Canvas& c, Context& ctx) override;
    void onIdle(Context& ctx) override;
    void onMinute(Context& ctx) override;
    bool busy() const override { return playing_; }
    int wakeIn(const Time& t) const override { (void)t; return 600; }
    int saveState() const override { return scene_ | (frame_ & 0xFFFF) << 4; }
    void restoreState(int s) override { scene_ = s & 15; frame_ = s >> 4; if (scene_ > 2) scene_ = 0; }

private:
    void start(Context& ctx);
    void step(Context& ctx);
    int scene_ = 0;        // 0 Lake, 1 Rain, 2 Night
    int frame_ = 0;        // advances every few seconds while playing, and on each timed wake
    bool playing_ = false;
    long startedAt_ = -1;  // seconds since midnight
    long lastFrame_ = -1;
    int sinceFull_ = 0;    // partial frames since the last full refresh (ghosting)
};

}  // namespace relax
