# Sound acquisition: provenance

The recordings NightClaw PC's modelled instruments are measured from, from the dinosaur-western research shortlist.
No recording is installed in the app: `desktop/sound-library/model/analyze.py` measures them (partials, noise,
vibrato, body) into `firmware/src/pt/model_data.h`, and the engine synthesizes the voices from those numbers. The raw
files are not committed; `fetch.sh` downloads exactly these files at the pinned commits and checks them against
`SHA256SUMS` (1,905 files). All of them are CC0, except the electric guitars and their cabinet (below), which Dylan
downloaded himself. The repository is private (Dylan, 20 November 2026), as these may not be redistributed.

## Synthesised, not recorded (18 November 2026)

The Whistler (a human whistle) has no recordings behind it: no CC0 recordings of a whistler were found in these
sources or in the open sample libraries checked. `desktop/sound-library/synth/whistle.py` writes its notes
(C4 to C6 every three semitones, soft and loud) into `build/sources/whistle` from a description of how a whistle
behaves (an almost pure tone, breath about it, a slow vibrato), each from a fixed seed; `analyze.py` then measures
them like the recordings. It is our own work under the project's licence; nobody's whistling was recorded or copied.

## Downloaded by Dylan: the electric guitars and their cabinet (20 November 2026)

Not CC0 and not fetched: Dylan downloaded these himself (the cloud environment cannot reach the hosts) for his own
use of NightClaw; nothing is distributed. Put them in `build/sources` by hand to measure again.

| Source | What we took | Where it goes in `build/sources` | Licence as shipped |
| --- | --- | --- | --- |
| METAL-GTX, Unreal Instruments | `Samples/Sus_Down/*_Sus_Down1.flac` and `Sus_EX/*_Sus_EX1.flac` (69 notes) | `eguitar/metalgtx/UI_METAL-GTX/` | "License-free. No credit required." (readme, translated) |
| Standard Guitar, Unreal Instruments | `Samples/Sus_Down/*_Sus_Down1.flac` (47 notes) | `eguitar/stdgtr/` | as METAL-GTX |
| Emilyguitar, Karoryfer | `notes/*_rr1.wav` (four layers, 72) | `eguitar/emily/` | "Royalty-free for all commercial and non-commercial use." |
| Shinyguitar, Karoryfer | `Samples/electric/*_rr1_2.wav` (the pickup, four layers, 68) | `eguitar/shiny/shinyguitar/` | as Emilyguitar |
| Guitar DI Lite, Boyss | `Samples/RR1-*.wav` (three layers, 48) | `eguitar/boyss/Guitar DI Lite/` | royalty-free in finished productions; no redistribution or other sound-ware |
| Origin Effects IR Cab Library V4 | the dark mixes of Modern Boutique 4x12 (a Bogner with Vintage 30s), British Straight 4x12 (a Marshall 1960), British Alnico 2x12 and British Checkerboard 4x12 (its "44.1 kHz" file is 48 kHz: resampled), from the 44.1 kHz folder | `cab/` | for use on your own device; no distribution |
| Redwirez 1960 G12M25 Starter | `1960-G12M25-421-CapEdge-1in.wav`, 44.1 kHz (a Marshall 1960 with Greenbacks, an MD421) | `cab/` | "Please do not redistribute the pack in part or in full." |

`desktop/sound-library/model/analyze.py` measures the guitars as it does the CC0 recordings (`manifest.py`'s
`egtr_*`); `desktop/sound-library/cab/gen_cab.py` writes each cabinet's first 200 ms into
`firmware/src/pt/gtr_cab.h`, which `firmware/src/pt/gtr_amp.c` convolves (a cabinet for each guitar). The other packs
Dylan downloaded (Bread's distortion guitar, the Kalthallen cabinets, the other cabinets and mics) are not used; Bread's served as a
reference for how bright an amped lead records. The full inventory is the project's `guitar-sources-inventory.md`.

## Fetched (15 November 2026)

| Source | License | Pinned commit | What we took | Why |
| --- | --- | --- | --- | --- |
| [VSCO 2 Community Edition](https://github.com/sgossner/VSCO-2-CE), Versilian Studios (recorded by Sam Gossner and Simon Dalzell) | CC0 1.0 (repository `LICENSE`) | `440300901dfe9275fd84e0b7763af1f8443ae62e` | Brass/Trumpet (sus, susvib, stac, two mutes), Strings/Cello Section (susvib, pizz, spiccato, tremolo), Percussion/Timpani | Solo trumpet calls; bowed and short cello gestures (a section, not the solo cello the shortlist prefers); timpani |
| [Versilian Community Sample Library (VCSL)](https://github.com/sgossner/VCSL), Versilian Studios | CC0 1.0 (repository `LICENSE`; README permits use in software and samplers) | `c1ea7bcc3c7309650ab0da9d15c9cd1fbc4a4c7e` | Harmonica Hohner Special 20 in C, Hohner Super 64; Bass Drum 2, Timpani 1, Frame Drum, Tom 1, Anvil, Gong 1, Slit Drum, Slapstick | Harmonica identity gestures; heavy, resonant percussion |
| [Lee Oskar harmonica](https://github.com/NeoSoundFonts/SimonePiervergili-LeeOskar), recorded by Simone Piervergili | CC0 1.0 (repository `LICENSE`) | `6a6f36088c99d4018c86c4c5496f97bceff4ee53` | All 10 samples (C4 to C7) and the SFZ with loop points | A fuller harmonica than VCSL's |
| [Karoryfer Pastabass](https://github.com/sfzinstruments/karoryfer.pastabass) (Bass VI), sfzinstruments mirror | CC0 1.0 (repository `LICENSE`) | `90135cd026db5d4fa0fe538240b4203f085f5244` | samples/spaghetti, linguine, tagliatelle, fetuccine (pick, flatwound, palm-muted, finger) | The twangy baritone of the western |
| [Karoryfer x bigcat cello](https://github.com/sfzinstruments/karoryfer-bigcat.cello), sfzinstruments mirror | CC0 1.0 (repository `LICENSE`) | `6fd75fbfc1dbb3109bf26220ba1adea46188a18b` | Samples/sus (down bow), staccato, pizzcato | The solo cello the shortlist prefers |
| [FreePats Spanish classical guitar](https://github.com/freepats/spanish-classical-guitar), roberto@zenvoid.org, GitHub mirror | CC0 1.0 (repository `LICENSE` and README) | `6f4eb1b092acc88f5448cea1a0001bd07b971af8` | samples (the FLAC notes) | Nylon guitar |

Updated 15 November 2026: Pastabass, the bigcat cello and the guitar added (reachable on GitHub after all); the Sonatina
trumpet (CC Sampling Plus 1.0) dropped with the recorded-instrument player, as the modelled trumpet is measured from
VSCO's five articulations. `sfz2regions.py` went with it.

Only the community (CC0) editions are used, not the commercial VSCO 2 Pro.

## Blocked from this cloud environment

These hosts are refused by the environment's network policy, so nothing was downloaded from them:

| Source | Host | License claim (from the research guide, not re-checked) |
| --- | --- | --- |
| Arizona desert recording (felix.blume, Tres Bellotas) | freesound.org | Page says CC0; needs a free Freesound account to download |
| Vintage alligator effects (craigsmith, USC) | freesound.org | Page says CC0; needs a Freesound account |

The two field recordings are ambience, not instruments, so they would not be modelled in any case.

## Measured but not modelled

VCSL's harmonica release samples, the bigcat cello's noises, and the bass drum and tom rolls are fetched or present
but not used by any model.

## Rules
- Record the source URL, archive or commit, license text and checksum for every file before it is used.
- A soundtrack recording is never a sample source.
- A free plugin's samples are not necessarily licensed for extraction or bundling; check the terms first.
