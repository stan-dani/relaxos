# Hardware test (phase 0)

A one-off Arduino sketch that measures what RelaxOS depends on: refresh times, whether grey
survives a partial refresh, the button and touch behaviour. Takes about 5 minutes once the
tools are installed.

## Quickest way (Mac)

Connect the Sticky by USB-C, open Terminal in this folder and run `bash setup-mac.sh`. It downloads
arduino-cli, the ESP32 board package and both libraries into `./.tools` (nothing system-wide,
about 1 GB), compiles, flashes, and saves the serial output to `results.txt`. Then follow step 4
below and send `results.txt`.

## Screen check (orientation and grey)

`bash setup-mac.sh screen` flashes a short check that asks two questions on the Sticky's own
screen: is the text upright, and do grey stripes survive a small fast update. Answer with the
top button (yes) or the bottom button (no); the answers stay on the screen at the end.

## Steps (Arduino IDE)

1. Arduino IDE with **esp32 by Espressif Systems** (Boards Manager). Follow Seeed's
   [Arduino Basics and Display](https://www.seeedstudio.com/sticky/docs/en/device-guide/arduino-basics/)
   guide until its HelloWorld example shows on the Sticky.
2. Library Manager: install **bb_captouch** by Larry Bank.
3. Open `relaxos_hw_test/relaxos_hw_test.ino`, keep the board settings from step 1
   (Tools > PSRAM > OPI PSRAM), upload.
4. Open Tools > Serial Monitor (the CH343P port, 115200 baud) and follow the prompts:
   - the screen shows which way is up,
   - after the grey bands and a small black box, press **UP** if the middle bands still look grey,
     **DOWN** if they changed,
   - for 60 seconds: press each button short and long, tap, swipe left, right, up, and from the
     left edge.
5. Copy everything between `=== RELAXOS HW TEST RESULTS` and `=== END ===` and send it back,
   plus one line: was the first screen upright with the buttons on the right edge?

The sketch has not been compiled by its author yet. If the IDE reports an error, send the error.

## What we already know (Seeed's Sticky guides)

| Part | Detail |
| --- | --- |
| Display | 800×480, controller SSD1677 or SSD2677 (varies by unit, detected automatically) |
| Refresh | 4-grey only in full refresh; partial refresh is black and white |
| Buttons | UP GPIO5, OK (AI) GPIO4, DOWN GPIO6, active low; only OK is documented as a deep-sleep wake source |
| Touch | GT911 on I2C SDA 3 / SCL 2, power 42, reset 41, interrupt 21 |
| Power | hold GPIO45 and GPIO46 high |
| Sensors | BQ27220 battery gauge, PCF8563 clock, SHT40, LSM6DS3TR-C on I2C SDA 1 / SCL 0 |
| Serial | CH343P, UART RX 44 / TX 43, 115200 |
