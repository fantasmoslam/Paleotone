// SPDX-License-Identifier: GPL-3.0-only
// The instrument, beat and creature names of each Home track, read from a built nightclaw.wasm (the firmware's own
// lists, as its screen shows them), for the guide: node web/nightclaw/site/voices.mjs NIGHTCLAW_WASM  -> JSON
import fs from "node:fs";

const bytes = fs.readFileSync(process.argv[2]);
let mem;
const wasi = { clock_time_get: (id, prec, out) => { new DataView(mem.buffer).setBigUint64(out, 0n, true); return 0; },
               fd_write: (fd, iov, n, out) => { new DataView(mem.buffer).setUint32(out, 0, true); return 0; } };
const stub = new Proxy(wasi, { get: (t, k) => t[k] || (() => 0) });
const { instance } = await WebAssembly.instantiate(bytes, { env: stub, wasi_snapshot_preview1: stub });
const ex = instance.exports;
mem = ex.memory;
ex._initialize?.();
ex.web_boot();
const str = (p) => { const m = new Uint8Array(mem.buffer); let e = p; while (m[e]) e++; return new TextDecoder().decode(m.subarray(p, e)); };
const tracks = {};
for (let t = 0; t < 7; t++) {
  ex.nc_track(t);
  tracks[str(ex.nc_track_name(t))] = Array.from({ length: ex.nc_voice_count() }, (_, i) => str(ex.nc_voice_name(i)));
}
console.log(JSON.stringify(tracks));
