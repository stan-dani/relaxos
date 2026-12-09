#!/bin/sh
# Builds the browser simulator: C++ -> WebAssembly (clang, no libc) -> one self-contained page.
# Needs: clang + wasm-ld (LLVM 15 or newer), python3 with Pillow.
# Output: dist/index.html (open it in any browser).
set -e
cd "$(dirname "$0")"
python3 tools/gen_fonts.py
mkdir -p build dist

SOURCES="src/hal/web/web_main.cpp src/os/system.cpp src/os/refresh_manager.cpp src/os/status_pill.cpp
         src/gfx/canvas.cpp src/gfx/icons.cpp src/apps/clock/classic_face.cpp src/gen/fonts.cpp"

${CLANG:-clang++} --target=wasm32 -std=c++17 -O2 -DRELAX_WEB \
    -ffreestanding -fno-exceptions -fno-rtti -fno-threadsafe-statics -nostdlib \
    -Wall -Wextra -Wno-unused-parameter \
    -Wl,--no-entry -Wl,--export=__wasm_call_ctors -Wl,--allow-undefined \
    -Wl,-z,stack-size=1048576 -Wl,--initial-memory=8388608 \
    -o build/relaxos.wasm $SOURCES

python3 tools/inline_wasm.py web/simulator.html build/relaxos.wasm dist/index.html
echo "built dist/index.html"
