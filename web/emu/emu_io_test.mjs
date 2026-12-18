// SPDX-License-Identifier: GPL-3.0-only
// emu_io.js's Web MIDI input choice and status lines, in Node: node web/emu/emu_io_test.mjs
import { isFm1Port, midiListenSet, midiReport } from "./emu_io.js";

let fails = 0;
const check = (ok, what) => { console.log(`emu_io: ${what.padEnd(70)} ${ok ? "ok" : "FAIL"}`); if (!ok) fails++; };
const fm1 = { id: "a", name: "PALEOTONE FM-1", state: "connected" };
const kb = { id: "b", name: "Keystep", state: "connected" };
const gone = { id: "c", name: "Old", state: "disconnected" };

check(isFm1Port("PALEOTONE FM-1") && isFm1Port("FM1") && isFm1Port("Teenage FM-1 MIDI 1") && !isFm1Port("Keystep"), "the FM-1 is found by its port name");
check(midiListenSet([fm1, kb, gone], "").length === 2, "all inputs: every connected one, none that is unplugged");
check(midiListenSet([fm1, kb], "b")[0] === kb && midiListenSet([fm1, kb], "b").length === 1, "one input chosen: only that one");
check(midiListenSet([fm1, kb], "zz").length === 2, "a chosen input that is gone: all of them again");
let r = midiReport([], "", new Set(), true);
check(!r.listening && /No MIDI device/.test(r.text), "nothing plugged in: says how to plug the FM-1 in");
r = midiReport([kb, fm1], "", new Set(), true);
check(r.listening && r.fm1 && /^Listening to PALEOTONE FM-1, Keystep/.test(r.text) && !/Switch on/.test(r.text), "the FM-1 is named first");
r = midiReport([fm1], "", new Set(["a"]), true);
check(!r.listening && /busy/.test(r.text) && /Reconnect/.test(r.text), "the FM-1 held by another program: says so");
r = midiReport([kb], "", new Set(), false);
check(r.listening && /No FM-1 seen/.test(r.text) && /Switch on to hear it/.test(r.text), "a keyboard but no FM-1, not switched on yet");
r = midiReport([fm1, kb], "", new Set(["a"]), true);
check(r.listening && !r.fm1 && /busy/.test(r.text) && !/No FM-1 seen/.test(r.text), "the FM-1 busy, another keyboard listened to");
process.exit(fails ? 1 : 0);
