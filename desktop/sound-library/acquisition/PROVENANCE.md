# Sound acquisition: provenance

Recorded instruments being evaluated for NightClaw PC, from the dinosaur-western research shortlist.
Nothing here is installed in the app. The raw files are not committed; `fetch.sh` downloads exactly
these files at the pinned commits and checks them against `SHA256SUMS` (643 files).

## Fetched (15 November 2026)

| Source | License | Pinned commit | What we took | Why |
| --- | --- | --- | --- | --- |
| [VSCO 2 Community Edition](https://github.com/sgossner/VSCO-2-CE), Versilian Studios (recorded by Sam Gossner and Simon Dalzell) | CC0 1.0 (repository `LICENSE`) | `440300901dfe9275fd84e0b7763af1f8443ae62e` | Brass/Trumpet (sus, susvib, stac, two mutes), Strings/Cello Section (susvib, pizz, spiccato, tremolo), Percussion/Timpani | Solo trumpet calls; bowed and short cello gestures (a section, not the solo cello the shortlist prefers); timpani |
| [Versilian Community Sample Library (VCSL)](https://github.com/sgossner/VCSL), Versilian Studios | CC0 1.0 (repository `LICENSE`; README permits use in software and samplers) | `c1ea7bcc3c7309650ab0da9d15c9cd1fbc4a4c7e` | Harmonica Hohner Special 20 in C, Hohner Super 64; Bass Drum 2, Timpani 1, Frame Drum, Tom 1, Anvil, Gong 1, Slit Drum, Slapstick | Harmonica identity gestures; heavy, resonant percussion |
| [Sonatina Symphonic Orchestra](https://github.com/peastman/sso) (Mattias Westlund; loops by Signal Experiments) | **CC Sampling Plus 1.0** (repository `LICENSE`), not CC0: allows use in music and transformed works. NightClaw is a personal project, not for sale, so this is fine | `32bbdb169aef636b8216029a2e056424ba7c2abb` | Samples-looped/Trumpet (13 notes, E3 to E6) and its looped SFZ for loop points and tuning | Replaces the VSCO trumpet, which Dylan found thin and unconvincing; these hold long notes |
| [Lee Oskar harmonica](https://github.com/NeoSoundFonts/SimonePiervergili-LeeOskar), recorded by Simone Piervergili | CC0 1.0 (repository `LICENSE`) | `6a6f36088c99d4018c86c4c5496f97bceff4ee53` | All 10 samples (C4 to C7) and the SFZ with loop points | Replaces the VCSL harmonica, which Dylan found thin |

`sfz2regions.py` turns an SFZ into the `regions.txt` the sample renderer reads (root note, tuning, start offset, loop points). Added 15 November 2026; the checksum list now covers 643 files.

Only the community (CC0) editions are used, not the commercial VSCO 2 Pro.

## Reachable next

Karoryfer Pastabass (Bass VI) and the Karoryfer x bigcat solo cello are mirrored on GitHub by
[sfzinstruments](https://github.com/sfzinstruments) (`karoryfer.pastabass`, `karoryfer-bigcat.cello`, CC0), so they no
longer need www.karoryfer.com. Not fetched yet.

## Blocked from this cloud environment

These hosts are refused by the environment's network policy, so nothing was downloaded from them:

| Source | Host | License claim (from the research guide, not re-checked) |
| --- | --- | --- |
| FreePats Spanish classical guitar | freepats.zenvoid.org | Check the instrument page's terms |
| Arizona desert recording (felix.blume, Tres Bellotas) | freesound.org | Page says CC0; needs a free Freesound account to download |
| Vintage alligator effects (craigsmith, USC) | freesound.org | Page says CC0; needs a Freesound account |

## Rules
- Record the source URL, archive or commit, license text and checksum for every file before it is used.
- A soundtrack recording is never a sample source.
- A free plugin's samples are not necessarily licensed for extraction or bundling; check the terms first.
