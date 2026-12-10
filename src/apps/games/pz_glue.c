// RelaxOS front end for Simon Tatham's Portable Puzzle Collection (tatham/, MIT licence).
// Runs one midend per puzzle and turns its drawing calls into rpz_* calls (pz_api.h).
#include <stdlib.h>
#include <string.h>
#include "tatham/puzzles.h"
#include "pz_api.h"

struct frontend {
    int g;
    midend *me;
    bool timer;
};

static const game *const kGames[PZ_COUNT] = {&bridges, &lightup, &mines, &net, &pattern, &solo};
static struct frontend gFe[PZ_COUNT];
static unsigned gSeed = 12345;

void fatal(const char *fmt, ...) { (void)fmt; abort(); }
void frontend_default_colour(frontend *fe, float *out) { (void)fe; out[0] = out[1] = out[2] = 1.0f; }
void activate_timer(frontend *fe) { fe->timer = true; }
void deactivate_timer(frontend *fe) { fe->timer = false; }
void get_random_seed(void **randseed, int *randseedsize) {
    unsigned *s = snew(unsigned);
    *s = gSeed = gSeed * 1103515245u + 12345u;
    *randseed = s;
    *randseedsize = sizeof(unsigned);
}
// Printing is not used on the Sticky.
void document_add_puzzle(document *doc, const game *game, game_params *par, game_ui *ui,
                         game_state *st, game_state *st2) {
    (void)doc; (void)game; (void)par; (void)ui; (void)st; (void)st2;
}

static int fg(drawing *dr) { return GET_HANDLE_AS_TYPE(dr, frontend)->g; }

static void d_text(drawing *dr, int x, int y, int fonttype, int fontsize, int align, int colour, const char *text) {
    (void)fonttype;
    rpz_text(fg(dr), x, y, fontsize, align, colour, text);
}
static void d_rect(drawing *dr, int x, int y, int w, int h, int colour) { rpz_rect(fg(dr), x, y, w, h, colour); }
static void d_line(drawing *dr, int x1, int y1, int x2, int y2, int colour) {
    rpz_line(fg(dr), (float)x1, (float)y1, (float)x2, (float)y2, 1.0f, colour);
}
static void d_thick(drawing *dr, float t, float x1, float y1, float x2, float y2, int colour) {
    rpz_line(fg(dr), x1, y1, x2, y2, t, colour);
}
static void d_polygon(drawing *dr, const int *coords, int n, int fill, int outline) { rpz_polygon(fg(dr), coords, n, fill, outline); }
static void d_circle(drawing *dr, int cx, int cy, int r, int fill, int outline) { rpz_circle(fg(dr), cx, cy, r, fill, outline); }
static void d_update(drawing *dr, int x, int y, int w, int h) { rpz_update(fg(dr), x, y, w, h); }
static void d_clip(drawing *dr, int x, int y, int w, int h) { rpz_clip(fg(dr), x, y, w, h); }
static void d_unclip(drawing *dr) { rpz_unclip(fg(dr)); }
static void d_start(drawing *dr) { (void)dr; }
static void d_end(drawing *dr) { (void)dr; }
static void d_status(drawing *dr, const char *text) { rpz_status_bar(fg(dr), text); }

struct blitter { int w, h; unsigned char *px; };
static blitter *d_blitter_new(drawing *dr, int w, int h) {
    (void)dr;
    blitter *b = snew(blitter);
    b->w = w; b->h = h;
    b->px = (unsigned char *)smalloc((size_t)(w > 0 ? w : 1) * (h > 0 ? h : 1));
    return b;
}
static void d_blitter_free(drawing *dr, blitter *b) { (void)dr; sfree(b->px); sfree(b); }
static void d_blitter_save(drawing *dr, blitter *b, int x, int y) { rpz_blit(fg(dr), b->px, x, y, b->w, b->h, 1); }
static void d_blitter_load(drawing *dr, blitter *b, int x, int y) { rpz_blit(fg(dr), b->px, x, y, b->w, b->h, 0); }
static char *d_text_fallback(drawing *dr, const char *const *strings, int n) {
    (void)dr; (void)n;
    return dupstr(strings[n - 1]);  // the last one is plain ASCII
}

static const drawing_api kApi = {
    1,
    d_text, d_rect, d_line, d_polygon, d_circle, d_update, d_clip, d_unclip, d_start, d_end, d_status,
    d_blitter_new, d_blitter_free, d_blitter_save, d_blitter_load,
    NULL, NULL, NULL, NULL, NULL, NULL,  // printing
    NULL, NULL,                          // line width, dotted lines: printing only
    d_text_fallback, d_thick,
};

// Animations and the "solved" flash: run them to the end at once (e-paper cannot animate).
static void finish(frontend *fe) {
    // (A few steps only: some puzzles keep the timer for their clock, which never stops.)
    for (int i = 0; i < 4 && fe->timer; i++) midend_timer(fe->me, 10.0f);
}

void *pz_alloc(int bytes) { return malloc((size_t)bytes); }

void pz_mouse(int g, int x, int y, int step, int right) {
    static const int kLeft[] = {LEFT_BUTTON, LEFT_DRAG, LEFT_RELEASE}, kRight[] = {RIGHT_BUTTON, RIGHT_DRAG, RIGHT_RELEASE};
    midend_process_key(gFe[g].me, x, y, right ? kRight[step] : kLeft[step]);
    finish(&gFe[g]);
}

void pz_seed(unsigned seed) { gSeed = seed ? seed : 1; }
const char *pz_name(int g) { return kGames[g]->name; }

void pz_start(int g, const char *params, int maxw, int maxh, int *w, int *h) {
    frontend *fe = &gFe[g];
    fe->g = g;
    if (!fe->me) fe->me = midend_new(fe, kGames[g], &kApi, fe);
    if (params && *params) {
        game_params *p = kGames[g]->default_params();
        kGames[g]->decode_params(p, params);
        midend_set_params(fe->me, p);
        kGames[g]->free_params(p);
    }
    midend_new_game(fe->me);
    *w = maxw;
    *h = maxh;
    midend_size(fe->me, w, h, true, 1.0);
    finish(fe);
}

void pz_new_game(int g) {
    midend_new_game(gFe[g].me);
    finish(&gFe[g]);
}
void pz_redraw(int g) { midend_redraw(gFe[g].me); }
void pz_force_redraw(int g) { midend_force_redraw(gFe[g].me); }

void pz_tap(int g, int x, int y, int right) {
    midend *me = gFe[g].me;
    midend_process_key(me, x, y, right ? RIGHT_BUTTON : LEFT_BUTTON);
    midend_process_key(me, x, y, right ? RIGHT_RELEASE : LEFT_RELEASE);
    finish(&gFe[g]);
}
void pz_drag(int g, int x0, int y0, int x1, int y1) {
    midend *me = gFe[g].me;
    midend_process_key(me, x0, y0, LEFT_BUTTON);
    midend_process_key(me, x1, y1, LEFT_DRAG);
    midend_process_key(me, x1, y1, LEFT_RELEASE);
    finish(&gFe[g]);
}
void pz_key(int g, int key) {
    midend_process_key(gFe[g].me, 0, 0, key);
    finish(&gFe[g]);
}
void pz_undo(int g) {
    midend_process_key(gFe[g].me, 0, 0, UI_UNDO);
    finish(&gFe[g]);
}
int pz_status(int g) { return gFe[g].me ? midend_status(gFe[g].me) : 0; }
int pz_colours(int g, const float **rgb) {
    int n = 0;
    *rgb = midend_colours(gFe[g].me, &n);
    return n;
}
