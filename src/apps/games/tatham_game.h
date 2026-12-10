// One of Simon Tatham's puzzles (tatham/, MIT licence) as a RelaxOS game: the puzzle draws into its
// own black-and-white picture, RelaxOS shows that picture and turns taps into its mouse and keys.
#pragma once
#include "games.h"
#include "pz_api.h"

namespace relax {

class TathamGame : public Game {
public:
    // id: PZ_*; params: the puzzle's parameter string ("" = its default); modes: the labels of the
    // two tap modes ("Dig", "Flag"), or nullptr for a digit pad (Solo).
    TathamGame(int id, const char* title, const char* params, const char* tapLabel, const char* markLabel);
    const char* name() const override { return title_; }
    const char* meta() const override;
    void newGame(uint32_t seed) override;
    void draw(Canvas& c) const override;
    bool onEvent(Context& ctx, const InputEvent& e) override;

    // From the puzzle (rpz_* in pz_api.h).
    void rect(int x, int y, int w, int h, int colour);
    void line(float x1, float y1, float x2, float y2, float width, int colour);
    void polygon(const int* xy, int n, int fill, int outline);
    void circle(int cx, int cy, int r, int fill, int outline);
    void text(int x, int y, int size, int align, int colour, const char* s);
    void update(int x, int y, int w, int h) { dirty_ = dirty_.unite(Rect(x, y, w, h)); }
    void clip(int x, int y, int w, int h) { off_.setClip(Rect(x, y, w, h)); }
    void unclip() { off_.resetClip(); }
    void status(const char* s);
    void blit(uint8_t* buf, int x, int y, int w, int h, bool save);

private:
    enum Tone : uint8_t { kBlack, kWhite, kStripes };
    void start();  // generates the first puzzle (on first use: generating takes a moment)
    void fill(const Rect& r, Tone t);
    void fill_span(int y, int x0, int x1, Tone t);
    Tone tone(int colour) const { return colour >= 0 && colour < kMaxColours ? tones_[colour] : kBlack; }
    uint8_t ink(int colour) const { return tone(colour) == kWhite ? kPaper : kInk; }
    Rect area() const;          // where the puzzle sits on screen
    Rect padRect(int k) const;  // Solo: 0..8 digits, 9 erase
    Rect modeRect(int k) const; // 0 tap, 1 mark
    static Rect undoRect() { return Rect(kScreenW - 28 - 150 - 10 - 110, 66, 110, 44); }
    void afterInput(Context& ctx);

    static constexpr int kMaxColours = 32;
    int id_;
    const char* title_;
    const char* params_;
    const char* tapLabel_;
    const char* markLabel_;
    bool started_ = false, mark_ = false;
    int fromX_ = -1, fromY_ = -1;  // Bridges: the island tapped first
    uint8_t* px_ = nullptr;
    int w_ = 0, h_ = 0;
    Canvas off_;
    Rect dirty_;
    Tone tones_[kMaxColours] = {};
    char status_[48] = {};
    mutable char meta_[24] = {};
};

}  // namespace relax
