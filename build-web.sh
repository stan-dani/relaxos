#!/bin/sh
# Builds the browser simulator: C++ -> WebAssembly (clang, no libc) -> one self-contained page.
# Needs: clang + wasm-ld (LLVM 15 or newer), python3 with Pillow.
# Output: dist/index.html (open it in any browser).
set -e
cd "$(dirname "$0")"
python3 tools/gen_fonts.py
mkdir -p build dist

SOURCES="src/hal/web/web_main.cpp $(find src/core src/os src/gfx src/apps -name '*.cpp' | sort | tr '\n' ' ') src/gen/fonts.cpp"

# C files (mcu-max): compiled as C, then linked with the rest.
COBJS=""
for f in $(find src/core src/os src/gfx src/apps -name '*.c' | sort); do
    o="build/$(basename "$f" .c).o"
    ${CC_WASM:-clang} --target=wasm32 -std=c99 -O2 -DRELAX_WEB -ffreestanding -nostdlib -c "$f" -o "$o"
    COBJS="$COBJS $o"
done

${CLANG:-clang++} --target=wasm32 -std=c++17 -O2 -DRELAX_WEB \
    -ffreestanding -fno-exceptions -fno-rtti -fno-threadsafe-statics -nostdlib \
    -Wall -Wextra -Wno-unused-parameter \
    -Wl,--no-entry -Wl,--export=__wasm_call_ctors -Wl,--allow-undefined \
    -Wl,-z,stack-size=1048576 -Wl,--initial-memory=8388608 \
    -o build/relaxos.wasm $SOURCES $COBJS

python3 tools/inline_wasm.py web/simulator.html build/relaxos.wasm dist/index.html
echo "built dist/index.html"
