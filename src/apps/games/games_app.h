// Games: a shelf of small games (2048, Minesweeper, Sudoku). The list shows each game's board as
// it was left; opening one continues it. Swipe up or hold button 3 goes back to the list.
#pragma once
#include "../../os/gallery.h"
#include "games.h"

namespace relax {

class GamesApp : public GalleryApp {
public:
    GamesApp();
    const char* name() const override { return "Games"; }
    Icon icon() const override { return Icon::Games; }
    bool onEvent(Context& ctx, const InputEvent& e) override;

protected:
    const char* subtitle() const override { return "3 games · tap one to play"; }
    int itemCount() const override { return kGames; }
    const char* itemName(int i) const override { return games_[i]->name(); }
    const char* itemMeta(int i) const override { return games_[i]->meta(); }
    void drawItem(Canvas& c, int i, const Time& t) const override;

private:
    static constexpr int kGames = 3;
    Game2048 g2048_;
    Minesweeper mines_;
    Sudoku sudoku_;
    Game* games_[kGames];
    bool seeded_ = false;
};

}  // namespace relax
