// Chess for RelaxOS: the board, input and screen are RelaxOS's; the engine is mcu-max (mcu-max/).
#include "games.h"
#include "../ui.h"
#include "../../core/store.h"
#include "../../core/text.h"
#include "../../gen/fonts.h"
#include "mcu-max/mcu-max.h"

namespace relax {

namespace {
const char* const kLevels[] = {"Easy", "Medium", "Hard"};
const uint32_t kNodes[] = {400, 4000, 25000};  // search size per level

int fileOf(int sq) { return MCUMAX_SQUARE_FILE(sq); }
int rankOf(int sq) { return MCUMAX_SQUARE_RANK(sq); }
bool dark(int file, int rank) { return (file + rank) % 2 == 0; }  // a1 is dark

// Diagonal stripes, 3 px wide: the dark squares (no single-pixel pattern for the panel).
void hatch(Canvas& c, const Rect& r) {
    Rect old = c.clip();
    c.setClip(r.intersect(old));
    for (int k = -r.h; k < r.w; k += 10) c.line((float)(r.x + k), (float)r.y, (float)(r.x + k + r.h), (float)(r.y + r.h), 3, kInk);
    c.setClip(old);
}

void utf8(uint32_t cp, char* out) {  // U+265A..265F are three bytes
    out[0] = (char)(0xE0 | (cp >> 12));
    out[1] = (char)(0x80 | ((cp >> 6) & 0x3F));
    out[2] = (char)(0x80 | (cp & 0x3F));
    out[3] = 0;
}

void piece(Canvas& c, const Rect& r, mcumax_piece p) {
    static const uint16_t kCp[] = {0, 0x265F, 0x265E, 0x265D, 0x265C, 0x265B, 0x265A};
    int type = MCUMAX_PIECE_TYPE(p);
    if (type < 1 || type > 6) return;
    const Glyph* g = P52.find(kCp[type]);
    if (!g) return;
    char s[4];
    utf8(kCp[type], s);
    int x = r.x + (r.w - g->w) / 2 - g->left, base = r.y + (r.h - g->h) / 2 - g->top;
    c.text(P52, x, base, s, kInk);
    if (MCUMAX_PIECE_COLOR(p) == MCUMAX_WHITE) c.text(P52W, x, base, s, kPaper);
}
}  // namespace

Rect Chess::squareRect(int file, int rank) { return Rect(kBoardX + file * kSq, kBoardY + (7 - rank) * kSq, kSq, kSq); }

const char* Chess::meta() const {
    TextBuf<24> m;
    m.add(kLevels[level_]);
    copyText(meta_, sizeof meta_, m.c_str());
    return meta_;
}

void Chess::refreshMoves() {
    mcumax_move buf[256];
    uint32_t n = mcumax_search_valid_moves(buf, 256);
    moveCount_ = n > 256 ? 256 : (int)n;
    for (int i = 0; i < moveCount_; i++) { moves_[i][0] = buf[i].from; moves_[i][1] = buf[i].to; }
    state_ = (int)mcumax_get_game_state();
}

void Chess::newGame(uint32_t) {
    mcumax_init();
    played_ = 0;
    sel_ = -1;
    thinking_ = false;
    refreshMoves();
}

void Chess::replay() {
    mcumax_init();
    for (int i = 0; i < played_; i++) {
        mcumax_move m;
        m.from = history_[i][0];
        m.to = history_[i][1];
        mcumax_play_move(m);
    }
    refreshMoves();
}

void Chess::draw(Canvas& c) const {
    drawHeader(c, "You play white");
    int lastFrom = -1, lastTo = -1;
    if (played_ && played_ % 2 == 0) { lastFrom = history_[played_ - 1][0]; lastTo = history_[played_ - 1][1]; }
    for (int rank = 0; rank < 8; rank++)
        for (int file = 0; file < 8; file++) {
            Rect r = squareRect(file, rank);
            int sq = MCUMAX_SQUARE(file, rank);
            mcumax_piece p = mcumax_get_piece((mcumax_square)sq);
            if (dark(file, rank)) {
                hatch(c, r);
                if (MCUMAX_PIECE_TYPE(p)) c.fillRoundRect(r.x + 4.0f, r.y + 4.0f, r.w - 8.0f, r.h - 8.0f, 8, kPaper);
            }
            if (sq == lastFrom || sq == lastTo) {  // the Sticky's last move: corner marks
                const int L = 14, t = 4;
                c.fillRect(Rect(r.x, r.y, L, t), kInk); c.fillRect(Rect(r.x, r.y, t, L), kInk);
                c.fillRect(Rect(r.right() - L, r.y, L, t), kInk); c.fillRect(Rect(r.right() - t, r.y, t, L), kInk);
                c.fillRect(Rect(r.x, r.bottom() - t, L, t), kInk); c.fillRect(Rect(r.x, r.bottom() - L, t, L), kInk);
                c.fillRect(Rect(r.right() - L, r.bottom() - t, L, t), kInk); c.fillRect(Rect(r.right() - t, r.bottom() - L, t, L), kInk);
            }
            piece(c, r, p);
            if (sq == sel_) {
                c.strokeRoundRect(r.x + 2.0f, r.y + 2.0f, r.w - 4.0f, r.h - 4.0f, 6, 4, kInk);
            }
        }
    // Where the selected piece can go: a dot on an empty square, a ring around a capture.
    if (sel_ >= 0)
        for (int i = 0; i < moveCount_; i++) {
            if (moves_[i][0] != sel_) continue;
            int to = moves_[i][1];
            Rect r = squareRect(fileOf(to), rankOf(to));
            float cx = r.x + r.w / 2.0f, cy = r.y + r.h / 2.0f;
            if (MCUMAX_PIECE_TYPE(mcumax_get_piece((mcumax_square)to))) {
                c.strokeRoundRect(r.x + 3.0f, r.y + 3.0f, r.w - 6.0f, r.h - 6.0f, 10, 5, kInk);
            } else {
                c.disc(cx, cy, 12, kPaper);
                c.disc(cx, cy, 8, kInk);
            }
        }
    c.strokeRoundRect(kBoardX - 3.0f, kBoardY - 3.0f, 8 * kSq + 6.0f, 8 * kSq + 6.0f, 4, 3, kInk);

    const char* status;
    bool whiteToMove = mcumax_get_current_side() == MCUMAX_WHITE;
    if (thinking_) status = "The Sticky is thinking…";
    else if (state_ == MCUMAX_GAME_CHECKMATE) status = whiteToMove ? "Checkmate · the Sticky wins" : "Checkmate · you win!";
    else if (state_ == MCUMAX_GAME_STALEMATE) status = "Stalemate · a draw";
    else if (state_ == MCUMAX_GAME_CHECK) status = "Check! Your move";
    else status = sel_ >= 0 ? "Tap where it goes" : "Your move: tap a piece";
    c.text(F22_6, kMargin, 624, status, kInk);

    TextBuf<24> lv;
    lv.add("Level: ").add(kLevels[level_]);
    button(c, levelRect(), lv.c_str(), false);
    button(c, undoRect(), "Undo", false);
}

bool Chess::onEvent(Context& ctx, const InputEvent& e) {
    const Rect board(kBoardX - 4, kBoardY - 4, 8 * kSq + 8, 8 * kSq + 8);
    const Rect below(0, kBoardY + 8 * kSq + 4, kScreenW, kScreenH - (kBoardY + 8 * kSq + 4));
    if (e.action != Action::Tap) return false;
    if (newButton().contains(e.x, e.y)) {
        if (thinking_) return true;
        newGame(0);
        ctx.invalidate(Rect(0, 60, kScreenW, kScreenH - 60), "new game");
        return true;
    }
    if (levelRect().contains(e.x, e.y)) {
        level_ = (level_ + 1) % 3;
        ctx.invalidate(levelRect(), "chess level");
        return true;
    }
    if (undoRect().contains(e.x, e.y)) {
        if (thinking_ || played_ == 0) return true;
        played_ -= played_ % 2 == 0 ? 2 : 1;  // back to before your last move
        if (played_ < 0) played_ = 0;
        sel_ = -1;
        replay();
        ctx.invalidate(board.unite(below), "undo");
        return true;
    }
    if (!board.contains(e.x, e.y)) return false;
    if (thinking_ || state_ >= MCUMAX_GAME_STALEMATE || mcumax_get_current_side() != MCUMAX_WHITE) return true;
    int file = (e.x - kBoardX) / kSq, rank = 7 - (e.y - kBoardY) / kSq;
    if (file < 0 || file > 7 || rank < 0 || rank > 7) return true;
    int sq = MCUMAX_SQUARE(file, rank);
    mcumax_piece p = mcumax_get_piece((mcumax_square)sq);
    bool own = MCUMAX_PIECE_TYPE(p) && MCUMAX_PIECE_COLOR(p) == MCUMAX_WHITE;
    if (sel_ >= 0) {
        for (int i = 0; i < moveCount_; i++) {
            if (moves_[i][0] != sel_ || moves_[i][1] != sq) continue;
            mcumax_move m;
            m.from = (mcumax_square)sel_;
            m.to = (mcumax_square)sq;
            if (mcumax_play_move(m) && played_ < 400) {
                history_[played_][0] = m.from;
                history_[played_][1] = m.to;
                played_++;
            }
            sel_ = -1;
            state_ = (int)mcumax_get_game_state();
            thinking_ = state_ < MCUMAX_GAME_STALEMATE;  // the Sticky answers once your move is on screen
            ctx.invalidate(board.unite(below), "your move");
            return true;
        }
    }
    sel_ = own && sq != sel_ ? sq : -1;
    ctx.invalidate(board.unite(below), "select piece");
    return true;
}

void Chess::onIdle(Context& ctx) {
    if (!thinking_) return;
    mcumax_move m = mcumax_search_best_move(kNodes[level_], 30);
    if (m.from != MCUMAX_SQUARE_INVALID && mcumax_play_move(m) && played_ < 400) {
        history_[played_][0] = m.from;
        history_[played_][1] = m.to;
        played_++;
    }
    thinking_ = false;
    refreshMoves();
    ctx.invalidate(Rect(0, kBoardY - 4, kScreenW, kScreenH - kBoardY + 4), "the Sticky's move");
}

}  // namespace relax
