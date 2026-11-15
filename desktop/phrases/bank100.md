# Phrase reuse report (2279947)

120 runs of 60 minutes: 20 scenes, seeds and Conductor off and on pooled per scene (6 runs each). Made by `desktop/phrases/run.sh`; what each column means is in `desktop/phrases/reuse.py`. Every Lead, Sequence and Sequence 2 a scene leaves at level 0 is brought up to 30, as they are when played. The Lead's Bank at 100: that share of its fresh ideas from the phrase bank (`desktop/phrases/bank`). This measures repetition; it is not a judgement of how anything sounds.

## Summary

- Scenes whose Lead plays: 20 of 20. Lead phrases over all runs: 18251.
- Different Lead rhythms heard in all scenes together: 149. The ten most common carry 35% of all phrases.
- How alike two scenes' Lead rhythms are (1 = the same mix): median 0.17, most alike pair 0.51, least alike 0.06.
- Lead intervals, all scenes: 16% repeated notes, 43% steps (1-2 semitones), 11% leaps of a fourth or more.

## Lead, per scene

| scene | name | tempo | mode | phrases / min | notes / phrase | fresh ideas | idea return, bars (median) | rhythms | top rhythm | top 10 overall | contours | top contour | range (5-95%) |
|---:|---|---:|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|---|
| 0 | EXTINCTION | 60 | Phrygian | 2.24 | 6.0 | 61% | 23 | 38 | 18% | 31% | 143 | 7% | 62-77 |
| 1 | STAMPEDE | 54 | Phrygian | 1.52 | 5.4 | 50% | 33 | 21 | 21% | 46% | 97 | 6% | 58-72 |
| 2 | RAPTOR NIGHT | 68 | Phrygian | 2.56 | 6.3 | 65% | 16 | 48 | 9% | 26% | 180 | 5% | 60-77 |
| 3 | BONE RIDER | 124 | Phrygian | 3.53 | 7.5 | 66% | 16 | 29 | 18% | 44% | 230 | 4% | 63-77 |
| 4 | BONE TEMPLE | 64 | Phrygian | 2.06 | 5.5 | 56% | 26 | 33 | 28% | 33% | 101 | 8% | 60-75 |
| 5 | DUST TRAIL | 112 | Minor pent. | 3.14 | 5.5 | 62% | 15 | 31 | 19% | 55% | 146 | 5% | 60-74 |
| 6 | TAR PIT | 62 | Phrygian | 2.29 | 6.4 | 65% | 16 | 44 | 9% | 33% | 172 | 3% | 59-76 |
| 7 | DISTANT HERD | 60 | Minor pent. | 1.97 | 5.5 | 63% | 16 | 38 | 11% | 43% | 127 | 6% | 68-87 |
| 8 | RED MESA | 128 | Phrygian | 3.77 | 6.5 | 64% | 12 | 40 | 9% | 31% | 237 | 3% | 65-79 |
| 9 | PRIMEVAL | 64 | Phrygian | 2.34 | 6.2 | 62% | 23 | 43 | 21% | 30% | 141 | 8% | 58-77 |
| 10 | FROZEN BONES | 60 | Aeolian | 2.16 | 6.0 | 61% | 23 | 43 | 10% | 16% | 133 | 4% | 64-81 |
| 11 | VOLCANIC DUSK | 76 | Phrygian | 2.44 | 6.1 | 64% | 27 | 51 | 9% | 28% | 163 | 4% | 63-80 |
| 12 | FOSSIL PASS | 104 | Minor pent. | 2.89 | 5.8 | 67% | 15 | 25 | 23% | 27% | 155 | 6% | 58-72 |
| 13 | SWAMP RITUAL | 70 | Minor pent. | 2.31 | 5.2 | 64% | 15 | 44 | 10% | 28% | 134 | 5% | 60-79 |
| 14 | STONE SENTINEL | 60 | Phrygian | 1.82 | 6.5 | 61% | 19 | 31 | 14% | 27% | 158 | 4% | 58-75 |
| 15 | HIGH FRONTIER | 116 | Dorian | 3.30 | 6.1 | 60% | 17 | 36 | 15% | 53% | 180 | 9% | 63-77 |
| 16 | MAMMOTH PASS | 64 | Dorian | 2.28 | 5.2 | 58% | 25 | 46 | 15% | 25% | 126 | 5% | 60-77 |
| 17 | NIGHT RIDER | 136 | Phrygian | 3.91 | 7.8 | 66% | 14 | 33 | 15% | 39% | 302 | 3% | 60-74 |
| 18 | LAST SUNRISE | 62 | Dorian | 2.23 | 5.7 | 64% | 17 | 54 | 11% | 27% | 151 | 3% | 70-85 |
| 19 | DEEP TIME | 60 | Minor pent. | 1.93 | 5.4 | 62% | 26 | 30 | 25% | 45% | 91 | 10% | 58-77 |

## The most alike scenes (Lead rhythms)

| scenes | likeness |
|---|---:|
| 3 BONE RIDER and 17 NIGHT RIDER | 0.51 |
| 8 RED MESA and 15 HIGH FRONTIER | 0.50 |
| 5 DUST TRAIL and 7 DISTANT HERD | 0.46 |
| 3 BONE RIDER and 8 RED MESA | 0.45 |
| 16 MAMMOTH PASS and 18 LAST SUNRISE | 0.45 |
| 3 BONE RIDER and 15 HIGH FRONTIER | 0.44 |
| 15 HIGH FRONTIER and 17 NIGHT RIDER | 0.43 |
| 7 DISTANT HERD and 13 SWAMP RITUAL | 0.42 |

## The ten most common Lead rhythms, all scenes

Notes, then onset to onset in sixteenths.

| rhythm | share of all phrases | scenes using it |
|---|---:|---:|
| 6 notes: 6 2 8 6 2 | 7% | 19 |
| 7 notes: 4 4 4 4 4 4 | 4% | 17 |
| 6 notes: 8 4 4 8 4 | 4% | 15 |
| 5 notes: 8 4 4 8 | 4% | 12 |
| 8 notes: 2 2 4 4 4 2 2 | 3% | 11 |
| 5 notes: 8 8 4 4 | 3% | 8 |
| 4 notes: 8 8 8 | 3% | 14 |
| 8 notes: 2 2 2 2 2 2 4 | 3% | 4 |
| 8 notes: 2 2 4 4 2 2 4 | 3% | 10 |
| 5 notes: 8 8 8 4 | 2% | 13 |

## Sequence and Sequence 2, per scene

Figures: every run of 8 notes in a row, by onset gaps and intervals. A loop of L notes repeated unchanged gives L figures. Different figures an hour (mean over runs) and the most common figure's share. Note-level change, not new ideas: Density thinning a pattern as it plays makes new figures too. STAMPEDE's Sequence 2 holds long notes that send no MIDI out, so the log can't see them.

| scene | name | Sequence: figures / hour | Sequence: top figure | Sequence 2: figures / hour | Sequence 2: top figure |
|---:|---|---:|---:|---:|---:|
| 0 | EXTINCTION | 2131 | 1% | 1171 | 0% |
| 1 | STAMPEDE | 1258 | 6% | - | silent |
| 2 | RAPTOR NIGHT | 2216 | 1% | 1360 | 0% |
| 3 | BONE RIDER | 2269 | 5% | 3356 | 1% |
| 4 | BONE TEMPLE | 1934 | 3% | 1750 | 0% |
| 5 | DUST TRAIL | 2172 | 5% | 3119 | 1% |
| 6 | TAR PIT | 2132 | 1% | 1125 | 0% |
| 7 | DISTANT HERD | 2146 | 1% | 1102 | 0% |
| 8 | RED MESA | 2201 | 5% | 3263 | 2% |
| 9 | PRIMEVAL | 2051 | 1% | 1270 | 0% |
| 10 | FROZEN BONES | 2096 | 1% | 1093 | 0% |
| 11 | VOLCANIC DUSK | 2305 | 3% | 2142 | 0% |
| 12 | FOSSIL PASS | 1939 | 5% | 2794 | 2% |
| 13 | SWAMP RITUAL | 2457 | 1% | 1362 | 0% |
| 14 | STONE SENTINEL | 1642 | 3% | 1484 | 0% |
| 15 | HIGH FRONTIER | 2159 | 5% | 3158 | 1% |
| 16 | MAMMOTH PASS | 2196 | 1% | 1221 | 0% |
| 17 | NIGHT RIDER | 2318 | 5% | 3444 | 2% |
| 18 | LAST SUNRISE | 2022 | 1% | 1210 | 0% |
| 19 | DEEP TIME | 2143 | 1% | 1069 | 0% |
