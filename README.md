# RelaxOS

A calm, e-ink-first operating system for the Seeed reTerminal Sticky (ESP32-S3, 3.97" 800×480
touch e-paper). Six apps (Clock, Photos, Notes, To-do, Calendar, Weather) share one pattern: a
list of designs, then one design full screen. See [docs/PLAN.md](docs/PLAN.md).

**Status: phase 1 (core and browser simulator).** The core draws the Clock "Classic" face and the
status pill; the RefreshManager turns every change into the smallest refresh that covers it. The
Sticky's display driver waits on phase 0 (hardware bring-up).

## Browser simulator

The same C++ core, compiled to WebAssembly, in a page that plays back every refresh like an
e-paper panel: per-mode delay, the black-and-white flash of a full refresh, and ghosting that
builds up with partial refreshes. A stats panel logs each refresh (reason, mode, size, share of
the screen) and the RefreshManager's ghosting estimate.

```sh
./build-web.sh          # needs clang + wasm-ld (LLVM 15+) and python3 with Pillow
open dist/index.html    # any browser, no server needed
```

Controls: click or drag on the screen (touch), the three buttons on the right edge (near the top) or keys <kbd>1</kbd>–<kbd>3</kbd>, <kbd>M</kbd> for
+1 minute, <kbd>F</kbd> for a full refresh, a battery slider. In phase 1 input is recorded and
shown; gestures and navigation arrive in phase 2.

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
src/os/         RefreshManager, status pill, phase-1 system shell
src/apps/clock/ Classic face
tools/          font generator, wasm inliner, headless snapshot
web/            simulator page
assets/fonts/   Inter (SIL Open Font License, see LICENSE-Inter.txt)
```

## Device build

`platformio.ini` has an `env:sticky` starting point. Run `python3 tools/gen_fonts.py` first. It has
not been built against the hardware yet: phase 0 confirms the board settings, display controller,
touch controller and button pins.
