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
    // Deferred work once the screen is up to date (the computer's chess move); see App::onIdle.
    virtual void onIdle(Context& ctx) { (void)ctx; }
    virtual bool busy() const { return false; }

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

// Chess against the Sticky, with the mcu-max engine (by Gissio, MIT; mcu-max/). You play white.
class Chess : public Game {
public:
    static constexpr int kSq = 56, kBoardX = (kScreenW - 8 * 56) / 2, kBoardY = 124;
    const char* name() const override { return "Chess"; }
    const char* meta() const override;
    void newGame(uint32_t seed) override;
    void draw(Canvas& c) const override;
    bool onEvent(Context& ctx, const InputEvent& e) override;
    void onIdle(Context& ctx) override;
    bool busy() const override { return thinking_; }

private:
    static Rect squareRect(int file, int rank);  // rank 0 = white's back rank, at the bottom
    static Rect levelRect() { return Rect(28, 676, 200, 72); }
    static Rect undoRect() { return Rect(252, 676, 200, 72); }
    void refreshMoves();  // the legal moves for the side to move
    void replay();        // rebuild the engine's position from the move history
    uint8_t moves_[256][2] = {};  // legal moves: from, to (mcu-max squares)
    int moveCount_ = 0;
    uint8_t history_[400][2] = {};
    int played_ = 0;
    int sel_ = -1;  // selected square (mcu-max), -1 for none
    int level_ = 1;  // 0 easy, 1 medium, 2 hard
    bool thinking_ = false;
    int state_ = 0;  // mcumax_game_state
    mutable char meta_[24] = {};
};

}  // namespace relax
