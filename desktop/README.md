# NightClaw PC 0.5.0 - MIDI input testing build

Extract the ZIP and open **NightClaw.exe**. Keep its DLL and configuration beside it. Requires Windows x64 and .NET Framework 4.8; no browser or music hardware is needed. Choose a scene and press Play. The app starts stopped.

## MIDI keyboard and knob input

Open **MIDI**, select your keyboard input and click **Connect**. Inputs are opened only when you connect. MIDI notes play the existing monophonic Lead, follow the selected scale and the engine's pitch range, and have last-note priority: release the newest key to return to an older held key. Note-on with zero velocity is treated as note-off. Sustain CC64 is tracked per MIDI channel. Keyboard playing starts the audio output without starting generative transport; Play starts the composition as before.

Select All channels or one Lead channel. **Play MIDI in the background** allows keyboard and learned knobs to keep working while you use another app. With it off, leaving the app releases MIDI-held notes and ignores background input. Mouse pads and MIDI take Lead ownership from each other; re-articulate a key after playing a mouse pad. Release keyboard clears incoming held notes and sustain without stopping the composition.

**Creature pads** optionally routes MIDI channel 10 notes 48-55 to the existing eight calls. It is off by default. Program your controller's pad notes if its current preset uses other numbers. Other channel-10 notes are ignored while this option is enabled. This option is generic and does not depend on a controller brand.

To map a knob or fader, choose one of four macros, seven track levels, master level, three conductor controls or tempo, press Learn next knob, then move the control. Pedal and panic CCs are reserved. Each target has one mapping, and each channel/CC pair controls one target. Macros are bipolar (-50 to +50, centred near CC64); track levels use 0-100. Save map and Load map transfer assignments in a separate XML file. Project files retain their version-3 format; controller maps are not embedded in them. Learned level changes are saved as scene edits, while macro moves remain temporary.

**MPK mini Plus (37 keys):** connecting it with an empty map applies the recommended map, and the MIDI page's *MPK recommended* button applies it at any time: K1 Filter, K2 Energy, K3 Space, K4 Dub, K5 Lead level, K6 Drone level, K7 Sequence level, K8 Master, from the factory program's CC 70-77 on channel 1. Keys play the Lead, pads stay creature calls, and Learn changes any knob.

**Akai MIDImix:** connecting it with an empty map, or the *MIDImix recommended* button, applies its map (factory preset, channel 1). Strips 1-7 are Drone, Sequence, Lead, Sequence 2, Atmosphere, Skin drums and Creature calls: top knob tone, middle knob movement (Ghosts for the drums, Auto chance for the calls), bottom knob reverb, fader level. Strip 8: knobs Focus, Closing space and Development, fader Energy. Master fader: Master. Bank Left/Right: previous/next scene; Solo: Conductor on/off; strip 8 Rec Arm: play/stop; strip 8 Mute: silence. Its other buttons do nothing (they never play the Lead). Only one MIDI input is open at a time, so the MPK and the MIDImix can't be used together yet.

Use normal absolute 7-bit CC messages. Relative encoders, velocity response, pitch bend, aftertouch/MPE, clock/transport input, generic effect-button learning, MIDI output/LED feedback and simultaneous input from multiple devices are not implemented in this first MIDI pass. The MPK can currently be used as the selected input; a future second control surface will require multi-device input and additional mappings.

Device list changes release keyboard notes; when the MIDI input list changes, select an input and reconnect. Refresh inputs closes the current connection safely. Hardware drivers and the application must still be checked with the user's physical controller: automated checks inject messages and simulate focus/device-change handling, not a real cable-unplug test.

The audio-engine DLL is byte-identical to the approved 0.4 build. MIDI changes sound only through the notes and controls you explicitly send.

## Restored NightClaw controls

**NightClaw tools** exposes the existing engine controls through the original page groups: sequence density/length/octave/grid, Lead phrases/glide/vibrato, repeats, echo and space, five filter-motion pages, atmosphere sound, arc, Skin drums and creature controls. Additional engine parameters appear under Other engine controls. All 141 parameter entries are reachable; MIDI output is labelled Pending and cannot be edited; input is configured separately on the MIDI page.

**Pattern lanes** provides 16 numbered switches for both gate, octave and accent lanes plus skips. Set Pattern mode as in the original instrument to hear manual lanes. All sixteen bits, including bit 16, save correctly. Each **Chord slot** exposes its root, kind and voicing; Chord progression includes the existing walk/loop setting and Drift. **Custom scale** lets you select allowed notes while keeping the root and at least two others.

**Perform** restores Filter, Dub, Energy and Space macros; the sixteen press-and-hold effects; Rise, Close, Transpose and the existing performance moves; Hold/Freeze, Lock, mutes and held solos. Next chord, Grow new patterns, Forget Lead theme, Rewalk chords and scene factory reset use the original engine actions. Automatic calls are off at startup as before; enable them explicitly here. Macros, mutes, holds and effects are temporary performance state, not saved scene settings. Held effects release on mouse capture loss or when leaving the application.

This is a control-restoration pass, not a claim of complete desktop feature parity. Hardware LED/display options and physical button shortcuts do not map directly to this front end; MIDI output, broader action mappings and remote control remain unimplemented. The expanded offline sound collection remains unintegrated.

## Conductor development

Enable Conductor in Composer to hear eight four-bar stages: Statement, Build, Lead, Drive, Contrast, Return, Climax and Release. The original motif and sequence generators still write the notes. This revision adds positive activity and development instead of mostly removing entries.

- **Development** controls staged lifts to sequence density, Lead phrase opportunities and existing drum ghost-note density. It also asks the existing sequence developer for changes at section boundaries, restores the opening sequences at Return, and can vary an automatic Lead motif at new-pair boundaries during Drive and Climax. Additional Lead variation keeps its note durations; player-captured themes are excluded from this additional mutation. At zero, these new lifts and development actions are disabled.
- **Focus** reduces supporting entries by up to 35%, rather than silencing them at maximum. Resting or muted foreground parts still yield to the ensemble; a manually held Lead takes the foreground outside Release.
- **Closing space** reduces new entries by up to 45% in Release. Existing notes and complete Lead continuations can ring through.
- **Seed** controls foreground exchanges and the new sequence-development choices. It does not reseed the entire original generator.

Saved mix levels, envelopes and the core drum pattern are not changed. Manual Pattern mode, written sequences and Lock prevent the additional automatic sequence edits. Existing Lead In and filter intros still apply; voices or density controls set to zero are not automatically switched on. Section labels describe direction, not a guaranteed note score. Original generator disables the conductor.

The new director remains a testing feature. Three 96-second scene comparisons produced more musical entries than 0.3 and 21-23 pattern/motif changes each; automated counts do not establish musical quality. The restored toolset can also be used with the original generator.

## Instrument and scene controls

Select a track on the left, choose its instrument or beat, and edit the large sliders. ADSR set to **Voice** uses the voice's original envelope. Skin drums retain their percussion decay model. Hold the lower numbered pads to play Lead manually; click the creature buttons to trigger calls. Manual Lead retains the original engine's priority and motif capture behavior.

Twenty scenes, fourteen beats and all existing native voices remain available. The separate expanded sound collection is paused and is **not integrated in this executable**. Scene & effects contains tempo, scale, Lead In, Bridge, Arc, Memory, effects, audio output selection and Master. Rest stops transport and permits tails; Silence stops notes and effects.

## Recorded instruments

The Drone, Sequence, Lead and Sequence 2 can each play a recorded instrument beside the synth: pick it
under **Recorded** on the track's page and set its level with the slider next to it. The instrument
plays the same notes the track plays, beside the synth. To hear the recording alone, turn the track's
own level to 0: while a recorded instrument is chosen, the track keeps playing its notes at level 0. *None* (the default) leaves the sound exactly as before.

The recording is part of the track, not laid on top of the mix:

- The track's ADSR shapes it, live. With the envelope set to *Voice*, the instrument's own envelope
  from its `profile.txt` is used.
- The track's Tone, Movement, Reverb and echo send reach it, as do the master Reverb and Echo, the
  track's mute, Drop (on the Sequences), Sweep (on the Sequence) and the track's meter.
- On the Lead it follows pitch bend, key velocity and pan. Glide and vibrato reach it when the scene's
  Lead is one of the synth's own voices; the Paleotone Lead sounds have no glide or vibrato, on the
  synth or the recording.

Each scene keeps its own choice and level per track, saved with the project (projects from the
earlier build that had one choice per track apply it to every scene). *Reset scene to factory* clears
that scene's recorded instruments. Each track's Recorded level can be learned as a MIDI target
(*Recorded level - Drone* and so on); the MPK and MIDImix recommended maps leave it unassigned.

The build ships Trumpet (Sonatina), Harmonica (Lee Oskar), and Cello bowed, pizzicato and spiccato
(VSCO 2 CE section) in the `samples` folder beside `NightClaw.exe`, with their licences and
`PROVENANCE.md`. Each instrument is a folder with `regions.txt` (root note, tuning, start, loop) and
`profile.txt` (attack, decay, sustain, release, gain, octave), so its envelope can be adjusted in a text
editor; the app reads it when a track first picks the instrument. The track's ADSR, when set, takes the
place of the profile's envelope.

## Projects

Version-1 and version-2 projects open with their original scenes and settings, stopped. They receive Development 70 when first loaded into this build. Legacy experimental Lead planner projects retain that mode until Original generator or Conductor is selected.

New saves use version 3 to include Development. These saves require 0.4 or newer. All scene parameters, custom scale, pattern lanes, envelopes and the existing planner state are preserved; performance macros, mutes and held effects remain temporary. Snapshots preserve settings and motif material, not an exact playback cursor.

## Build and checks

Run desktop/build.ps1 -Gcc C:/path/to/gcc.exe with native MinGW-w64 GCC. Without -Gcc, the existing WSL cross-compiler route is used. The interface compiler ships with Windows .NET Framework. Both routes produce build/nightclaw-pc/NightClaw.exe.

NightClaw.exe --self-test OUTPUT_DIRECTORY checks all twenty scenes both with and without direction, legacy planner, envelopes, project validation, conductor persistence and muted WASAPI output. --smoke OUTPUT.png renders the Instrument and Composer forms.

desktop/test_conductor.c checks direction permissions and seeds. The Python integration check takes baseline DLL, new DLL, a real version-1 project and output folder; it compares original audio, directed output and project migration. It uses Python standard-library modules only. Automated checks establish behavior and compatibility, not a human listening assessment.

GPL-3.0 source and original synthesis credits remain in the repository. Included taiko assets have separate CC BY-SA 4.0 attribution in TAIKO-ATTRIBUTION.md.

Activity regression checks: run desktop/test_responsive.py with baseline DLL, new DLL and output directory. Run desktop/test_ui.ps1 in Windows PowerShell STA mode to check buffered live playback, bounded redraws and no hidden-tab repainting.

Additional tests: desktop/test_tools.py validates parameter persistence, signed pattern masks, custom scales, macros and effects. desktop/test_ui.ps1 checks all control entries are reachable, a real bit-16 checkbox edit, held effect routing/release, and bounded playback redraws.

Run NightClaw.exe --midi-test OUTPUT_DIRECTORY for deterministic MIDI routing, sustain, channel, map validation, callback-queue and native held-note checks. The regular --self-test includes these checks.
