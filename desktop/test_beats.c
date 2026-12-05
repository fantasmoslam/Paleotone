/* SPDX-License-Identifier: GPL-3.0-only */
/* The Skins' PC beats (taiko_rhythm.h, amb.c, desktop/pc_beats.c): the hardware's fourteen, then the PC's 24 (TRAIN ..
 * STOMP; the trip-hop DRIFT .. ASH, swung; the sparse EMBER .. MOSS; the laid-back AMBLE .. LOPE), on the taiko:
 *   each by name, each plays, none as another; the swung ones' off sixteenths late by their swing, every other hit on
 *     its sixteenth (the straight beats straight); a stop dropping a swung hit not yet played;
 *   each scene keeps its own beat, a hardware beat in a PC one's place; the project keeps them (v12 on); a v11 project
 *     opens on its own beats; a project saved with a Surge kit (step 4's) opens, its beats kept; damaged parts refused;
 *     Reset scene its own beat back.
 *   gcc -O2 -ffp-contract=off -std=c99 -w -DEN_HOST -DEN_DESKTOP -c firmware/src/pt/pt.c -o ptd.o
 *   gcc -O2 -std=gnu99 -Wall -Wextra -DEN_HOST -DEN_DESKTOP -Ifirmware/src/dsp -Idesktop -o test_beats \
 *       desktop/test_beats.c desktop/pc_engine.c desktop/vst_host.c firmware/src/dsp/amb.c ptd.o -ldl -lm */
#define _GNU_SOURCE
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include "amb.h"
#include "../firmware/src/dsp/taiko_rhythm.h"

void pc_init(void); void pc_set(int, int); int pc_get(int); int pc_save(uint8_t *, int); int pc_load(const uint8_t *, int);
void pc_panic(void); void pc_scene(int); void pc_play(int); void pc_render(float *, int); void pc_tool_action(int);
int pc_beat(void); int pc_beat_count(void); const char *pc_beat_name(int); void pc_beat_set(int);

static int fails, checks;
#define CHECK(c, ...) do { checks++; if (!(c)) { printf("FAIL %d: ", __LINE__); printf(__VA_ARGS__); printf("\n"); fails++; } } while (0)
#define SR 44100
static const char *const PC_BEATS[24] = {"TRAIN", "SHUFFLE", "BACKBEAT", "TWOSTEP", "MARCH", "STOMP",
                                         "DRIFT", "SMOKE", "HAZE", "MURK", "SLUMP", "ASH",
                                         "EMBER", "STILL", "SIGH", "CAVERN", "DRIP", "MOSS",
                                         "AMBLE", "ROAM", "GRAZE", "TIDE", "NOMAD", "LOPE"};
static float buf[SR * 2];

static void skins_only(void)                     /* (the Skins alone, no ghosts: the beat as written) */
{
    pc_set(P_CRACKLE, 0), pc_set(P_CLLEVEL, 0), pc_set(P_LEAD, 0), pc_set(P_SEQ2, 0);
    pc_set(P_SKLEVEL, 70), pc_set(P_SKVERB, 0), pc_set(P_SKDENS, 0);
    en_mute(EN_M_CHORD | EN_M_PINGS | EN_M_BASS | EN_M_KICK | EN_M_HATS | EN_M_NOISE);
}
/* the beat b played for secs: each hit's sixteenth (from the start) and how late in it (samples), into st and late;
 * the sixteenth's length into *step; the RMS */
#define MAXH 512
static int hits(int b, double secs, int *st, int *late, int *nh, double *step)
{
    const int n = (int)(secs * SR);
    uint32_t h0, s;
    long t = 0, s_at = 0, first = -1, last = -1;
    int k = 0, nst = 0;
    double sum = 0.0;
    pc_init();
    skins_only();
    pc_beat_set(b);
    pc_play(1);
    h0 = en_skin_hits, s = en_bars;
    for (t = 0; t < n; t += 8) {
        int i;
        pc_render(buf, 8);
        for (i = 0; i < 16; i++)
            sum += (double)buf[i] * buf[i];
        if (en_bars != s) {                       /* (a sixteenth began in these 8 samples) */
            s = en_bars, s_at = t, nst++;
            if (first < 0)
                first = t;
            last = t;
        }
        while (en_skin_hits != h0 && k < MAXH) {
            h0++;
            st[k] = (int)s - 1, late[k] = (int)(t - s_at), k++;
        }
        h0 = en_skin_hits;
    }
    pc_play(0);
    pc_panic();
    en_mute(0);
    *nh = k;
    *step = nst > 1 ? (double)(last - first) / (nst - 1) : 0.0;
    return (int)(1e6 * sqrt(sum / (2.0 * n)));
}
static void names_and_play(void)
{
    static int st[38][MAXH], late[MAXH], nh[38];
    double step;
    int i, j;
    CHECK(pc_beat_count() == 38, "%d beats, not 38", pc_beat_count());
    for (i = 0; i < 24; i++)
        CHECK(!strcmp(pc_beat_name(14 + i), PC_BEATS[i]), "beat %d is %s, not %s", 14 + i, pc_beat_name(14 + i), PC_BEATS[i]);
    for (i = 0; i < pc_beat_count(); i++)
        for (j = i + 1; j < pc_beat_count(); j++)
            CHECK(strcmp(pc_beat_name(i), pc_beat_name(j)), "beats %d and %d are both %s", i, j, pc_beat_name(i));
    for (i = 14; i < 38; i++) {
        const int r = hits(i, 8.0, st[i], late, &nh[i], &step);
        CHECK(nh[i] >= 4 && r > 0, "%s: %d hits, RMS %d", pc_beat_name(i), nh[i], r);
    }
    for (i = 14; i < 38; i++)
        for (j = i + 1; j < 38; j++)
            CHECK(nh[i] != nh[j] || memcmp(st[i], st[j], sizeof(int) * (size_t)nh[i]), "%s and %s play the same hits",
                  pc_beat_name(i), pc_beat_name(j));
    printf("ok: the PC's 24 beats by name after the hardware's 14, every name its own; each plays on the taiko, none as "
           "another\n");
}
static void swing(void)
{
    int st[MAXH], late[MAXH], nh, b, k;
    double step;
    printf("   the swung beats (each off sixteenth's hits late by, samples):");
    for (b = 14; b < 38; b++) {
        int odd = 0, bad = 0;
        double want;
        hits(b, 8.0, st, late, &nh, &step);
        want = TAIKO_SWING[b] * 0.01 * step;
        for (k = 0; k < nh; k++) {
            const double exp = (st[k] & 1) ? want : 0.0;
            odd += st[k] & 1;
            if (fabs(late[k] - exp) > 9.0)
                bad++;
        }
        CHECK(!bad, "%s: %d of %d hits off their place (swing %d%% of %.0f samples)", pc_beat_name(b), bad, nh,
              TAIKO_SWING[b], step);
        if (TAIKO_SWING[b]) {
            CHECK(odd > 0, "%s: no off-sixteenth hits to swing", pc_beat_name(b));
            printf(" %s %.0f", pc_beat_name(b), want);
        }
    }
    printf("\n");
    for (k = 0, b = 0; b < 38; b++)
        k += TAIKO_SWING[b] != 0;
    CHECK(k == 6, "%d beats swung, not the trip-hop six", k);
    {   /* a stop while a swung hit waits: dropped */
        uint32_t s, h;
        int t, dropped = 0, tries = 0;
        pc_init();
        skins_only();
        pc_beat_set(14 + 6);                      /* (DRIFT) */
        pc_play(1);
        for (t = 0; t < 8 * SR && !dropped; t += 8) {
            s = en_bars;
            pc_render(buf, 8);
            if (en_bars != s && (en_bars & 1u) == 0u) {   /* (an off sixteenth just ticked: en_bars counts past it) */
                const int pos = (int)((en_bars - 1u) % TAIKO_RHY[20].len);
                if (TAIKO_RHY[20].v[pos]) {
                    tries++;
                    h = en_skin_hits;
                    pc_play(0);
                    pc_render(buf, SR / 4);
                    dropped = en_skin_hits == h;
                    break;
                }
            }
        }
        CHECK(tries && dropped, "a stop: a swung hit waiting still played (%d)", tries);
        pc_panic();
        en_mute(0);
    }
    printf("ok: the trip-hop six swung on their off sixteenths, every other hit on its sixteenth, every other beat "
           "straight; a stop drops a swung hit waiting\n");
}

static uint32_t fnv(const uint8_t *p, int n) { uint32_t h = 2166136261u; while (n--) h = (h ^ *p++) * 16777619u; return h; }
static void seal(uint8_t *d, uint32_t ver, int len)
{
    uint32_t h;
    memcpy(d + 4, &ver, 4);
    memcpy(d + 8, &len, 4);
    h = fnv(d + 16, len - 16);
    memcpy(d + 12, &h, 4);
}
static void put32(uint8_t *d, uint32_t v) { d[0] = (uint8_t)v, d[1] = (uint8_t)(v >> 8), d[2] = (uint8_t)(v >> 16), d[3] = (uint8_t)(v >> 24); }
static uint8_t file[1 << 22], file2[1 << 22];
#define LVL (12 + 4 * (8 + 4 * EN_NPIECES))          /* (v13's patch levels' part: pc_plugins.c lv_size) */
#define OCT (8 + 4 * (8 + 4 * EN_NPIECES))           /* (v14's octaves' part: pc_plugins.c oc_size) */
#define DES (8 + 12 * EN_NPIECES)                    /* (v15's designed creatures' part, last, none set: pc_designer.c) */
static int part_at(const uint8_t *d, int n)      /* (the beats' part's offset in a v12, v13 or v14 file) */
{
    int i;
    for (i = n - 8; i > 16 && memcmp(d + i, "NCKT", 4); i--)
        ;
    return i;
}
static void project(void)
{
    int n, n2, off, cut, i;
    pc_init();
    pc_scene(0);
    pc_beat_set(17);
    pc_scene(1);
    CHECK(pc_beat() < 14, "scene 1 took scene 0's PC beat (%d)", pc_beat());
    pc_beat_set(37);
    pc_scene(0);
    CHECK(pc_beat() == 17, "scene 0's PC beat not kept (%d)", pc_beat());
    pc_scene(2);
    pc_beat_set(3);
    CHECK(pc_beat() == 3, "a hardware beat in scene 2 (%d)", pc_beat());
    pc_scene(3);
    pc_beat_set(26);
    pc_beat_set(5);
    CHECK(pc_beat() == 5, "a hardware beat after a PC one (%d)", pc_beat());
    pc_scene(0), pc_scene(3);
    CHECK(pc_beat() == 5, "the hardware beat not kept over the PC one (%d)", pc_beat());
    pc_beat_set(38), pc_beat_set(-1);
    CHECK(pc_beat() == 5, "a beat past the list taken (%d)", pc_beat());
    pc_scene(0);
    n = pc_save(file, sizeof file);
    CHECK(file[4] == 15, "saved as version %d", file[4]);
    pc_init();
    CHECK(pc_load(file, n) == 0 && pc_beat() == 17, "v15: scene 0's beat %d, not 17", pc_beat());
    pc_scene(1);
    CHECK(pc_beat() == 37, "v15: scene 1's beat %d, not 37", pc_beat());
    pc_scene(2);
    CHECK(pc_beat() == 3, "v15: scene 2's beat %d, not 3", pc_beat());
    pc_scene(1);
    pc_tool_action(4);                            /* (Reset scene) */
    CHECK(pc_beat() < 14, "Reset scene kept the PC beat (%d)", pc_beat());
    {   /* v11: no beats' part, every scene its own beat */
        pc_init();
        pc_beat_set(16);
        n2 = pc_save(file2, sizeof file2);
        off = part_at(file2, n2);
        seal(file2, 11u, off);
        pc_init();
        pc_beat_set(3);
        CHECK(pc_load(file2, off) == 0 && pc_beat() < 14, "a v11 project: beat %d", pc_beat());
    }
    {   /* a project saved with a Surge kit (step 4): scene 0 "Saloon", its Low drum's sound 10 bytes, beat 17 */
        static const char NAME[] = "Saloon";
        const int nl = (int)strlen(NAME);
        off = part_at(file, n);
        memcpy(file2, file, (size_t)off);
        memcpy(file2 + off, file + off, 8);
        i = off + 8;
        put32(file2 + i, (uint32_t)nl), memcpy(file2 + i + 4, NAME, (size_t)nl), i += 4 + nl;
        memcpy(file2 + i, file + off + 8 + 4, (size_t)(n - DES - OCT - LVL - off - 12)), i += n - DES - OCT - LVL - off - 12;   /* (scene 0's beat on, as
                                                  * saved; v12: no levels after) */
        {   /* scene 0's first drum: 10 bytes */
            const int at = off + 8 + 4 + nl + 4;
            memmove(file2 + at + 14, file2 + at + 4, (size_t)(i - at - 4));
            put32(file2 + at, 10u), memset(file2 + at + 4, 7, 10), i += 10;
        }
        seal(file2, 12u, i);
        pc_init();
        CHECK(pc_load(file2, i) == 0 && pc_beat() == 17, "a project with a Surge kit: %d, beat %d", pc_load(file2, i), pc_beat());
        pc_scene(1);
        CHECK(pc_beat() == 37, "a project with a Surge kit: scene 1's beat %d", pc_beat());
        n2 = i;
    }
    {   /* damaged parts refused */
        for (cut = 1; cut < 60; cut += 7) {
            memcpy(file2, file, (size_t)n);
            seal(file2, 15u, n - cut);
            CHECK(pc_load(file2, n - cut) != 0, "a v15 project %d bytes short opens", cut);
        }
        off = part_at(file, n);
        memcpy(file2, file, (size_t)n);
        file2[off + 4] = 9;                       /* (9 scenes) */
        seal(file2, 15u, n);
        CHECK(pc_load(file2, n) != 0, "a beats' part of the wrong scene count opens");
        memcpy(file2, file, (size_t)n);
        put32(file2 + off + 12, 3u);              /* (scene 0's PC beat: 3, a hardware one) */
        seal(file2, 15u, n);
        CHECK(pc_load(file2, n) != 0, "a PC beat of 3 opens");
        memcpy(file2, file, (size_t)n);
        put32(file2 + off + 12, 38u);             /* (past the list) */
        seal(file2, 15u, n);
        CHECK(pc_load(file2, n) != 0, "a PC beat of 38 opens");
        memcpy(file2, file, (size_t)n);
        put32(file2 + off + 16, 5u);              /* (a drum's sound with no kit) */
        seal(file2, 15u, n);
        CHECK(pc_load(file2, n) != 0, "a drum's sound with no kit opens");
    }
    (void)n2;
    printf("ok: each scene its own beat, a hardware beat in a PC one's place; v15 keeps them; Reset scene; a v11 project "
           "on its own beats; one saved with a Surge kit opens with its beats; damaged parts refused\n");
}

int main(void)
{
    names_and_play();
    swing();
    project();
    printf("%d checks, %s\n", checks, fails ? "FAILED" : "all passed");
    return fails != 0;
}
