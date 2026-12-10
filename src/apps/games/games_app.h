// Games: Chess (mcu-max), 2048, and six of Simon Tatham's puzzles (Sudoku, Mines, Pattern, Light Up,
// Bridges, Net). The list shows each game's board as
// it was left; opening one continues it. Swipe up or hold button 3 goes back to the list.
#pragma once
#include "../../os/gallery.h"
#include "games.h"
#include "tatham_game.h"

namespace relax {

class GamesApp : public GalleryApp {
public:
    GamesApp();
    const char* name() const override { return "Games"; }
    Icon icon() const override { return Icon::Games; }
    bool onEvent(Context& ctx, const InputEvent& e) override;
    void onIdle(Context& ctx) override { if (full_) games_[index_]->onIdle(ctx); }
    bool busy() const override { return full_ && games_[index_]->busy(); }

protected:
    const char* subtitle() const override { return "Tap a game to play"; }
    int itemCount() const override { return kGames; }
    const char* itemName(int i) const override { return games_[i]->name(); }
    const char* itemMeta(int i) const override { return games_[i]->meta(); }
    void drawItem(Canvas& c, int i, const Time& t) const override;

private:
    static constexpr int kGames = 8;
    Chess chess_;
    Game2048 g2048_;
    TathamGame solo_{PZ_SOLO, "Sudoku", "", nullptr, nullptr};
    TathamGame mines_{PZ_MINES, "Mines", "9x9n10", "Dig", "Flag"};
    TathamGame pattern_{PZ_PATTERN, "Pattern", "10x10", "Fill", "Dot"};
    TathamGame lightup_{PZ_LIGHTUP, "Light Up", "", "Bulb", "Dot"};
    TathamGame bridges_{PZ_BRIDGES, "Bridges", "", "Bridge", "Block"};
    TathamGame net_{PZ_NET, "Net", "", "Turn left", "Turn right"};
    Game* games_[kGames];
    bool seeded_ = false;
};

}  // namespace relax
