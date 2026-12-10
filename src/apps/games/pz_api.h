// The bridge between Simon Tatham's puzzles (C, tatham/) and RelaxOS (C++). pz_glue.c runs the
// puzzles' "midend"; the rpz_* drawing calls are answered by TathamGame (tatham_game.cpp).
#pragma once
#ifdef __cplusplus
extern "C" {
#endif

enum { PZ_BRIDGES, PZ_LIGHTUP, PZ_MINES, PZ_NET, PZ_PATTERN, PZ_SOLO, PZ_COUNT };

// Starts puzzle `g` with a parameter string ("9x9n10" for Mines, "" for the default) and fits it
// into maxw x maxh pixels; returns the size it takes in *w, *h. Seeds come from pz_seed().
void pz_start(int g, const char *params, int maxw, int maxh, int *w, int *h);
void pz_seed(unsigned seed);
void pz_new_game(int g);
void pz_redraw(int g);        // draws what changed (rpz_* calls)
void pz_force_redraw(int g);  // draws everything
// Input. right = the second mouse button (flag, mark, turn the other way).
void pz_tap(int g, int x, int y, int right);
// One raw mouse step: PZ_PRESS, PZ_DRAG or PZ_RELEASE, with the second button if right.
enum { PZ_PRESS, PZ_DRAG, PZ_RELEASE };
void pz_mouse(int g, int x, int y, int step, int right);
void pz_drag(int g, int x0, int y0, int x1, int y1);  // press at x0,y0, release at x1,y1
void pz_key(int g, int key);  // a typed character ('1'..'9', '\b')
void pz_undo(int g);
int pz_status(int g);  // +1 solved, -1 lost, 0 playing
int pz_colours(int g, const float **rgb);  // the puzzle's palette (3 floats per colour)
const char *pz_name(int g);
void *pz_alloc(int bytes);  // from the C library (the C++ side has none in the simulator)

// Answered by the C++ side. Coordinates are in the puzzle's own pixels.
void rpz_rect(int g, int x, int y, int w, int h, int colour);
void rpz_line(int g, float x1, float y1, float x2, float y2, float width, int colour);
void rpz_polygon(int g, const int *coords, int npoints, int fill, int outline);
void rpz_circle(int g, int cx, int cy, int r, int fill, int outline);
void rpz_text(int g, int x, int y, int size, int align, int colour, const char *text);
void rpz_update(int g, int x, int y, int w, int h);
void rpz_clip(int g, int x, int y, int w, int h);
void rpz_unclip(int g);
void rpz_status_bar(int g, const char *text);
void rpz_blit(int g, void *buf, int x, int y, int w, int h, int save);  // save = 1: screen -> buf

#define PZ_ALIGN_VCENTRE 0x100
#define PZ_ALIGN_HCENTRE 0x001
#define PZ_ALIGN_HRIGHT 0x002

#ifdef __cplusplus
}
#endif
