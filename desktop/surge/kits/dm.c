/* SPDX-License-Identifier: GPL-3.0-only */
/* The kits' generator's measures (kits.py): dm taiko [tone decay] | dm <Surge XT.vst3> <a.fxp> [note vel] ...
 * each hit's peak dBFS, RMS of its first 300 ms, the time to -40 dB under the peak, the share above 2 kHz and below
 * 150 Hz (the note held 100 ms, 3 s rendered). Built from the repository's root:
 *   gcc -O2 -std=gnu99 -Idesktop -o build/host/dm desktop/surge/kits/dm.c desktop/vst_host.c -ldl -lm */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include "vst_host.h"
#include "../../../firmware/src/dsp/taiko.c"
#define SR 44100
#define N (SR * 3)
static float L[N], R[N];
static void report(const char *name)
{
    double pk = 0, s3 = 0, hi = 0, lo = 0, tot = 0, h1 = 0, x1 = 0, l1 = 0;
    int i, end = 0;
    const double a = exp(-2 * M_PI * 2000.0 / SR), b = 1 - exp(-2 * M_PI * 150.0 / SR);
    for (i = 0; i < N; i++) {
        double x = 0.5 * (L[i] + R[i]);
        if (fabs(L[i]) > pk) pk = fabs(L[i]);
        if (fabs(R[i]) > pk) pk = fabs(R[i]);
        if (i < SR * 3 / 10) s3 += x * x;
        h1 = a * (h1 + x - x1), x1 = x;       /* (one-pole high-pass, twice) */
        hi += h1 * h1;
        l1 += b * (x - l1), lo += l1 * l1;
        tot += x * x;
    }
    for (i = N - 1; i >= 0; i--)
        if (fabs(L[i]) > pk * 0.01 || fabs(R[i]) > pk * 0.01) { end = i; break; }
    printf("%-40s peak %6.1f  rms300 %6.1f  t40 %5.0f ms  >2k %6.1f  <150 %6.1f\n", name, 20 * log10(pk + 1e-12),
           10 * log10(s3 / (SR * 0.3) + 1e-24), end * 1000.0 / SR, 10 * log10(hi / (tot + 1e-24) + 1e-24),
           10 * log10(lo / (tot + 1e-24) + 1e-24));
}
static uint8_t *fxp_state(const char *path, int *len)
{
    FILE *f = fopen(path, "rb");
    static uint8_t fx[4 << 20];
    uint8_t *st;
    int n;
    uint32_t one = 1, z = 0, cl;
    if (!f) return 0;
    n = (int)fread(fx, 1, sizeof fx, f);
    fclose(f);
    cl = (uint32_t)fx[56] << 24 | (uint32_t)fx[57] << 16 | (uint32_t)fx[58] << 8 | fx[59];
    if (n < 60 || cl > (uint32_t)n - 60) return 0;
    st = malloc(cl + 16);
    memcpy(st, "NCV3", 4), memcpy(st + 4, &one, 4), memcpy(st + 8, &cl, 4), memcpy(st + 12, fx + 60, cl), memcpy(st + 12 + cl, &z, 4);
    *len = (int)cl + 16;
    return st;
}
int main(int c, char **v)
{
    int i, k;
    if (c > 1 && !strcmp(v[1], "taiko")) {
        static const int vel[5] = {0, 76, 113, 97, 88};
        int tone = c > 2 ? atoi(v[2]) : 38, decay = c > 3 ? atoi(v[3]) : 48;
        for (k = 1; k <= 4; k++) {
            char nm[64];
            taiko_quiet();
            taiko_hit((unsigned)k, vel[k], decay);
            for (i = 0; i < N; i += 256) taiko_render(L + i, R + i, 256, tone);
            snprintf(nm, sizeof nm, "taiko kind %d (tone %d decay %d)", k, tone, decay);
            report(nm);
        }
        return 0;
    }
    {
        char err[256];
        vh_inst *p = vh_create(v[1], 32, err, sizeof err);
        if (!p) { printf("no Surge: %s\n", err); return 1; }
        for (k = 2; k < c; k++) {
            int len, note = 60, vel = 100;
            uint8_t *st = fxp_state(v[k], &len);
            const char *nm = strrchr(v[k], '/');
            float l[32], r[32];
            if (k + 2 < c && atoi(v[k + 1]) > 0) note = atoi(v[k + 1]), vel = atoi(v[k + 2]);
            if (!st || vh_set_state(p, st, len)) { printf("%s: would not load\n", v[k]); continue; }
            vh_reset(p);
            for (i = 0; i < SR; i += 32) vh_process(p, l, r, 32);   /* (settle, its tails gone) */
            vh_note(p, note, vel, 1);
            for (i = 0; i < N; i += 32) {
                if (i == SR / 10) vh_note(p, note, 0, 0);
                vh_process(p, L + i, R + i, 32);
            }
            {
                char lab[96];
                snprintf(lab, sizeof lab, "%.30s n%d v%d", nm ? nm + 1 : v[k], note, vel);
                report(lab);
            }
            free(st);
            if (k + 2 < c && atoi(v[k + 1]) > 0) k += 2;
        }
        vh_destroy(p);
    }
    return 0;
}
