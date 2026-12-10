#!/bin/sh
# Builds the browser simulator: C++ -> WebAssembly (clang, no libc) -> one self-contained page.
# Needs: clang + wasm-ld (LLVM 15 or newer), python3 with Pillow.
# Output: dist/index.html (open it in any browser).
set -e
cd "$(dirname "$0")"
python3 tools/gen_fonts.py
mkdir -p build dist

SOURCES="src/hal/web/web_main.cpp $(find src/core src/os src/gfx src/apps -name '*.cpp' | sort | tr '\n' ' ') src/gen/fonts.cpp"

# C files (mcu-max, Simon Tatham's puzzles): compiled as C against wasi-libc, the one C library
# in the simulator (the puzzles need malloc, sprintf and friends). WASI_SYSROOT points at an
# unpacked wasi-sysroot (wasi-sdk 25), WASI_RT at libclang_rt.builtins-wasm32.a.
WASI_SYSROOT=${WASI_SYSROOT:-$HOME/wasi/wasi-sysroot-25.0}
WASI_RT=${WASI_RT:-$HOME/wasi/libclang_rt.builtins-wasm32-wasi-25.0/libclang_rt.builtins-wasm32.a}
COBJS=""
mkdir -p build/c
for f in $(find src/core src/os src/gfx src/apps -name '*.c' | sort); do
    o="build/c/$(echo "$f" | tr '/' '_' | sed 's/\.c$/.o/')"
    if [ ! -f "$o" ] || [ "$f" -nt "$o" ] || [ "$(dirname "$f")/tatham/puzzles.h" -nt "$o" ]; then
        ${CC_WASM:-clang} --target=wasm32-wasi --sysroot="$WASI_SYSROOT" -std=c99 -O2 -DRELAX_WEB -w -c "$f" -o "$o"
    fi
    COBJS="$COBJS $o"
done
COBJS="$COBJS $WASI_SYSROOT/lib/wasm32-wasi/libc.a $WASI_RT"

${CLANG:-clang++} --target=wasm32 -std=c++17 -O2 -DRELAX_WEB \
    -ffreestanding -fno-exceptions -fno-rtti -fno-threadsafe-statics -nostdlib \
    -Wall -Wextra -Wno-unused-parameter \
    -Wl,--no-entry -Wl,--export=__wasm_call_ctors -Wl,--allow-undefined \
    -Wl,-z,stack-size=1048576 -Wl,--initial-memory=67108864 \
    -o build/relaxos.wasm $SOURCES $COBJS

python3 tools/inline_wasm.py web/simulator.html build/relaxos.wasm dist/index.html
echo "built dist/index.html"
