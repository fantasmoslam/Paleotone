// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Leo Kuroshita (@kurogedelic), Hügelton Instruments
// PALEOTONE in an AudioWorklet: paleotone.wasm is the FM-1 firmware's sound, sequencer and UI against a simulated
// FM-1 (web/emu/paleo_web.c). Each render quantum asks it for 128 frames, which runs the device's clock forward;
// between quanta the page's input goes in and, about 30 times a second (4 when the page is hidden), the screen,
// the lights and any changed flash go out. After X0X's web/emu/worklet.js (charlesvestal/fm1-x0x, GPL-3.0).

import { STORE_AREAS } from "./emu_io.js";
import { Pcm24Recorder, RECORD_MAX_SECONDS } from "./audio_export.js";
import { wasiStubs } from "./wasi_stubs.js";

// The flash the page keeps: storage.c's areas (projects, user presets and their FM6 patches, the user sample
// slots 0x97000..0xDFFFF; the autosave 0xE5000..0xE6FFF (1.2) and FM6's voice bank 0xE7000 (1.4.1); the settings and
// the second FM6 copy 0xFC000..0xFFFFF), only the sectors that hold something (an erased sector is all 0xFF). {offset: bytes}
export { STORE_AREAS };
export function storeSectors(nor) {
  const out = {};
  for (const [a, b] of STORE_AREAS)
    for (let off = a; off < b; off += 4096) {
      const s = nor.subarray(off, off + 4096);
      if (s.some((v) => v !== 0xFF)) out[off] = s.slice();
    }
  return out;
}
export function restoreSectors(nor, sectors) {
  for (const [k, v] of Object.entries(sectors || {})) {
    const off = +k, b = v instanceof Uint8Array ? v : new Uint8Array(v);
    if (STORE_AREAS.some(([a, e]) => off >= a && off + 4096 <= e && off % 4096 === 0) && b.length === 4096)
      nor.set(b, off);
  }
}

export const HOLD_MS = 24;

function projectInput(ex, bytes, restore) {
  if (!(bytes instanceof Uint8Array) || !bytes.length || bytes.length > ex.web_project_import_capacity()) return false;
  new Uint8Array(ex.memory.buffer, ex.web_project_import_buffer(), bytes.length).set(bytes);
  return !!(restore ? ex.web_project_restore(bytes.length) : ex.web_project_validate(bytes.length));
}

if (typeof registerProcessor === "function") {
  const clock = globalThis.performance ? () => globalThis.performance.now() : () => Date.now();
  class Felucca extends AudioWorkletProcessor {
    constructor() {
      super();
      this.ex = null;
      this.sentDraws = -1;
      this.sentWrites = -1;
      this.sentLeds = "";
      this.lastFrame = 0;
      this.period = 1 / 30;
      this.busy = 0;
      this.frames = 0;
      this.queue = [];                                // button / key changes, each held >= HOLD_MS of device time
      this.nextOk = 0;
      this.recorder = new Pcm24Recorder();
      this.stateBufs = [];                            // web/tiles only: empty buffers the page gave back for the state
      this.port.onmessage = (e) => this.onMessage(e.data);
    }

    async onMessage(m) {
      if (m.type === "load") {
        try {
          let ex = null;
          const { instance } = await WebAssembly.instantiate(m.wasm, wasiStubs(() => ex.memory));
          ex = instance.exports;
          ex._initialize();
          if (ex.web_nor) {                             // (a build with a flash: the saves kept in this browser)
            ex.web_nor_erase();
            restoreSectors(new Uint8Array(ex.memory.buffer, ex.web_nor(), ex.web_nor_size()), m.sectors);
          }
          ex.web_master(m.master ?? 700);
          ex.web_boot();
          if (m.runtime && !projectInput(ex, m.runtime, true)) throw new Error("The imported live project is invalid");
          this.ex = ex;
          this.sentWrites = ex.web_flash_writes_count ? ex.web_flash_writes_count() : 0;
          this.port.postMessage({ type: "ready", rate: ex.web_sample_rate() });
        } catch (err) {
          this.port.postMessage({ type: "error", message: String(err && err.message || err) });
        }
        return;
      }
      const ex = this.ex;
      if (!ex) return;
      if ((m.type === "snapshot" || m.type === "validate-project") && !ex.web_project_capture) {
        this.port.postMessage({ type: m.type, id: m.id, error: "This build keeps no projects in the browser" });
      } else if (m.type === "snapshot") {
        const p = ex.web_project_capture(), n = ex.web_project_size();
        if (!p || !n) { this.port.postMessage({ type: "snapshot", id: m.id, error: "Could not capture the live project" }); return; }
        const runtime = new Uint8Array(ex.memory.buffer, p, n).slice();
        const sectors = storeSectors(new Uint8Array(ex.memory.buffer, ex.web_nor(), ex.web_nor_size()));
        const transfer = [runtime.buffer, ...Object.values(sectors).map((x) => x.buffer)];
        this.port.postMessage({ type: "snapshot", id: m.id, runtime, sectors }, transfer);
      } else if (m.type === "validate-project") {
        this.port.postMessage({ type: "validate-project", id: m.id, ok: projectInput(ex, m.runtime, false) });
      } else if (m.type === "record-start") {
        if (this.recorder.active) {
          this.port.postMessage({ type: "record-error", message: "A recording is already running" });
        } else {
          const rate = Math.round(globalThis.sampleRate || ex.web_sample_rate());
          this.recorder.start(rate * RECORD_MAX_SECONDS);
          this.port.postMessage({ type: "record-started", rate, maxSeconds: RECORD_MAX_SECONDS });
        }
      } else if (m.type === "record-stop") {
        if (this.recorder.active) {
          const done = this.recorder.stop();
          this.sendRecordingChunk(done.chunk);
          this.port.postMessage({ type: "record-stopped", frames: done.frames, peak: done.peak,
                                  clipped: done.clipped, reason: "user" });
        }
      } else if (m.type === "buttons" || m.type === "keys") this.queue.push(m);
      else if (m.type === "enc") ex.web_enc(m.role, m.n | 0);
      else if (m.type === "master") ex.web_master(m.value | 0);
      else if (m.type === "midi") ex.web_midi(m.data[0] | 0, m.data[1] | 0, m.data[2] | 0);
      else if (m.type === "visible") this.period = m.on ? 1 / 30 : 1 / 4;
      else if (m.type === "state-buffer" && ex.web_state_base) this.stateBufs.push(m.buffer);   // web/tiles: a buffer back
      else if (m.type === "open-family" && ex.web_open_family) ex.web_open_family(m.fam >>> 0);   // web/tiles: a tile touched
    }

    sendRecordingChunk(chunk) {
      if (!chunk) return;
      this.port.postMessage({ type: "record-chunk", bytes: chunk.bytes, frames: chunk.frames,
                              peak: this.recorder.peak, clipped: this.recorder.clipped }, [chunk.bytes.buffer]);
    }

    record(left, right) {
      if (!this.recorder.active) return;
      const result = this.recorder.write(left, right);
      for (const chunk of result.chunks) this.sendRecordingChunk(chunk);
      if (result.stopped)
        this.port.postMessage({ type: "record-stopped", frames: result.frames, peak: result.peak,
                                clipped: result.clipped, reason: "limit" });
    }

    publish() {
      const ex = this.ex, mem = ex.memory.buffer;
      const msg = { type: "frame" };
      const leds = [ex.web_lit_buttons(), ex.web_lit_keys(), ex.web_dim_buttons(), ex.web_dim_keys(), ex.web_dim_level(),
                    ex.web_breath_buttons(), ex.web_breath_keys(), ex.web_mid_keys ? ex.web_mid_keys() : 0];
      const an = ex.web_anim_levels ? ex.web_anim_levels() : 0;   // the power-on sweep: each LED's level
      const anim = an ? Array.from(new Uint8Array(mem, an, 41)) : null;
      const key = leds.join(",") + (anim ? ";" + anim.join(",") : "");
      if (key !== this.sentLeds) {
        this.sentLeds = key;
        msg.leds = leds;
        msg.anim = anim;
      }
      if (this.frames >= 44100) {                     // the share of real time spent running the device
        msg.load = this.busy / (this.frames / 44.1);
        this.busy = this.frames = 0;
      }
      const transfer = [];
      const draws = ex.web_screen_draws();
      if (draws !== this.sentDraws) {
        this.sentDraws = draws;
        msg.fb = new Uint16Array(mem, ex.web_screen(), 240 * 240).slice();
        transfer.push(msg.fb.buffer);
      }
      const writes = ex.web_flash_writes_count ? ex.web_flash_writes_count() : 0;
      if (writes !== this.sentWrites) {               // a save is done within one main-loop pass: whole here
        this.sentWrites = writes;
        msg.sectors = storeSectors(new Uint8Array(mem, ex.web_nor(), ex.web_nor_size()));
      }
      // web/tiles (a build with web_state_base): a copy of the device's state for the page's mirror, which draws the
      // pages not on the screen. Only into a buffer the page gave back, so nothing is allocated here; none free: none sent.
      if (ex.web_state_base && this.stateBufs.length) {
        const a = ex.web_state_base(), n = ex.web_state_end() - a, buf = this.stateBufs.pop();
        if (buf.byteLength === n) {
          new Uint8Array(buf).set(new Uint8Array(mem, a, n));
          msg.state = buf;
          msg.fam = ex.web_cur_fam();
          msg.overlay = ex.web_overlay();
          transfer.push(buf);
        }
      }
      if (msg.leds || msg.fb || msg.sectors || msg.state || msg.load !== undefined) this.port.postMessage(msg, transfer);
    }

    // A click's down and up can arrive within one render quantum, but the FM-1's contacts never close for less than
    // its debounce, and the UI reads them once a frame: each change of the buttons or the keys stays HOLD_MS of the
    // device's time before the next one goes in (a tap: down for a frame and more, then up).
    input() {
      const ex = this.ex, now = ex.web_now_ms();
      while (this.queue.length && now - this.nextOk >= 0) {
        const m = this.queue.shift();
        if (m.type === "buttons") ex.web_buttons(m.mask >>> 0);
        else ex.web_keys(m.mask >>> 0);
        this.nextOk = now + HOLD_MS;
      }
    }

    process(inputs, outputs) {
      const ex = this.ex;
      if (!ex) return true;
      if (this.queue.length) this.input();
      const out = outputs[0], n = out[0].length;
      const t0 = clock();
      ex.web_render(n);
      this.busy += clock() - t0;
      this.frames += n;
      out[0].set(new Float32Array(ex.memory.buffer, ex.web_out_l(), n));
      if (out[1]) out[1].set(new Float32Array(ex.memory.buffer, ex.web_out_r(), n));
      this.record(out[0], out[1] || out[0]);
      if (currentTime - this.lastFrame >= this.period) {
        this.lastFrame = currentTime;
        this.publish();
      }
      return true;
    }
  }
  registerProcessor("paleotone", Felucca);
}
