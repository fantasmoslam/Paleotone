# NightClaw PC 0.5.0 testing milestone

Adds generic Windows MIDI input above the approved 0.4 musical engine. The engine DLL is byte-identical to 0.4; source audio/DSP, factory scenes, conductor and project format remain unchanged.

One selectable MIDI input; last-held-note priority with return to previous keys; channel filter; per-channel sustain; note-on-zero and panic/reset handling; optional channel-10 creature pads for notes 48-55. MIDI Learn maps absolute 7-bit CCs to four macros, seven track levels, master level, three conductor controls and tempo. Assignments save/load separately with validated XML. Live controls reflect mapped levels and macros. Input is cleared on disconnect/device change, overflow, project/scene change, stop/panic and focus loss unless background playing is enabled.

Driver callback only queues short packets. UI dispatch is bounded; no WinMM stop/reset/close or synthesis occurs in the callback. Actual MIDI device opening is explicit. No controller-specific development or physical controller note/unplug test was performed.

Checks: synthetic MIDI routing, sustain, channel isolation, same-pitch ownership, key fallback, retransmitted notes, reserved CCs, creature pads, maps and invalid XML, callback batching/overflow/stale events, native held-note rendering; live UI mapping, project dirty-state semantics, background hold and focus/device-change release; existing 141-control and bounded-redraw UI checks; native twenty-scene/project/WASAPI regression suite. DLL hash matches 0.4 exactly.

Follow-up fixes after 0.5.0 (CI-tested, not yet in a delivered package): version-2 projects must have the exact version-2 size; MIDI close failures are reported and the stuck input is kept alive for late driver callbacks; ports are reselected by name, maker/product id and position among identical devices rather than WinMM index; the legacy Lead planner now waits for the next bar line (en_bars counts sixteenths). These touch desktop/pc_engine.c, so the engine DLL is no longer byte-identical to 0.4. firmware/src/dsp/amb.c is unchanged, and Conductor/original-composer audio paths are untouched; only the legacy planner's mid-playback entry timing differs.

Remaining: physical MPK test, velocity/pitch/aftertouch expression, simultaneous MIDI inputs for a keyboard plus control surface, full action/pad mappings and MIDI output feedback. Tablet remote and expanded offline soundbank integration remain pending. Controller purchases and device-specific integration are deferred; see BACKLOG.md.
