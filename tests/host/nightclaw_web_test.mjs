// SPDX-License-Identifier: GPL-3.0-only
// NightClaw in the browser: the shipped WASM, AudioWorklet, MIDI, recorder and saved-scene files, without a browser or
// an audio device. Every check runs and is reported; the run fails at the end if any did.
//
//   node tests/host/nightclaw_web_test.mjs [BUILD_DIR]      (web/nightclaw/build.sh's output; default build/nightclaw)
import fs from "node:fs";
import path from "node:path";
import { pathToFileURL } from "node:url";
import assert from "node:assert/strict";
const root = path.resolve(process.argv[2] || "build/nightclaw");
const bytes = fs.readFileSync(root + "/nightclaw.wasm");
let failures = 0, passes = 0;
async function check(name, fn) {
  try { await fn(); passes++; }
  catch (e) { failures++; console.log(`FAIL ${name}: ${e.message.split("\n")[0]}`); }
}

async function boot(store = {}) {
  let mem;
  const stub = new Proxy({clock_time_get: (id, p, o) => { new DataView(mem.buffer).setBigUint64(o, 0n, true); return 0; },
    fd_write: (fd, iov, n, o) => { new DataView(mem.buffer).setUint32(o, 0, true); return 0; }}, {get: (t, k) => t[k] || (() => 0)});
  const {instance} = await WebAssembly.instantiate(bytes, {env: stub, wasi_snapshot_preview1: stub});
  const ex = instance.exports; mem = ex.memory; ex._initialize?.();
  for (const [o, b] of Object.entries(store)) { new Uint8Array(mem.buffer, ex.web_store(+o), b.length).set(b); ex.web_store_set_len(+o, b.length); }
  ex.web_master(2800); ex.web_boot();
  const str = p => { const m = new Uint8Array(mem.buffer); let e = p; while (m[e]) e++; return new TextDecoder().decode(m.subarray(p, e)); };
  const state = () => Array.from(new Int32Array(mem.buffer, ex.nc_state(), 32));
  const render = (n = 4410, keep = null) => {
    let peak = 0;
    while (n > 0) {
      const len = Math.min(128, n); ex.web_render(len);
      for (const p of [ex.web_out_l(), ex.web_out_r()]) for (const v of new Float32Array(mem.buffer, p, len)) {
        assert(Number.isFinite(v)); assert(Math.abs(v) <= 1.05, "audio output bound"); peak = Math.max(peak, Math.abs(v));
        if (keep) keep.push(v);
      }
      n -= len;
    }
    return peak;
  };
  return {ex, mem, str, state, render};
}

// ------------------------------------------------------------------ the WASM, called directly
const b = await boot(), {ex, str, state, render} = b;
const names = Array.from({length: ex.nc_scene_count()}, (_, i) => str(ex.nc_scene_name(i)));
await check("twenty scenes, RAPTOR NIGHT and the six western scenes among them", () => {
  assert.equal(names.length, 20);
  for (const n of ["RAPTOR NIGHT", "BONE RIDER", "DUST TRAIL", "RED MESA", "FOSSIL PASS", "HIGH FRONTIER", "NIGHT RIDER"]) assert(names.includes(n), n);
});
for (let i = 0; i < names.length; i++)
  await check(`scene ${names[i]} plays`, () => { ex.nc_scene(i); assert.equal(state()[0], i); assert(render(44100) > 0.001, "silent"); });
const raptor = names.indexOf("RAPTOR NIGHT");
let voices = [];
await check("Home, Lead and its voices", () => {
  ex.nc_scene(raptor); ex.nc_track(2);
  assert.equal(state()[1], 7); assert.equal(str(ex.nc_page_name()), "Home");
  voices = Array.from({length: ex.nc_voice_count()}, (_, i) => str(ex.nc_voice_name(i)));
  for (const name of ["Theremin", "Cello", "Cello Low", "Sub Pad", "Fat Pad"]) assert(voices.includes(name), name + " available");
  ex.nc_voice(voices.indexOf("Theremin")); assert.equal(state()[7], voices.indexOf("Theremin"));
  const s = state(); ex.nc_control(0, s[12] - 1); assert.equal(state()[12], s[12] - 1);
  ex.web_keys(1); render(4410); ex.web_keys(0); render(4410);
});
await check("Skin: fourteen beats", () => { ex.nc_track(5); assert.equal(ex.nc_voice_count(), 14); ex.nc_voice(13); assert.equal(state()[7], 13); });
await check("Calls: manual by default, Auto toggles", () => {
  ex.nc_track(6); assert.equal(state()[9], 1); assert.equal(state()[6], 0);
  ex.nc_calls_auto(1); render(1024); assert.equal(state()[6], 1); ex.nc_calls_auto(0); render(1024);
  ex.web_keys(1); render(22050); ex.web_keys(0);
});
await check("Perform, Key and Chords pages", () => {
  ex.nc_page(17); assert.equal(state()[9], 2); ex.nc_page(18); assert.equal(str(ex.nc_control_name(0)), "Tempo");
  ex.nc_page(15); assert.equal(state()[1], 15);
});
await check("Lead octave", () => {
  ex.nc_page(3); const octave = state()[15]; ex.nc_track(2); ex.nc_octave(octave >= 1 ? -1 : 1); ex.nc_page(3);
  assert.equal(state()[15], octave + (octave >= 1 ? -1 : 1));
});
await check("PLAY and Hold", () => {
  ex.nc_track(2); ex.nc_play(0); render(1024); assert.equal(state()[3], 0); ex.nc_play(1); render(1024); assert.equal(state()[3], 1);
  ex.nc_hold(1); render(1024); assert.equal(state()[4], 1); ex.nc_hold(0); render(1024); assert.equal(state()[4], 0);
});
await check("save, reboot, the edits are back", async () => {
  ex.nc_track(2); ex.nc_voice(voices.indexOf("Theremin")); ex.nc_track(5); ex.nc_voice(13);
  ex.nc_save(); assert.equal(state()[5], 0); const saved = {};
  for (let i = 0; i < ex.web_nobj(); i++) { const n = ex.web_store_len(i); if (n >= 0) saved[i] = new Uint8Array(b.mem.buffer, ex.web_store(i), n).slice(); }
  assert(Object.keys(saved).length > 0);
  const r = await boot(saved); r.ex.nc_track(2); assert.equal(r.state()[7], voices.indexOf("Theremin"));
  r.ex.nc_track(5); assert.equal(r.state()[7], 13); assert.equal(r.state()[6], 0);
});

// MIDI in: the same boot twice, the same calls, one with a note: the note must change the sound (the firmware's
// midi_in plays the Lead); a non-note message is refused by the adapter.
await check("MIDI note on / off plays the Lead", async () => {
  const run = async (withNote) => {
    const x = await boot(); x.ex.nc_scene(names.indexOf("BONE RIDER")); x.ex.nc_track(2); x.render(4410);
    if (withNote) assert.equal(x.ex.nc_midi(0x90, 60, 100), 1, "note on queued");
    const out = []; x.render(22050, out);
    if (withNote) assert.equal(x.ex.nc_midi(0x80, 60, 0), 1, "note off queued");
    x.render(4410, out);
    return out;
  };
  const a = await run(false), c = await run(true);
  let diff = 0; for (let i = 0; i < a.length; i++) diff = Math.max(diff, Math.abs(a[i] - c[i]));
  assert(diff > 0.001, "a MIDI note made no difference to the output");
  assert.equal(ex.nc_midi(0xB0, 1, 64), 0, "a CC is not passed to the firmware");
  assert.equal(ex.nc_midi(0xF8, 0, 0), 0, "clock is not passed to the firmware");
});

// ------------------------------------------------------------------ the AudioWorklet (as shipped, an ES module)
for (const rate of [44100, 48000]) {
  const messages = []; let Processor, now = 0;
  globalThis.AudioWorkletProcessor = class { constructor() { this.port = {onmessage: null, postMessage: m => messages.push(m)}; } };
  globalThis.registerProcessor = (name, ctor) => { assert.equal(name, "nightclaw"); Processor = ctor; };
  Object.defineProperty(globalThis, "currentTime", {get: () => now, configurable: true});
  Object.defineProperty(globalThis, "sampleRate", {value: rate, configurable: true, writable: true});
  await import(pathToFileURL(root + "/worklet.js").href + "?rate=" + rate);
  const p = new Processor(); await p.message({type: "load", wasm: bytes, store: {}});
  const out = [new Float32Array(128), new Float32Array(128)];
  const advance = (seconds) => { for (let k = 0; k < Math.ceil(rate * seconds / 128); k++) { now += 128 / rate; p.process([], [out]); } };
  const snapshot = () => Array.from(new Int32Array(p.mem.buffer, p.ex.nc_state(), 32));
  await check(`${rate} Hz: loads`, () => { assert(messages.some(m => m.type === "ready")); assert(!messages.some(m => m.type === "error")); });
  await check(`${rate} Hz: commands and saved bytes`, async () => {
    await p.message({type: "track", value: 5}); await p.message({type: "voice", value: 12});
    await p.message({type: "control", col: 0, value: 80}); await p.message({type: "save"});
    assert(messages.some(m => m.store), "saved bytes sent to the page");
  });
  await check(`${rate} Hz: two seconds of finite stereo, the screen, timing`, () => {
    let peak = 0;
    for (let k = 0; k < Math.ceil(rate * 2 / 128); k++) {
      now = k * 128 / rate; assert.equal(p.process([], [out]), true);
      for (const ch of out) for (const v of ch) { assert(Number.isFinite(v)); assert(Math.abs(v) <= 1.05); peak = Math.max(peak, Math.abs(v)); }
    }
    assert(peak > 0.001); assert(messages.some(m => m.fb?.length === 57600)); assert(!messages.some(m => m.type === "error"));
    const t = p.ex.web_now(); assert(Math.abs(t - 2000) < 70, "firmware timing at " + rate + ": " + t);
  });
  await check(`${rate} Hz: no screen traffic while hidden`, async () => {
    await p.message({type: "keys", mask: 0x7fffffff}); await p.message({type: "keys", mask: 0});
    await p.message({type: "visible", value: false}); const before = messages.length;
    for (let k = 0; k < 10; k++) { now += 128 / rate; p.process([], [out]); }
    assert.equal(messages.length, before);
    await p.message({type: "visible", value: true});
  });
  await check(`${rate} Hz: the physical panel (encoders, LFO, GLO save)`, async () => {
    await p.message({type: "track", value: 2}); advance(.05);
    await p.message({type: "enc", role: 0, n: 1}); advance(.05); assert.equal(snapshot()[2], 3, "SELECT one detent selects the next track");
    const oldVoice = snapshot()[7], nVoice = p.ex.nc_voice_count();
    await p.message({type: "enc", role: 1, n: 1}); advance(.05); assert.equal(snapshot()[7], (oldVoice + 1) % nVoice, "ALGORITHM detent");
    const oldScene = snapshot()[0]; await p.message({type: "enc", role: 2, n: 1}); advance(.05); assert.equal(snapshot()[0], (oldScene + 1) % 20, "PRESETS detent");
    await p.message({type: "track", value: 2}); advance(.05);
    for (let i = 0; i < 4; i++) {
      const s = snapshot(), off = 12 + i * 3, n = s[off] < s[off + 2] ? 1 : -1;
      await p.message({type: "enc", role: 3 + i, n}); advance(.05); assert.equal(snapshot()[off], s[off] + n, "K" + (i + 1));
    }
    await p.message({type: "buttons", mask: 1 << 3}); advance(.08); await p.message({type: "buttons", mask: 0}); advance(.08);
    assert.equal(snapshot()[1], 3, "LFO opens the Lead page");
    await p.message({type: "buttons", mask: 1 << 5}); advance(.65); await p.message({type: "buttons", mask: 0}); advance(.08);
    assert.equal(snapshot()[5], 0, "GLO held half a second saves");
  });
  await check(`${rate} Hz: MIDI messages reach the firmware without errors`, async () => {
    await p.message({type: "midi", data: [0x90, 62, 100]}); advance(.2); await p.message({type: "midi", data: [0x80, 62, 0]}); advance(.05);
    await p.message({type: "midi", data: "junk"}); advance(.01);
    assert(!messages.some(m => m.type === "error"));
  });
  await check(`${rate} Hz: recording (24-bit chunks, frames add up, stop)`, async () => {
    const from = messages.length;
    await p.message({type: "record-start"}); advance(1.0); await p.message({type: "record-stop"});
    const got = messages.slice(from), started = got.find(m => m.type === "record-started"), stopped = got.find(m => m.type === "record-stopped");
    assert(started, "record-started"); assert.equal(started.rate, rate); assert(stopped, "record-stopped");
    const chunks = got.filter(m => m.type === "record-chunk"), frames = chunks.reduce((n, m) => n + m.frames, 0);
    assert(chunks.length > 0, "chunks"); assert.equal(frames, stopped.frames, "chunk frames add up");
    assert(Math.abs(frames - rate) <= 256, "about one second recorded: " + frames);
    assert(chunks.every(m => m.bytes.length === m.frames * 6), "24-bit stereo"); assert(stopped.peak > 0.001, "not silent");
    await p.message({type: "record-start"}); await p.message({type: "record-start"});
    assert(messages.some(m => m.type === "record-error"), "a second start refused"); await p.message({type: "record-stop"});
  });
  await check(`${rate} Hz: MASTER at zero is silent`, async () => {
    await p.message({type: "master", value: 0}); advance(.1); assert(out.every(ch => ch.every(v => Math.abs(v) < .00001)));
    await p.message({type: "master", value: 2800});
  });
}

// ------------------------------------------------------------------ the MIDI panel map and the saved-scene files
const io = await import(pathToFileURL(root + "/nightclaw_io.js").href);
await check("panel CC map: buttons, MASTER, absolute and relative encoders", () => {
  const last = new Map();
  assert.deepEqual(io.panelCcAction(31, 127, last), {type: "button", cc: 31, name: "HOME", bit: 6, down: true});
  assert.equal(io.panelCcAction(31, 0, last).down, false);
  assert.equal(io.panelCcAction(112, 127, last).value, 4096);
  assert.equal(io.panelCcAction(116, 60, last).type, "seed");
  assert.equal(io.panelCcAction(116, 63, last).n, 3);
  assert.equal(io.panelCcAction(116, 40, last).n, -8, "at most 8 detents a message");
  assert.equal(io.panelCcAction(117, 1, last, "relative").n, 1);
  assert.equal(io.panelCcAction(117, 127, last, "relative").n, -1);
  assert.equal(io.panelCcAction(7, 100, last), null, "other CCs are not the panel's");
  assert.equal(new Set(io.PANEL_BUTTONS.map(x => x.bit)).size, 14);
});
await check("notes press the panel's keys only while REC is held", () => {
  const d = new Set();
  assert.equal(io.panelNoteAction([0x90, 60, 100], false, d), null);
  assert.deepEqual(io.panelNoteAction([0x90, 60, 100], true, d), {type: "key", id: "mn0:60", key: 7, down: true});
  assert.deepEqual(io.panelNoteAction([0x80, 60, 0], false, d), {type: "key", id: "mn0:60", key: 7, down: false}, "released after REC");
  assert.equal(io.panelNoteAction([0x90, 40, 100], true, d), null, "below F3");
});
await check("saved-scene file: round trip, damage refused", () => {
  const objects = {0: new Uint8Array([1, 2, 3]), 2: new Uint8Array(3840).fill(7)};
  const file = io.makeState(objects, "f9b11d6"), back = io.readState(JSON.stringify(file));
  assert.deepEqual(Object.keys(back.objects), ["0", "2"]); assert.deepEqual(back.objects[2], objects[2]);
  const bad = JSON.parse(JSON.stringify(file)); bad.objects[0].data = io.bytesToBase64(new Uint8Array([1, 2, 4]));
  assert.throws(() => io.readState(bad), /checksum/);
  assert.throws(() => io.readState({format: "other"}), /Not a NightClaw/);
  assert.throws(() => io.makeState({}, ""), /Nothing is saved/);
  assert.throws(() => io.makeState({4: new Uint8Array(1)}, ""), /Invalid/);
});

console.log(`nightclaw web: ${passes} passed, ${failures} failed`);
process.exit(failures ? 1 : 0);
