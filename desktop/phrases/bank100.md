# Phrase reuse report (d06da50)

120 runs of 60 minutes: 20 scenes, seeds and Conductor off and on pooled per scene (6 runs each). Made by `desktop/phrases/run.sh`; what each column means is in `desktop/phrases/reuse.py`. Every Lead, Sequence and Sequence 2 a scene leaves at level 0 is brought up to 30, as they are when played. The Lead's Bank at 100: that share of its fresh ideas from the phrase bank (`desktop/phrases/bank`). This measures repetition; it is not a judgement of how anything sounds.

## Summary

- Scenes whose Lead plays: 20 of 20. Lead phrases over all runs: 18819.
- Different Lead rhythms heard in all scenes together: 259. The ten most common carry 27% of all phrases.
- How alike two scenes' Lead rhythms are (1 = the same mix): median 0.16, most alike pair 0.51, least alike 0.01.
- Lead intervals, all scenes: 15% repeated notes, 51% steps (1-2 semitones), 10% leaps of a fourth or more.

## Lead, per scene

| scene | name | tempo | mode | phrases / min | notes / phrase | fresh ideas | idea return, bars (median) | rhythms | top rhythm | top 10 overall | contours | top contour | range (5-95%) |
|---:|---|---:|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|---|
| 0 | EXTINCTION | 60 | Phrygian | 2.28 | 5.5 | 48% | 27 | 58 | 16% | 24% | 98 | 12% | 60-75 |
| 1 | STAMPEDE | 54 | Phrygian | 1.56 | 4.9 | 36% | 39 | 30 | 12% | 41% | 62 | 12% | 58-72 |
| 2 | RAPTOR NIGHT | 68 | Phrygian | 2.58 | 5.3 | 44% | 26 | 63 | 10% | 13% | 136 | 11% | 60-75 |
| 3 | BONE RIDER | 124 | Phrygian | 3.61 | 7.8 | 50% | 30 | 57 | 8% | 27% | 221 | 9% | 61-77 |
| 4 | BONE TEMPLE | 64 | Phrygian | 2.12 | 5.2 | 45% | 37 | 39 | 27% | 45% | 70 | 12% | 56-75 |
| 5 | DUST TRAIL | 112 | Minor pent. | 3.34 | 5.8 | 50% | 26 | 83 | 8% | 15% | 180 | 6% | 57-74 |
| 6 | TAR PIT | 62 | Phrygian | 2.29 | 4.8 | 48% | 25 | 59 | 8% | 23% | 101 | 11% | 57-74 |
| 7 | DISTANT HERD | 60 | Minor pent. | 2.05 | 4.5 | 46% | 24 | 47 | 15% | 34% | 75 | 17% | 68-87 |
| 8 | RED MESA | 128 | Phrygian | 3.79 | 6.8 | 48% | 28 | 60 | 11% | 35% | 199 | 11% | 63-79 |
| 9 | PRIMEVAL | 64 | Phrygian | 2.44 | 5.4 | 45% | 27 | 56 | 14% | 32% | 98 | 11% | 56-75 |
| 10 | FROZEN BONES | 60 | Aeolian | 2.24 | 5.3 | 42% | 32 | 43 | 6% | 18% | 92 | 9% | 62-81 |
| 11 | VOLCANIC DUSK | 76 | Phrygian | 2.51 | 5.5 | 50% | 30 | 62 | 7% | 23% | 124 | 7% | 63-82 |
| 12 | FOSSIL PASS | 104 | Minor pent. | 2.98 | 5.5 | 48% | 42 | 62 | 6% | 15% | 140 | 11% | 55-72 |
| 13 | SWAMP RITUAL | 70 | Minor pent. | 2.41 | 4.5 | 49% | 25 | 60 | 10% | 27% | 85 | 13% | 60-79 |
| 14 | STONE SENTINEL | 60 | Phrygian | 2.01 | 6.3 | 48% | 26 | 48 | 10% | 32% | 129 | 12% | 58-75 |
| 15 | HIGH FRONTIER | 116 | Dorian | 3.37 | 6.9 | 50% | 26 | 50 | 7% | 32% | 181 | 6% | 62-77 |
| 16 | MAMMOTH PASS | 64 | Dorian | 2.39 | 4.7 | 43% | 25 | 58 | 7% | 22% | 102 | 15% | 60-77 |
| 17 | NIGHT RIDER | 136 | Phrygian | 4.06 | 8.1 | 48% | 27 | 53 | 12% | 31% | 237 | 12% | 58-74 |
| 18 | LAST SUNRISE | 62 | Dorian | 2.28 | 4.6 | 43% | 27 | 55 | 16% | 33% | 95 | 15% | 68-84 |
| 19 | DEEP TIME | 60 | Minor pent. | 1.96 | 4.2 | 47% | 52 | 46 | 16% | 16% | 62 | 17% | 58-75 |

## The most alike scenes (Lead rhythms)

| scenes | likeness |
|---|---:|
| 4 BONE TEMPLE and 9 PRIMEVAL | 0.51 |
| 16 MAMMOTH PASS and 18 LAST SUNRISE | 0.45 |
| 0 EXTINCTION and 11 VOLCANIC DUSK | 0.40 |
| 0 EXTINCTION and 4 BONE TEMPLE | 0.39 |
| 7 DISTANT HERD and 13 SWAMP RITUAL | 0.38 |
| 11 VOLCANIC DUSK and 18 LAST SUNRISE | 0.37 |
| 6 TAR PIT and 10 FROZEN BONES | 0.37 |
| 8 RED MESA and 17 NIGHT RIDER | 0.37 |

## The ten most common Lead rhythms, all scenes

Notes, then onset to onset in sixteenths.

| rhythm | share of all phrases | scenes using it |
|---|---:|---:|
| 6 notes: 6 2 8 6 2 | 5% | 19 |
| 7 notes: 4 4 4 4 4 4 | 4% | 17 |
| 4 notes: 8 8 8 | 3% | 19 |
| 2 notes: 16 | 3% | 17 |
| 8 notes: 2 2 2 2 2 2 4 | 2% | 4 |
| 4 notes: 1 15 1 | 2% | 6 |
| 7 notes: 2 2 4 4 4 4 | 2% | 9 |
| 4 notes: 4 4 8 | 2% | 15 |
| 10 notes: 2 2 2 2 2 2 2 2 2 | 2% | 4 |
| 4 notes: 8 4 4 | 2% | 14 |

## Sequence and Sequence 2, per scene

Figures: every run of 8 notes in a row, by onset gaps and intervals. A loop of L notes repeated unchanged gives L figures. Different figures an hour (mean over runs) and the most common figure's share. Note-level change, not new ideas: Density thinning a pattern as it plays makes new figures too. STAMPEDE's Sequence 2 holds long notes that send no MIDI out, so the log can't see them.

| scene | name | Sequence: figures / hour | Sequence: top figure | Sequence 2: figures / hour | Sequence 2: top figure |
|---:|---|---:|---:|---:|---:|
| 0 | EXTINCTION | 2157 | 1% | 1170 | 0% |
| 1 | STAMPEDE | 1240 | 6% | - | silent |
| 2 | RAPTOR NIGHT | 2132 | 1% | 1366 | 0% |
| 3 | BONE RIDER | 2315 | 5% | 3348 | 1% |
| 4 | BONE TEMPLE | 1907 | 3% | 1750 | 0% |
| 5 | DUST TRAIL | 2149 | 5% | 3102 | 1% |
| 6 | TAR PIT | 2143 | 1% | 1123 | 0% |
| 7 | DISTANT HERD | 2158 | 1% | 1094 | 0% |
| 8 | RED MESA | 2207 | 5% | 3241 | 2% |
| 9 | PRIMEVAL | 2045 | 1% | 1273 | 0% |
| 10 | FROZEN BONES | 2139 | 1% | 1084 | 0% |
| 11 | VOLCANIC DUSK | 2276 | 3% | 2143 | 0% |
| 12 | FOSSIL PASS | 1924 | 5% | 2783 | 2% |
| 13 | SWAMP RITUAL | 2461 | 1% | 1356 | 0% |
| 14 | STONE SENTINEL | 1615 | 3% | 1490 | 0% |
| 15 | HIGH FRONTIER | 2172 | 5% | 3177 | 1% |
| 16 | MAMMOTH PASS | 2254 | 1% | 1222 | 0% |
| 17 | NIGHT RIDER | 2302 | 5% | 3465 | 2% |
| 18 | LAST SUNRISE | 1997 | 1% | 1211 | 0% |
| 19 | DEEP TIME | 2130 | 1% | 1069 | 0% |
