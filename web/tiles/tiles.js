// SPDX-License-Identifier: GPL-3.0-only
// PALEOTONE tiled screens: every screen button's page on the laptop at once, live.
//
// The device (tiles.wasm in the AudioWorklet, web/emu/worklet.js) plays and runs the UI as web/emu does. Its screen
// is the live tile: the tile of the page family on it. Up to 30 times a second it hands the page a copy of its state;
// the mirror (the same tiles.wasm, here on the main thread) takes the copy and draws each other tile's page, the
// one its button would open (tiles_web.c web_tile_draw). Nothing is drawn by this page itself: every pixel is the
// firmware's.
//
// Control: a tile touched = its page opens on the device and that tile is live (touched again: its next page). Only
// the screen moves: unlike a button tap, a touch never also deletes a note or opens the song (web_open_family). MIDI
// in: the browser version's panel CCs (emu_io.js: buttons CC 25..40, knobs CC 112..119) move the panel as its own
// buttons and knobs, everything else goes to the firmware as MIDI.
import { wasiStubs } from "./wasi_stubs.js";
import { panelCcAction } from "./emu_io.js";

// The FM-1's two rows of six buttons, where they sit on the panel (as web/emu draws it), and the page family each
// opens (params.c FAM_*; HOME opens TRACKS in this build). PLAY and REC open no page: their places stay dark.
export const FM1_TILES = [
  { name: "FX", fam: 3 }, { name: "SCL", fam: 4 }, { name: "ENV", fam: 1 }, { name: "LFO", fam: 2 },
  { name: "EDIT", fam: 5 }, { name: "GLO", fam: 6 },
  { name: "HOME", fam: 10 }, { name: "SAVE", fam: 7 }, { name: "ARP", fam: 8 }, { name: "SEQ", fam: 9 },
  { name: "PLAY", fam: null }, { name: "REC", fam: null },
];
export const FM1_COLS = 6;
const W = 240, PX = W * W, STATE_BUFFERS = 2;

// The biggest square tiles for n tiles in a w x h area: in cols columns, or in the columns that give the biggest.
export function bestGrid(n, w, h, gap = 4, cols0 = 0) {
  let best = { cols: 1, rows: n, size: 0 };
  for (let cols = cols0 || 1; cols <= (cols0 || n); cols++) {
    const rows = Math.ceil(n / cols);
    const size = Math.floor(Math.min((w - gap * (cols - 1)) / cols, (h - gap * (rows - 1)) / rows));
    if (size > best.size) best = { cols, rows, size };
  }
  return best;
}

// RGB565 as the panel gets it (high byte first) -> RGBA, once for all 65536 values.
const LUT = new Uint32Array(65536);
for (let i = 0; i < 65536; i++) {
  const v = ((i & 0xFF) << 8) | (i >> 8);
  const r = (v >> 11) & 31, g = (v >> 5) & 63, b = v & 31;
  LUT[i] = 0xFF000000 | (((b << 3) | (b >> 2)) << 16) | (((g << 2) | (g >> 4)) << 8) | ((r << 3) | (r >> 2));
}

export class Tiles {
  constructor(root, tiles = FM1_TILES, cols = FM1_COLS) {
    this.cols = cols;
    this.root = root;
    this.tiles = tiles.map((t) => {
      const el = document.createElement("canvas");
      el.width = el.height = W;
      el.className = "tile";
      el.dataset.name = t.name;
      const ctx = el.getContext("2d", { alpha: false });
      const img = ctx.createImageData(W, W);
      root.append(el);
      return { ...t, el, ctx, img, px: new Uint32Array(img.data.buffer), last: null };
    });
    this.node = null;
    this.mirror = null;
    this.focus = this.tiles.findIndex((t) => t.fam === 10);   // the tile showing the device's live screen (HOME first)
    this.live = null;           // the device's last screen
    this.stats = { states: 0, ms: 0 };
    this.layout();
    addEventListener("resize", () => this.layout());
    for (const [i, t] of this.tiles.entries())
      if (t.fam !== null) t.el.addEventListener("pointerdown", (e) => { e.preventDefault(); this.tap(i); });
      else { t.el.classList.add("empty"); t.ctx.fillRect(0, 0, W, W); }
  }

  layout() {
    const r = this.root.getBoundingClientRect();
    const g = bestGrid(this.tiles.length, r.width, r.height, 4, this.cols);
    this.root.style.gridTemplateColumns = `repeat(${g.cols}, ${g.size}px)`;
    this.root.style.gridAutoRows = `${g.size}px`;
  }

  async start(ac, wasmBytes) {
    let ex = null;
    const { instance } = await WebAssembly.instantiate(wasmBytes, wasiStubs(() => ex.memory));
    ex = instance.exports;
    ex._initialize();
    ex.web_boot();
    this.mirror = ex;
    this.stateSize = ex.web_state_end() - ex.web_state_base();
    await ac.audioWorklet.addModule("worklet.js");
    const node = new AudioWorkletNode(ac, "paleotone", { numberOfInputs: 0, numberOfOutputs: 1, outputChannelCount: [2] });
    node.connect(ac.destination);
    this.node = node;
    await new Promise((res, rej) => {
      node.port.onmessage = (e) => {
        const m = e.data;
        if (m.type === "ready") res();
        else if (m.type === "error") rej(new Error(m.message));
        else if (m.type === "frame") this.frame(m);
      };
      const copy = wasmBytes.slice(0);
      node.port.postMessage({ type: "load", wasm: copy, master: 700 }, [copy]);
    });
    for (let i = 0; i < STATE_BUFFERS; i++) this.giveBack(new ArrayBuffer(this.stateSize));
    this.send({ type: "visible", on: true });
  }

  send(m) { if (this.node) this.node.port.postMessage(m); }
  giveBack(buffer) { this.node.port.postMessage({ type: "state-buffer", buffer }, [buffer]); }

  tap(i) { this.send({ type: "open-family", fam: this.tiles[i].fam }); }

  frame(m) {
    if (m.fb) this.live = m.fb;
    if (m.state) {
      this.findFocus(m.fam, m.overlay);
      this.drawMirror(m.state);
    }
    if (this.live && this.focus >= 0) this.paint(this.tiles[this.focus], this.live);
    for (const [i, t] of this.tiles.entries()) t.el.classList.toggle("focus", i === this.focus);
  }

  // The live tile: the one of the family on the device's screen. A menu, a held button's screen or the record
  // screen over it, or a family no tile has: the live tile stays.
  findFocus(fam, overlay) {
    const f = overlay ? -1 : this.tiles.findIndex((t) => t.fam === fam);
    if (f < 0 || f === this.focus) return;
    if (this.tiles[this.focus].last) this.paint(this.tiles[this.focus], this.tiles[this.focus].last);
    this.focus = f;
  }

  drawMirror(state) {
    const ex = this.mirror, base = ex.web_state_base(), t0 = performance.now();
    const mem = () => new Uint8Array(ex.memory.buffer, base, this.stateSize);
    const src = new Uint8Array(state);
    for (const [i, t] of this.tiles.entries()) {
      if (i === this.focus || t.fam === null) continue;
      mem().set(src);                              // each tile from the device's state, not the last tile's
      if (!ex.web_tile_draw(t.fam)) { t.last = null; t.ctx.fillRect(0, 0, W, W); continue; }   // (no page: the drum track)
      t.last = new Uint16Array(ex.memory.buffer, ex.web_screen(), PX).slice();
      this.paint(t, t.last);
    }
    this.stats.states++;
    this.stats.ms += performance.now() - t0;
    this.giveBack(state);
  }

  paint(t, fb) {
    const px = t.px;
    for (let i = 0; i < PX; i++) px[i] = LUT[fb[i]];
    t.ctx.putImageData(t.img, 0, 0);
  }

  // MIDI from a controller (the real FM-1 / SMK-37 later): panel CCs move the panel, the rest plays.
  midi(data, last) {
    const d = Array.from(data || []);
    if (d.length < 2 || d[0] < 0x80 || d[0] >= 0xF0) return;
    if ((d[0] & 0xF0) === 0xB0 && d.length >= 3) {
      const a = panelCcAction(d[1], d[2], last, "absolute");
      if (a && a.type === "button") {
        this.held = a.down ? (this.held | 0) | (1 << a.bit) : (this.held | 0) & ~(1 << a.bit);
        this.send({ type: "buttons", mask: this.held });
        return;
      }
      if (a && a.type === "encoder") { this.send({ type: "enc", role: a.role, n: a.n }); return; }
      if (a && a.type === "master") { this.send({ type: "master", value: a.value }); return; }
      if (a) return;
    }
    this.send({ type: "midi", data: [d[0], d[1], d[2] || 0] });
  }
}
