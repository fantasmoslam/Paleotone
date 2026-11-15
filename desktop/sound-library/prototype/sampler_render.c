/* SPDX-License-Identifier: GPL-3.0-only */
/* Sample-playback experiment (offline, not in the app): NightClaw plays a scene as usual, and the
 * notes its own parts send to MIDI out also trigger recorded instruments beside the synth.
 *   sampler_render <scene> <seed> <seconds> <conductor 0|1> <map> <mix.wav> <samples-only.wav> [synth-only.wav]
 * The map has one line per part:  <midi channel 1-4> <folder of 44.1 kHz 16-bit stereo WAVs>
 *   <gain> <release ms> <octave shift> [<max ms>]
 * Sample names carry their pitch with middle C as C3 (A#3, C4, ...; checked by measuring the recordings)
 * and optionally a velocity layer (_v1 .. _v9).
 * Prints the sampler's own CPU cost per second of audio. */
#define _POSIX_C_SOURCE 200809L
#include <dirent.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include "amb.h"
void en_desktop_direction(int, int, int, int, int);
void en_desktop_direction_reset(void);

typedef struct { int16_t *d; long n, offset, ls, le; int root, vel, tune; } smp_t;   /* ls..le: loop, 0 0 = none */
typedef struct { int ch; smp_t s[256]; int ns; float gain, rel; int oct; long maxlen; } inst_t;
typedef struct { const smp_t *s; double pos, step; float g, env, fall; int ch, note, on; long age, left; } voice_t;
static inst_t inst[4]; static int ninst;
static voice_t vo[48];
static long age;

static int note_of(const char *name, int *vel)
{
    const char *p; int best = -1;
    *vel = 0;
    for (p = name; *p; p++) {
        if (p[0] == '_' && (p[1] == 'v' || p[1] == 'V') && p[2] >= '1' && p[2] <= '9') *vel = p[2] - '0';
        if ((p == name || p[-1] == '_' || p[-1] == '-' || p[-1] == ' ') && *p >= 'A' && *p <= 'G') {
            static const int base[] = {9, 11, 0, 2, 4, 5, 7};
            int n = base[*p - 'A'], k = 1, neg = 0;
            if (p[1] == '#') { n++; k++; } else if (p[1] == 'b') { n--; k++; }
            if (p[k] == '-') { neg = 1; k++; }
            if (p[k] >= '0' && p[k] <= '9' && (p[k + 1] == '_' || p[k + 1] == '.' || p[k + 1] == ' ')) best = 12 * ((neg ? -1 : 1) * (p[k] - '0') + 2) + n;   /* (VSCO and VCSL name middle C "C3") */
        }
    }
    return best;
}
static int16_t *load(const char *path, long *frames)
{
    FILE *f = fopen(path, "rb"); unsigned char h[12], c[8]; int16_t *d = NULL; uint32_t sz;
    if (!f) return NULL;
    if (fread(h, 1, 12, f) != 12 || memcmp(h, "RIFF", 4) || memcmp(h + 8, "WAVE", 4)) { fclose(f); return NULL; }
    while (fread(c, 1, 8, f) == 8) {
        sz = c[4] | c[5] << 8 | c[6] << 16 | (uint32_t)c[7] << 24;
        if (!memcmp(c, "data", 4)) { d = malloc(sz); *frames = (long)(fread(d, 1, sz, f) / 4); break; }
        fseek(f, (long)(sz + (sz & 1)), SEEK_CUR);
    }
    fclose(f);
    return d;
}
/* A folder may carry regions.txt (written from an SFZ by sfz2regions.py): one line per sample,
 * "file root_midi tune_cents offset loop_start loop_end", root 60 = middle C. Without it, notes come
 * from the file names. */
static int load_regions(inst_t *I, const char *dir)
{
    char path[1024], line[1024], name[512]; FILE *f; smp_t *s;
    snprintf(path, sizeof path, "%s/regions.txt", dir);
    if (!(f = fopen(path, "r"))) return 0;
    while (fgets(line, sizeof line, f) && I->ns < 256) {
        s = &I->s[I->ns];
        memset(s, 0, sizeof *s);
        if (line[0] == '#' || sscanf(line, "%511s %d %d %ld %ld %ld", name, &s->root, &s->tune, &s->offset, &s->ls, &s->le) != 6) continue;
        if (strlen(dir) + strlen(name) + 2 > sizeof path) continue;
        snprintf(path, sizeof path, "%s/%s", dir, name);
        if (!(s->d = load(path, &s->n))) { fprintf(stderr, "cannot read %s\n", path); exit(2); }
        if (s->le > s->n - 1) s->le = s->n - 1;
        if (s->le <= s->ls) s->ls = s->le = 0;
        if (s->offset >= s->n - 1) s->offset = 0;
        I->ns++;
    }
    fclose(f);
    return I->ns;
}
static void load_inst(inst_t *I, const char *dir)
{
    DIR *D; struct dirent *e; char path[1024];
    if (load_regions(I, dir)) return;
    if (!(D = opendir(dir))) { fprintf(stderr, "no folder %s\n", dir); exit(2); }
    while ((e = readdir(D)) && I->ns < 256) {
        int vel, n = note_of(e->d_name, &vel);
        if (n < 0 || !strstr(e->d_name, ".wav")) continue;
        if (strlen(dir) + strlen(e->d_name) + 2 > sizeof path) continue;
        snprintf(path, sizeof path, "%s/%s", dir, e->d_name);
        memset(&I->s[I->ns], 0, sizeof I->s[I->ns]);
        if ((I->s[I->ns].d = load(path, &I->s[I->ns].n))) { I->s[I->ns].root = n; I->s[I->ns].vel = vel; I->ns++; }
    }
    closedir(D);
    if (!I->ns) { fprintf(stderr, "no pitched samples in %s\n", dir); exit(2); }
}
static const smp_t *pick(const inst_t *I, int note, int vel)
{
    const smp_t *b = NULL; int i, bd = 999, maxv = 1;
    for (i = 0; i < I->ns; i++) if (I->s[i].vel > maxv) maxv = I->s[i].vel;
    for (i = 0; i < I->ns; i++) {   /* nearest pitch first, then the velocity layer nearest this velocity */
        const int want = 1 + (vel * maxv) / 128, d = abs(I->s[i].root - note) * 16 + abs((I->s[i].vel ? I->s[i].vel : want) - want);
        if (d < bd) { bd = d; b = &I->s[i]; }
    }
    return b;
}
void en_midi_out(uint32_t st, uint32_t d1, uint32_t d2)
{
    const int ch = (int)(st & 15) + 1, type = (int)(st & 0xF0);
    int i, k;
    for (k = 0; k < ninst; k++) {
        inst_t *I = &inst[k];
        if (I->ch != ch) continue;
        if (type == 0x90 && d2) {
            const int note = (int)d1 + 12 * I->oct; voice_t *v = &vo[0];
            for (i = 0; i < 48; i++) { if (!vo[i].s) { v = &vo[i]; break; } if (vo[i].age < v->age) v = &vo[i]; }
            v->s = pick(I, note, (int)d2); v->pos = (double)v->s->offset; v->step = pow(2.0, (note - v->s->root) / 12.0 + v->s->tune / 1200.0);
            v->g = I->gain * (0.35f + 0.65f * (float)d2 / 127.0f); v->env = 1; v->fall = 1.0f / (I->rel * 44.1f);
            v->ch = ch; v->note = (int)d1; v->on = 1; v->age = ++age; v->left = I->maxlen;
        } else if (type == 0x80 || type == 0x90 || (type == 0xB0 && d1 == 123)) {
            for (i = 0; i < 48; i++) if (vo[i].s && vo[i].on && vo[i].ch == ch && (type == 0xB0 || vo[i].note == (int)d1)) vo[i].on = 0;
        }
    }
}
static void run_voices(float *out, int n)
{
    int i, j;
    for (i = 0; i < 48; i++) {
        voice_t *v = &vo[i];
        if (!v->s) continue;
        for (j = 0; j < n; j++) {
            const long p = (long)v->pos; const float fr = (float)(v->pos - p);
            if (p + 1 >= v->s->n || v->env <= 0) { v->s = NULL; break; }
            if (!v->on || (v->left > 0 && --v->left == 0)) { v->on = 0; v->env -= v->fall; }
            out[2 * j] += v->g * v->env * ((1 - fr) * v->s->d[2 * p] + fr * v->s->d[2 * p + 2]) * (1.0f / 32768.0f);
            out[2 * j + 1] += v->g * v->env * ((1 - fr) * v->s->d[2 * p + 1] + fr * v->s->d[2 * p + 3]) * (1.0f / 32768.0f);
            v->pos += v->step;
            if (v->s->le && v->pos >= (double)v->s->le) v->pos -= (double)(v->s->le - v->s->ls);   /* loop through the release too */
        }
    }
}
static void put32(FILE *f, uint32_t v) { fputc(v & 255, f); fputc(v >> 8 & 255, f); fputc(v >> 16 & 255, f); fputc(v >> 24, f); }
static FILE *wav_open(const char *path, uint32_t frames)
{
    FILE *f = fopen(path, "wb");
    fwrite("RIFF", 1, 4, f); put32(f, 36 + frames * 4); fwrite("WAVEfmt ", 1, 8, f); put32(f, 16);
    put32(f, 1 | 2u << 16); put32(f, 44100); put32(f, 44100 * 4); put32(f, 4 | 16u << 16); fwrite("data", 1, 4, f); put32(f, frames * 4);
    return f;
}
static void wav_put(FILE *f, float x) { long s = lrintf(x * 32767.0f); s = s > 32767 ? 32767 : s < -32768 ? -32768 : s; fputc(s & 255, f); fputc(s >> 8 & 255, f); }
int main(int argc, char **argv)
{
    int16_t pp[P_NPARAMS]; uint16_t pl; int32_t b[128]; float st[128];
    int piece, p, j; long blocks, k; double cpu = 0, peak = 0; char line[1200];
    FILE *m, *mix, *stem, *syn = NULL;
    if (argc < 8) { fprintf(stderr, "usage: sampler_render scene seed seconds conductor map mix.wav samples.wav\n"); return 2; }
    piece = atoi(argv[1]); blocks = (long)(atof(argv[3]) * 44100 / 64);
    if (!(m = fopen(argv[5], "r"))) return 2;
    while (fgets(line, sizeof line, m) && ninst < 4) {
        char dir[1024]; inst_t *I = &inst[ninst]; double maxms = 0;
        if (line[0] == '#' || sscanf(line, "%d \"%1023[^\"]\" %f %f %d %lf", &I->ch, dir, &I->gain, &I->rel, &I->oct, &maxms) < 5) continue;
        I->maxlen = (long)(maxms * 44.1); load_inst(I, dir); ninst++;
    }
    fclose(m);
    en_init(); en_seed((uint32_t)strtoul(argv[2], NULL, 10)); en_piece(piece, pp, &pl);
    for (p = 0; p < P_NPARAMS; p++) en_set(p, pp[p]);
    en_set(P_MIDI, 1); en_pool(pl); en_piece_theme(piece); en_drum_pattern(en_piece_beat(piece)); en_regrow();
    en_desktop_direction(atoi(argv[4]), 70, 85, 7391, 70); en_desktop_direction_reset(); en_play(1);
    mix = wav_open(argv[6], (uint32_t)(blocks * 64)); stem = wav_open(argv[7], (uint32_t)(blocks * 64));
    if (argc > 8) syn = wav_open(argv[8], (uint32_t)(blocks * 64));
    for (k = 0; k < blocks; k++) {
        struct timespec t0, t1;
        en_render(b, 64, 2048);
        memset(st, 0, sizeof st);
        clock_gettime(CLOCK_MONOTONIC, &t0); run_voices(st, 64); clock_gettime(CLOCK_MONOTONIC, &t1);
        cpu += (t1.tv_sec - t0.tv_sec) + (t1.tv_nsec - t0.tv_nsec) * 1e-9;
        for (j = 0; j < 128; j++) {
            const float x = b[j] * (1.0f / 8388608.0f) + st[j];
            if (fabsf(x) > peak) peak = fabsf(x);
            wav_put(mix, x); wav_put(stem, st[j]);
            if (syn) wav_put(syn, b[j] * (1.0f / 8388608.0f));
        }
    }
    fclose(mix); fclose(stem);
    if (syn) fclose(syn);
    printf("scene %d: sampler %.3f ms CPU per second of audio (%.2f%% of one core), mix peak %.3f\n", piece, 1000 * cpu / atof(argv[3]), 100 * cpu / atof(argv[3]), peak);
    return 0;
}
