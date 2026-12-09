#!/bin/bash
# RelaxOS hardware test: installs everything, builds the sketch, flashes the Sticky, records results.
# For a Mac (Apple silicon or Intel). Everything goes into one folder next to this script
# (./.tools), so nothing is installed system-wide; delete that folder to remove it all.
#
#   1. Connect the Sticky with a USB-C cable.
#   2. In Terminal:  bash setup-mac.sh
#   3. Follow the prompts on the Sticky's screen and in Terminal.
set -euo pipefail

HERE="$(cd "$(dirname "$0")" && pwd)"
TOOLS="$HERE/.tools"
SKETCH="$HERE/relaxos_hw_test"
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
#    Tries the newest 3.x first. About 1 GB the first time; later runs skip it.
say "2/5  Installing the ESP32 board package 3.x (first time: several minutes)"
A core update-index
INSTALLED=""
for V in 3.3.6 3.3.5 3.3.4 3.3.3 3.3.2 3.3.1 3.3.0 3.2.1 3.2.0; do
    if A core install "esp32:esp32@$V" >/dev/null 2>&1; then INSTALLED="$V"; break; fi
done
if [ -z "$INSTALLED" ]; then echo "Could not install an ESP32 3.x board package."; exit 1; fi
echo "ESP32 board package $INSTALLED"

# 3. Libraries: Seeed_GFX2 (display, from GitHub, as Seeed's guide says) and bb_captouch (touch)
say "3/5  Installing libraries"
A lib install bb_captouch
A lib install --git-url https://github.com/Seeed-Studio/Seeed_GFX2.git

# 4. Build
say "4/5  Compiling the test sketch"
A compile --fqbn "$FQBN" "$SKETCH"

# 5. Find the Sticky's port and flash
PORT="$(ls /dev/cu.wchusbserial* /dev/cu.usbserial* /dev/cu.usbmodem* 2>/dev/null | head -1 || true)"
if [ -z "$PORT" ]; then
    echo "No Sticky found on USB. Check the cable (it must carry data), then run this script again."
    echo "Ports seen:"; ls /dev/cu.* 2>/dev/null || true
    exit 1
fi
say "5/5  Flashing the Sticky on $PORT"
A upload --fqbn "$FQBN" -p "$PORT" "$SKETCH"

say "Test running. Follow the prompts (on the screen and below)."
echo "When you see '=== END ===', press Ctrl+C. Everything is saved to: $RESULTS"
echo
sleep 2
A monitor -p "$PORT" -c baudrate=115200 | tee "$RESULTS"
