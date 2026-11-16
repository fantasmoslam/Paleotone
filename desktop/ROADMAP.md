# NightClaw PC roadmap

The one place to see where NightClaw for PC stands. Updated in every commit that changes status.
Last updated: 15 November 2026. Branch `nightclaw-pc`, [PR 42](https://github.com/fantasmoslam/Paleotone/pull/42) (ready for review, not merged).

Legend: [x] done, [~] in progress, [ ] not started. "Paused" items wait for Dylan to ask.

**Latest Windows build:** [build page](https://github.com/fantasmoslam/Paleotone/actions/runs/43695311239) (sign in to GitHub, then Artifacts at the bottom: NightClaw-PC-Windows-x64) from `nightclaw-research` (15 November 2026: 31 modelled instruments synthesized from the recordings replace the recorded-instrument player; earlier: MPK and MIDImix maps, Theremin Lead in Raptor Night, every Lead an octave down). Self-tests and the modelled-instrument checks passed. SHA-256 of the zip: `147398DAB1AB0AA4697808CB0D0651B2DDF0BB206A083370E217F8E2EBBED4B5` (check with `Get-FileHash`). The exe is unsigned, so browsers may warn about a new download.

## Done

### Builds
- [x] 0.1: native Windows x64 app with the existing synth and twenty scenes, WASAPI output, track/voice/ADSR editing, versioned projects. The independent Lead planner from this build was rejected as the musical baseline.
- [x] 0.2: optional director coordinating the original generators.
- [x] 0.2.1: playback flicker fixed (buffered drawing, bounded redraws).
- [x] 0.3: activity-aware conductor. Found too sedate.
- [x] 0.4: livelier development, all NightClaw tools restored (141 parameters reachable). **Sound approved by Dylan.**
- [x] 0.5: MIDI keyboard input, sustain, channel filter, creature pads, MIDI Learn on 16 targets.

### Sound and engine research
- [x] SAURUS Classic and Layered SAURUS 2 recovered from Paleotone history and auditioned (22 Layered presets rendered).
- [x] 232 offline sound definitions written (batches 1 to 5), of a 384 target.
- [x] Dinosaur-western research guide: shortlist, licenses screened, search terms, annotation method.

### 14 to 15 November 2026
- [x] Windows CI build fixed (all eight C# sources, UTF-8).
- [x] PR title and description rewritten around 0.5.
- [x] Version-2 project files must be exactly the version-2 size.
- [x] MIDI disconnect: close failures reported, stuck input kept alive safely.
- [x] MIDI ports matched by device name and ids, not port number.
- [x] Legacy Lead planner waits for a real bar line.
- [x] MIDI Learn advances to the next target, and waits for a deliberate knob turn (the MPK joystick was winning every learn).
- [x] MPK mini Plus recommended map, no Learn needed: K1 Filter, K2 Energy, K3 Space, K4 Dub, K5 Lead, K6 Drone, K7 Sequence, K8 Master (factory CC 70-77, channel 1). Applied on connect when the map is empty, or with the *MPK recommended* button. Waiting on Dylan to confirm the knobs land where listed.
- [x] Physical MPK Mini Plus test passed: playing, fallback, sustain, channels, Learn on every knob, map save/load, panic, unplug/replug.
- [x] Velocity on Lead (full velocity = the old level; can be turned off).
- [x] Pitch bend on the synth and Paleotone Lead voices (off/2/5/7/12 semitones; Piano not bent).
- [x] Learnable actions: play/stop, silence, next/previous scene, conductor on/off (stable target ids 16-20; old maps still load).
- [x] Silent-input check: all 20 scenes render exactly as the previous build (firmware and desktop golden tests, now in CI).
- [x] Dylan's listening check of the expression build passed.
- [x] Two-hour render through the Windows app in CI: finite, bounded, every scene audible, memory and handles flat, about 110x real time.

- [x] Engine soak: four hours per scene for all twenty scenes, Conductor off and on (160 hours): clean, steady levels, flat memory, slowest 84x real time.
- [x] PR 42 marked ready for review (not merged).

### Research items, started 15 November 2026 (branch `nightclaw-research`)
- [x] Fixed-seed comparison tool against 0.4 (`desktop/compare/compare.sh`): matched 0.4 on 80 of 80 renders when it was built. Latest check (120 renders, Conductor off and on): 36 identical and 84 different (42 off, 42 on, scenes 0-3, 5, 6, 8-10, 12, 15-18). The modelled instruments change none of them (120 of 120 identical to the build before them); the Conductor-off differences are not yet traced, since the Lead octave change only accounted for Conductor-on renders.
- [x] VSCO 2 CE trumpet, cello section and timpani, and VCSL harmonicas and percussion, fetched at pinned commits with checksums and provenance (`desktop/sound-library/acquisition/`).
- [x] Sample-playback experiment: NightClaw's own notes trigger the recorded instruments beside the synth, offline. About 0.03% of one core. Three scene mixes and a percussion reel rendered for listening.
- [x] Sample note names fixed (VSCO/VCSL call middle C "C3"; everything had played an octave high).
- [x] Replaced the trumpet and harmonica after Dylan's listen: Sonatina solo trumpet and Lee Oskar harmonica, both with loop points so long notes hold. The sample renderer now reads loop points. The Lead plays G5 to D6, too high for either instrument, so the recorded Lead now plays an octave lower.

## In progress
- [x] Dylan: the solo trumpet and harmonica sound good; they need a good ADSR (no more test renders needed for that).
- [x] Raptor Night's Lead is now the Theremin, an octave down (A4 to D5), at Dylan's request. The Bone Whistle at G5 to D6 was screechy. Fixed-seed check: only Raptor Night with the Conductor on changes; the other 78 renders are identical to 0.4. 
- [x] Every scene's Lead is now an octave down (Dylan's choice; on his PC: "a lot better, much much better"). Fixed-seed check against 0.4: the 26 renders that differ are all Conductor-on renders of scenes whose Lead plays in the first 30 s; every Conductor-off render and every scene without a Lead in that window is identical. Lead pads and MIDI keyboard notes on the Lead follow the new octave too (the Lead octave control shifts both); the Lead octave knob can still move it back up.
- [x] Standing sound rule in the repository's `CLAUDE.md`: err dark and quiet; leads and recorded instruments usually an octave lower.
- [x] FreePats guitar, Pastabass and the bigcat cello fetched from their GitHub mirrors at pinned commits and modelled. The two Freesound recordings are still blocked by this environment's network policy.

## Left

### Release and merge (needs Dylan)
- [ ] Merge PR 42 into `twrecks-completion`. Paused until Dylan asks.
- [ ] Real-time soak on Dylan's PC with live audio and the MPK attached (the CI soak is offline rendering).

### Code follow-ups
- [ ] Two MIDI inputs at once (keyboard plus control surface) with source-aware note ownership.
- [ ] Aftertouch; more actions; MIDI output and LED feedback; software pickup for faders.
- [ ] Native snapshot versioning whenever C layouts, parameter counts or voice numbering change.
- [ ] Simpler chord and pattern editing, without removing existing controls.

### Controllers (paused)
- [x] Akai MIDImix recommended map (Dylan asked, 15 November 2026): strips 1-7 the tracks (tone, movement, reverb, level), strip 8 the Conductor knobs and Energy, master fader, bank buttons for scenes, Solo for the Conductor, Rec Arm 8 play/stop, Mute 8 silence. 21 new learnable targets (each track's tone, movement, reverb). Untested on hardware: Dylan doesn't own one yet.
- [ ] Two MIDI inputs at once, so the MPK and the MIDImix work together.
- [ ] Used Arturia BeatStep Pro: Dylan is researching it. No listing or price searches.

### Sound bank (paused)
- [ ] Remaining 152 definitions: sequences/pulses 40, percussion/impacts 48, drones/textures 64.
- [ ] Install definitions as real voices: stable ids, real-time DSP, envelope/register/level checks, persistence, composer profiles, CPU and long-session tests.

### Dinosaur engines (paused)
- [ ] Integrate Layered SAURUS 2 into creature calls, keeping Classic presets and call ids.
- [ ] Review shared random state before any parallel or polyphonic use; benchmark the coefficient cache on PC.

### Tablet remote (paused)
- [ ] Tablet remote control of the PC app.

### Musical expansion from the research guide (not started)
- [~] Modelled instruments in place of sample playback (15 November 2026). Dylan found the recorded instruments' ADSR behaviour weird and asked for instrument presets synthesized as accurately as possible from all the collected and planned recordings; he chose to remove the recorded-instrument player. Done: the Recorded row, the `samples` folder and the sampler are gone (projects of versions 4 and 5 still open, without that choice); 31 instruments measured from VSCO 2 CE, VCSL, Lee Oskar, Pastabass, the bigcat solo cello and the FreePats guitar (every note and dynamic layer: partials over time, string stiffness, the noise between the partials, vibrato, drift, body) and played by a new additive engine, at the end of the Drone (8), Sequence and Sequence 2 (18) and Lead (18) lists. The track's ADSR is a dynamic on bowed and blown ones (a slow attack swells from nothing, darker while quiet), velocity moves through the layers, Tone is a 24 dB/octave low-pass (the Drone's Colour on the Drone), the Lead's vibrato knob, glide and bend reach them; every control is checked by `test_models` in CI. `verify.py` plays each instrument's recorded notes back and measures them against the recordings (`sound-library/model/report.md`: over 150 notes and layers the partials come within 2.5 dB, median, the noise within 4.2 dB). Levelled 3 dB under each track's own voice (`tools/pt_levels.py --desktop`). Fixed-seed check: all 120 renders identical to the previous build (the default voices are unchanged). Not covered: VCSL's harmonica releases, the solo cello's noises and the bass drum and tom rolls are not modelled; noise bands stay at the recorded frequencies when transposed; a section's players drifting apart is derived from the measured drift; the recommended MIDI maps are unchanged. Waiting on Dylan to try it.
- [ ] Instrument profiles: register, articulation and breath/bow/pluck behaviour per role.
- [~] Phrase bank and lead/answer rules (Dylan, 15 November 2026: "Phrase bank hoarding operation is a go"; variation and richness are the point). Plan agreed in review: a library of original phrase families written relative to the harmony (degrees over the chord root, rhythm, articulation, breath), tagged by part (Lead, bass, accompaniment, drums), job (opening, statement, answer, suspension, continuation, arrival, transition, withdrawal), length, mood and intensity, each with an answer, a restrained and an intense form. A bank idea goes through the Lead's existing memory, variation, answers and theme returns; instrument profiles fit it to the voice. A per-part Bank control (0 = today's behaviour, proven by `compare.sh`). Desktop only. Step 1 done: `desktop/phrases/run.sh` logs every scene's notes over long fixed-seed runs and `reuse.py` measures repetition; baseline `desktop/phrases/baseline.md` (120 one-hour runs, Conductor off and on, every Lead and Sequence a scene leaves at level 0 brought up to 30, as Dylan plays them; `baseline-as-loaded.md` the scenes as they load): 63 different Lead rhythms in all 20 scenes, the ten most common carry 72% of every phrase; phrases average 3.4 to 4.3 notes; two scenes' Lead rhythms are 0.44 alike at the median, the fast Western scenes most of all (Bone Rider, Red Mesa, High Frontier and Night Rider 0.77 to 0.84); 36 to 63% of phrases are fresh ideas, a remembered one returning after a median 16 to 37 bars. The factory scenes leave tracks at level 0 by design (Sequence 2 in 11, the Lead in 7, the Sequence and the skin drums in 6, the calls in 5), the same as 0.4. Step 2 done: the family format (`desktop/phrases/FORMAT.md`: degrees over the chord root in a seven-note scale, lengths in sixteenths, marks for short, accent, slur, scoop and breath; drums by hit kind; part, job, mood, tempo, answers; idea, answer, restrained and intense forms, short and long optional) and `phrasec.py`, which refuses a family that breaks a rule (size, held notes on the chord, strong beats, Lead leaps turning back, range, open and closed endings, breath, forms and families distinct, drums on the beat) and reads every form through both pentatonic scales on every chord root (a passing tone the scale lacks is let go; a family that would lose more than a quarter of its notes must say `scales 7`); it compiles the bank to `firmware/src/dsp/phrase_bank.h`. `tests/test_phrasec.py` (50 checks) runs in CI, with the bank checked and the table compared against it once the bank exists. Step 3 done (the part the bank needs): `desktop/phrases/profiles.sh` measures all 185 voices on the Lead, Sequence and Sequence 2 lists through the whole instrument (onset, whether a held note holds, fades or dies, its fall, the octaves that sound) and writes `profiles.md` and `firmware/src/dsp/phrase_profiles.h`, with the modelled instruments' recorded ranges and, set by hand for the blown and bowed models, the longest note (the recordings' median held note) and the breath or bow gap; `tests/test_profiles.c` checks it against the lists (1,116 checks) and CI measures again and fails if the profiles are out of date. Step 4 written, not yet wired: `desktop/phrases/bank/lead.txt`, 96 original Lead families, 12 for each job, all rules kept (moods: still 32, searching 30, dark 28, grand 27, tense 23, wild 15; tempos: mid 44, slow 38, fast 21, any 14); its 384 forms use 172 different rhythms, the ten most common carry 24% of them (today's Lead: 63 and 72%), and 59 forms use one of today's ten most common rhythms, mostly the short restrained forms. Fast and wild families are the thinnest and are the first to grow, for the faster cinematic scenes. The engine's five-note reading (`firmware/src/dsp/phrase_pent.h`) is ported and agrees with the checker's note for note on 43,960 lines (`tests/test_pent.py`, in CI). Step 5 done (desktop): the Lead bank is wired. Scene & effects has a **Lead bank** slider (0-100, Off by default; saved with the project, version 6, older projects open with it off; a MIDI Learn target, not on the MPK or MIDImix recommended maps, which have no free knob; Original generator turns it off): the share of the Lead's fresh ideas (its theme and the line's, while no offspring of the keys' theme is due) taken from the bank, a family for the arc's moment (Emerge an opening; Flow a statement, continuation or suspension; Solo a statement, continuation or transition, an arrival at the rise's top; the Bridge a suspension, transition or withdrawal), the tempo, the scale and the mode's mood, none of the last 8 again, its form by intensity; then the Lead's own memory, variation, answers and returns. Off proven identical (`compare.sh --ref` the commit before: 120 of 120 renders the same). `tests/test_bank.c` (36,115 checks: the share, the families drawn, every form as taken in every scene and in the major pentatonic and Lydian) and the project tests run in CI; the Windows self-test covers the slider's persistence and the bank in all twenty scenes. Not yet: the answer job (for cross-part answers), and per-scene moods (the mode stands in until the scene palettes). Found on the way: the Lead's own dice (`ld_rng`) start from the same value in every scene and every seed, so its draws differ only through the chords and settings; the bank's dice take the seed and the scene. Reuse report with the Lead bank at 100 (`desktop/phrases/bank100.md`, the same 120 one-hour runs as the baseline): 149 different Lead rhythms (63 before), the ten most common carry 35% (72%), two scenes' Lead rhythms 0.17 alike at the median (0.44; the fast Western scenes no longer the most alike), 5.2 to 7.8 notes a phrase (3.4 to 4.3), 50 to 67% fresh ideas (36 to 63%), leaps of a fourth or more 11% of intervals (8%). Busier and leapier than today's Lead: for Dylan's ear before any scene uses it. Step 6 (Dylan, 15 November: "start on 2 and 1 together", after testing: "very very good"): the bank played as written. A bank call is answered by its family's answer form (in the call's octave, its ending as written; 103 of 103 in the tests laid out as written); the marks travel with the motif through memory and variation and are played as the voice's profile allows (slur legato and every other note its own attack, short at half length, accent at full velocity against 0.85 for other bank notes, scoop from two semitones under, a blown or bowed model's note cut at its longest); the families' first articulation written by `desktop/phrases/articulate.py`'s conventions (758 notes: 436 slurs, 191 shorts, 112 scoops, 34 accents more) and checked. Bank off still identical (120 of 120). The first cinematic round: `desktop/phrases/bank/lead-cinematic.txt`, 41 new fast Lead families of grandeur and discovery (tempos: fast 25, mid or fast 16; moods: grand 22, searching 19, tense 11, wild 10, dark 4), six for each job but the answer (withdrawal five), all rules kept, 137 families in the bank; the checker now counts a ',' breath as an entry, as the engine plays it (a sixteenth's rest), so no form outgrows the Lead's 16. `tests/test_bank.c`: 51,374 checks, all passed. Reuse report at Bank 100 after this round (`bank100.md`, rewritten): 259 different Lead rhythms (149 after step 5, 63 before the bank), the ten most common carry 27% (35%, 72%), two scenes' Lead rhythms 0.16 alike at the median, 4.2 to 8.1 notes a phrase, 36 to 50% fresh ideas, leaps of a fourth or more 10% of intervals. Second round (Dylan: "great work, lets keep going"): the slow scenes (14 of 20 under 80 BPM) and the Phrygian ones' dark and tense moods had only 5 to 8 families a job to draw from (one dark or tense continuation for a slow Phrygian scene), so `desktop/phrases/bank/lead-slow.txt` adds 54 (tempos: slow 33, slow or mid 13, fast 8; moods: dark 30, tense 19, still 11, searching 10; 29 for seven-note scenes only, the still and searching ones written to keep their shape in the five-note scenes), 6 to 8 a job, articulated by `articulate.py` and checked: 191 families. `tests/test_bank.c` (68,186 checks) now asks every bank answer in a seven-note scene to keep its written steps exactly, allowing only a held note the engine fits to the chord sounding (the generator's own rule, two degrees at most). The answer job's families are not drawn yet (they wait for cross-part answers). Reuse report at Bank 100 after it (`bank100.md`): 296 different Lead rhythms (259 after the first round), the ten most common carry 21% (27%), two scenes 0.14 alike at the median (0.16), leaps of a fourth or more 9% of intervals. Third round (Dylan, 16 November: "let's start on that"), to 303 families: 112 more where a scene had the fewest to draw from, in five files: `lead-mid.txt` (28 mid-tempo still and searching, on the chord's own notes so every five-note scale keeps them), `lead-pent.txt` (21 slow ones the same way, for the slow pentatonic and Dorian scenes), `lead-fast-dark.txt` (21 for the fast Phrygian scenes), `lead-dusk.txt` (14 slow Phrygian) and `lead-frontier.txt` (14 fast searching and grand for High Frontier, 14 mid-tempo grand and searching for any scale), articulated by `articulate.py` and checked. Every scene now has 9 to 21 families a job to draw from (6 to 15 before), 6 to 16 of them in its own moods. `tests/test_bank.c`: 104,406 checks. Reuse report at Bank 100 after it (`bank100.md`): 354 different Lead rhythms (296 after the second round), the ten most common carry 23% (21%: the new mid and slow families share some of the plainer rhythms), two scenes 0.12 alike at the median (0.14), leaps of a fourth or more 10% of intervals. Next: the answer and restraint rules. Cinematic faster-tempo pieces of grandeur and discovery are wanted among the new scenes (Dylan). First-pass floor 224 families (Lead 96, bass 48, accompaniment 40, drums 40), grown wherever a reuse report over long fixed-seed renders shows ideas returning too soon or one shape dominating. Order: reuse report on today's Lead (baseline); family format, compiler and rule checker; the instrument-profile fields the bank needs; answer windows and restraint rules on top of the Conductor; the Lead bank, wired and tested; then bass, accompaniment and drums, cross-part answers, scene palettes and new factory scenes (Dylan asked; built after the Lead bank so each gets its own palette: the modelled instruments, the unused modes Mixolydian, Lydian, major pentatonic and Ionian; raises the 20-scene limit and the project version, with the scene pages, program-change maps and golden tests; the existing 20 stay as they are), and growth. Why the Leads sound alike now: one shared generator in every scene (17 rhythms, 3 contours, one pitch rule, one register, one call/answer grammar), and 10 of 20 scenes are Phrygian; 0.4 is only the comparison reference, nothing pulls the music toward it.
- [ ] Foreground and answer rules: part of the item above (answer windows, unanswered statements, capped exchanges, the keys always in front).
- [ ] Parked until the phrase bank and lead/answer work is done (Dylan: "we will return to them"): trace the 42 Conductor-off renders that differ from 0.4; the rest of the instrument profiles (articulation and breath/bow/pluck behaviour in the sound); legato transitions between modelled notes; a human whistle or wordless voice; a re-audit of the latest code; STAMPEDE's held Sequence 2 notes (the heavy-profile path) send no MIDI out, unlike every other note; the scenes' modes (10 of 20 Phrygian; Dylan's call).
- [ ] Environment director: landscape and creature events that continue, recede, answer or become exposed in silence.
- [~] Download the shortlist with provenance records: VSCO 2 CE, VCSL, Lee Oskar harmonica, Pastabass, the bigcat cello and the FreePats guitar (GitHub mirror) done, all CC0, pinned in `fetch.sh` (the Sonatina trumpet dropped with the player); the Arizona desert recording and the vintage alligator effects are blocked here (freesound.org).
- [ ] Reference-cue study notes (lawful link, edition, cue, timestamps, the musical relationship). Optional: Dylan's favourite moments.
- [x] Fixed-seed comparison tool against 0.4, used for every musical change from now on.

## Ground rules
- Err dark and quiet: start lower, darker and quieter than seems right (also in `CLAUDE.md`, which every session reads).
- Keep the 0.4 sound as the reference. Keep the internal synth.
- When Dylan describes behaviour that isn't broken, explain it rather than adding features.
- Don't present simulated MIDI as hardware validation, or test metrics as musical approval.


## PC interface redesign — 15 November 2026
- New presentation on `codex/nightclaw-pc-interface`, based on `93f73ae7e87128e2c6051378b21e63d8cc415a69`. Engine and firmware sources unchanged.
- Rounded owner-painted buttons, toggles, faders and selectors; embedded Clayborn headings with Segoe UI body text; FM-1 palette.
- Master beside transport; Lead bank beside Conductor; grouped actions, toggles and held performance pads; lane selection keeps every pattern step reachable.
- Added six-page fit/help/control checks, simulated 150/200% layout checks and minimum-window screenshots. See `desktop/UI-REDESIGN.md` for scope and evidence. CI validation in progress; no merge or listening approval implied.



### Approved interface typography follow-up — 15 November 2026
- Dylan chose the original rounded PC redesign over the three illustrated concepts.
- Unified application text to FM-1 Clayborn, minimum 12 pt, including tooltips, MIDI table rows and status text. Wider labels, two-row pad groups and three held-effect/move banks make space for the larger type.
- Font, six-page fit, every tools group, performance banks and simulated 150/200% DPI checks are tracked with the existing UI/MIDI and engine checks in PR 44. Native engine unchanged.

### Interface review fixes — 16 November 2026 (PR 44)
- [x] Claude reviewed PR 44 and Dylan asked for the fixes: page tabs sized to their captions (a strip above the pages), a dark Seed field with − and +, MIDI status under the map instead of cut off, "No MIDI inputs found" in the empty input box, "&" no longer dropped from headings, Classic generator in the status line, a clearer caption by Return to classic, the Pedal tooltip corrected, no hold-marker dots.
- [x] New layout check: every caption, tab, selector, MIDI message and status line must fit as drawn.
- [x] Conductor plan cards sized to their text (the second line sat on the card's edge, overlapping the row below); checked by the layout test.
- [x] Workflow cleaned: LF line endings, no branch-specific skips (all engine checks run), no screenshot in every log, no self-comparing DLL hash step.
- [x] Engine and firmware sources unchanged from `nightclaw-research`; full CI passed: all engine and phrase-bank checks, Windows self-tests, UI and MIDI checks, the two-hour render.
- [x] Merged into `nightclaw-research` on 16 November 2026, together with PR 45, at Dylan's request.

## Visual MIDImix mapping (2026-11-15)

Implemented on `codex/nightclaw-midimix`, based on the reviewed PC interface: compact MIDI sub-tab, expandable controller window, categorized/searchable full control catalog, per-input response modes, both upper-button layers, source learning, version-2 map files and shared mouse/MIDI gesture ownership. See [MIDI-MAPPING.md](MIDI-MAPPING.md). Physical MIDImix verification and simultaneous multi-port MIDI input remain follow-up work.

### MIDImix page review fixes — 16 November 2026 (PR 45)

- [x] Compact MIDImix tab: the controller fills the tab's height on the left (knobs about 15 px at the smallest window, was a thin strip of dots); the selected control's name and assignment sit in a column beside it; the three actions stay along the bottom.
- [x] Assignment summary on separate lines: function, its group in the function list, then response and input. No gap above it.
- [x] Assignments list shows each function's name (with the part added when names are shared, e.g. "Drone: Attack"); the group is in the row tooltip. Channel, CC / note and Last value are fixed narrow columns. The Learn selector and learn messages use the same names.
- [x] Expanded window: the button reads "Close view" and works, instead of a greyed-out "Expand view"; the controller has focus when the window opens.
- [x] Softer edges: no square box around a selected knob (its ring is already heavier), rounded outline on selected buttons and faders, the switch focus ring is a pill around the switch and its caption (all switches), the Map picker's search box is a rounded field.
- [x] Workflow: removed the `codex/nightclaw-midimix` push trigger.
- [x] Tests: knob size on the MIDI page, every control name and every possible assignment summary fit, every function name and the column headings fit the Assignments list, labels are unique, the expanded window's Close view and focus, the controller returns to the tab.
- [x] Merged with PR 44 into `nightclaw-research` on 16 November 2026 (combined CI run 43965971070 passed). At the smallest window the Assignments list shows three rows (more at the default size).
