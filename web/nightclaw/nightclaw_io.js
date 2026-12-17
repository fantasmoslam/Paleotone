// SPDX-License-Identifier: GPL-3.0-only
// NightClaw in the browser: the MIDI panel map and the saved-state files. Kept free of DOM and AudioWorklet APIs so
// every boundary can be tested in Node (tests/host/nightclaw_web_test.mjs). The panel map is Paleotone's
// (web/emu/emu_io.js), with NightClaw's button names; the state file holds the browser's saved objects, the same bytes
// the firmware writes to its flash.

export const STATE_FORMAT = "nightclaw-browser-state";
export const STATE_VERSION = 1;
export const STATE_MAX_OBJECTS = 4;      // OBJ_NOBJ (firmware/src/app/plat.h)
export const STATE_MAX_BYTES = 3840;      // PLAT_STORE_MAX

// MIDI CCs that turn the panel's own knobs and press its buttons ("Panel CC mapping"). The same numbers as Paleotone's
// browser version, so one controller program drives both.
export const PANEL_KNOBS = [
  { cc: 112, name: "MASTER", role: "master" },
  { cc: 113, name: "SELECT", role: 0 },
  { cc: 114, name: "PRESETS", role: 2 },
  { cc: 115, name: "ALGORITHM", role: 1 },
  { cc: 116, name: "KNOB 1", role: 3 },
  { cc: 117, name: "KNOB 2", role: 4 },
  { cc: 118, name: "KNOB 3", role: 5 },
  { cc: 119, name: "KNOB 4", role: 6 },
];
/* (CC32, Bank Select LSB, and CC38, Data Entry LSB, skipped) */
export const PANEL_BUTTONS = [
  { cc: 25, name: "FX", bit: 0 }, { cc: 26, name: "SEL", bit: 1 },
  { cc: 27, name: "ENV", bit: 2 }, { cc: 28, name: "LFO", bit: 3 },
  { cc: 29, name: "EDIT", bit: 4 }, { cc: 30, name: "GLO", bit: 5 },
  { cc: 31, name: "HOME", bit: 6 }, { cc: 33, name: "SAVE", bit: 7 },
  { cc: 34, name: "ARP", bit: 8 }, { cc: 35, name: "SEQ", bit: 9 },
  { cc: 36, name: "PLAY", bit: 10 }, { cc: 37, name: "REC", bit: 11 },
  { cc: 39, name: "OCT-", bit: 12 }, { cc: 40, name: "OCT+", bit: 13 },
];
const KNOB_BY_CC = new Map(PANEL_KNOBS.map((x) => [x.cc, x]));
const BUTTON_BY_CC = new Map(PANEL_BUTTONS.map((x) => [x.cc, x]));
export const REC_BIT = 11;

/* One CC: a button (127 pressed, 0 released), MASTER (absolute) or an encoder (absolute: the change since the last
 * value, the first value only remembered; relative: 1..63 up, 65..127 down), at most 8 detents a message. */
export function panelCcAction(cc, value, last, mode = "absolute") {
  cc |= 0; value = Math.max(0, Math.min(127, value | 0));
  const button = BUTTON_BY_CC.get(cc);
  if (button) return { type: "button", ...button, down: value >= 64 };
  const knob = KNOB_BY_CC.get(cc);
  if (!knob) return null;
  if (knob.role === "master") return { type: "master", ...knob, value: Math.round(value * 4096 / 127) };
  let n = 0;
  if (mode === "relative") {
    n = value > 0 && value < 64 ? value : value > 64 ? value - 128 : 0;
  } else {
    const before = last.get(cc);
    last.set(cc, value);
    if (before === undefined) return { type: "seed", ...knob };
    n = value - before;
  }
  n = Math.max(-8, Math.min(8, n));
  return n ? { type: "encoder", ...knob, n } : { type: "seed", ...knob };
}

export function midiKeyIndex(note) {
  note |= 0;
  return note >= 53 && note <= 79 ? note - 53 : -1;       // F3 .. G5, the FM-1's 27 keys
}

/* A note while REC is held (the effects grid) presses the panel's own key, as Paleotone's does while a layer button is
 * held; its release lets the same key go. Anything else is not the panel's: null. */
export function panelNoteAction(data, recHeld, diverted) {
  const d = Array.from(data || []), kind = (d[0] || 0) & 0xF0;
  if (d.length < 2 || (kind !== 0x80 && kind !== 0x90)) return null;
  const id = `mn${d[0] & 15}:${d[1] & 127}`;
  const on = kind === 0x90 && (d[2] || 0) > 0, off = kind === 0x80 || kind === 0x90 && !(d[2] || 0);
  if (off && diverted.delete(id)) return { type: "key", id, key: midiKeyIndex(d[1]), down: false };
  const key = midiKeyIndex(d[1]);
  if (on && key >= 0 && recHeld) {
    diverted.add(id);
    return { type: "key", id, key, down: true };
  }
  return null;
}

/* CRC-32 (IEEE), so a damaged or hand-edited file is refused rather than loaded */
const CRC = (() => {
  const t = new Uint32Array(256);
  for (let n = 0; n < 256; n++) {
    let c = n;
    for (let k = 0; k < 8; k++) c = c & 1 ? 0xEDB88320 ^ (c >>> 1) : c >>> 1;
    t[n] = c >>> 0;
  }
  return t;
})();
export function stateCrc(bytes) {
  let c = 0xFFFFFFFF;
  for (const b of bytes) c = CRC[(c ^ b) & 255] ^ (c >>> 8);
  return (c ^ 0xFFFFFFFF) >>> 0;
}
export function bytesToBase64(bytes) {
  let s = "";
  for (let i = 0; i < bytes.length; i += 0x8000) s += String.fromCharCode(...bytes.subarray(i, i + 0x8000));
  return btoa(s);
}
export function base64ToBytes(data, size) {
  if (typeof data !== "string" || data.length > Math.ceil(size / 3) * 4 + 4) throw new Error("Invalid state data");
  const bytes = Uint8Array.from(atob(data), (c) => c.charCodeAt(0));
  if (bytes.length !== size) throw new Error("State size mismatch");
  return bytes;
}

/* objects: { "0": Uint8Array, ... } as the firmware saved them in this browser */
export function makeState(objects, firmware) {
  const list = Object.entries(objects || {}).map(([key, bytes]) => {
    if (!/^\d+$/.test(key) || +key >= STATE_MAX_OBJECTS || !(bytes instanceof Uint8Array) || bytes.length > STATE_MAX_BYTES)
      throw new Error("Invalid saved object");
    return { object: +key, size: bytes.length, crc: stateCrc(bytes), data: bytesToBase64(bytes) };
  }).sort((a, b) => a.object - b.object);
  if (!list.length) throw new Error("Nothing is saved in this browser yet: hold GLO to save first");
  return { format: STATE_FORMAT, version: STATE_VERSION, firmware: String(firmware || ""), created: new Date().toISOString(), objects: list };
}

export function readState(file) {
  if (typeof file === "string") file = JSON.parse(file);
  if (!file || file.format !== STATE_FORMAT || file.version !== STATE_VERSION || !Array.isArray(file.objects))
    throw new Error("Not a NightClaw browser state file");
  if (!file.objects.length || file.objects.length > STATE_MAX_OBJECTS) throw new Error("Invalid number of saved objects");
  const objects = {};
  for (const o of file.objects) {
    if (!o || !Number.isInteger(o.object) || o.object < 0 || o.object >= STATE_MAX_OBJECTS || o.object in objects ||
        !Number.isInteger(o.size) || o.size < 0 || o.size > STATE_MAX_BYTES || !Number.isInteger(o.crc))
      throw new Error("Invalid saved object");
    const bytes = base64ToBytes(o.data, o.size);
    if (stateCrc(bytes) !== o.crc >>> 0) throw new Error("State checksum mismatch");
    objects[o.object] = bytes;
  }
  return { file, objects };
}
