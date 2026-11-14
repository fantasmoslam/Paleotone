# PC milestone 0.3.0

The desktop conductor now resolves its planned foreground against actual part activity. Resting or muted foreground parts yield to the ensemble. Recent notes bridge short gaps; native and imported held voices remain active; Lead continuations finish unchanged. Manual Lead takes the foreground outside the deliberate closing-space window. Scheduled and effective foreground are shown separately in the status line when they differ.

The 0.2.1 buffered UI remains. No additional animation or polling is introduced. Existing generator, native voices, note lengths, mix values, drum patterns and version-2 project structure remain intact. Version-1 projects still migrate.

Checks: all twenty scenes with and without conductor; finite audio and muted WASAPI; three 70-second original-generator comparisons against 0.1.0; old project migration and current project validation. A muted Lead with full separation produces identical supporting audio to the original generator during its opening window. An eight-second manual hold keeps foreground without retriggering; muted parts release their claims; scene changes clear activity; closing space survives manual playing. Existing live Windows form repaint check is retained in desktop/test_ui.ps1.

Limits: activity means real note events and voice state with a short grace period, not an audio-analysis system. Original scenes still govern entry, phrase and harmony decisions. Instrument-aware roles and phrase evaluation remain future work. Sound-library expansion is paused at 232 offline synth definitions; those definitions are not yet integrated. Recording/export, MIDI and tablet control remain subsequent work.
