# NightClaw PC 0.3.0 - Responsive conductor development build

Extract the ZIP and open **NightClaw.exe**. Keep its DLL and configuration beside it. Requires Windows x64 and .NET Framework 4.8; no browser or music hardware is needed. Choose a scene and press Play. The app starts stopped.

## Conductor

Open Composer and enable **Conductor**. The original NightClaw generator keeps writing the music. A 32-bar direction schedule gives Lead, Sequence and Sequence 2 foreground windows, ensemble windows and a closing breathing window. The display shows permissions to enter, not a score or a promise that every part will play. Existing Lead In, phrase density and scene arrangement still apply. When the foreground has no active or recently played notes, other parts receive permission to continue. Muted parts yield immediately after their level applies. The status line distinguishes the scheduled window from the part actually taking the foreground.

- **Part separation:** reduces supporting sequence entries and starts of new Lead pairs outside their foreground windows. At 100%, supporting new entries yield while the foreground is active; ensemble windows and a resting foreground admit all three parts.
- **Closing space:** reduces new entries in the final four bars. Existing notes and Lead answers can carry through this window.
- **Seed:** controls the sequence exchanges and development foreground choices. It does not reseed the original melody generator. Inner windows can change on each 32-bar passage.
- **Original generator:** disables direction and any saved legacy Lead planner.

Conductor admission uses the engine's musical clock. It never changes pitches, envelopes, saved mix levels or held-note lengths. Lead call/answer and sentence continuations finish before yielding. Changes affect subsequent admissions immediately; they do not restart the musical clock. The conductor observes real note starts and voice state for native and imported parts. A one-bar grace period bridges short gaps; held voices and complete Lead continuations retain activity. Manual Lead takes the foreground outside the final breathing window. It does not yet choose roles based on instrument type or evaluate harmony and phrase quality.

## Instrument and scene controls

Select a track on the left, choose its instrument or beat, and edit the large sliders. ADSR set to **Voice** uses the voice's original envelope. Skin drums retain their percussion decay model. Hold the lower numbered pads to play Lead manually; click the creature buttons to trigger calls. Manual Lead retains the original engine's priority and motif capture behavior.

Twenty scenes, fourteen beats and all existing native voices remain available. The separate expanded sound collection is paused and is **not integrated in this executable**. Scene & effects contains tempo, scale, Lead In, Bridge, Arc, Memory, effects, audio output selection and Master. Rest stops transport and permits tails; Silence stops notes and effects.

## Projects

Save writes all scene settings, envelopes, master, conductor settings and legacy planner state to a version-2 **.nightclaw** snapshot. Version-1 projects open with their original settings, stopped. If an old project enabled the experimental Lead planner, it remains active and is identified in the status line. Click Original generator or enable Conductor to leave it. The legacy planner has no new editing interface.

The project format remains version 2 and is compatible with 0.2.x. Version-1 projects are also accepted. Snapshots preserve settings and motif material, not an exact playback cursor. Conductor seed alone does not reproduce an entire musical performance.

## Build and checks

Run desktop/build.ps1 -Gcc C:/path/to/gcc.exe with native MinGW-w64 GCC. Without -Gcc, the existing WSL cross-compiler route is used. The interface compiler ships with Windows .NET Framework. Both routes produce build/nightclaw-pc/NightClaw.exe.

NightClaw.exe --self-test OUTPUT_DIRECTORY checks all twenty scenes both with and without direction, legacy planner, envelopes, project validation, conductor persistence and muted WASAPI output. --smoke OUTPUT.png renders the Instrument and Composer forms.

desktop/test_conductor.c checks direction permissions and seeds. The Python integration check takes baseline DLL, new DLL, a real version-1 project and output folder; it compares original audio, directed output and project migration. It uses Python standard-library modules only. Automated checks establish behavior and compatibility, not a human listening assessment.

GPL-3.0 source and original synthesis credits remain in the repository. Included taiko assets have separate CC BY-SA 4.0 attribution in TAIKO-ATTRIBUTION.md.

Activity regression checks: run desktop/test_responsive.py with baseline DLL, new DLL and output directory. Run desktop/test_ui.ps1 in Windows PowerShell STA mode to check buffered live playback, bounded redraws and no hidden-tab repainting.
