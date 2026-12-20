// Drift: ambient scenes by colour cycling (as in the classic palette-cycling pictures): each scene
// is drawn once into a map of palette entries, and a frame only turns the palette. Five dithered scenes (Lake,
// Rain, Snow, Night, Falls) where one part moves: the water ripples, rain falls, snow drifts
// down, stars twinkle, a waterfall pours into a pool. A new frame every few seconds, redrawing only the part that moves. It plays for a few
// minutes after you open it or tap, then rests (so the Sticky can sleep); while asleep the scene
// still changes every 10 minutes (the sun and moon follow the real time).
// Hold button 3: how often a full refresh clears ghosting (every 100 or 300 frames, or never).
// Tap: play / pause. Button 3 or swipe: next scene. Button 1: speed (fast: a new frame as soon
// as the screen has shown the last one, about one a second; 1.5 s; 3 s).
#pragma once
#include "../../os/app.h"

namespace relax {

// A Drift scene colour cycled inside `r` (the Wall's Drift widget). `frame` turns the palette,
// `slow` steps every 10 minutes.
void drawDriftWidget(Canvas& c, const Rect& r, int scene, int frame, int slow, const Time& t);

class DriftApp : public App {
public:
    const char* name() const override { return "Drift"; }
    Icon icon() const override { return Icon::Drift; }
    bool onEvent(Context& ctx, const InputEvent& e) override;
    void draw(Canvas& c, Context& ctx) override;
    void onIdle(Context& ctx) override;
    void onMinute(Context& ctx) override;
    void openItem(Context& ctx, int item) override { if (item >= 0 && item < 5) { scene_ = item; start(ctx); } }
    bool busy() const override { return playing_; }
    int partialsBeforeFull() const override;
    // Asleep: wake at the next round ten minutes (:00, :10, …), when the scene steps on.
    int wakeIn(const Time& t) const override { return (9 - t.minute % 10) * 60 + (60 - t.second); }
    int saveState() const override { return scene_ | speed_ << 4 | fullEvery_ << 6 | (frame_ & 0xFFFF) << 8; }
    void restoreState(int s) override {
        scene_ = s & 15; speed_ = s >> 4 & 3; fullEvery_ = s >> 6 & 3; frame_ = s >> 8;
        if (fullEvery_ > 2) fullEvery_ = 0;
        if (scene_ > 4) scene_ = 0;
        if (speed_ > 2) speed_ = 0;
    }

private:
    void start(Context& ctx);
    void step(Context& ctx);
    int scene_ = 0;        // 0 Lake, 1 Rain, 2 Snow, 3 Night, 4 Falls
    int speed_ = 0;        // 0 fast, 1 every 1.5 s, 2 every 3 s
    int fullEvery_ = 0;    // 0: every 100 frames, 1: every 300, 2: never
    int frame_ = 0;        // advances every few seconds while playing, and on each timed wake
    bool playing_ = false;
    uint32_t startedAt_ = 0;  // ms
    uint32_t lastFrame_ = 0;
    int slow_ = 0;         // steps every 10 minutes: clouds move on
    int mapScene_ = -1, mapSlow_ = -1;  // what the colour-cycling map in the scratch buffer holds
};

}  // namespace relax
