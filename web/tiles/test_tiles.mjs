// SPDX-License-Identifier: GPL-3.0-only
// The tiled screens' mirror against the device:  node web/tiles/test_tiles.mjs [build/tiles/tiles.wasm]
// Two instances of tiles.wasm, as the page runs them. The device plays the demo; for each tile's family the mirror,
// given a copy of the device's state taken BEFORE the device goes there, must draw what the device then shows. Also:
// a touch (web_open_family) moves only the screen, and is refused while a button is held.
import { readFileSync } from "node:fs";
import { resolve, dirname } from "node:path";
import { pathToFileURL } from "node:url";
import { wasiStubs } from "../emu/wasi_stubs.js";

const wasmPath = resolve(process.argv[2] || "build/tiles/tiles.wasm");
const bytes = readFileSync(wasmPath);
// tiles.js as built (it imports its neighbours there: sh web/tiles/build.sh copies them in)
const { FM1_TILES, bestGrid } = await import(pathToFileURL(dirname(wasmPath) + "/tiles.js").href);
async function inst() {
  let ex;
  const { instance } = await WebAssembly.instantiate(bytes, wasiStubs(() => ex.memory));
  ex = instance.exports; ex._initialize(); ex.web_boot(); return ex;
}
const dev = await inst(), mir = await inst();
const run = (ms) => { const n = Math.round(ms * 44.1); for (let k = 0; k < n; k += 1024) dev.web_render(Math.min(1024, n - k)); };
const screen = (ex) => new Uint16Array(ex.memory.buffer, ex.web_screen(), 240 * 240).slice();
const copy = () => {
  const a = dev.web_state_base(), b = dev.web_state_end();
  new Uint8Array(mir.memory.buffer).set(new Uint8Array(dev.memory.buffer, a, b - a), a);
};
const differ = (x, y) => { let n = 0; for (let i = 0; i < x.length; i++) n += x[i] !== y[i]; return n; };
let failed = 0;
const check = (what, ok, more = "") => { console.log(`tiles: ${what}`.padEnd(72) + (ok ? "ok" : "FAILED " + more)); if (!ok) failed++; };

run(2500);
check("the state copy is the same size in both", dev.web_state_end() - dev.web_state_base() === mir.web_state_end() - mir.web_state_base());
for (const play of [0, 1]) {
  if (play) { dev.web_buttons(1 << 10); run(60); dev.web_buttons(0); run(500); }
  const pages = FM1_TILES.filter((t) => t.fam !== null);
  for (const order of [pages, [...pages].reverse()]) for (const t of order) {
    if (dev.web_cur_fam() === t.fam) continue;            // the live tile: the device's own screen is shown
    copy();
    mir.web_tile_draw(t.fam);
    const m = screen(mir);
    dev.web_open_family(t.fam);
    run(play ? 16 : 100);                                  // the device's next frame (playing: before the playhead moves on)
    const d = differ(m, screen(dev));
    // playing, the playhead and the meters move in the frame between: a few hundred pixels at most
    check(`${play ? "playing" : "stopped"}: ${t.name} tile = the device on that page`, d <= (play ? 1500 : 40), `${d} px differ`);
    check(`${play ? "playing" : "stopped"}: ${t.name} touched opens its family`, dev.web_cur_fam() === t.fam);
  }
}
const fam = dev.web_cur_fam(), other = FM1_TILES.find((t) => t.fam !== null && t.fam !== fam).fam;
dev.web_buttons(1 << 0); run(400);                         // FX held: its layer screen
check("a touch while a button is held does nothing", dev.web_open_family(other) === 0 && dev.web_cur_fam() === fam);
dev.web_buttons(0); run(400);
const g = bestGrid(FM1_TILES.length, 1366, 768, 4, 6);
check("the FM-1's 12 places on 1366 x 768: 6 x 2, about the FM-1's own size", g.cols === 6 && g.rows === 2 && g.size >= 220, JSON.stringify(g));
console.log(failed ? `tiles: ${failed} FAILED` : "tiles: all ok");
process.exit(failed ? 1 : 0);
