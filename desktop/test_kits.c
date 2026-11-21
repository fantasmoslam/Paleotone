/* SPDX-License-Identifier: GPL-3.0-only */
/* The Skins' Surge kits (desktop/pc_kits.c, amb.c's kit hook), step 4:
 *   without Surge: the kits' folder read in kits.txt's order with each kit's beat; a kit wanted with no Surge refused
 *     with its reason, the taiko playing; the PC's six beats by name, each scene keeping its own, in the project too, a
 *     hardware beat taking its place; each scene's kit kept by name in the project, one this PC hasn't kept and saved
 *     again; a v11 project opening on the taiko and its own beats; a damaged kit part refused;
 *   with Surge: every kit loads, each drum sounds on its own hit kind and no other, its Tone control found; each kit's
 *     level against the taiko's on one beat; the Tone (what is sent, and brighter at 85 than at 5) and the Decay (what
 *     is sent, and each drum's tail at 95 against 5: the drums it barely moves listed); the knobs' texts; each scene its
 *     kit, a drum changed in its window kept with the scene and the project; Reset scene back to the taiko; a missing
 *     kit (the taiko, its name kept); the CPU with a kit against the taiko.
 *   gcc -O2 -ffp-contract=off -std=c99 -w -DEN_HOST -DEN_DESKTOP -c firmware/src/pt/pt.c -o ptd.o
 *   gcc -O2 -std=gnu99 -Wall -Wextra -DEN_HOST -DEN_DESKTOP -Ifirmware/src/dsp -Idesktop -o test_kits \
 *       desktop/test_kits.c desktop/pc_engine.c desktop/vst_host.c firmware/src/dsp/amb.c ptd.o -ldl -lm
 *   test_kits "desktop/surge/NightClaw Kits" ["Surge XT.vst3"] */
#define _GNU_SOURCE
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <time.h>
#include "amb.h"

void pc_init(void); void pc_set(int, int); int pc_get(int); int pc_save(uint8_t *, int); int pc_load(const uint8_t *, int);
int pc_save_size(void); void pc_panic(void); void pc_scene(int); int pc_scene_current(void); void pc_play(int);
void pc_render(float *, int); void pc_value_text(int, int, char *); void pc_tool_action(int);
int pc_beat(void); int pc_beat_count(void); const char *pc_beat_name(int); void pc_beat_set(int);
int pc_kits_start(const char *, const char *); int pc_kit_count(void); const char *pc_kit_name(int); int pc_kit_rhythm(int);
int pc_kit_current(void); const char *pc_kit_scene(void); int pc_kit_playing(void); const char *pc_kit_error(void);
int pc_kit_choose(int); const char *pc_kit_drum(int); double pc_kit_value(int, const char *); double pc_kit_sent(int, int);
int pc_kit_tone_found(int); int pc_kit_heard(int); void pc_kit_hit(int, int); double pc_kit_gain(int); int pc_kit_note(int);
int pc_kit_edit(int, const char *, double);

static int fails, checks;
#define CHECK(c, ...) do { checks++; if (!(c)) { printf("FAIL %d: ", __LINE__); printf(__VA_ARGS__); printf("\n"); fails++; } } while (0)
#define SR 44100
static const char *const KITS[] = {"Taiko (Surge)", "Wagon Train", "Gallop Toms", "Spaghetti Western", "Saloon", "Campfire",
                                   "Tumbleweed", "War Drums", "50s Rock", "Rockabilly", "Surf", "Garage", "Thunder", "Stone",
                                   "Bone", "Tribal", "Machine"};
static const char *const RHY[] = {"", "TRAIN", "GALOP", "MARCH", "TWOSTEP", "QUAKE", "TRES", "WAR2", "BACKBEAT", "SHUFFLE",
                                  "RAIN", "STOMP", "QUAKE", "WAR", "TALK", "HUNT", "SPIRAL"};
#define NKITS ((int)(sizeof KITS / sizeof *KITS))
static const char *const PC_BEATS[6] = {"TRAIN", "SHUFFLE", "BACKBEAT", "TWOSTEP", "MARCH", "STOMP"};
static const int KIND_DRUM[5] = {-1, 1, 0, 2, 3};
static const char *const DRUM[4] = {"Low", "Mid", "High", "Accent"};

static float buf[SR * 12 * 2];
static int beat_by_name(const char *s)
{
    int i;
    for (i = 0; i < pc_beat_count(); i++)
        if (!strcmp(pc_beat_name(i), s))
            return i;
    return -1;
}
static int kit_by_name(const char *s)
{
    int i;
    for (i = 0; i < pc_kit_count(); i++)
        if (!strcmp(pc_kit_name(i), s))
            return i;
    return -1;
}
static void render(float *out, int frames)        /* (interleaved, in the app's chunks) */
{
    int o;
    for (o = 0; o < frames; o += 128)
        pc_render(out + 2 * o, frames - o < 128 ? frames - o : 128);
}
static double rms2(const float *x, int frames)
{
    double s = 0.0;
    int i;
    for (i = 0; i < 2 * frames; i++)
        s += (double)x[i] * x[i];
    return sqrt(s / (2.0 * (frames > 0 ? frames : 1)));
}
static double band(const float *x, int frames, double lo)   /* (the share above lo Hz, dB; the left channel) */
{
    double a = exp(-2.0 * 3.14159265 * lo / SR), y1 = 0.0, x1 = 0.0, y2 = 0.0, x2 = 0.0, s = 0.0, t = 1e-30;
    int i;
    for (i = 0; i < frames; i++) {
        const double v = x[2 * i];
        y1 = a * (y1 + v - x1), x1 = v;
        y2 = a * (y2 + y1 - x2), x2 = y1;
        s += y2 * y2, t += v * v;
    }
    return 10.0 * log10(s / t + 1e-30);
}
static double t40(const float *x, int frames)    /* (ms till it stays 40 dB under its peak) */
{
    float pk = 0.0f;
    int i, e = 0;
    for (i = 0; i < 2 * frames; i++)
        if (fabsf(x[i]) > pk)
            pk = fabsf(x[i]);
    for (i = 0; i < 2 * frames; i++)
        if (fabsf(x[i]) > pk * 0.01f)
            e = i / 2;
    return e * 1000.0 / SR;
}
static void skins_only(void)                     /* (the Skins alone, as made: Tone and Decay 45, no reverb) */
{
    pc_set(P_CRACKLE, 0), pc_set(P_CLLEVEL, 0), pc_set(P_LEAD, 0), pc_set(P_SEQ2, 0);
    pc_set(P_SKLEVEL, 70), pc_set(P_SKVERB, 0), pc_set(P_SKTONE, 45), pc_set(P_SKDECAY, 45), pc_set(P_SKDENS, 70);
    en_mute(EN_M_CHORD | EN_M_PINGS | EN_M_BASS | EN_M_KICK | EN_M_HATS | EN_M_NOISE);
}
static double beat_run(double secs)              /* (the piece playing, the Skins alone: their RMS) */
{
    const int n = (int)(secs * SR);
    double r;
    pc_play(1);
    render(buf, n);
    r = rms2(buf, n);
    pc_play(0);
    pc_panic();
    render(buf, SR);
    return r;
}
static double hit(int kind, int vel, double secs) /* (one hit, the piece stopped: into buf, its RMS) */
{
    const int n = (int)(secs * SR);
    pc_panic();                                   /* (what was ringing stopped) */
    render(buf, SR / 10);
    pc_kit_heard(0), pc_kit_heard(1), pc_kit_heard(2), pc_kit_heard(3);
    pc_kit_hit(kind, vel);
    render(buf, n);
    return rms2(buf, n);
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
static uint8_t file[1 << 22], file2[1 << 22];
static int part_at(const uint8_t *d, int n)      /* (the kit part's offset in a v12 file) */
{
    int i;
    for (i = n - 8; i > 16 && memcmp(d + i, "NCKT", 4); i--)
        ;
    return i;
}

/* ---- without Surge */
static void folder(const char *dir)
{
    int i, n;
    pc_init();
    n = pc_kits_start("", dir);
    CHECK(n == NKITS, "%d kits in the folder, not %d", n, NKITS);
    for (i = 0; i < NKITS && i < n; i++) {
        CHECK(!strcmp(pc_kit_name(i), KITS[i]), "kit %d is %s, not %s (kits.txt's order)", i, pc_kit_name(i), KITS[i]);
        CHECK(pc_kit_rhythm(i) == (RHY[i][0] ? beat_by_name(RHY[i]) : -1), "%s suggests beat %d, not %s", KITS[i],
              pc_kit_rhythm(i), RHY[i][0] ? RHY[i] : "none");
    }
    CHECK(pc_kit_current() == -1 && !pc_kit_scene()[0] && !pc_kit_playing(), "a new project not on the taiko");
    CHECK(pc_kit_choose(4) != 0 && strstr(pc_kit_error(), "Surge XT is not") && !pc_kit_playing() && pc_kit_current() == 4,
          "a kit with no Surge: %d, %s", pc_kit_playing(), pc_kit_error());
    CHECK(pc_kit_choose(NKITS) != 0 && pc_kit_choose(-2) != 0, "a kit past the list taken");
    printf("ok: the kits' folder: %d kits in kits.txt's order, each its beat; with no Surge a kit refused with its reason\n", n);
}
static void beats(void)
{
    char t[32];
    int i, n, a, b, off;
    pc_init();
    CHECK(pc_beat_count() == 20, "%d beats, not 20", pc_beat_count());
    for (i = 0; i < 6; i++)
        CHECK(!strcmp(pc_beat_name(14 + i), PC_BEATS[i]), "beat %d is %s, not %s", 14 + i, pc_beat_name(14 + i), PC_BEATS[i]);
    pc_scene(0);
    pc_beat_set(17);
    pc_scene(1);
    b = pc_beat();
    CHECK(b < 14, "scene 1 took scene 0's PC beat (%d)", b);
    pc_beat_set(19);
    pc_scene(0);
    CHECK(pc_beat() == 17, "scene 0's PC beat not kept (%d)", pc_beat());
    pc_scene(2);
    a = pc_beat();
    pc_beat_set(3);
    CHECK(pc_beat() == 3, "a hardware beat in scene 2 (%d)", pc_beat());
    pc_scene(0);
    n = pc_save(file, sizeof file);
    pc_init();
    CHECK(pc_load(file, n) == 0 && pc_beat() == 17, "v12: scene 0's beat %d, not 17", pc_beat());
    pc_scene(1);
    CHECK(pc_beat() == 19, "v12: scene 1's beat %d, not 19", pc_beat());
    pc_scene(2);
    CHECK(pc_beat() == 3, "v12: scene 2's beat %d, not 3", pc_beat());
    pc_scene(1);
    pc_beat_set(5);
    CHECK(pc_beat() == 5, "a hardware beat after a PC one (%d)", pc_beat());
    pc_scene(0);
    pc_scene(1);
    CHECK(pc_beat() == 5, "the hardware beat not kept over the PC one (%d)", pc_beat());
    (void)a;
    {   /* each PC beat plays, and not as another */
        double r[6];
        int j;
        for (i = 0; i < 6; i++) {
            pc_init();
            skins_only();
            pc_beat_set(14 + i);
            r[i] = beat_run(6.0);
            CHECK(r[i] > 1e-4, "%s: the Skins silent on it (%g)", PC_BEATS[i], r[i]);
        }
        for (i = 0; i < 6; i++)
            for (j = i + 1; j < 6; j++)
                CHECK(fabs(r[i] - r[j]) > 1e-7, "%s and %s sound the same", PC_BEATS[i], PC_BEATS[j]);
        en_mute(0);
    }
    pc_init();
    pc_value_text(P_SKTONE, 55, t);
    CHECK(strcmp(t, "+4 st") != 0, "the taiko's Tone reads as a kit's (%s)", t);
    {   /* v11: no kit part, every scene on the taiko and its own beat */
        pc_init();
        pc_beat_set(16);
        n = pc_save(file, sizeof file);
        off = part_at(file, n);
        seal(file, 11u, off);
        pc_init();
        pc_beat_set(3);
        CHECK(pc_load(file, off) == 0 && pc_beat() < 14 && pc_kit_current() == -1, "a v11 project: beat %d, kit %d", pc_beat(),
              pc_kit_current());
    }
    printf("ok: the PC's six beats by name, each scene its own, in the project; a hardware beat in their place; each plays "
           "as itself; a v11 project on the taiko and its own beats\n");
}
static void project_names(const char *dir)
{
    int n, n2, off, cut;
    pc_init();
    pc_kits_start("", dir);
    pc_scene(0), pc_kit_choose(kit_by_name("Saloon"));
    pc_scene(1), pc_kit_choose(kit_by_name("Garage"));
    pc_scene(0);
    n = pc_save(file, sizeof file);
    pc_init();
    CHECK(pc_kit_current() == -1, "a new project kept a kit");
    CHECK(pc_load(file, n) == 0 && !strcmp(pc_kit_scene(), "Saloon") && pc_kit_current() == kit_by_name("Saloon"),
          "v12: scene 0's kit %s", pc_kit_scene());
    pc_scene(1);
    CHECK(!strcmp(pc_kit_scene(), "Garage"), "v12: scene 1's kit %s", pc_kit_scene());
    pc_scene(2);
    CHECK(pc_kit_current() == -1, "v12: scene 2 not on the taiko (%s)", pc_kit_scene());
    pc_scene(0);
    pc_kits_start("", "/nonexistent");           /* (a PC without these kits) */
    CHECK(pc_kit_count() == 0 && pc_kit_current() == -2 && !strcmp(pc_kit_scene(), "Saloon") && !pc_kit_playing(),
          "a kit this PC hasn't: %d, %s", pc_kit_current(), pc_kit_scene());
    n2 = pc_save(file2, sizeof file2);
    CHECK(n2 == n && !memcmp(file2 + part_at(file2, n2), file + part_at(file, n), (size_t)(n - part_at(file, n))),
          "a kit this PC hasn't not saved again as it was");
    pc_kits_start("", dir);
    {   /* damaged kit parts refused, the project as it was */
        memcpy(file2, file, (size_t)n);
        for (cut = 1; cut < 60; cut += 7) {
            seal(file2, 12u, n - cut);
            CHECK(pc_load(file2, n - cut) != 0, "a v12 project %d bytes short opens", cut);
        }
        off = part_at(file, n);
        memcpy(file2, file, (size_t)n);
        file2[off + 4] = 9;                       /* (9 scenes) */
        seal(file2, 12u, n);
        CHECK(pc_load(file2, n) != 0, "a kit part of the wrong scene count opens");
        memcpy(file2, file, (size_t)n);
        file2[off + 12 + 2] = '/';                /* ("Sa/oon") */
        seal(file2, 12u, n);
        CHECK(pc_load(file2, n) != 0, "a kit named with a / opens");
        memcpy(file2, file, (size_t)n);
        file2[off + 12 + 6] = 3;                  /* (scene 0's PC beat: 3, a hardware one) */
        file2[off + 13 + 6] = file2[off + 14 + 6] = file2[off + 15 + 6] = 0;
        seal(file2, 12u, n);
        CHECK(pc_load(file2, n) != 0, "a PC beat of 3 opens");
        CHECK(!strcmp(pc_kit_scene(), "Saloon") || pc_scene_current() != 0, "a refused file changed the scene's kit (%s)",
              pc_kit_scene());
    }
    printf("ok: each scene's kit in the project by name; one this PC hasn't kept and saved again as it was; damaged kit "
           "parts refused\n");
}

/* ---- with Surge */
static void each_kit(void)
{
    double lv[NKITS], taiko;
    int i, d, k;
    pc_init();
    skins_only();
    pc_beat_set(beat_by_name("TWOSTEP"));         /* (all four kinds) */
    taiko = beat_run(10.0);
    CHECK(taiko > 1e-4, "the taiko silent (%g)", taiko);
    for (i = 0; i < NKITS; i++) {
        const int r = pc_kit_rhythm(i);
        pc_init();
        CHECK(pc_kit_choose(i) == 0 && pc_kit_playing() && pc_kit_current() == i, "%s would not load: %s", KITS[i],
              pc_kit_error());
        if (!pc_kit_playing()) {
            lv[i] = 0;
            continue;
        }
        CHECK(pc_beat() == (r >= 0 ? r : pc_beat()), "%s: its beat %d not taken (%d)", KITS[i], r, pc_beat());
        for (d = 0; d < 4; d++) {
            CHECK(pc_kit_tone_found(d) >= 1, "%s %s: its Tone control not found", KITS[i], DRUM[d]);
            CHECK(strstr(pc_kit_drum(d), KITS[i]) && strstr(pc_kit_drum(d), DRUM[d]), "%s %s: its patch is %s", KITS[i],
                  DRUM[d], pc_kit_drum(d));
            CHECK(pc_kit_note(d) > 20 && pc_kit_note(d) < 100 && fabs(pc_kit_gain(d)) <= 24.0, "%s %s: note %d gain %g",
                  KITS[i], DRUM[d], pc_kit_note(d), pc_kit_gain(d));
        }
        skins_only();
        for (k = 1; k <= 4; k++) {
            const double a = hit(k, 100, 0.6);
            for (d = 0; d < 4; d++) {
                const int h = pc_kit_heard(d);
                if (d == KIND_DRUM[k])
                    CHECK(h, "%s: hit kind %d, its %s silent", KITS[i], k, DRUM[d]);
                else
                    CHECK(!h, "%s: hit kind %d, the %s sounded", KITS[i], k, DRUM[d]);
            }
            CHECK(a > 1e-4 && rms2(buf, SR / 10) < 0.5, "%s: hit kind %d, RMS %g", KITS[i], k, a);
        }
        pc_beat_set(beat_by_name("TWOSTEP"));
        lv[i] = 20.0 * log10(beat_run(10.0) / taiko);
        CHECK(lv[i] > -9.0 && lv[i] < 1.5, "%s: %+.1f dB against the taiko on TWOSTEP", KITS[i], lv[i]);
    }
    printf("ok: every kit loads, each drum on its hit kind alone, its Tone found; levels against the taiko (TWOSTEP, dB):");
    for (i = 0; i < NKITS; i++)
        printf("%s %s %+.1f", i ? "," : "", KITS[i], lv[i]);
    printf("\n");
    en_mute(0);
}
static void tone_decay(void)
{
    char t[32];
    int i, d, few = 0, moved = 0, tried = 0;
    double c0, s, lo, hi;
    pc_init();
    pc_kit_choose(kit_by_name("50s Rock"));
    skins_only();
    hit(3, 100, 0.1);
    for (d = 0; d < 4; d++) {
        c0 = pc_kit_sent(d, 2);
        pc_set(P_SKTONE, 85);
        hit(KIND_DRUM[1] == d ? 1 : d == 0 ? 2 : d == 2 ? 3 : 4, 100, 0.05);
        s = pc_kit_sent(d, 0);
        CHECK(fabs(s - fmin(1.0, c0 + 40 * 0.4 / 130.0)) < 1e-4, "%s: Tone 85 sent %g, its own %g", DRUM[d], s, c0);
        pc_set(P_SKTONE, 45);
        hit(1, 100, 0.05), hit(2, 100, 0.05), hit(3, 100, 0.05), hit(4, 100, 0.05);
        CHECK(fabs(pc_kit_sent(d, 0) - c0) < 1e-4, "%s: Tone 45 not its own (%g, %g)", DRUM[d], pc_kit_sent(d, 0), c0);
    }
    pc_set(P_SKTONE, 5);
    hit(1, 100, 0.4);
    lo = band(buf, (int)(0.4 * SR), 2000.0);
    pc_set(P_SKTONE, 85);
    hit(1, 100, 0.4);
    hi = band(buf, (int)(0.4 * SR), 2000.0);
    CHECK(hi > lo + 3.0, "the hat no brighter at Tone 85 (%.1f dB above 2 kHz) than at 5 (%.1f)", hi, lo);
    pc_set(P_SKTONE, 45);
    pc_value_text(P_SKTONE, 55, t);
    CHECK(!strcmp(t, "+4 st"), "Tone 55 reads %s", t);
    pc_value_text(P_SKTONE, 45, t);
    CHECK(!strcmp(t, "as made"), "Tone 45 reads %s", t);
    pc_value_text(P_SKDECAY, 85, t);
    CHECK(!strcmp(t, "x2.00"), "Decay 85 reads %s", t);
    {   /* the Decay: what is sent, and each drum's length (to 40 dB under its peak) at 95 against 5 */
        c0 = pc_kit_sent(0, 3);
        pc_set(P_SKDECAY, 85);
        hit(2, 100, 0.05);
        CHECK(fabs(pc_kit_sent(0, 1) - fmin(1.0, c0 + 1.0 / 13.0)) < 1e-4, "Decay 85 sent %g, its own %g", pc_kit_sent(0, 1), c0);
        printf("   the Decay's reach (each drum's length at 95 against 5; under x1.25 listed):");
        for (i = 0; i < NKITS; i++) {
            pc_init();
            if (pc_kit_choose(i))
                continue;
            skins_only();
            for (d = 0; d < 4; d++) {
                const int kind = d == 0 ? 2 : d == 1 ? 1 : d == 2 ? 3 : 4;
                double a, b;
                pc_set(P_SKDECAY, 5);
                hit(kind, 100, 3.0);
                a = t40(buf, 3 * SR);
                pc_set(P_SKDECAY, 95);
                hit(kind, 100, 3.0);
                b = t40(buf, 3 * SR);
                tried++;
                if (b >= a * 1.25)
                    moved++;
                else
                    printf("%s %s %s %.0f-%.0f ms (%d controls)", few++ ? "," : "", KITS[i], DRUM[d], a, b, (int)pc_kit_sent(d, 4));
                CHECK(a < 2000.0, "%s %s rings %.0f ms at Decay 5", KITS[i], DRUM[d], a);
            }
        }
        printf("%s\n", few ? "" : " none");
        CHECK(moved * 4 >= tried * 3, "the Decay lengthens only %d of %d drums by x1.25 or more", moved, tried);
    }
    printf("ok: the Tone (sent from each drum's own, the hats brighter at 85: %+.1f against %+.1f dB above 2 kHz), its "
           "texts; the Decay (sent, %d of %d drums x1.25 or more longer at 95 than at 5)\n", hi, lo, moved, tried);
    en_mute(0);
}
static void scenes_saving(const char *surge, const char *dir)
{
    int n, n2;
    double v, v0;
    pc_init();
    pc_scene(0), pc_kit_choose(kit_by_name("Saloon"));
    pc_scene(1), pc_kit_choose(kit_by_name("Garage"));
    pc_scene(2);
    CHECK(!pc_kit_playing() && pc_kit_current() == -1, "scene 2 not on the taiko");
    pc_scene(1);
    CHECK(pc_kit_playing() && strstr(pc_kit_drum(0), "Garage"), "scene 1 not Garage (%s)", pc_kit_drum(0));
    v0 = pc_kit_value(1, "A Volume");
    CHECK(v0 >= 0.0 && pc_kit_edit(1, "A Volume", v0 > 0.5 ? 0.3 : 0.7) == 0, "the Mid's A Volume (%g)", v0);
    v = pc_kit_value(1, "A Volume");
    CHECK(fabs(v - v0) > 0.1, "the edit not taken (%g, %g)", v, v0);
    {   /* the Tone and Decay away from 45 as the scene is left: its kept sound as made, not with them in it */
        const double c = pc_kit_sent(1, 2), e = pc_kit_sent(1, 3);
        pc_set(P_SKTONE, 85), pc_set(P_SKDECAY, 95);
        hit(1, 100, 0.05);
        pc_scene(0), pc_scene(1);
        CHECK(fabs(pc_kit_sent(1, 2) - c) < 1e-4 && fabs(pc_kit_sent(1, 3) - e) < 1e-4,
              "the kept sound took the Tone and Decay in (%g against %g, %g against %g)", pc_kit_sent(1, 2), c, pc_kit_sent(1, 3), e);
        n = pc_save(file, sizeof file);
        pc_init();
        pc_load(file, n);
        pc_scene(1);
        CHECK(fabs(pc_kit_sent(1, 2) - c) < 1e-4 && fabs(pc_kit_sent(1, 3) - e) < 1e-4,
              "the saved sound took the Tone and Decay in (%g against %g, %g against %g)", pc_kit_sent(1, 2), c, pc_kit_sent(1, 3), e);
        pc_set(P_SKTONE, 45), pc_set(P_SKDECAY, 45);
    }
    pc_scene(0);
    CHECK(strstr(pc_kit_drum(0), "Saloon") && fabs(pc_kit_value(1, "A Volume") - v) > 0.05, "scene 0 not Saloon as made (%s)",
          pc_kit_drum(0));
    pc_scene(1);
    CHECK(strstr(pc_kit_drum(0), "Garage") && fabs(pc_kit_value(1, "A Volume") - v) < 0.01, "scene 1's edit not kept (%g, %g)",
          pc_kit_value(1, "A Volume"), v);
    n = pc_save(file, sizeof file);
    pc_init();
    CHECK(pc_load(file, n) == 0, "v12 with kits would not open");
    pc_scene(1);
    CHECK(strstr(pc_kit_drum(0), "Garage") && fabs(pc_kit_value(1, "A Volume") - v) < 0.01, "v12: scene 1's edit not kept (%g, %g)",
          pc_kit_value(1, "A Volume"), v);
    pc_kit_choose(kit_by_name("Garage"));
    CHECK(fabs(pc_kit_value(1, "A Volume") - v0) < 0.01, "the kit chosen again not as made (%g, %g)", pc_kit_value(1, "A Volume"), v0);
    pc_scene(0);
    pc_tool_action(4);                               /* (Reset scene) */
    CHECK(!pc_kit_playing() && pc_kit_current() == -1 && pc_beat() < 14, "Reset scene: kit %d, beat %d", pc_kit_current(), pc_beat());
    {   /* a kit this PC hasn't: the taiko, its name kept */
        pc_init();
        pc_kit_choose(kit_by_name("Surf"));
        n = pc_save(file, sizeof file);
        pc_kits_start(surge, "/nonexistent");
        pc_init();
        CHECK(pc_load(file, n) == 0 && !pc_kit_playing() && pc_kit_current() == -2 && !strcmp(pc_kit_scene(), "Surf") &&
              strstr(pc_kit_error(), "no such kit"), "a missing kit: %d, %s", pc_kit_current(), pc_kit_error());
        n2 = pc_kit_count();
        pc_kits_start(surge, dir);
        CHECK(n2 == 0 && pc_kit_playing() && strstr(pc_kit_drum(0), "Surf"), "the kits back: %s", pc_kit_drum(0));
    }
    printf("ok: each scene its kit; a drum changed in its window kept with the scene and the project, the kit chosen "
           "again as made; Reset scene back to the taiko; a missing kit the taiko with its name kept\n");
}
static double cpu_run(void)
{
    const int n = 20 * SR;
    clock_t c = clock();
    pc_play(1);
    render(buf, n / 2), render(buf, n / 2);
    pc_play(0);
    return (double)(clock() - c) / CLOCKS_PER_SEC / 20.0 * 100.0;
}
static void cpu(void)
{
    double t, k;
    pc_init();
    skins_only();
    en_mute(0);
    pc_beat_set(beat_by_name("TWOSTEP"));
    t = cpu_run();
    pc_init();
    pc_kit_choose(kit_by_name("War Drums"));
    skins_only();
    en_mute(0);
    pc_beat_set(beat_by_name("TWOSTEP"));
    k = cpu_run();
    printf("ok: the CPU, the whole piece on this machine's one core: %.1f%% with the taiko, %.1f%% with a kit (War Drums)\n",
           t, k);
}

int main(int argc, char **argv)
{
    const char *dir = argc > 1 ? argv[1] : "desktop/surge/NightClaw Kits";
    char *adir = realpath(dir, 0), *surge = argc > 2 ? realpath(argv[2], 0) : 0;
    if (!adir) {
        printf("FAIL: no kits at %s\n", dir);
        return 1;
    }
    folder(adir);
    beats();
    project_names(adir);
    if (argc > 2) {
        CHECK(surge != 0, "no Surge XT at %s", argv[2]);
        if (surge) {
            pc_init();
            CHECK(pc_kits_start(surge, adir) == NKITS, "the kits with Surge: %d", pc_kit_count());
            each_kit();
            tone_decay();
            scenes_saving(surge, adir);
            cpu();
        }
    }
    printf("%d checks, %s\n", checks, fails ? "FAILED" : "all passed");
    free(adir), free(surge);
    return fails != 0;
}
