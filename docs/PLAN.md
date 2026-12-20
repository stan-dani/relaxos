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
- Gestures (swipe left/right, swipe up, left-edge swipe) and the three hardware buttons (see
  "Buttons") for every action.
- A voice assistant on a long press of button 1, using a speech-to-text service chosen in Settings.
- A refresh manager that picks partial or full refresh and keeps ghosting under control.
- Deep sleep between updates, waking on touch, button or timer.
- Data: local notes and lists, photos from storage, weather from a public API, calendar from an
  ICS link.

Not in v1: runtime-loaded apps, landscape layouts, writing notes on the device.

## Hardware

ESP32-S3R8 (8 MB PSRAM), 3.97" 800×480 touch e-paper, Wi-Fi 2.4 GHz, Bluetooth 5.0, 750 mAh,
temperature/humidity sensor, accelerometer, three buttons (on the right edge, near the top, in phone position), microphone.

Known from Seeed's documentation and the Seeed_GFX2 library: display controller SSD1677 or
SSD2677 (detected at start); partial refresh is black and white only, 4-level grey needs a full
refresh; GT911 touch (I2C SDA 3, SCL 2, INT 21); buttons from the top: GPIO 4 (Seeed's OK), GPIO 5
(UP), GPIO 6 (DOWN), active low; only GPIO 4, the top button, is documented as a deep-sleep wake source; BQ27220 battery gauge, PCF8563 clock,
SHT40 sensor, LSM6DS3TR-C accelerometer.

To confirm in phase 0 (`tools/hw-test`): real refresh times, whether grey survives later partial
refreshes, which GPIO is the top, middle and bottom button, whether touch or the other buttons can
wake from sleep.

Design consequence: in areas updated with a partial refresh, grey text and hairlines show as black
or white until the next full refresh. The simulator shows this.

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
| Framework | Arduino (`framework = arduino`) via PlatformIO; ESP-IDF functions called directly where needed (sleep, GPIO hold, RTC GPIO). Move to Arduino as an ESP-IDF component only if something needs `sdkconfig` (offline voice with ESP-SR, say) |
| UI rendering | Own small renderer |
| Fonts | Inter pre-rendered to 4-level (2-bit) bitmap fonts at fixed sizes |
| Icons | Line icons drawn from stroke primitives at any size (changed from pre-rendered bitmaps in phase 1) |
| Photos | Dithered to 1-bit before upload |
| Storage | LittleFS for data, NVS for Wi-Fi keys |
| Apps | Compiled in behind one `App` interface |
| Data in | Open-Meteo, ICS link, the Sticky's own web page |
| Simulator | The same C++ compiled to WebAssembly with clang, running in the browser |

## Buttons

The three buttons sit on the right edge near the top (phone position), numbered from the top.

| Button | Click | Hold |
| --- | --- | --- |
| 1 | Select: in the dock while it is open from button 2, otherwise in the open app | Voice assistant |
| 2 | Dock: next app, in a loop (the first click opens the dock) | Same as click |
| 3 | Open app: next item, in a loop, if the app needs it | Back (full screen to list) |

A dock opened with button 2 closes by itself 4 s after the last move is shown on screen. The map is one table
in `src/os/input.cpp`.

## Phases

### Phase 0 – Hardware bring-up

Results (`tools/hw-test`, 9 Dec 2026): controller SSD1677. Partial refresh 0.84 s for 112×34 px,
1.07 s for the whole screen; full black-and-white 2.16 s; full grey 2.72 s. Rotation 1 is upright
(buttons on the right). A partial refresh after a grey refresh scrambles the whole screen, so after
any grey refresh the next refresh must be a full one. The UI is therefore black and white (greys as
dot patterns); real grey only for a full-screen photo or an idle screen. Touch: GT911, coordinates already in 480×800 portrait.
Buttons: all three work, click and hold.

- [x] Build and flash Seeed's display example; identify display controller, touch controller,
      button GPIOs and flash size.
- [x] Measure full and partial refresh times; log touch and buttons.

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
- [x] Sticky implementation of `DisplayDriver` (Seeed_GFX2, rotation 1, black and white).
- [x] Black-and-white UI: solid text, 1-bit thumbnails.
- [x] Panel rule found on the device: no single-pixel patterns or meshes (dither, dotted lines,
      shrunk small text). The SSD1677 streaks along them. Thumbnails draw small text as bars.
- [x] Seeed_GFX2 patch: partial refreshes now send the displayed frame as the old image.

Done when: the Clock "Classic" face and the status pill look the same in the browser simulator and
on the Sticky, and the stats panel shows the minute tick as one small partial refresh.

### Phase 2 – Input, navigation, app framework
- [x] InputManager: tap, swipes, left-edge swipe; button click and hold (600 ms) with the button
      map above.
- [x] `App` interface and System (app switching, dock, status pill as overlay layers).
- [x] GalleryApp: 2×2 list with thumbnails, full-screen view, paging, back to the list.
- [x] Dock: left-edge swipe or button 2; button 2 loops through apps, button 1 selects, closes
      after 2 s.
- [x] Clock with three faces (Classic, Analog, Words); the other five apps as placeholders with
      their design lists.
- [x] Refresh model matching the Sticky: partial (black and white), full black and white, full grey.
- [x] Unit tests for the refresh manager, gestures and buttons.
- [ ] Button 1 hold: voice assistant entry point (recording screen in phase 4).
- [x] Touch and buttons wired on the Sticky (GT911, GPIO 4/5/6); battery from the BQ27220.

Done when: every app and design can be reached by touch alone and by buttons alone, in the
simulator and on the Sticky.

### Phase 3 – The six apps with local data
- [x] Clock: four faces (Classic, Analog, Words, Pixel); the minute tick redraws only the time.
- [x] Photos: four sample pictures drawn from solid shapes (no dithering: the panel streaks on it).
- [x] Notes: three sample notes, large text, voice-note chip.
- [x] To-do: three lists; tap an item (or button 1 for the next open one) to tick it.
- [x] Calendar: Today (with NEXT), Week, Month, Upcoming, from sample events around the real date.
- [x] Weather: Now, Hourly, 5 days from a sample forecast; Indoor from the Sticky's SHT40 sensor.
- [x] Data from files on flash (LittleFS) instead of built-in samples: notes, lists, photos and
      books are written by the Sticky's web pages (4.3) and kept on flash or the memory card.

Done when: all six apps match the canvas designs on the device, with sample data.

### Phase 4 – Connectivity and data
Built in steps, each flashed and tried on the Sticky:
- [x] 4.1 Wi-Fi setup: open network "RelaxOS-Setup" with a captive settings page; saved settings
      (LittleFS); internet time with the chosen time zone; settings page at http://relaxos.local;
      Wi-Fi state in the status pill; the setup network reopens if Wi-Fi fails for 30 s.
- [x] 4.2 Weather from Open-Meteo every 30 min (retry after 5), for the city set on the settings page;
      the sample forecast stays as the fallback while offline.
- [x] 4.3 Notes, lists and photos edited on the Sticky's content page (/content) and saved on flash;
      ticks on the device are saved too; photos converted in the browser to an e-ink-safe halftone
      (4 x 4 cells: white, corner 2 x 2 dot or full); lists with more than 4 items get list pages.
- [x] 4.4 Calendar from the ICS link every 20 min (retry after 5), streamed through a tested reader
      (folding, all-day, UTC, DAILY/WEEKLY/MONTHLY/YEARLY repeats, EXDATE, moved instances,
      cancelled); 7 days back to 60 ahead, 80 events; samples until a link is set.
- [x] 4.5 Voice assistant, mock: hold button 1 → Listening card → a sample sentence becomes a new
      item in the open to-do list, or a new note anywhere else (saved on flash). core/voice.cpp
      is the one place a real service plugs in.
- [ ] 4.5b Real voice: record with the microphone; the audio goes to a
      speech-to-text service and the text goes to the open app (a note, a to-do item). The
      service and its key are set on the settings page.

Done when: the Sticky runs a day on real data without a cable.

### Phase 5 – Power and polish
- [x] Wi-Fi only when needed: on for the sync (weather and calendar) every 30 minutes, every 2 hours
      below 15% battery, and for 3 minutes after the Sticky or its web page is used.
- [x] Light sleep when idle and Wi-Fi is off: wakes at the next minute, on a button or a touch;
      RAM and screen stay. Processor at 240 MHz: at 80 MHz drawing felt slow, and it sleeps when idle.
- [x] Sleep sooner: default 3 min (1/3/5/10/30/60/never); Wi-Fi no longer holds deep sleep off
      (only a sync, the setup network or web use in the last minute); hold button 2 for 1.5 s to
      sleep at once (after it is let go).
- [x] Asleep, each screen wakes only when it changes: Clock every minute (timer wake: the saved
      frame is drawn again and handed to the display library as the previous frame - patch 4 - so
      only the minute gets a fast refresh; the time is set from the internet once an hour),
      Weather and Calendar every hour (sync, full refresh), everything else never (the pill then
      shows the battery, not a time that would stop).
- [x] Wi-Fi off while the Sticky is used: on only for syncs, and for 5 minutes after a tap on the
      status pill (web pages; the bottom line shows the address).
- [ ] Measure: battery % over a night and a day of normal use (target: weeks, not a night).
      Battery log on flash (/battery.csv): %, voltage, average current, mAh left, Wi-Fi, wakeups;
      every 15 min and at boot, deep sleep and wake. Serial 'b' prints, 'B' clears; /api/battery.
- [x] Faster: draw only the changed region; one panel window for the copy; switching apps with a
      fast refresh; Seeed_GFX2 patch 2 keeps the controller awake between fast refreshes while in use.
- [x] Deep sleep after 10 min without use (5/10/30/60/never on the settings page): screen keeps its
      picture with an "Asleep since … · press a button" bar; Wi-Fi, touch and chip off; any button
      wakes (ext1 on GPIO 4/5/6), the app and screen are restored from RTC memory.
- [ ] First-launch gesture hints; settings screen on the device.

Done when: battery life is measured, sleep current and wakeups per hour are as low as the hardware
allows, and nobody needs the hints twice.

### Phase 6 – Reader and Games
- [x] Reader: EPUB books uploaded on the content page (/api/book), kept in /books on flash; opened
      and laid out with atomic14's diy-esp32-epub-reader engine (MIT) in Literata; headings, bold,
      italic, justified text; position per book kept on flash; tap halves, swipes or buttons turn
      pages. A sample book in the simulator and while no book is added. Not yet: pictures, tables.
      Books go on the microSD card (/sd/books, shares the panel's SPI bus) when one is in.
- [x] Chess against the Sticky: mcu-max engine (MIT), three levels, legal-move dots, undo; the
      engine answers after your move is on screen (App::onIdle).
- [x] Games: 2048 (arrow pad); six of Simon Tatham's puzzles (MIT): Sudoku, Mines, Pattern,
      Light Up, Bridges, Net. Front end pz_glue.c + tatham_game.cpp: each puzzle draws into its own
      picture; greys become 3 px stripes, per-puzzle colour tweaks; tap / mark modes, digit pad,
      Bridges by tapping two islands. The simulator links wasi-libc for them (build-web.sh).
      Boards are kept while the Sticky runs (not through deep sleep yet).
- [x] Dock fits 8 apps (cells shrink from 110 to 87 px above 6 apps).
- [x] Manga: `tools/hw-test/rlx_manga.py` (run with `setup-mac.sh manga <file>`) cuts a comic into
      panels and stacks them per screen as an `.rlx` file (1-bit, 480×740, with title, author and
      cover); the Reader shows them full screen.

### Phase 6b – Wall, Drift and the setup app
- [x] Wall: home screen of widgets on a 4×8 grid, up to 6 walls with up to 16 widgets each.
      Twelve kinds (Clock, Weather, Calendar, To-do, Reader, Notes, Photos, Games, Drift, Day,
      Battery, Indoor), any size from 1×1; a tap opens the app, or the chosen item in it.
- [x] Wall styles over your own arrangement: Boxes, Bento, Newspaper, Terminal, Poster, Planner,
      Timeline, Dials. Full-screen walls hide the header and the status pill.
- [x] Per-widget choices: which photo, game, book (kept by file name) or Drift scene; Clock looks
      (Digital, Analog, In words, Date first); Weather looks (Now, Next hours, Big icon, In words);
      Drift speed (fast, 1.5 s, 3 s). A narrow clock stacks hours over minutes.
- [x] The book being read is kept in /books/.reading, so the Reader widget survives deep sleep.
- [x] Drift: colour cycling on the 1-bit panel. Each scene (Lake, Rain, Snow, Night, Falls) is
      worked out once into a 1-byte-per-pixel map; a frame only turns the palette. Speeds by
      button 1, full refresh every 100/300/never (hold button 3); wakes on the round ten minutes
      while asleep. The Drift widget uses the same scenes, scaled and cut to the widget, and wakes
      the Sticky from light sleep for each frame.
- [x] Setup app at relaxos.local (`src/hal/sticky/app_page.html`, embedded as `app_page.h`): Home,
      Wall (drag and resize grid, styles, presets, per-widget choices), Library (covers, progress),
      Lists, Settings; JSON API under /api. The old /settings, /content and /wall pages remain.
- [ ] Confirm on the Sticky: Reader widget after deep sleep, Drift widget motion and speeds,
      clock and weather looks.
- [ ] Drift: endless animation with light sleep between frames (GitHub issue #8).

### Phase 7 – Habit engine and sensor features

The Sticky learns when, where and how it is used, suggests the next app, and later opens it by
itself for rules the user approved. Everything runs on the device: a count-based model of a few KB
in static arrays (no STL, no heap), no neural network and no cloud. The same sensors also drive
gestures, a learned sleep timeout, smarter full refreshes, room-climate alerts, a battery forecast
and prefetch.

**Context signals**

| Signal | Source | Encoding | Cost |
| --- | --- | --- | --- |
| Time | PCF8563 clock | 48 half-hour slots × weekday/weekend | none |
| Place | Wi-Fi scan (all networks heard + signal strength), BLE scan later | place cluster id, 0 = unknown | scan only when Wi-Fi is on anyway or placement changed |
| Placement | LSM6DS3TR-C accelerometer, gyroscope briefly after a wake | mounted, flat, in hand, moving, face down | accelerometer always on in low-power mode; gyroscope a few seconds |
| Power | BQ27220 | USB, battery OK, battery low | none |
| Climate | SHT40 | coarse humidity/temperature bucket | none |
| Previous app | System | app index | none |

**Placement detection** (IMU, no magnetometer on the Sticky)

- Snap onto steel: a sharp, few-millisecond spike caught by the IMU's tap/wake-up interrupt, then
  sudden stillness.
- Mounted: screen vertical, perfectly still, no hand tremor for 10 s or more. Flat: gravity on the
  Z axis and still. In hand: small constant rotation on the gyroscope.
- Fridge door: a swing around the vertical axis and back, with a jolt on closing (gyroscope).
- Thresholds come from logged spikes and the 2 s after them, not from the datasheet.

**Place detection** (Wi-Fi fingerprinting)

- Each scan = the 10 strongest networks with their signal strength, neighbours' networks included,
  matched to stored fingerprints with k-nearest neighbours.
- Places are clusters with no names needed; one tap on the settings page can name one ("Kitchen").
- Expect room-level accuracy; adjacent rooms can mix. About 50 fingerprints = a few KB.
- Never scan on a timer: only when Wi-Fi is on anyway (`net::poke()` after use) or after a
  placement change.

**Model**

- Decaying Naive Bayes over the signals above. Classes = the apps + NONE ("woke, opened nothing"),
  so it also learns when not to act. Counts × 0.98 once a day: old habits fade over about a month.
- App-transition table ("after X comes Y") as the previous-app feature.
- Rules for the user: frequent context → app cells become rules, e.g. "Mounted · Kitchen ·
  07:30–08:30 weekdays → Notes". Each rule keeps a trust score Beta(accepts + 1, rejects + 1);
  Thompson sampling decides whether to show it.
- Size about 4 KB; prediction takes microseconds.

**From suggesting to acting** (starting values, tuned on replayed logs)

| Tier | Enters when | What the Sticky does |
| --- | --- | --- |
| Observe | always | logs only |
| Suggest | rule seen ≥ 5 times on ≥ 3 days, probability ≥ 0.55 | first press of button 2 focuses the predicted app instead of the next one; button 1 opens it |
| Act | probability ≥ 0.85, trust high over ≥ 10 suggestions, and the user approved the rule on the settings page | opens the app at a trigger moment (wake, placement change, minute tick), shows "hold ◀ to undo" |
| Demote | undo within 10 s, or 2 rejections in a row | drops a tier; cooldown 1, 2, 4 … days |

Undo = dock press, a switch to another app, or Back within 10 s of an automatic launch. Taps inside
the opened app count as acceptance. Never interrupt an app in use; at most one automatic action per
trigger; quiet hours and a global switch on the settings page.

**Storage**

- `/habit.log` on LittleFS: 16-byte records in a 64 KB ring (about 4,000 events: months of use).
  Batched in RAM and RTC memory, flushed at app close and before deep sleep.
- `/habit.model`: counts, fingerprints and rules, about 8 KB, rebuilt from the log if missing or
  the format changes.
- `/api/habit` exports the log as JSON; "Forget everything" on the settings page.

**Where it goes in the code**

| Part | File |
| --- | --- |
| Log app opens and closes with their source | `src/os/system.cpp`: `switchTo(app, Source)` |
| Undo and acceptance | `src/os/system.cpp`: `handle()` |
| Model, rules, decisions | new `src/core/habit.h/.cpp` |
| Context snapshot | new `src/hal/sticky/context.cpp` (stub in `src/hal/web/`) |
| IMU driver (Wire1, 0x6A) | new `src/hal/sticky/imu.cpp` |
| Wi-Fi fingerprints | `src/hal/sticky/net.cpp` |
| Log and model files | new `src/hal/sticky/habit_log.cpp` (like `battery_log.cpp`) |
| Flush before sleep, decide on wake | `deepSleep()` and `setup()` in `sticky_main.cpp` |
| Settings, export | `net.cpp` next to `/api/battery` |
| Tests and log replay | `test/test_habit.cpp` in `run-tests.sh` |

**Sensor features**

| Feature | How it works | Where in the code |
| --- | --- | --- |
| Flip and tap gestures | IMU hardware interrupts, no ML: face down → do not disturb or focus timer; double tap → next page; pick up → wake | `imu.cpp` raises InputEvents; `System::handle()` acts |
| Wake on pick-up | IMU interrupt as a deep-sleep wake source next to the buttons; first check on the schematic that GPIO7 carries the IMU interrupt | `deepSleep()` wake mask, `setup()` wake cause |
| Learned sleep timeout | per placement, about the 90th percentile of past session lengths from the habit log; replaces the fixed 10 min | `sticky_main.cpp` `loop()`, from `habit.cpp` |
| Smart full refreshes | the ghosting clean-up waits for a moment the model predicts nobody is looking (NONE class likely) | `refresh_manager.cpp` asks `habit.cpp` |
| Room-climate alerts | running average and change rate of SHT40 readings: humidity ≥ 70 % for 2 h → "open a window"; temperature down 4 °C in 20 min → "window open?" | new `src/core/climate.cpp`, notice through `System::showNotice()` |
| Battery forecast | daily drain from /battery.csv, regressed on Wi-Fi minutes and refreshes → "empty on Thursday at today's pace"; flags firmware that drains faster | new `src/core/battery_model.cpp`, shown in Weather Indoor or the settings page |
| Prefetch | when Weather or Calendar is predicted, sync 5 min before instead of waiting for the 30-min cycle | `net.cpp` sync schedule, from `habit.cpp` |

**Steps**

- [ ] 7.1 IMU driver and placement detection; log placement and raw snap spikes for two weeks.
- [ ] 7.2 Flip and tap gestures; wake on pick-up once GPIO7 is confirmed on the schematic.
- [ ] 7.3 Room-climate alerts from the SHT40.
- [ ] 7.4 Battery forecast from /battery.csv.
- [ ] 7.5 Wi-Fi fingerprints and place clusters; check they separate the rooms the Sticky is used in.
- [ ] 7.6 Habit log and model, collecting only; nothing changes for the user. Replay the log in tests.
- [ ] 7.7 Learned sleep timeout per placement, from the logged session lengths.
- [ ] 7.8 Suggestions: button 2 focuses the predicted app; accept/reject updates the trust scores.
- [ ] 7.9 Prefetch and smart full refreshes from the predictions.
- [ ] 7.10 Automatic launch for approved rules, with undo, cooldowns and quiet hours.

Done when: the habit engine adds no wake-ups or refreshes of its own (checked in /battery.csv), the
predicted app is right more often than "most recent app" on a month of real logs, approved rules
are undone less than 1 time in 10, and gestures, alerts and the forecast work for a week without a
false alarm a day.

### Later
Landscape layouts, runtime apps, OTA updates, manga conversion from the phone (in the setup app
instead of on the Mac), boot-loop safe mode.

## Decisions taken

- Battery life: as long as possible; asleep by default, phase 5 measures and cuts sleep current
  and wakeups.
- Notes and lists: the Sticky's own web page first, other connections after v1.
- Photos: web-page uploads are enough for v1.
- Landscape: not in v1.
- Buttons: button 1 selects (hold: voice assistant), button 2 loops through the dock, button 3
  loops through the open app (hold: back).
