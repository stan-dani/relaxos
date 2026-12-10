// Small games for e-paper: nothing moves on its own, every turn redraws only what changed.
// Written for RelaxOS (no heap, solid black and white, strokes of 2 px or more).
#pragma once
#include "../../os/app.h"

namespace relax {

struct Rng {
    uint32_t s = 2463534242u;
    void seed(uint32_t v) { s = v ? v : 2463534242u; }
    uint32_t next() { s ^= s << 13; s ^= s >> 17; s ^= s << 5; return s; }
    int below(int n) { return (int)(next() % (uint32_t)n); }
};

class Game {
public:
    virtual const char* name() const = 0;
    virtual const char* meta() const = 0;  // short status for the list card
    virtual void newGame(uint32_t seed) = 0;
    virtual void draw(Canvas& c) const = 0;
    virtual bool onEvent(Context& ctx, const InputEvent& e) = 0;

    // Shared layout: a caption, the "New game" button at the top right, the board below.
    static constexpr int kHeaderBaseline = 96;
    static Rect newButton() { return Rect(kScreenW - 28 - 150, 66, 150, 44); }
    static void button(Canvas& c, const Rect& r, const char* label, bool on, bool big = false);
    static void drawHeader(Canvas& c, const char* caption);
};

class Game2048 : public Game {
public:
    const char* name() const override { return "2048"; }
    const char* meta() const override;
    void newGame(uint32_t seed) override;
    void draw(Canvas& c) const override;
    bool onEvent(Context& ctx, const InputEvent& e) override;

private:
    bool move(int dir);  // 0 left, 1 right, 2 up, 3 down; false if nothing moved
    void spawn();
    bool canMove() const;
    uint8_t v_[16] = {};  // exponents: 1 = 2, 2 = 4, ...
    int score_ = 0;
    bool won_ = false, over_ = false;
    Rng rng_;
    mutable char meta_[24] = {};
};

class Minesweeper : public Game {
public:
    static constexpr int kCols = 8, kRows = 10, kMines = 12, kCell = 53;
    const char* name() const override { return "Minesweeper"; }
    const char* meta() const override;
    void newGame(uint32_t seed) override;
    void draw(Canvas& c) const override;
    bool onEvent(Context& ctx, const InputEvent& e) override;

private:
    static Rect cellRect(int i);
    void placeMines(int safe);
    int around(int i) const;
    void reveal(int i);
    bool mine_[kCols * kRows] = {}, open_[kCols * kRows] = {}, flag_[kCols * kRows] = {};
    bool placed_ = false, lost_ = false, won_ = false, flagMode_ = false;
    int boom_ = -1;
    Rng rng_;
    mutable char meta_[24] = {};
};

class Sudoku : public Game {
public:
    static constexpr int kCell = 46;
    const char* name() const override { return "Sudoku"; }
    const char* meta() const override;
    void newGame(uint32_t seed) override;
    void draw(Canvas& c) const override;
    bool onEvent(Context& ctx, const InputEvent& e) override;

private:
    static Rect cellRect(int i);
    static Rect padRect(int k);  // 0..8 = digits 1..9, 9 = erase
    bool conflict(int i) const;
    bool solved() const;
    uint8_t given_[81] = {}, value_[81] = {};
    int sel_ = -1;
    Rng rng_;
    mutable char meta_[24] = {};
};

}  // namespace relax
