#!/bin/sh
# Copies the portable core and the Sticky glue into firmware/relaxos/src, so the folder
# firmware/relaxos is a complete Arduino sketch (Arduino compiles a sketch's src/ folder).
set -e
cd "$(dirname "$0")/.."
python3 tools/gen_fonts.py >/dev/null
OUT=firmware/relaxos/src
rm -rf "$OUT"
mkdir -p "$OUT/hal"
cp -r src/core src/gfx src/os src/apps src/gen "$OUT/"
cp src/hal/display.h "$OUT/hal/"
cp -r src/hal/sticky "$OUT/hal/"
echo "firmware/relaxos is ready"
