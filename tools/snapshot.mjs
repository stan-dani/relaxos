// Runs the WebAssembly build headless in Node and writes the framebuffer as a PGM image,
// plus the refresh events as JSON lines. Used for screenshot tests and quick checks.
//   node tools/snapshot.mjs build/relaxos.wasm out.pgm [HH:MM ...]
// Each extra HH:MM sets the time and steps once more, so a minute tick can be checked.
import { readFileSync, writeFileSync } from 'node:fs';

const [wasmPath, outPath, ...times] = process.argv.slice(2);
const { instance } = await WebAssembly.instantiate(readFileSync(wasmPath), {
  env: { js_sin: Math.sin, js_cos: Math.cos },
});
const x = instance.exports;
const mem = () => new Uint8Array(x.memory.buffer);
const cstr = (p) => { const m = mem(); let e = p; while (m[e]) e++; return new TextDecoder().decode(m.subarray(p, e)); };

function drain() {
  const n = x.relax_step();
  const base = x.relax_events();
  const v = new Int32Array(x.memory.buffer, base, n * 8);
  for (let i = 0; i < n; i++) {
    const [ex, ey, ew, eh, mode, reason, ghost, partials] = v.subarray(i * 8, i * 8 + 8);
    console.log(JSON.stringify({ x: ex, y: ey, w: ew, h: eh, mode: ['fast', 'quality', 'full'][mode],
      reason: cstr(reason), screenPct: +(ew * eh / 3840).toFixed(1), ghostPermille: ghost, partialsSinceFull: partials }));
  }
  x.relax_events_clear();
}

x.__wasm_call_ctors();
x.relax_init();
x.relax_set_time(14, 32, 0, 2, 8, 12, 2026);
drain();
for (const t of times) {
  const [h, m] = t.split(':').map(Number);
  x.relax_set_time(h, m, 0, 2, 8, 12, 2026);
  drain();
}
const w = x.relax_width(), h = x.relax_height();
const fb = new Uint8Array(x.memory.buffer, x.relax_framebuffer(), w * h);
writeFileSync(outPath, Buffer.concat([Buffer.from(`P5\n${w} ${h}\n255\n`), Buffer.from(fb)]));
