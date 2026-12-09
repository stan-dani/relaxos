#!/usr/bin/env python3
"""Put the WebAssembly module into the simulator page as base64, so the page is one file."""
import base64
import sys

page, wasm, out = sys.argv[1:4]
html = open(page, encoding='utf-8').read()
marker = '__RELAXOS_WASM_BASE64__'
if marker not in html:
    sys.exit(f'{page} has no {marker} marker')
data = base64.b64encode(open(wasm, 'rb').read()).decode('ascii')
open(out, 'w', encoding='utf-8').write(html.replace(marker, data))
print(f'{out}: {len(data) // 1024} KB of wasm inlined')
