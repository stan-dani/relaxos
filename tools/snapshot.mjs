// Runs the WebAssembly build headless in Node: plays a script of inputs, prints every refresh event
// as a JSON line, and saves screenshots as PGM images. Used for screenshot tests and quick checks.
//
//   node tools/snapshot.mjs build/relaxos.wasm STEP...
//
// Steps:
//   time:HH:MM        set the clock (the first step defaults to 14:32, Tuesday 8 December 2026)
//   tap:X,Y           tap the screen
//   swipe:X1,Y1,X2,Y2 drag from one point to another
//   b1 | b2 | b3      click a button (1, 2, 3 from the top of the right edge)
//   long-b1 | long-b2 | long-b3     hold a button for 800 ms (button 2: 1600 ms, sleep)
//   full              force a full redraw and refresh
//   wait:MS           let time pass (the core is ticked every 50 ms)
//   shot:FILE.pgm     save the framebuffer
import { readFileSync, writeFileSync } from 'node:fs';

const [wasmPath, ...steps] = process.argv.slice(2);
let x;
// The puzzles use a C library (wasi-libc); its few system calls get stand-ins.
const wasi = new Proxy({}, { get: (_, name) => (name === 'proc_exit' ? (c) => { throw new Error('exit ' + c); } : (name === 'environ_sizes_get' || name === 'args_sizes_get') ? (a, b) => { const v = new Uint32Array(x.memory.buffer); v[a >> 2] = 0; v[b >> 2] = 0; return 0; } : (name === 'environ_get' || name === 'args_get') ? () => 0 : name === 'fd_write' ? (fd, iovs, n, out) => { const v = new Uint32Array(x.memory.buffer); let t = 0; for (let i = 0; i < n; i++) t += v[(iovs >> 2) + 2 * i + 1]; v[out >> 2] = t; return 0; }
  : name === 'random_get' ? (p, n) => { const m = new Uint8Array(x.memory.buffer, p, n); for (let i = 0; i < n; i++) m[i] = (Math.random() * 256) | 0; return 0; }
  : name === 'clock_time_get' ? (id, prec, p) => { new BigUint64Array(x.memory.buffer, p, 1)[0] = BigInt(Date.now()) * 1000000n; return 0; }
  : () => 52) });
const { instance } = await WebAssembly.instantiate(readFileSync(wasmPath), {
  env: { js_sin: Math.sin, js_cos: Math.cos },
  wasi_snapshot_preview1: wasi,
});
x = instance.exports;
const MODES = ['partial', 'full b/w', 'full grey'];
const cstr = (p) => { const m = new Uint8Array(x.memory.buffer); let e = p; while (m[e]) e++; return new TextDecoder().decode(m.subarray(p, e)); };
let ms = 1000;

function drain(label) {
  const n = x.relax_step();
  const v = new Int32Array(x.memory.buffer, x.relax_events(), n * 8);
  for (let i = 0; i < n; i++) {
    const [ex, ey, ew, eh, mode, reason, ghost, partials] = v.subarray(i * 8, i * 8 + 8);
    console.log(JSON.stringify({ step: label, action: cstr(x.relax_last_action()), mode: MODES[mode], reason: cstr(reason),
      rect: [ex, ey, ew, eh], screenPct: +(ew * eh / 3840).toFixed(1), ghostPermille: ghost, partialsSinceFull: partials }));
  }
  x.relax_events_clear();
}

const BUTTON = { b1: 0, b2: 1, b3: 2 };
function press(name, hold) {
  x.relax_button(BUTTON[name], 1, ms);
  for (let t = 0; t < hold; t += 50) { ms += 50; x.relax_tick(ms); }
  x.relax_button(BUTTON[name], 0, ms);
}

x.__wasm_call_ctors();
x.relax_init();
x.relax_set_time(14, 32, 0, 2, 8, 12, 2026);
drain('boot');
for (const step of steps) {
  const [cmd, arg] = step.split(':');
  ms += 400;
  if (cmd === 'time') { const [h, m] = arg.split(':').length > 1 ? arg.split(':') : [arg, step.split(':')[2]]; x.relax_set_time(+h, +m, 0, 2, 8, 12, 2026); }
  else if (cmd === 'tap') { const [px, py] = arg.split(',').map(Number); x.relax_touch(1, px, py, ms); x.relax_touch(3, px, py, ms + 80); }
  else if (cmd === 'swipe') {
    const [x1, y1, x2, y2] = arg.split(',').map(Number);
    x.relax_touch(1, x1, y1, ms);
    for (let i = 1; i <= 5; i++) x.relax_touch(2, x1 + (x2 - x1) * i / 5, y1 + (y2 - y1) * i / 5, ms + i * 30);
    x.relax_touch(3, x2, y2, ms + 200);
  }
  else if (cmd in BUTTON) press(cmd, 100);
  else if (cmd.startsWith('long-')) press(cmd.slice(5), cmd === 'long-b2' ? 1600 : 800);
  else if (cmd === 'full') x.relax_force_full();
  else if (cmd === 'wait') { for (let t = 0; t < +arg; t += 50) { ms += 50; x.relax_tick(ms); } }
  else if (cmd === 'shot') {
    const fb = new Uint8Array(x.memory.buffer, x.relax_framebuffer(), 480 * 800);
    writeFileSync(arg, Buffer.concat([Buffer.from('P5\n480 800\n255\n'), Buffer.from(fb)]));
    continue;
  }
  drain(step);
}
