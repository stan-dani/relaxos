#include "games_app.h"

namespace relax {

GamesApp::GamesApp() : games_{&chess_, &g2048_, &solo_, &mines_, &pattern_, &lightup_, &bridges_, &net_} {
    for (int i = 0; i < kGames; i++) games_[i]->newGame(0x9E3779B9u * (uint32_t)(i + 1));
}

void GamesApp::drawItem(Canvas& c, int i, const Time&) const { games_[i]->draw(c); }

bool GamesApp::onEvent(Context& ctx, const InputEvent& e) {
    if (!seeded_) {  // new boards from the clock, so every start of the Sticky deals new games
        const Time& t = ctx.time();
        uint32_t seed = (uint32_t)(t.year * 372 + t.month * 31 + t.day) * 86400u + t.hour * 3600u + t.minute * 60u + t.second;
        for (int i = 0; i < kGames; i++) games_[i]->newGame(seed * 2654435761u + (uint32_t)i * 97u);
        seeded_ = true;
    }
    if (full_ && e.action != Action::SwipeUp && e.action != Action::Back) {
        if (games_[index_]->onEvent(ctx, e)) return true;
        // In a game, button 3 and side swipes do not jump to the next game.
        if (e.action == Action::Next || e.action == Action::SwipeLeft || e.action == Action::SwipeRight) return true;
    }
    return GalleryApp::onEvent(ctx, e);
}

}  // namespace relax
