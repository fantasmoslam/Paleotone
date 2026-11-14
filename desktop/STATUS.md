# NightClaw PC 0.4.0 testing milestone

Two user findings addressed: the 0.3 conductor was primarily subtractive and sedate, and the desktop front end omitted much of the existing toolset.

Tool restoration exposes 141 parameter entries through the original groups and additional controls, including chord slots, manual 16-bit lanes, repeats, filter motion, full atmosphere/effects, custom scale, four performance macros, sixteen held effects, held solos, mutes, Hold/Lock and original engine actions. MIDI is visibly disabled pending routing.

The optional director now applies staged density/phrase/drum lifts, asks the original sequence developer for changes at section boundaries, returns to opening patterns, and requests additional validated automatic Lead motif variation at new-pair boundaries while preserving durations. Focus and Release now leave supporting pulse instead of allowing complete removal. Existing generator remains available with the director off.

Checks: twenty scenes with and without direction; original PCM identity for three 70-second scenes when off; three 96-second director comparisons (more note entries overall, 21-23 actual pattern/motif changes each); v1/v2 migration and v3 round trips; every parameter, custom scales, pattern bit 16; macros, sixteen effects, actions and panic; UI enumeration of 141 entries and actual checkbox/held-effect routing; bounded redraws and no hidden-tab repainting; muted WASAPI; non-desktop engine compilation.

Limits: still a testing build. More activity and structural variation do not establish musical quality. Hardware-specific controls, MIDI, remote control and expanded offline sound-bank integration remain incomplete. See TOOL-PARITY.md. The original engine's scene entry rules and phrase generation remain authoritative.
