# Sound acquisition: provenance

Recorded instruments being evaluated for NightClaw PC, from the dinosaur-western research shortlist.
Nothing here is installed in the app. The raw files are not committed; `fetch.sh` downloads exactly
these files at the pinned commits and checks them against `SHA256SUMS` (614 files).

## Fetched (15 November 2026)

| Source | License | Pinned commit | What we took | Why |
| --- | --- | --- | --- | --- |
| [VSCO 2 Community Edition](https://github.com/sgossner/VSCO-2-CE), Versilian Studios (recorded by Sam Gossner and Simon Dalzell) | CC0 1.0 (repository `LICENSE`) | `440300901dfe9275fd84e0b7763af1f8443ae62e` | Brass/Trumpet (sus, susvib, stac, two mutes), Strings/Cello Section (susvib, pizz, spiccato, tremolo), Percussion/Timpani | Solo trumpet calls; bowed and short cello gestures (a section, not the solo cello the shortlist prefers); timpani |
| [Versilian Community Sample Library (VCSL)](https://github.com/sgossner/VCSL), Versilian Studios | CC0 1.0 (repository `LICENSE`; README permits use in software and samplers) | `c1ea7bcc3c7309650ab0da9d15c9cd1fbc4a4c7e` | Harmonica Hohner Special 20 in C, Hohner Super 64; Bass Drum 2, Timpani 1, Frame Drum, Tom 1, Anvil, Gong 1, Slit Drum, Slapstick | Harmonica identity gestures; heavy, resonant percussion |

Only the community (CC0) editions are used, not the commercial VSCO 2 Pro.

## Blocked from this cloud environment

These hosts are refused by the environment's network policy, so nothing was downloaded from them:

| Source | Host | License claim (from the research guide, not re-checked) |
| --- | --- | --- |
| Karoryfer Pastabass (Bass VI) | www.karoryfer.com | Free catalog says CC0; keep the catalog statement with the archive |
| Karoryfer x bigcat cello (solo) | www.karoryfer.com | Free catalog says CC0 |
| FreePats Spanish classical guitar | freepats.zenvoid.org | Check the instrument page's terms |
| Arizona desert recording (felix.blume, Tres Bellotas) | freesound.org | Page says CC0; needs a free Freesound account to download |
| Vintage alligator effects (craigsmith, USC) | freesound.org | Page says CC0; needs a Freesound account |

## Rules
- Record the source URL, archive or commit, license text and checksum for every file before it is used.
- A soundtrack recording is never a sample source.
- A free plugin's samples are not necessarily licensed for extraction or bundling; check the terms first.
