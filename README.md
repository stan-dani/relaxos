# RelaxOS

A calm, e-ink-first operating system for the Seeed reTerminal Sticky (ESP32-S3, 3.97" 800×480
touch e-paper). Ten apps: **Wall** (your own pages of widgets from the other apps), Clock,
Photos, Notes, To-do, Calendar, Weather, Reader, Games and **Drift** (slow ambient scenes by
colour cycling). Most share one pattern: a list of designs, then one design full screen. See
[docs/PLAN.md](docs/PLAN.md).

**Status: phases 0–4 done, phase 5 (power and polish) in progress; open work is in the GitHub
issues.** It runs on the Sticky: weather, an ICS calendar, a battery log, light and deep sleep.

- **Setup app:** open `http://relaxos.local` (tap the status pill first to turn Wi-Fi on). Home
  (status and quick actions), Wall, Library, Lists and Settings; save it to your phone's home screen.
- **Wall:** arrange widgets on a 4 × 8 grid, at any size, then pick one of eight styles (Boxes,
  Bento, Newspaper, Terminal, Poster, Planner, Timeline, Dials). Every app has a widget; Photos,
  Games, Reader and Drift can show a chosen photo, game, book or scene, and a tap opens it. Walls
  can be full screen, without the status pill. Ready-made designs are starting points.
- **Reader:** EPUB books (memory card or internal) on a cover carousel, each with its own cover in
  black and white, and manga: `bash setup-mac.sh manga book.cbz` cuts the pages into panels
  (`.rlx`) for the small screen. Add books in the setup app or with `bash setup-mac.sh books <address>`.
- **Games:** Chess, 2048 and six of Simon Tatham's puzzles (Sudoku, Mines, Pattern, Light Up,
  Bridges, Net).
- **Drift:** Lake, Rain, Snow, Night and Falls. Each scene is drawn once into a map of palette
  entries; a frame only turns the palette (one look-up a pixel), about a frame a second on e-paper.

## Screenshots

From the browser simulator, which runs the same code as the device. Every app starts with a list
of designs (top), and a tap opens one full screen (bottom). The last two are the dock (button 2)
and the sleeping screen: the pill shows a moon and when the Sticky fell asleep.

![All apps](docs/images/screens/overview-apps.png)

![Apps opened](docs/images/screens/overview-open.png)

The Wall (Morning, Reading and Calm walls) and the Reader's shelf:

![Wall and Reader](docs/images/screens/overview-wall-reader.png)

One wall in the eight styles, and the setup app on a phone:

![Wall styles](docs/images/screens/overview-wall-styles.png)

![Setup app](docs/images/screens/setup-app-phone.png)

Single screens are in [docs/images/screens](docs/images/screens).

## Design

The first design canvas (made before the code), portrait as the Sticky is held, and the early
landscape explorations. Single screens are in [docs/images/design](docs/images/design). Sample
photos are left out of the renders.

![Design, portrait](docs/images/design/overview-portrait.png)

![Design explorations, landscape](docs/images/design/overview-landscape.png)

## Browser simulator

The same C++ core, compiled to WebAssembly, in a page that plays back every refresh like an
e-paper panel: per-mode delay, the black-and-white flash of a full refresh, and ghosting that
builds up with partial refreshes. A stats panel logs each refresh (reason, mode, size, share of
the screen) and the RefreshManager's ghosting estimate.

```sh
./build-web.sh          # needs clang + wasm-ld (LLVM 15+), python3 with Pillow, and wasi-sysroot
                        # + libclang_rt.builtins-wasm32 from wasi-sdk 25 in ~/wasi (see build-web.sh)
open dist/index.html    # any browser, no server needed
```

Controls: click or drag on the screen (touch), the three buttons on the right edge (near the top) or keys <kbd>1</kbd>–<kbd>3</kbd>, <kbd>M</kbd> for
+1 minute, <kbd>F</kbd> for a full refresh, a battery slider. Button 1 selects (hold: voice
assistant), button 2 loops through the dock, button 3 loops through the open app (hold: back).

## Dock design

The dock holds 8 apps in one column. Each further 8 apps add a column, and with a third column
(17–24 apps) it covers the whole screen. These are the options we compared (option 2 was chosen,
adapted to keep 8 per column):

![Dock options](docs/images/dock/overview.png)

| Today, 8 apps | Option 2: more columns | Option 1: favourites | Option 1: all apps | Option 3: two pages |
|---|---|---|---|---|
| ![](docs/images/dock/today-8-apps.png) | ![](docs/images/dock/option-2-two-columns.png) | ![](docs/images/dock/option-1-favourites.png) | ![](docs/images/dock/option-1-all-apps.png) | ![](docs/images/dock/option-3-two-pages.png) |

## Tests

```sh
./run-tests.sh                                              # RefreshManager unit tests
node tools/snapshot.mjs build/relaxos.wasm out.pgm 14:33   # render headless, print refresh events
```

## Layout

```
src/core/       types, float math, text helpers (no STL, no heap)
src/hal/        DisplayDriver interface; web/ = simulator exports, sticky/ = device (phase 0 stub)
src/gfx/        canvas renderer, bitmap fonts, line icons
src/os/         System, InputManager, RefreshManager, GalleryApp, dock, status pill
src/apps/       the nine apps (wall/ = Wall) (reader/ = Reader; games/ = Chess, 2048, tatham/ puzzles)
src/hal/sticky/reader/  EPUB books on the Sticky; atomic14/ = the book engine (see Credits)
tools/          font generator, wasm inliner, headless snapshot
web/            simulator page
assets/fonts/   Inter, Literata (SIL OFL) and DejaVu Sans (chess pieces); see LICENSE-*.txt
```

## Device build

`platformio.ini` has an `env:sticky` starting point. Run `python3 tools/gen_fonts.py` first. It has
not been built against the hardware yet: phase 0 confirms the board settings, display controller,
touch controller and button pins.

## Credits

- **Book engine:** the Reader opens and lays out EPUB files with the engine of
  [diy-esp32-epub-reader](https://github.com/atomic14/diy-esp32-epub-reader) by Chris Greening
  (atomic14), MIT licence. It is also the project that
  [CrossPoint Reader](https://github.com/crosspoint-reader/crosspoint-reader) started from, which
  inspired the Reader. The copied files are in `src/hal/sticky/reader/atomic14/` with their licence;
  RelaxOS's changes are noted at the top of each changed file.
- **miniz** (MIT) for unzipping and **TinyXML-2** (zlib licence) for XML, both used by the book
  engine; their licences are next to them in `src/hal/sticky/reader/atomic14/`.
- **Fonts:** [Inter](https://rsms.me/inter/) for the interface and
  [Literata](https://github.com/googlefonts/literata) for books, both SIL Open Font License 1.1.
- **Chess engine:** [mcu-max](https://github.com/Gissio/mcu-max) by Gissio (based on H.G. Muller's
  micro-Max), MIT licence, in `src/apps/games/mcu-max/` with its licence; the board and controls
  are RelaxOS's. Chess pieces are drawn from the DejaVu Sans symbols (Bitstream Vera licence,
  `assets/fonts/LICENSE-DejaVu.txt`).
- **Puzzles:** Sudoku (Solo), Mines, Pattern, Light Up, Bridges and Net are from
  [Simon Tatham's Portable Puzzle Collection](https://www.chiark.greenend.org.uk/~sgtatham/puzzles/),
  MIT licence, copyright Simon Tatham and contributors (see `src/apps/games/tatham/LICENCE.txt`).
  The files are unchanged apart from a note at the top of `puzzles.h`; RelaxOS adds the front end
  (`pz_glue.c`, `tatham_game.cpp`) that draws them in black and white for e-paper.
- **2048** follows Gabriele Cirulli's game; the code is written for RelaxOS.
