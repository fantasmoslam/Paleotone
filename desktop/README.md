# NightClaw PC 0.4.0 - Tools and development testing build

Extract the ZIP and open **NightClaw.exe**. Keep its DLL and configuration beside it. Requires Windows x64 and .NET Framework 4.8; no browser or music hardware is needed. Choose a scene and press Play. The app starts stopped.

## Restored NightClaw controls

**NightClaw tools** exposes the existing engine controls through the original page groups: sequence density/length/octave/grid, Lead phrases/glide/vibrato, repeats, echo and space, five filter-motion pages, atmosphere sound, arc, Skin drums and creature controls. Additional engine parameters appear under Other engine controls. All 141 parameter entries are reachable; MIDI output is labelled Pending and cannot be edited because this build has no MIDI routing.

**Pattern lanes** provides 16 numbered switches for both gate, octave and accent lanes plus skips. Set Pattern mode as in the original instrument to hear manual lanes. All sixteen bits, including bit 16, save correctly. Each **Chord slot** exposes its root, kind and voicing; Chord progression includes the existing walk/loop setting and Drift. **Custom scale** lets you select allowed notes while keeping the root and at least two others.

**Perform** restores Filter, Dub, Energy and Space macros; the sixteen press-and-hold effects; Rise, Close, Transpose and the existing performance moves; Hold/Freeze, Lock, mutes and held solos. Next chord, Grow new patterns, Forget Lead theme, Rewalk chords and scene factory reset use the original engine actions. Automatic calls are off at startup as before; enable them explicitly here. Macros, mutes, holds and effects are temporary performance state, not saved scene settings. Held effects release on mouse capture loss or when leaving the application.

This is a control-restoration pass, not a claim of complete desktop feature parity. Hardware LED/display options and physical button shortcuts do not map directly to this front end; MIDI input/output, controller mapping and remote control remain unimplemented. The expanded offline sound collection remains unintegrated.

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
