/* SPDX-License-Identifier: GPL-3.0-only */
/* Recorded instruments (desktop/pc_sampler.c) through the desktop engine API:
 *  - with no instrument chosen the output is bit-identical to a build that never touched the
 *    sampler, for every scene, Conductor off and on;
 *  - an instrument on the Lead plays (voices start, the mix changes, stays finite and bounded);
 *  - its choice and level survive save/load; missing folders and bad indices are refused.
 *   test_sampler <samples-dir> <instrument>
 * Each render runs in its own process: the engine keeps state across pc_init. */
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <time.h>
#include <sys/wait.h>
#include <unistd.h>
#include "amb.h"

void pc_init(void); void pc_scene(int); void pc_play(int); void pc_render(float *, int);
void pc_direction_set(int, int); int pc_save_size(void); int pc_save(uint8_t *, int); int pc_load(const uint8_t *, int);
int pc_samples_dir(const char *); int pc_sample_find(const char *); int pc_sample_set(int, int); int pc_sample_get(int);
void pc_sample_level(int, int); int pc_sample_level_get(int); int pc_sample_voices(void); int pc_sample_count(void);
int pc_track_param(int, int); void pc_set(int, int); void pc_envelope_set(int, int, int);
void pc_bend(int); void pc_note_velocity(int, int); int pc_sample_get(int); int pc_sample_last_note(void);
void pc_tool_action(int);

/* every synth track at level 0, each of the first four playing the instrument at level lv: the recording alone */
static int solo_env[4] = {-1, -1, -1, -1};   /* the tracks' ADSR for solo_run (-1: Voice) */
static double solo_rms;
static void solo_run(const char *dir, const char *inst, int lv, int scene, float *peak, int *voices)
{
    static float buf[1024]; int t, b, i; double sq = 0; *peak = 0; *voices = 0;
    pc_init(); pc_samples_dir(dir); pc_scene(scene);
    for (t = 0; t < 4; t++) for (i = 0; i < 4; i++) pc_envelope_set(t, i, solo_env[i]);
    for (t = 0; t < 7; t++) pc_set(pc_track_param(t, 0), 0);
    for (t = 0; t < 4; t++) { pc_sample_set(t, pc_sample_find(inst)); pc_sample_level(t, lv); }
    pc_direction_set(0, 1); pc_play(1);
    for (b = 0; b < 44100 * 40 / 512; b++) {
        pc_render(buf, 512);
        for (i = 0; i < 1024; i++) { if (fabsf(buf[i]) > *peak) *peak = fabsf(buf[i]); sq += (double)buf[i] * buf[i]; }
        if (pc_sample_voices() > *voices) *voices = pc_sample_voices();
    }
    solo_rms = sqrt(sq / ((double)b * 1024));
}

static uint32_t hash_render(int scene, int conductor, const char *dir, int seconds, int *voices, float *peak, double *cpu)
{
    static float buf[2 * 512]; uint32_t h = 2166136261u; long blocks = (long)seconds * 44100 / 512, b; int i, most = 0; float pk = 0;
    clock_t t0;
    pc_init();
    if (dir) pc_samples_dir(dir);
    pc_scene(scene); pc_direction_set(0, conductor); pc_play(1);
    t0 = clock();
    for (b = 0; b < blocks; b++) {
        pc_render(buf, 512);
        for (i = 0; i < 1024; i++) {
            uint32_t u; memcpy(&u, &buf[i], 4); h = (h ^ u) * 16777619u;
            if (!isfinite(buf[i]) || fabsf(buf[i]) > 1.0f) { printf("FAIL: non-finite or out-of-range sample\n"); exit(1); }
            if (fabsf(buf[i]) > pk) pk = fabsf(buf[i]);
        }
        if (pc_sample_voices() > most) most = pc_sample_voices();
    }
    if (cpu) *cpu = (double)(clock() - t0) / CLOCKS_PER_SEC;
    if (voices) *voices = most;
    if (peak) *peak = pk;
    return h;
}

typedef struct { uint32_t h; int voices; float peak; double cpu; } result_t;
static result_t forked(int scene, int conductor, const char *dir, const char *inst, int seconds)
{
    int fd[2]; result_t r; pid_t p;
    memset(&r, 0, sizeof r);
    fflush(stdout);
    if (pipe(fd)) exit(2);
    if (!(p = fork())) {
        close(fd[0]);
        if (inst) {   /* choose the instrument after init, inside hash_render's setup */
            pc_init(); pc_samples_dir(dir);
            if (pc_sample_set(2, pc_sample_find(inst)) != 0) { printf("FAIL: cannot load %s\n", inst); fflush(stdout); _exit(1); }
            pc_sample_level(2, 60);
            pc_scene(scene); pc_direction_set(0, conductor); pc_play(1);
            {
                static float buf[1024]; long b, blocks = (long)seconds * 44100 / 512; int i; clock_t t0 = clock();
                r.h = 2166136261u;
                for (b = 0; b < blocks; b++) {
                    pc_render(buf, 512);
                    for (i = 0; i < 1024; i++) {
                        uint32_t u; memcpy(&u, &buf[i], 4); r.h = (r.h ^ u) * 16777619u;
                        if (!isfinite(buf[i]) || fabsf(buf[i]) > 1.0f) { printf("FAIL: non-finite or out-of-range sample\n"); fflush(stdout); _exit(1); }
                        if (fabsf(buf[i]) > r.peak) r.peak = fabsf(buf[i]);
                    }
                    if (pc_sample_voices() > r.voices) r.voices = pc_sample_voices();
                }
                r.cpu = (double)(clock() - t0) / CLOCKS_PER_SEC;
            }
        } else r.h = hash_render(scene, conductor, dir, seconds, &r.voices, &r.peak, &r.cpu);
        if (write(fd[1], &r, sizeof r) != sizeof r) _exit(2);
        _exit(0);
    }
    close(fd[1]);
    if (read(fd[0], &r, sizeof r) != sizeof r) { int st; waitpid(p, &st, 0); printf("FAIL: render process failed\n"); exit(1); }
    close(fd[0]); { int st; waitpid(p, &st, 0); if (st) exit(1); }
    return r;
}

/* One track's recording alone (every synth level 0, only this track's instrument), with one change
 * applied: its hash, RMS, peak, most voices and loudest meter reading. */
typedef struct { uint32_t h; double rms; float peak, meter; int voices; } solo_t;
static solo_t solo_with(const char *dir, const char *inst, int track, int scene, int change, int value)
{
    static const uint32_t mute[4] = {EN_M_CHORD, EN_M_PINGS, EN_M_BASS, EN_M_KICK | EN_M_HATS};
    static float buf[1024]; solo_t o; int t, b, i; double sq = 0; int fd[2]; pid_t p;
    memset(&o, 0, sizeof o);
    fflush(stdout); if (pipe(fd)) exit(2);
    if (!(p = fork())) {
        close(fd[0]);
        o.h = 2166136261u;
        pc_init(); pc_samples_dir(dir); pc_scene(scene);
        for (t = 0; t < 7; t++) pc_set(pc_track_param(t, 0), 0);
        pc_sample_set(track, pc_sample_find(inst)); pc_sample_level(track, 70);
        switch (change) {   /* 0 none; 1-3 the track's Tone, Movement, Reverb (value); 4 its echo; 5 its mute; 6 bend (cents);
                             * 7 vibrato; 8 master Reverb; 9 PERFORM Drop; 10 a held key at velocity value (no Conductor) */
        case 1: case 2: case 3: pc_set(pc_track_param(track, change), value); break;
        case 4: pc_set(P_ECHO, 80); pc_set(track == 0 ? P_DRECHO : track == 1 ? P_SQECHO : track == 2 ? P_LDECHO : P_S2ECHO, value); break;   /* (the master Echo up, so the send is heard) */
        case 5: en_mute(mute[track]); break;
        case 6: pc_bend(value); break;
        case 7: pc_set(P_VIB, value); break;
        case 8: pc_set(P_REVERB, value); break;
        case 9: en_perf(EN_PF_DROP); break;
        }
        if (change == 10) { pc_play(1); pc_note_velocity(62, value); }
        else { pc_direction_set(0, 1); pc_play(1); }
        for (b = 0; b < 44100 * 25 / 512; b++) {
            pc_render(buf, 512);
            for (i = 0; i < 1024; i++) { uint32_t u; memcpy(&u, &buf[i], 4); o.h = (o.h ^ u) * 16777619u; if (fabsf(buf[i]) > o.peak) o.peak = fabsf(buf[i]); sq += (double)buf[i] * buf[i]; }
            if (pc_sample_voices() > o.voices) o.voices = pc_sample_voices();
            if (en_layer_act[track] > o.meter) o.meter = en_layer_act[track];
        }
        o.rms = sqrt(sq / ((double)b * 1024));
        if (write(fd[1], &o, sizeof o) != sizeof o) _exit(2);
        _exit(0);
    }
    close(fd[1]);
    if (read(fd[0], &o, sizeof o) != sizeof o) { printf("FAIL: render process failed\n"); exit(1); }
    close(fd[0]); { int st; waitpid(p, &st, 0); }
    return o;
}

static int effects(const char *dir)
{
    static const char *const inst[4] = {"Cello bowed", "Cello pizzicato", "Harmonica", "Cello spiccato"};
    static const char *const name[4] = {"Drone", "Sequence", "Lead", "Sequence 2"};
    int t;
    for (t = 0; t < 4; t++) {
        int scene, c; solo_t base;
        for (scene = 0; scene < 20; scene++) { base = solo_with(dir, inst[t], t, scene, 0, 0); if (base.voices > 0 && base.rms > 1e-4) break; }
        if (scene == 20) { printf("FAIL: no scene plays the %s's recording\n", name[t]); return 1; }
        if (base.meter <= 0.0f) { printf("FAIL: %s meter does not show its recording\n", name[t]); return 1; }
        for (c = 1; c <= 3; c++) {
            const solo_t lo = solo_with(dir, inst[t], t, scene, c, 0), hi = solo_with(dir, inst[t], t, scene, c, 100);
            if (lo.h == hi.h) { printf("FAIL: %s %s does not reach its recording\n", name[t], c == 1 ? "Tone" : c == 2 ? "Movement" : "Reverb"); return 1; }
        }
        {   /* the echo send: some scenes route a track's echo away for the synth too, so the first scene where it is heard */
            int es;
            for (es = 0; es < 20; es++) {
                const solo_t lo = solo_with(dir, inst[t], t, es, 4, 0), hi = solo_with(dir, inst[t], t, es, 4, 100);
                if (lo.voices > 0 && lo.h != hi.h) break;
            }
            if (es == 20) { printf("FAIL: %s echo does not reach its recording in any scene\n", name[t]); return 1; }
        }
        { const solo_t m = solo_with(dir, inst[t], t, scene, 5, 0); if (m.peak > 1e-4f) { printf("FAIL: %s mute leaves its recording (peak %.5f)\n", name[t], m.peak); return 1; } }
        if (t == 1 || t == 3) { const solo_t d = solo_with(dir, inst[t], t, scene, 9, 0); if (d.peak > 1e-4f) { printf("FAIL: Drop leaves the %s's recording\n", name[t]); return 1; } }
        { const solo_t r0 = solo_with(dir, inst[t], t, scene, 8, 0), r1 = solo_with(dir, inst[t], t, scene, 8, 100); if (r0.h == r1.h) { printf("FAIL: the master Reverb misses the %s's recording\n", name[t]); return 1; } }
        printf("ok: %s recording (%s, scene %d): its Tone, Movement, Reverb and echo, the master Reverb, its mute%s and its meter all reach it\n", name[t], inst[t], scene, t == 1 || t == 3 ? ", Drop" : "");
        if (t == 2) {
            const solo_t b0 = solo_with(dir, inst[t], t, scene, 6, 0), b1 = solo_with(dir, inst[t], t, scene, 6, 300);
            solo_t v0, v1; int vs;
            for (vs = 0; vs < 20; vs++) {   /* (vibrato: the synth's own Lead voices have it, the Paleotone sounds don't) */
                v0 = solo_with(dir, inst[t], t, vs, 7, 0); v1 = solo_with(dir, inst[t], t, vs, 7, 100);
                if (v0.voices > 0 && v0.h != v1.h) break;
            }
            const solo_t k0 = solo_with(dir, inst[t], t, scene, 10, 127), k1 = solo_with(dir, inst[t], t, scene, 10, 25);
            if (b0.h == b1.h) { printf("FAIL: the Lead's bend misses its recording\n"); return 1; }
            if (v0.h == v1.h) { printf("FAIL: the Lead's vibrato misses its recording\n"); return 1; }
            if (!(k0.rms > 0 && k1.rms < 0.7 * k0.rms)) { printf("FAIL: key velocity does not shape the Lead's recording (%.5f vs %.5f)\n", k1.rms, k0.rms); return 1; }
            printf("ok: the Lead's bend, vibrato and key velocity reach its recording (soft key RMS %.5f vs %.5f)\n", k1.rms, k0.rms);
        }
    }
    return 0;
}

/* the pitch (Hz) of a held Lead key, 0.4 s in: the synth's alone (inst NULL), or the recording's alone */
static int held_note;   /* (the note the recording played, from held_pitch's process) */
static double held_pitch(const char *dir, const char *inst, int scene, int note)
{
    static float buf[2 * 44100 * 2], mono[8192]; int fd[2], t, i, k, best = 0; pid_t p; double f = 0, ac[1200], mx = 0;
    fflush(stdout); if (pipe(fd)) exit(2);
    if (!(p = fork())) {
        close(fd[0]);
        pc_init(); pc_samples_dir(dir); pc_scene(scene);
        for (t = 0; t < 7; t++) if (t != 2 || inst) pc_set(pc_track_param(t, 0), 0);
        pc_set(P_REVERB, 0); pc_set(P_ECHO, 0); pc_set(P_VIB, 0);
        if (inst) { pc_sample_set(2, pc_sample_find(inst)); pc_sample_level(2, 70); }
        pc_play(1); pc_note_velocity(note, 127);
        for (i = 0; i < 2 * 44100; i += 512) { pc_render(buf + 2 * i, 512); if (i == 8192) held_note = pc_sample_last_note(); }
        for (i = 0; i < 8192; i++) mono[i] = buf[2 * (17640 + i)] + buf[2 * (17640 + i) + 1];
        for (k = 30; k < 1200; k++) { double a = 0; for (i = 0; i + k < 8192; i++) a += (double)mono[i] * mono[i + k]; ac[k] = a; if (a > mx) mx = a; }
        for (k = 31; k < 1199; k++) if (ac[k] > 0.85 * mx && ac[k] >= ac[k - 1] && ac[k] >= ac[k + 1]) { best = k; break; }
        f = best ? 44100.0 / best : 0;
        if (write(fd[1], &f, sizeof f) != sizeof f || write(fd[1], &held_note, sizeof held_note) != sizeof held_note) _exit(2);
        _exit(0);
    }
    close(fd[1]);
    if (read(fd[0], &f, sizeof f) != sizeof f || read(fd[0], &held_note, sizeof held_note) != sizeof held_note) f = 0;
    close(fd[0]); { int st; waitpid(p, &st, 0); }
    return f;
}

/* the recording sounds the note the engine sends it, in tune, for every instrument, on the synth's own Lead voice
 * (Raptor Night, the Theremin, with its glide: also against the synth's measured pitch) and on a Paleotone Lead
 * sound (Extinction, no glide) */
static int pitch(const char *dir)
{
    static const char *const inst[5] = {"Trumpet", "Harmonica", "Cello bowed", "Cello pizzicato", "Cello spiccato"};
    static const int scenes[2] = {2, 0};
    int i, k;
    for (i = 0; i < 2; i++) {
        const double fs = held_pitch(dir, NULL, scenes[i], 62);
        for (k = 0; k < 5; k++) {
            const double fr = held_pitch(dir, inst[k], scenes[i], 62), want = 440.0 * pow(2.0, (held_note - 69) / 12.0);
            const double cents = fr > 0 && held_note >= 0 ? 1200.0 * log2(fr / want) : 9999, vs = fs > 0 && fr > 0 ? 1200.0 * log2(fr / fs) : 9999;
            if (fabs(cents) > 30 || (i == 0 && fabs(vs) > 30)) { printf("FAIL: scene %d: %s on the Lead at %.1f Hz for note %d (%.1f Hz), synth %.1f Hz\n", scenes[i], inst[k], fr, held_note, want, fs); return 1; }
            printf("ok: scene %d: %s on the Lead plays note %d in tune (%.1f Hz, %+.0f cents%s)\n", scenes[i], inst[k], held_note, fr, cents, i == 0 ? ", as the synth's Theremin" : "");
        }
    }
    return 0;
}

static uint32_t fnv(const uint8_t *p, int n) { uint32_t h = 2166136261u; while (n--) h = (h ^ *p++) * 16777619u; return h; }
static void put32(uint8_t *p, uint32_t v) { memcpy(p, &v, 4); }

/* each scene keeps its own recorded instruments; v5, v4 and v3 projects load as they were saved */
static int scenes_and_files(const char *dir)
{
    static uint8_t data[1 << 20], old[1 << 20]; int n, k = -1, v3, i;
    pc_init(); pc_samples_dir(dir);
    pc_scene(9); pc_sample_set(2, k = pc_sample_find("Trumpet")); pc_sample_level(2, 33);
    pc_scene(5); if (pc_sample_get(2) != -1) { printf("FAIL: scene 5 took scene 9's recorded instrument\n"); return 1; }
    pc_sample_set(0, pc_sample_find("Cello bowed"));
    pc_scene(9); if (pc_sample_get(2) != k || pc_sample_level_get(2) != 33 || pc_sample_get(0) != -1) { printf("FAIL: scene 9's recorded instrument not kept\n"); return 1; }
    n = pc_save(data, sizeof data);
    pc_init(); pc_samples_dir(dir);
    if (pc_load(data, n)) { printf("FAIL: v5 load\n"); return 1; }
    if (pc_sample_get(2) != -1) { pc_scene(9); }
    pc_scene(9); if (pc_sample_get(2) != k || pc_sample_level_get(2) != 33) { printf("FAIL: v5 lost scene 9\n"); return 1; }
    pc_scene(5); if (pc_sample_get(0) != pc_sample_find("Cello bowed") || pc_sample_get(2) != -1) { printf("FAIL: v5 lost scene 5\n"); return 1; }
    v3 = n - 20 * 4 * 32 - 20 * 4 * 4;
    memcpy(old, data, (size_t)v3);   /* a v4 file (the test builds): one choice per track for every scene */
    memset(old + v3, 0, 4 * 32 + 16); strcpy((char *)old + v3 + 2 * 32, "Harmonica"); put32(old + v3 + 4 * 32 + 2 * 4, 44);
    for (i = 0; i < 4; i++) if (i != 2) put32(old + v3 + 4 * 32 + i * 4, 50);
    put32(old + 4, 4); put32(old + 8, (uint32_t)(v3 + 4 * 32 + 16)); put32(old + 12, fnv(old + 16, v3 + 4 * 32 + 16 - 16));
    if (pc_load(old, v3 + 4 * 32 + 16)) { printf("FAIL: v4 load\n"); return 1; }
    for (i = 0; i < 20; i += 7) { pc_scene(i); if (pc_sample_get(2) != pc_sample_find("Harmonica") || pc_sample_level_get(2) != 44) { printf("FAIL: v4 choice not in scene %d\n", i); return 1; } }
    memcpy(old, data, (size_t)v3); put32(old + 4, 3); put32(old + 8, (uint32_t)v3); put32(old + 12, fnv(old + 16, v3 - 16));
    if (pc_load(old, v3)) { printf("FAIL: v3 load\n"); return 1; }
    for (i = 0; i < 20; i++) { pc_scene(i); if (pc_sample_get(0) != -1 || pc_sample_get(2) != -1) { printf("FAIL: a v3 project kept recorded instruments\n"); return 1; } }
    pc_scene(4); pc_sample_set(2, pc_sample_find("Trumpet")); pc_sample_level(2, 20); pc_sample_set(1, pc_sample_find("Cello pizzicato"));
    pc_scene(6); pc_sample_set(2, pc_sample_find("Harmonica"));
    pc_scene(4); pc_tool_action(4);   /* "Reset scene to factory": that scene's recordings go too, other scenes keep theirs */
    if (pc_sample_get(2) != -1 || pc_sample_get(1) != -1 || pc_sample_level_get(2) != 50) { printf("FAIL: scene reset kept its recorded instruments\n"); return 1; }
    pc_scene(6); if (pc_sample_get(2) != pc_sample_find("Harmonica")) { printf("FAIL: resetting scene 4 cleared scene 6\n"); return 1; }
    printf("ok: each scene keeps its own recorded instruments; v5, v4 and v3 projects load as saved; Reset scene clears only that scene's\n");
    return 0;
}

int main(int argc, char **argv)
{
    int s, c; const char *dir = argc > 1 ? argv[1] : "build/nightclaw-pc/samples", *inst = argc > 2 ? argv[2] : "harmonica";
    for (s = 0; s < 20; s++) for (c = 0; c < 2; c++) {
        result_t a = forked(s, c, NULL, NULL, 20), b = forked(s, c, dir, NULL, 20);
        if (a.h != b.h) { printf("FAIL: scene %d conductor %d: listing instruments changed the synth\n", s, c); return 1; }
    }
    printf("ok: no instrument chosen, all 20 scenes with the Conductor off and on render as before\n");
    {
        result_t syn = forked(2, 1, dir, NULL, 90), smp = forked(2, 1, dir, inst, 90);
        if (smp.voices < 1 || smp.h == syn.h) { printf("FAIL: %s on the Lead never played (voices %d)\n", inst, smp.voices); return 1; }
        printf("ok: %s on the Lead plays (up to %d voices, peak %.3f vs %.3f synth); render %.2f s CPU for 90 s of audio\n", inst, smp.voices, smp.peak, syn.peak, smp.cpu);
    }
    {   /* the synth's levels at zero: the recorded instrument still plays, alone */
        int sc, v0, v1; float p0, p1;
        for (sc = 0; sc < 20; sc += 3) {
            pid_t p; fflush(stdout); p = fork();
            if (!p) {
                solo_run(dir, inst, 0, sc, &p0, &v0); solo_run(dir, inst, 60, sc, &p1, &v1);
                if (p0 > 1e-4f || v0 < 1 || v1 < 1 || p1 < 0.01f) { printf("FAIL: scene %d with the synth at level 0: silent-instrument peak %.5f, voices %d/%d, instrument peak %.4f\n", sc, p0, v0, v1, p1); fflush(stdout); _exit(1); }
                printf("ok: scene %d, synth levels 0: synth silent (peak %.6f), %s alone plays (peak %.3f, %d voices)\n", sc, p0, inst, p1, v1);
                fflush(stdout); _exit(0);
            }
            { int st; waitpid(p, &st, 0); if (st) return 1; }
        }
    }
    {   /* the track's ADSR shapes the recording: a slow attack and no sustain make it quieter */
        pid_t p; fflush(stdout); p = fork();
        if (!p) {
            float pk; int vc; double voice, shaped;
            solo_run(dir, inst, 60, 9, &pk, &vc); voice = solo_rms;
            solo_env[0] = 100; solo_env[1] = 40; solo_env[2] = 0; solo_env[3] = 20;
            solo_run(dir, inst, 60, 9, &pk, &vc); shaped = solo_rms;
            if (!(shaped < 0.6 * voice)) { printf("FAIL: the track ADSR did not shape %s (RMS %.5f vs %.5f)\n", inst, shaped, voice); fflush(stdout); _exit(1); }
            printf("ok: the track ADSR shapes %s (slow attack, no sustain: RMS %.5f vs %.5f with Voice)\n", inst, shaped, voice);
            fflush(stdout); _exit(0);
        }
        { int st; waitpid(p, &st, 0); if (st) return 1; }
    }
    {
        static uint8_t data[1 << 20]; int n, k;
        pc_init(); if (pc_samples_dir(dir) < 1) { printf("FAIL: no instruments in %s\n", dir); return 1; }
        if (pc_sample_set(2, 999) != -1 || pc_sample_set(7, 0) != -1) { printf("FAIL: bad index accepted\n"); return 1; }
        k = pc_sample_find(inst);
        if (pc_sample_set(2, k) || pc_sample_get(2) != k) { printf("FAIL: set\n"); return 1; }
        pc_sample_level(2, 37);
        n = pc_save(data, sizeof data);
        if (n != pc_save_size()) { printf("FAIL: save size\n"); return 1; }
        pc_sample_set(2, -1); pc_sample_level(2, 90);
        if (pc_load(data, n) || pc_sample_get(2) != k || pc_sample_level_get(2) != 37) { printf("FAIL: instrument not restored by load\n"); return 1; }
        data[n - 20] ^= 1;
        if (!pc_load(data, n)) { printf("FAIL: corrupt v4 accepted\n"); return 1; }
        if (pc_samples_dir("/nonexistent-nightclaw") != 0 || pc_sample_get(2) != -1) { printf("FAIL: missing folder\n"); return 1; }
        printf("ok: choice and level survive save/load; corrupt files, bad indices and missing folders refused\n");
    }
    if (pitch(dir) || scenes_and_files(dir) || effects(dir)) return 1;
    printf("PASS: recorded instruments\n");
    return 0;
}
