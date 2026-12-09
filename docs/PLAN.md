# RelaxOS – implementation plan

The living version of this plan is the Claude doc
[RelaxOS – implementation plan](https://claude.ai/artifact/KyfgQXK9iK8Tf4fLPtn9XM).
This file is a copy for the repository; the doc wins if they differ.

## Goal and scope

RelaxOS v1 is a C++ firmware for the Seeed reTerminal Sticky that runs six apps (Clock, Photos,
Notes, To-do, Calendar, Weather) in one shared pattern: a list of designs, then one design full
screen. It is built in six phases, starting with a browser simulator so the UI can be iterated
and shared without flashing the device.

In v1:

- The canvas design: Inter-based UI, status pill floating top right, hidden overlay dock on the
  left edge, list (2×2 cards) and full-screen views per app.
- Gestures (swipe left/right, swipe down, left-edge swipe) and hardware buttons for every action.
- A refresh manager that picks partial or full refresh and keeps ghosting under control.
- Deep sleep between updates, waking on touch, button or timer.
- Data: local notes and lists, photos from storage, weather from a public API, calendar from an
  ICS link.

Not in v1: runtime-loaded apps, landscape layouts, writing notes on the device.

## Hardware

ESP32-S3R8 (8 MB PSRAM), 3.97" 800×480 touch e-paper, Wi-Fi 2.4 GHz, Bluetooth 5.0, 750 mAh,
temperature/humidity sensor, accelerometer, three buttons (on the right edge, near the top, in phone position), microphone.

To confirm in phase 0: display controller and its partial-refresh modes, touch controller and its
wake interrupt, the three buttons' GPIOs and which can wake from deep sleep, flash size.

## Architecture

Five layers; apps only describe what to draw, and the RefreshManager alone decides when and how
the panel updates.

| Layer | Parts |
| --- | --- |
| Apps | Clock, Photos, Notes, To-do, Calendar, Weather |
| App framework | AppManager (lifecycle, back stack), GalleryApp (list + full screen, paging) |
| System | InputManager, RefreshManager, overlay layer (status pill, dock), services |
| Graphics | framebuffers (app + overlay), renderer, fonts and icons |
| Hardware layer | Sticky drivers, browser simulator (the only part that differs per target) |

## Key decisions

| Decision | Choice |
| --- | --- |
| Language | C++17, no STL and no heap in the core, so the same code builds for ESP32 and WebAssembly |
| Framework | ESP-IDF via PlatformIO, Arduino as a component |
| UI rendering | Own small renderer |
| Fonts | Inter pre-rendered to 4-level (2-bit) bitmap fonts at fixed sizes |
| Icons | Line icons drawn from stroke primitives at any size (changed from pre-rendered bitmaps in phase 1) |
| Photos | Dithered to 1-bit before upload |
| Storage | LittleFS for data, NVS for Wi-Fi keys |
| Apps | Compiled in behind one `App` interface |
| Data in | Open-Meteo, ICS link, the Sticky's own web page |
| Simulator | The same C++ compiled to WebAssembly with clang, running in the browser |

## Phases

### Phase 0 – Hardware bring-up
- [ ] Build and flash Seeed's display example; identify display controller, touch controller,
      button GPIOs and flash size.
- [ ] Measure full and partial refresh times; log touch and buttons.

Done when: a test pattern draws, a 112×34 px rectangle updates with a partial refresh, every touch
and button press is logged.

### Phase 1 – Core and simulator
- [x] `DisplayDriver` interface; browser simulator implementation (WebAssembly).
- [x] Simulator page: device frame, mouse = touch, three right-edge buttons (keys 1–3) = hardware buttons.
- [x] E-ink effects: refresh delay per mode, full-refresh flash, ghosting that builds up.
- [x] Refresh stats panel: reason, mode, area, share of screen, ghosting level.
- [x] Renderer: rects, rounded rects, lines, circles, bitmap-font text.
- [x] Font pipeline: `tools/gen_fonts.py` turns Inter into C++ glyph tables.
- [x] `RefreshManager`: merges dirty rectangles, aligns to 8 px, counts ghosting, forces a full
      refresh when due.
- [ ] Sticky implementation of `DisplayDriver` (needs phase 0 answers).

Done when: the Clock "Classic" face and the status pill look the same in the browser simulator and
on the Sticky, and the stats panel shows the minute tick as one small partial refresh.

### Phase 2 – Input, navigation, app framework
InputManager (gestures, button short/long/double), `App` interface, AppManager, GalleryApp,
overlay dock and status pill as system layers.

### Phase 3 – The six apps with local data
### Phase 4 – Connectivity and data
### Phase 5 – Power and polish
### Later
Landscape layouts, runtime apps, voice notes, OTA updates.

## Decisions taken

- Battery life: as long as possible; asleep by default, phase 5 measures and cuts sleep current
  and wakeups.
- Notes and lists: the Sticky's own web page first, other connections after v1.
- Photos: web-page uploads are enough for v1.
- Landscape: not in v1.
