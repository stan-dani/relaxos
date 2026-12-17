#!/bin/bash
# RelaxOS hardware test: installs everything, builds the sketch, flashes the Sticky, records results.
# For a Mac (Apple silicon or Intel). Everything goes into one folder next to this script
# (./.tools), so nothing is installed system-wide; delete that folder to remove it all.
#
#   1. Connect the Sticky with a USB-C cable.
#   2. In Terminal:  bash setup-mac.sh          (the full hardware test)
#                or: bash setup-mac.sh screen   (the short screen check: orientation and grey)
#                or: bash setup-mac.sh os       (RelaxOS itself, from the relaxos folder)
#                or: bash setup-mac.sh log      (only show RelaxOS's log: no build, no flashing)
#                or: bash setup-mac.sh books IP (send the books in ./books to the Sticky over Wi-Fi:
#                                                tap the pill first, IP is on its bottom line)
#                or: bash setup-mac.sh manga FILE [--ltr] (turn a .cbz/.zip or folder of pages into
#                                                a .rlx manga in ./books, panel by panel)
#   3. Follow the prompts on the Sticky's screen and in Terminal.
set -euo pipefail

HERE="$(cd "$(dirname "$0")" && pwd)"

# Books: upload every EPUB in ./books to the Reader, over Wi-Fi (no cable needed).
if [ "${1:-}" = "books" ]; then
    IP="${2:-}"
    if [ -z "$IP" ]; then
        echo "Tap the pill on the Sticky (Wi-Fi on), then run: bash setup-mac.sh books <the address on its bottom line>"
        exit 1
    fi
    IP="${IP#http://}"; IP="${IP%/}"
    shopt -s nullglob
    for f in "$HERE"/books/*.epub "$HERE"/books/*.rlx; do
        printf 'Sending %s ... ' "$(basename "$f")"
        curl -sS -m 600 -F "file=@$f;type=application/octet-stream" "http://$IP/api/book" && echo
    done
    echo "Done. Open the Reader on the Sticky."
    exit 0
fi
# Manga: cut each page into its panels for the small screen (needs Python 3, which macOS offers to install).
if [ "${1:-}" = "manga" ]; then
    shift
    if [ -z "${1:-}" ]; then
        echo "Usage: bash setup-mac.sh manga <book.cbz | book.zip | folder of pages> [--ltr] [--title T] [--author A]"
        echo "Manga reads right to left; add --ltr for western comics."
        exit 1
    fi
    VENV="$HERE/.tools/manga-venv"
    if ! "$VENV/bin/python3" -c "import PIL, numpy, scipy" 2>/dev/null; then
        echo "Installing Pillow, numpy and scipy into $VENV (once) ..."
        mkdir -p "$HERE/.tools"
        [ -x "$VENV/bin/python3" ] || python3 -m venv "$VENV"
        "$VENV/bin/pip" install -q --upgrade pip pillow numpy scipy
    fi
    mkdir -p "$HERE/books"
    "$VENV/bin/python3" "$HERE/rlx_manga.py" "$@" --out "$HERE/books"
    echo "Done. Put the .rlx in the card's books folder, or send it: bash setup-mac.sh books <IP>"
    exit 0
fi
TOOLS="$HERE/.tools"
SKETCH="$HERE/relaxos_hw_test"
[ "${1:-}" = "screen" ] && SKETCH="$HERE/relaxos_screen_check"
[ "${1:-}" = "os" ] && SKETCH="$HERE/relaxos"
[ "${1:-}" = "log" ] && SKETCH="$HERE/relaxos"
RESULTS="$HERE/results.txt"
CLI_VERSION="1.3.1"
FQBN="esp32:esp32:XIAO_ESP32S3:PSRAM=opi"   # Seeed's Sticky guide: board XIAO_ESP32S3, OPI PSRAM

say() { printf '\n\033[1m%s\033[0m\n' "$*"; }
mkdir -p "$TOOLS"

# 1. arduino-cli (Arduino's command-line tool; same compiler and libraries as the Arduino IDE)
CLI="$TOOLS/arduino-cli"
if [ ! -x "$CLI" ]; then
    say "1/5  Downloading arduino-cli $CLI_VERSION"
    case "$(uname -m)" in arm64) ARCH=ARM64 ;; *) ARCH=64bit ;; esac
    curl -fsSL "https://github.com/arduino/arduino-cli/releases/download/v${CLI_VERSION}/arduino-cli_${CLI_VERSION}_macOS_${ARCH}.tar.gz" \
        | tar -xz -C "$TOOLS" arduino-cli
fi
CONF="$TOOLS/arduino-cli.yaml"
cat > "$CONF" <<EOF
board_manager:
  additional_urls:
    - https://espressif.github.io/arduino-esp32/package_esp32_index.json
directories:
  data: $TOOLS/data
  downloads: $TOOLS/downloads
  user: $TOOLS/user
library:
  enable_unsafe_install: true
EOF
A() { "$CLI" --config-file "$CONF" "$@"; }

# 2. ESP32 board package, 3.x: Seeed_GFX2 does not build on 4.x yet (ESP-IDF 6 changed the LCD API).
#    About 1 GB the first time; skipped (no downloads at all) once installed.
if A core list 2>/dev/null | grep -Eq '^esp32:esp32[[:space:]]+3\.'; then
    say "2/5  ESP32 board package 3.x already installed"
else
    say "2/5  Installing the ESP32 board package 3.x (first time: several minutes)"
    A core update-index
    AVAILABLE="$(A core search esp32:esp32 --all 2>/dev/null || true)"
    INSTALLED=""
    for V in 3.3.6 3.3.5 3.3.4 3.3.3 3.3.2 3.3.1 3.3.0 3.2.1 3.2.0; do
        if grep -q "[[:space:]]$V[[:space:]]" <<<"$AVAILABLE"; then
            A core install "esp32:esp32@$V"
            INSTALLED="$V"
            break
        fi
    done
    if [ -z "$INSTALLED" ]; then echo "Could not find an ESP32 3.x board package."; exit 1; fi
fi

# 3. Libraries: Seeed_GFX2 (display, from GitHub, as Seeed's guide says), bb_captouch (touch),
#    ArduinoJson (saved settings)
LIBS="$TOOLS/user/libraries"
if [ -d "$LIBS/bb_captouch" ] && [ -d "$LIBS/Seeed_GFX2" ] && [ -d "$LIBS/ArduinoJson" ]; then
    say "3/5  Libraries already installed"
else
    say "3/5  Installing libraries"
    [ -d "$LIBS/bb_captouch" ] || A lib install bb_captouch
    [ -d "$LIBS/Seeed_GFX2" ] || A lib install --git-url https://github.com/Seeed-Studio/Seeed_GFX2.git
    [ -d "$LIBS/ArduinoJson" ] || A lib install ArduinoJson
fi

# RelaxOS patches for Seeed_GFX2 (in seeed_gfx2_patched/): 1) partial refreshes send the old image
# (fixes streaks), 2) the controller can stay awake between partial refreshes (faster),
# 3) keeping it awake also keeps the driver's copy of the screen right,
# 4) after deep sleep it can be told what the screen still shows (fast minute updates),
# 5) the Sticky's auto driver (SSD1677 or SSD2677) passes those on to the chip fitted.
GFX_DIR="$LIBS/Seeed_GFX2/src/panel"
if ! grep -q "5: Sticky auto driver" "$GFX_DIR/Panel_EPaper.cpp"; then
    echo "Updating Seeed_GFX2 with the RelaxOS patches"
    cp "$HERE/seeed_gfx2_patched/Panel_EPaper.cpp" "$HERE/seeed_gfx2_patched/Panel_EPaper.h" "$GFX_DIR/"
    cp "$HERE/seeed_gfx2_patched/core/Driver.h" "$GFX_DIR/../core/"
    cp "$HERE/seeed_gfx2_patched/driver/epaper/Driver_SSD1677.h" "$HERE/seeed_gfx2_patched/driver/epaper/Driver_SSD2677.h" \
       "$HERE/seeed_gfx2_patched/driver/epaper/Driver_Sticky_Auto.h" "$GFX_DIR/../driver/epaper/"
fi

# 4. Build (not for "log")
if [ "${1:-}" != "log" ]; then
say "4/5  Compiling the test sketch"
A compile --fqbn "$FQBN" "$SKETCH"
fi

# 5. Find the Sticky's port and flash
PORT="$(ls /dev/cu.wchusbserial* /dev/cu.usbserial* /dev/cu.usbmodem* 2>/dev/null | head -1 || true)"
if [ -z "$PORT" ]; then
    echo "No Sticky found on USB. Check the cable (it must carry data), then run this script again."
    echo "Ports seen:"; ls /dev/cu.* 2>/dev/null || true
    exit 1
fi
if [ "${1:-}" != "log" ]; then
say "5/5  Flashing the Sticky on $PORT"
A upload --fqbn "$FQBN" -p "$PORT" "$SKETCH"
fi

if [ "${1:-}" = "os" ] || [ "${1:-}" = "log" ]; then
    say "RelaxOS is running on the Sticky. Its log is below (Ctrl+C to stop; the Sticky keeps running)."
else
    say "Test running. Follow the prompts (on the screen and below)."
    echo "When you see '=== END ===', press Ctrl+C. Everything is saved to: $RESULTS"
fi
echo
sleep 2
A monitor -p "$PORT" -c baudrate=115200 | tee "$RESULTS"
