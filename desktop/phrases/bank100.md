# Phrase reuse report (ccfa26b)

120 runs of 60 minutes: 20 scenes, seeds and Conductor off and on pooled per scene (6 runs each). Made by `desktop/phrases/run.sh`; what each column means is in `desktop/phrases/reuse.py`. Every Lead, Sequence and Sequence 2 a scene leaves at level 0 is brought up to 30, as they are when played. The Lead's Bank at 100: that share of its fresh ideas from the phrase bank (`desktop/phrases/bank`). This measures repetition; it is not a judgement of how anything sounds.

## Summary

- Scenes whose Lead plays: 20 of 20. Lead phrases over all runs: 18866.
- Different Lead rhythms heard in all scenes together: 296. The ten most common carry 21% of all phrases.
- How alike two scenes' Lead rhythms are (1 = the same mix): median 0.14, most alike pair 0.47, least alike 0.01.
- Lead intervals, all scenes: 13% repeated notes, 50% steps (1-2 semitones), 9% leaps of a fourth or more.

## Lead, per scene

| scene | name | tempo | mode | phrases / min | notes / phrase | fresh ideas | idea return, bars (median) | rhythms | top rhythm | top 10 overall | contours | top contour | range (5-95%) |
|---:|---|---:|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|---|
| 0 | EXTINCTION | 60 | Phrygian | 2.26 | 5.7 | 47% | 25 | 64 | 8% | 22% | 125 | 11% | 60-77 |
| 1 | STAMPEDE | 54 | Phrygian | 1.52 | 5.1 | 34% | 38 | 33 | 13% | 33% | 60 | 9% | 56-70 |
| 2 | RAPTOR NIGHT | 68 | Phrygian | 2.64 | 5.8 | 45% | 23 | 77 | 7% | 19% | 142 | 10% | 60-77 |
| 3 | BONE RIDER | 124 | Phrygian | 3.63 | 7.9 | 51% | 25 | 52 | 10% | 24% | 223 | 9% | 61-77 |
| 4 | BONE TEMPLE | 64 | Phrygian | 2.08 | 5.3 | 49% | 36 | 43 | 9% | 37% | 108 | 12% | 58-75 |
| 5 | DUST TRAIL | 112 | Minor pent. | 3.32 | 5.7 | 50% | 29 | 72 | 9% | 23% | 154 | 8% | 57-74 |
| 6 | TAR PIT | 62 | Phrygian | 2.32 | 5.6 | 48% | 23 | 68 | 10% | 28% | 145 | 11% | 59-76 |
| 7 | DISTANT HERD | 60 | Minor pent. | 1.94 | 4.2 | 44% | 28 | 45 | 14% | 19% | 66 | 18% | 68-85 |
| 8 | RED MESA | 128 | Phrygian | 3.72 | 7.6 | 49% | 26 | 64 | 9% | 3% | 237 | 10% | 63-79 |
| 9 | PRIMEVAL | 64 | Phrygian | 2.41 | 5.2 | 42% | 26 | 58 | 9% | 29% | 119 | 11% | 58-73 |
| 10 | FROZEN BONES | 60 | Aeolian | 2.28 | 5.7 | 48% | 26 | 49 | 10% | 33% | 124 | 14% | 64-83 |
| 11 | VOLCANIC DUSK | 76 | Phrygian | 2.55 | 5.2 | 47% | 30 | 62 | 8% | 25% | 116 | 14% | 61-80 |
| 12 | FOSSIL PASS | 104 | Minor pent. | 3.07 | 5.9 | 52% | 28 | 77 | 8% | 11% | 163 | 10% | 58-72 |
| 13 | SWAMP RITUAL | 70 | Minor pent. | 2.37 | 4.2 | 47% | 39 | 56 | 9% | 11% | 84 | 11% | 60-79 |
| 14 | STONE SENTINEL | 60 | Phrygian | 1.99 | 5.6 | 48% | 27 | 56 | 7% | 23% | 109 | 14% | 58-75 |
| 15 | HIGH FRONTIER | 116 | Dorian | 3.41 | 7.1 | 51% | 29 | 56 | 14% | 28% | 203 | 9% | 63-77 |
| 16 | MAMMOTH PASS | 64 | Dorian | 2.45 | 5.1 | 43% | 26 | 56 | 8% | 20% | 113 | 12% | 60-77 |
| 17 | NIGHT RIDER | 136 | Phrygian | 4.02 | 8.4 | 52% | 25 | 68 | 6% | 8% | 241 | 6% | 58-74 |
| 18 | LAST SUNRISE | 62 | Dorian | 2.40 | 4.9 | 45% | 24 | 60 | 9% | 17% | 100 | 16% | 67-87 |
| 19 | DEEP TIME | 60 | Minor pent. | 2.02 | 4.4 | 47% | 37 | 54 | 10% | 31% | 85 | 17% | 55-75 |

## The most alike scenes (Lead rhythms)

| scenes | likeness |
|---|---:|
| 4 BONE TEMPLE and 9 PRIMEVAL | 0.47 |
| 0 EXTINCTION and 10 FROZEN BONES | 0.38 |
| 3 BONE RIDER and 17 NIGHT RIDER | 0.37 |
| 3 BONE RIDER and 15 HIGH FRONTIER | 0.35 |
| 8 RED MESA and 17 NIGHT RIDER | 0.34 |
| 14 STONE SENTINEL and 19 DEEP TIME | 0.32 |
| 6 TAR PIT and 19 DEEP TIME | 0.30 |
| 4 BONE TEMPLE and 6 TAR PIT | 0.30 |

## The ten most common Lead rhythms, all scenes

Notes, then onset to onset in sixteenths.

| rhythm | share of all phrases | scenes using it |
|---|---:|---:|
| 6 notes: 6 2 8 6 2 | 3% | 18 |
| 7 notes: 4 4 4 4 4 4 | 3% | 15 |
| 5 notes: 4 4 4 4 | 2% | 16 |
| 5 notes: 6 2 8 8 | 2% | 10 |
| 5 notes: 8 4 4 8 | 2% | 19 |
| 6 notes: 4 4 4 4 4 | 2% | 10 |
| 4 notes: 8 8 8 | 2% | 16 |
| 8 notes: 4 2 2 4 4 2 2 | 2% | 3 |
| 6 notes: 4 8 2 2 4 | 2% | 6 |
| 6 notes: 8 4 4 8 4 | 2% | 15 |

## Sequence and Sequence 2, per scene

Figures: every run of 8 notes in a row, by onset gaps and intervals. A loop of L notes repeated unchanged gives L figures. Different figures an hour (mean over runs) and the most common figure's share. Note-level change, not new ideas: Density thinning a pattern as it plays makes new figures too. STAMPEDE's Sequence 2 holds long notes that send no MIDI out, so the log can't see them.

| scene | name | Sequence: figures / hour | Sequence: top figure | Sequence 2: figures / hour | Sequence 2: top figure |
|---:|---|---:|---:|---:|---:|
| 0 | EXTINCTION | 2152 | 1% | 1175 | 0% |
| 1 | STAMPEDE | 1227 | 6% | - | silent |
| 2 | RAPTOR NIGHT | 2153 | 1% | 1360 | 0% |
| 3 | BONE RIDER | 2295 | 5% | 3368 | 1% |
| 4 | BONE TEMPLE | 1919 | 3% | 1757 | 0% |
| 5 | DUST TRAIL | 2120 | 5% | 3097 | 1% |
| 6 | TAR PIT | 2126 | 1% | 1123 | 0% |
| 7 | DISTANT HERD | 2154 | 1% | 1102 | 0% |
| 8 | RED MESA | 2227 | 5% | 3284 | 2% |
| 9 | PRIMEVAL | 2023 | 1% | 1268 | 0% |
| 10 | FROZEN BONES | 2072 | 1% | 1086 | 0% |
| 11 | VOLCANIC DUSK | 2276 | 3% | 2144 | 0% |
| 12 | FOSSIL PASS | 1912 | 5% | 2799 | 2% |
| 13 | SWAMP RITUAL | 2384 | 1% | 1363 | 0% |
| 14 | STONE SENTINEL | 1630 | 3% | 1479 | 0% |
| 15 | HIGH FRONTIER | 2191 | 5% | 3163 | 1% |
| 16 | MAMMOTH PASS | 2182 | 1% | 1228 | 0% |
| 17 | NIGHT RIDER | 2349 | 5% | 3447 | 2% |
| 18 | LAST SUNRISE | 2003 | 1% | 1204 | 0% |
| 19 | DEEP TIME | 2142 | 1% | 1069 | 0% |
