# PC milestone 0.2.1

The optional desktop conductor coordinates admissions to the original Lead and two sequences over 32 bars. It preserves original motif generation, call/answer continuations, note lengths, harmony, envelopes and manual mix values. The earlier experimental Lead planner remains only for old-project compatibility and internal regression tests.

Validation: original-generator PCM is byte-identical to 0.1.0 for three independently initialized 70-second scenes (2, 6, 14). Directed output differs and remains finite/bounded. Version-1 project migration, version-2 round trips, malformed settings, manual held notes and panic pass. The native self-test covers twenty scenes with and without direction plus muted Windows WASAPI lifecycle. Actual Instrument and Composer forms are rendered for inspection. Non-desktop engine compilation is also checked.

This is a direction schedule, not a complete adaptive ensemble composer. It does not detect whether another part is sounding or infer instrument-specific phrasing. Original scene arrangement and Lead In can defer music beyond the displayed foreground window. Musical listening assessment remains with the user.

Sound-library expansion is paused at 232 synth definitions. Those offline definitions and recovered dinosaur work remain in desktop/sound-library and are not yet integrated into the executable.

Next: responsive coordination based on actual part activity, instrument-aware phrase decisions, then integration of existing expanded voices. Recording/export, MIDI controller support and tablet control remain subsequent work.

0.2.1 fixes playback flicker: buffered conductor drawing, labels and layout containers; conductor repaints only on bar changes while visible; status refresh reduced to twice per second. Audio DLL and project format are unchanged.
