# Sample playback experiment

`sampler_render.c` renders a scene through the normal engine and lets the notes NightClaw's own parts
send to MIDI out (drone 1, Sequence 2, Lead 3, Sequence 2 on 4) also trigger recorded instruments
beside the synth. It is an offline listening experiment, not app integration: no loop points, linear
interpolation, nearest-pitch sample choice, a fixed release, and no instrument profiles yet.

Build like `desktop/test_expression.c`, convert the samples to 44.1 kHz 16-bit stereo, then for example:

    sampler_render 2 7391 75 1 raptor.map mix.wav samples.wav synth.wav

`raptor.map`:

    2 "build/samples/cello-pizz" 0.45 250 0
    3 "build/samples/trumpet-sus" 0.40 300 0 4000

Sample names use middle C = C3 (VSCO and VCSL convention, confirmed by measuring the recordings). The first renders read them as C4, so every sample played an octave too high and sounded thin; fixed the same day.

First results (15 November 2026), Conductor on, seed 7391, 75 s: the sampler costs about 0.3 ms of
CPU per second of audio (0.03% of one core) with up to 48 voices. The synth part of each mix is
sample-identical to a synth-only render. Listening files are in the project's
`nightclaw-research/auditions` folder.
