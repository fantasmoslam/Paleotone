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

void pc_init(void); void pc_scene(int); void pc_play(int); void pc_render(float *, int);
void pc_direction_set(int, int); int pc_save_size(void); int pc_save(uint8_t *, int); int pc_load(const uint8_t *, int);
int pc_samples_dir(const char *); int pc_sample_find(const char *); int pc_sample_set(int, int); int pc_sample_get(int);
void pc_sample_level(int, int); int pc_sample_level_get(int); int pc_sample_voices(void); int pc_sample_count(void);
int pc_track_param(int, int); void pc_set(int, int);

/* every synth track at level 0, each of the first four playing the instrument at level lv: the recording alone */
static void solo_run(const char *dir, const char *inst, int lv, int scene, float *peak, int *voices)
{
    static float buf[1024]; int t, b, i; *peak = 0; *voices = 0;
    pc_init(); pc_samples_dir(dir); pc_scene(scene);
    for (t = 0; t < 7; t++) pc_set(pc_track_param(t, 0), 0);
    for (t = 0; t < 4; t++) { pc_sample_set(t, pc_sample_find(inst)); pc_sample_level(t, lv); }
    pc_direction_set(0, 1); pc_play(1);
    for (b = 0; b < 44100 * 40 / 512; b++) {
        pc_render(buf, 512);
        for (i = 0; i < 1024; i++) if (fabsf(buf[i]) > *peak) *peak = fabsf(buf[i]);
        if (pc_sample_voices() > *voices) *voices = pc_sample_voices();
    }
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
    printf("PASS: recorded instruments\n");
    return 0;
}
