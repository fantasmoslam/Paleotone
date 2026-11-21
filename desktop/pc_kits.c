/* SPDX-License-Identifier: GPL-3.0-only */
/* NightClaw PC, Surge as the engine, step 4 (Dylan's go, 21 November 2026): the Skins' kits. A kit is a folder in
 * "Surge/NightClaw Kits" beside NightClaw: four Surge patches, one drum each (Low.fxp, Mid.fxp, High.fxp, Accent.fxp),
 * and kit.txt (the beat it suggests, each drum's note and gain). "Taiko (recordings)", the hardware's own, is no kit:
 * the Skins as ever. Four Surge copies, made the first time a kit is wanted, play it (amb.h en_kit_ops), taiko.c's hit
 * kinds onto them: 2 the heavy drum the Low, 1 the light the Mid, 3 the high the High, 4 the bend the Accent.
 *   the Skins' Tone   each drum's Tone filter, 0.4 semitones a step from its patch's own at 45 (the Tone's default):
 *                     a Waveshaper with no shape in a free FX slot (kit.txt names it: "G1", or "A3,B3" one a scene),
 *                     its High Cut a 12 dB low-pass after all the drum's own filters and effects; a kit.txt naming
 *                     none, each scene's first LP filter
 *   the Skins' Decay  each drum's Amp EG decay and release, and those of each voice LFO shaped as an envelope that
 *                     moves a level (many drums are shaped so), doubled every 40 steps from its patch's own at 45
 *   Level, Ghosts and Reverb as ever (amb.c mixes the kit as it mixed the taiko)
 * Each drum's own window is Surge's (pc_kit_editor_open): what is set there is the drum's own, kept with the scene and
 * the project. Each scene keeps its kit (by name, and each drum's sound if it was changed in its window) and its PC
 * beat (the six after the hardware's fourteen, taiko_rhythm.h), and the project keeps them all (v12).
 * Included by pc_engine.c, after pc_space.c. */
#ifndef _WIN32
#include <dirent.h>
#endif

#define KD 4                                      /* (the drums: Low, Mid, High, Accent) */
#define KIT_NAME 48
#define KIT_MAX 64
#define KIT_TONE0 45                              /* (the Tone and Decay where each drum is as its patch has it) */
#define KIT_TONE_SEMIS 0.4
#define KIT_DECAY_STEPS 40.0
#define KIT_GATE 4410                             /* (each hit's note held 100 ms) */
#define KIT_IDLE (2 * 44100)
#define KIT_NE 28                                 /* (the Decay's controls: 2 scenes, the Amp EG and 6 LFOs, 2 each) */                      /* (a drum silent this long, no note held: not run till its next) */
static const char *const KD_FILE[KD] = {"Low", "Mid", "High", "Accent"};
static const int KIND_DRUM[5] = {-1, 1, 0, 2, 3};   /* (taiko.c's hit kinds 1..4: the drum that plays each) */
typedef struct {
    vh_inst *inst;
    int on;                                       /* (its patch in) */
    int note;
    double gain;                                  /* (dB, kit.txt's) */
    float g;
    char slot[2][4];                              /* (its Tone's FX slots, kit.txt's: "G1"; "" none, its LP filter) */
    int kc[2];                                    /* (the Tone's cutoffs, each scene's; -1 none) */
    double c0[2], cs[2];                          /* (their values as the patch has them, normalised; what was last sent) */
    int ne, ke[KIT_NE];                           /* (the Decay's: each scene's Amp EG decay and release, and those of
                                                   * each voice LFO shaped as an envelope that moves a level) */
    double e0[KIT_NE], es[KIT_NE];
    int gate;                                     /* (samples till its note is let go; 0: none held) */
    int quiet;                                    /* (samples it has been silent) */
    int edited;                                   /* (its window opened since its patch came in: kept with the scene) */
    int heard;                                    /* (it sounded since pc_kit_heard last asked) */
    int rest;                                     /* (its sound being read out: as made, NightClaw's Tone and Decay off) */
} kit_drum;
static kit_drum kdr[KD];
static int kit_hold = 1;                          /* (no kit in, or one on its way: no hits, silence) */
static char kit_surge[1024], kit_dir[1024], kit_err[1200];
static char kit_list[KIT_MAX][KIT_NAME];
static int kit_rhy[KIT_MAX];                      /* (each kit's beat, -1 none said) */
static int kit_count;
static char kit_now[KIT_NAME];                    /* (the kit playing; "": the taiko) */
static char kit_of[NPIECES][KIT_NAME];            /* (each scene's) */
static uint8_t *kit_st[NPIECES][KD];              /* (each scene's drums' sounds, if changed in their windows) */
static int kit_st_len[NPIECES][KD];
static int8_t pc_beat_of[NPIECES];                /* (each scene's PC beat, 14..19; -1: the project's own) */

/* ---- the engine's thread (amb.h en_kit_ops), under the lock */
static double kit_clamp(double v) { return v < 0.0 ? 0.0 : v > 1.0 ? 1.0 : v; }
static void kit_hit(int kind, int vel)
{
    kit_drum *d;
    if (kit_hold || kind < 1 || kind > 4)
        return;
    d = &kdr[KIND_DRUM[kind]];
    if (!d->on)
        return;
    if (d->gate)
        vh_note(d->inst, d->note, 0, 0);
    vh_note(d->inst, d->note, vel, 1);
    d->gate = KIT_GATE, d->quiet = 0;
}
static void kit_send(kit_drum *d, int tone, int decay)
{
    const double co = (double)(tone - KIT_TONE0) * KIT_TONE_SEMIS / 130.0,
                 eo = (double)(decay - KIT_TONE0) / KIT_DECAY_STEPS / 13.0;   /* (Surge's times: 2^x s, x over 13) */
    int sc, k;
    if (d->rest || vh_editor_is_open(d->inst))
        return;                                   /* (its window's: what is set there stays) */
    for (sc = 0; sc < 2; sc++) {
        if (d->kc[sc] >= 0) {
            const double v = kit_clamp(d->c0[sc] + co);
            if (fabs(v - d->cs[sc]) > 1e-5)
                vh_param_live(d->inst, d->kc[sc], v, 0), d->cs[sc] = v;
        }
    }
    for (k = 0; k < d->ne; k++) {
        const double v = kit_clamp(d->e0[k] + eo);
        if (fabs(v - d->es[k]) > 1e-5)
            vh_param_live(d->inst, d->ke[k], v, 1), d->es[k] = v;   /* (a hit now with it) */
    }
}
static int kit_render(float *l, float *r, int n, int tone, int decay)
{
    float bl[PLUG_BLOCK], br[PLUG_BLOCK];
    int i, j, o, any = 0;
    if (n <= 0) {                                 /* (every drum let go and quiet) */
        for (i = 0; i < KD; i++)
            if (kdr[i].inst) {
                vh_note(kdr[i].inst, -1, 0, 0);
                vh_reset(kdr[i].inst);
                kdr[i].gate = 0, kdr[i].quiet = KIT_IDLE;
            }
        return 0;
    }
    memset(l, 0, sizeof *l * (size_t)n), memset(r, 0, sizeof *r * (size_t)n);
    if (kit_hold)
        return 0;
    for (i = 0; i < KD; i++) {
        kit_drum *d = &kdr[i];
        if (!d->on)
            continue;
        kit_send(d, tone, decay);
        if (d->quiet >= KIT_IDLE && !d->gate && !vh_pending(d->inst) && !vh_editor_is_open(d->inst))
            continue;                             /* (silent, nothing held: not run) */
        for (o = 0; o < n; o += PLUG_BLOCK) {
            const int m = n - o < PLUG_BLOCK ? n - o : PLUG_BLOCK;
            int on;
            if (d->gate && (d->gate -= m) <= 0)
                d->gate = 0, vh_note(d->inst, d->note, 0, 0);
            on = vh_process(d->inst, bl, br, m);
            d->quiet = on ? 0 : d->quiet + m;
            if (on) {
                d->heard = 1;
                for (j = 0; j < m; j++)
                    l[o + j] += bl[j] * d->g, r[o + j] += br[j] * d->g;
                any = 1;
            }
        }
    }
    return any;
}
static const en_kit_ops KIT_OPS = {kit_hit, kit_render};
API void pc_beat_set(int i);

/* ---- the kits' folder (the app's thread) */
static int kit_find(const char *name)
{
    int i;
    for (i = 0; i < kit_count; i++)
        if (!strcmp(kit_list[i], name))
            return i;
    return -1;
}
static int beat_by_name(const char *s)
{
    int i;
    for (i = 0; i < EN_NBEAT; i++)
        if (!strcmp(en_beat_name(i), s))
            return i;
    return -1;
}
/* a file by its UTF-8 path (Windows: by its wide name, so a folder named in any language opens) */
static FILE *kit_fopen(const char *path, const char *mode)
{
#ifdef _WIN32
    wchar_t w[1200], m[8];
    if (!MultiByteToWideChar(CP_UTF8, 0, path, -1, w, 1200) || !MultiByteToWideChar(CP_UTF8, 0, mode, -1, m, 8))
        return 0;
    return _wfopen(w, m);
#else
    return fopen(path, mode);
#endif
}
/* kit.txt: "rhythm=TRAIN"; "low=60 -3.5 G1" (a drum: its note, its gain in dB, its Tone's FX slots); '#' a note */
static int kit_read(const char *name, int *note, double *gain, int *rhythm, char (*slot)[2][4])
{
    char path[1200], line[256];
    FILE *f;
    int i;
    snprintf(path, sizeof path, "%s/%s/kit.txt", kit_dir, name);
    if (!(f = kit_fopen(path, "r")))
        return -1;
    for (i = 0; i < KD; i++)
        note[i] = 60, gain[i] = 0.0, slot[i][0][0] = slot[i][1][0] = 0;
    *rhythm = -1;
    while (fgets(line, sizeof line, f)) {
        char key[32], val[64];
        int nt;
        double gn;
        if (line[0] == '#' || sscanf(line, " %31[^= ] = %63[^\r\n]", key, val) != 2)
            continue;
        if (!strcmp(key, "rhythm")) {
            char b[16];
            if (sscanf(val, "%15s", b) == 1)
                *rhythm = beat_by_name(b);
            continue;
        }
        for (i = 0; i < KD; i++) {
            char k[16];
            int c;
            for (c = 0; KD_FILE[i][c]; c++)
                k[c] = (char)(KD_FILE[i][c] | 32);
            k[c] = 0;
            if (!strcmp(key, k)) {
                char sl[16] = "";
                gn = 0.0;
                if (sscanf(val, "%d %lf %15s", &nt, &gn, sl) >= 1 && nt >= 0 && nt < 128 && gn >= -48.0 && gn <= 24.0) {
                    int a = 0, n = 0;
                    note[i] = nt, gain[i] = gn;
                    while (n < 2 && strchr("ABSG", sl[a]) && sl[a] && sl[a + 1] >= '1' && sl[a + 1] <= '4') {
                        slot[i][n][0] = sl[a], slot[i][n][1] = sl[a + 1], slot[i][n][2] = 0, n++;
                        a += 2;
                        if (sl[a] != ',')
                            break;
                        a++;
                    }
                }
            }
        }
    }
    fclose(f);
    return 0;
}
static void kit_add(const char *name)
{
    char path[1200];
    FILE *f;
    int note[KD], rhythm;
    double gain[KD];
    char slot[KD][2][4];
    if (kit_count >= KIT_MAX || !*name || name[0] == '.' || strlen(name) >= KIT_NAME || kit_find(name) >= 0)
        return;
    snprintf(path, sizeof path, "%s/%s/kit.txt", kit_dir, name);
    if (!(f = kit_fopen(path, "r")))
        return;
    fclose(f);
    snprintf(kit_list[kit_count], KIT_NAME, "%s", name);
    kit_rhy[kit_count] = kit_read(name, note, gain, &rhythm, slot) ? -1 : rhythm;
    kit_count++;
}
static int kit_cmp(const void *a, const void *b) { return strcmp((const char *)a, (const char *)b); }
/* the kits: kits.txt's order first (a name a line), then any other folder with a kit.txt, by name */
static void kit_scan(void)
{
    char path[1200], line[256];
    FILE *f;
    kit_count = 0;
    snprintf(path, sizeof path, "%s/kits.txt", kit_dir);
    if ((f = kit_fopen(path, "r"))) {
        while (fgets(line, sizeof line, f)) {
            line[strcspn(line, "\r\n")] = 0;
            if (line[0] && line[0] != '#')
                kit_add(line);
        }
        fclose(f);
    }
    {
        char found[KIT_MAX][KIT_NAME];
        int n = 0, i;
#ifdef _WIN32
        WIN32_FIND_DATAW fd;
        HANDLE h;
        wchar_t w[1200];
        snprintf(path, sizeof path, "%s\\*", kit_dir);
        if (MultiByteToWideChar(CP_UTF8, 0, path, -1, w, 1200) && (h = FindFirstFileW(w, &fd)) != INVALID_HANDLE_VALUE) {
            do
                if ((fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) && n < KIT_MAX &&
                    WideCharToMultiByte(CP_UTF8, 0, fd.cFileName, -1, found[n], KIT_NAME, 0, 0) > 0)
                    n++;
            while (FindNextFileW(h, &fd));
            FindClose(h);
        }
#else
        DIR *dir = opendir(kit_dir);
        struct dirent *e;
        while (dir && (e = readdir(dir)))
            if (n < KIT_MAX && strlen(e->d_name) < KIT_NAME)
                snprintf(found[n++], KIT_NAME, "%s", e->d_name);
        if (dir)
            closedir(dir);
#endif
        qsort(found, (size_t)n, KIT_NAME, kit_cmp);
        for (i = 0; i < n; i++)
            kit_add(found[i]);
    }
}

/* ---- a kit in (the app's thread, the lock not held: Surge's states) */
static uint8_t *kit_fxp(const char *path, int *len)   /* (a .fxp as Surge's state: NCV3, version 1, the patch) */
{
    FILE *f = kit_fopen(path, "rb");
    uint8_t *h = 0, *o = 0;
    long n;
    if (!f)
        return 0;
    if (!fseek(f, 0, SEEK_END) && (n = ftell(f)) > 60 && n < (64L << 20) && !fseek(f, 0, SEEK_SET) &&
        (h = malloc((size_t)n)) && fread(h, 1, (size_t)n, f) == (size_t)n) {
        const uint32_t cs = (uint32_t)h[56] << 24 | (uint32_t)h[57] << 16 | (uint32_t)h[58] << 8 | h[59];
        if (!memcmp(h, "CcnK", 4) && !memcmp(h + 8, "FPCh", 4) && !memcmp(h + 16, "cjs3", 4) && cs > 0 &&
            cs <= (uint32_t)n - 60 && (o = malloc((size_t)cs + 16))) {
            memcpy(o, "NCV3", 4);
            o[4] = 1, o[5] = o[6] = o[7] = 0;
            o[8] = (uint8_t)cs, o[9] = (uint8_t)(cs >> 8), o[10] = (uint8_t)(cs >> 16), o[11] = (uint8_t)(cs >> 24);
            memcpy(o + 12, h + 60, cs);
            memset(o + 12 + cs, 0, 4);
            *len = (int)cs + 16;
        }
    }
    free(h);
    fclose(f);
    return o;
}
static int kit_make(void)                         /* (the four Surge copies, once) */
{
    int i;
    char err[256];
    for (i = 0; i < KD; i++)
        if (!kdr[i].inst) {
            vh_inst *p = vh_create(kit_surge, PLUG_BLOCK, err, sizeof err);
            if (!p) {
                snprintf(kit_err, sizeof kit_err, "Surge would not start for the kit: %s", err);
                return -1;
            }
            pc_lock();
            kdr[i].inst = p;
            pc_unlock();
            vh_tempo(p, (double)proj.par[P_TEMPO]);
        }
    return 0;
}
/* which voice LFOs (bits 0..5) of scene sc ('a', 'b') are shaped as envelopes (Surge's shape 6) and move a level (an
 * oscillator's, the noise's, a ring's, the pre-filter gain or the scene's volume): many drums are shaped by those, not
 * by their Amp EG. x: the patch's XML */
static unsigned kit_env_lfos(const char *x, char sc)
{
    static const char *const LEVEL[] = {"level_o1", "level_o2", "level_o3", "level_noise", "level_ring12", "level_ring23",
                                        "level_pfg", "volume"};
    char t[64];
    unsigned m = 0, env = 0;
    int k;
    for (k = 0; k < 6; k++) {
        snprintf(t, sizeof t, "<%c_lfo%d_shape type=\"0\" value=\"6\"", sc, k);
        if (strstr(x, t))
            env |= 1u << k;
    }
    for (k = 0; env && k < (int)(sizeof LEVEL / sizeof *LEVEL); k++) {
        const char *a, *e, *q;
        snprintf(t, sizeof t, "<%c_%s ", sc, LEVEL[k]);
        if (!(a = strstr(x, t)) || !(e = strchr(a, '>')) || e[-1] == '/')
            continue;                             /* (none, or no modulation: <x ... />) */
        snprintf(t, sizeof t, "</%c_%s>", sc, LEVEL[k]);
        if (!(q = strstr(e, t)))
            continue;
        for (a = e; (a = strstr(a, "source=\"")) && a < q; a += 8) {
            const int src = atoi(a + 8);
            if (src >= 17 && src <= 22)           /* (voice LFO 1..6) */
                m |= 1u << (src - 17);
        }
    }
    return m & env;
}
static char *kit_xml(vh_inst *p)                  /* (the patch's XML as it is now, NUL-ended; 0 none) */
{
    uint8_t *st;
    char *x = 0;
    int n, a, b;
    if (vh_get_state(p, &st, &n))
        return 0;
    for (a = 0; a + 5 <= n && memcmp(st + a, "<?xml", 5); a++)
        ;
    for (b = a; b + 8 <= n && memcmp(st + b, "</patch>", 8); b++)
        ;
    if (b + 8 <= n && (x = malloc((size_t)(b + 8 - a) + 1)))
        memcpy(x, st + a, (size_t)(b + 8 - a)), x[b + 8 - a] = 0;
    free(st);
    return x;
}
/* a drum's controls (its sound just in, or its window closed): its Tone's (its FX slots' High Cut; none named, each
 * scene's first low-pass filter's cutoff), its Decay's (each scene's Amp EG decay and release, and the decay and
 * release of each LFO kit_env_lfos finds); found into kc, ke and *ne */
static void kit_controls(int i, int kc[2], int ke[KIT_NE], int *ne)
{
    kit_drum *d = &kdr[i];
    char t[64], *x;
    int sc, f, k;
    vh_param_retitle(d->inst);                    /* (its effects' controls are named by their types) */
    x = kit_xml(d->inst);
    *ne = 0;
    for (sc = 0; sc < 2; sc++) {
        unsigned lfo;
        kc[sc] = -1;
        if (d->slot[0][0]) {                      /* (the Waveshaper's High Cut, before its shape) */
            if (d->slot[sc][0]) {
                snprintf(t, sizeof t, "FX %s Pre-Shaper - High Cut", d->slot[sc]);
                kc[sc] = vh_param_find(d->inst, t);
            }
            f = 2;
        } else
            f = 0;
        for (; f < 2 && kc[sc] < 0; f++) {
            int ty;
            snprintf(t, sizeof t, "%c Filter %d Type", 'A' + sc, f + 1);
            if ((ty = vh_param_find(d->inst, t)) < 0)
                continue;
            vh_param_text(d->inst, ty, vh_param_get(d->inst, ty), t, sizeof t);
            if (!strncmp(t, "LP", 2)) {
                snprintf(t, sizeof t, "%c Filter %d Cutoff", 'A' + sc, f + 1);
                kc[sc] = vh_param_find(d->inst, t);
            }
        }
        for (k = 0; k < 2; k++) {
            snprintf(t, sizeof t, "%c Amp EG %s", 'A' + sc, k ? "Release" : "Decay");
            if ((ke[*ne] = vh_param_find(d->inst, t)) >= 0)
                ++*ne;
        }
        lfo = x ? kit_env_lfos(x, (char)('a' + sc)) : 0;
        for (f = 0; f < 6; f++)
            for (k = 0; (lfo >> f & 1) && k < 2; k++) {
                snprintf(t, sizeof t, "%c LFO %d %s", 'A' + sc, f + 1, k ? "Release" : "Decay");
                if ((ke[*ne] = vh_param_find(d->inst, t)) >= 0)
                    ++*ne;
            }
    }
    free(x);
}
/* the drums' controls read from Surge's controller as they are now: the drum's own (NightClaw's Tone and Decay reach its
 * sound alone, never the controller, so what it shows is what the patch, or its window, set); sent again around them */
static void kit_pull(int i)
{
    kit_drum *d = &kdr[i];
    int kc[2], ke[KIT_NE], ne, sc, k;
    double c[2], e[KIT_NE];
    kit_controls(i, kc, ke, &ne);
    for (sc = 0; sc < 2; sc++)
        c[sc] = kc[sc] >= 0 ? vh_param_get(d->inst, kc[sc]) : 0.0;
    for (k = 0; k < ne; k++)
        e[k] = vh_param_get(d->inst, ke[k]);
    pc_lock();                                    /* (the engine's kit_send reads them) */
    for (sc = 0; sc < 2; sc++)
        d->kc[sc] = kc[sc], d->c0[sc] = c[sc], d->cs[sc] = -1.0;
    d->ne = ne;
    for (k = 0; k < ne; k++)
        d->ke[k] = ke[k], d->e0[k] = e[k], d->es[k] = -1.0;
    pc_unlock();
}
/* the drums' sounds about to be read out (a scene left, the project saved): each as made, NightClaw's Tone and Decay
 * taken off for an unheard block and held off till rest(0) (then sent again) */
static void kit_rest(int on)
{
    float l[PLUG_BLOCK], r[PLUG_BLOCK];
    int i, sc, k;
    pc_lock();
    for (i = 0; i < KD; i++) {
        kit_drum *d = &kdr[i];
        if (!d->on)
            continue;
        if (on) {
            const int open = vh_editor_is_open(d->inst);   /* (its window's: the controls as it shows them) */
            for (sc = 0; sc < 2; sc++)
                if (d->kc[sc] >= 0)
                    vh_param_live(d->inst, d->kc[sc], open ? vh_param_get(d->inst, d->kc[sc]) : d->c0[sc], 0), d->cs[sc] = -1.0;
            for (k = 0; k < d->ne; k++)
                vh_param_live(d->inst, d->ke[k], open ? vh_param_get(d->inst, d->ke[k]) : d->e0[k], 0), d->es[k] = -1.0;
            vh_process(d->inst, l, r, PLUG_BLOCK);
        }
        d->rest = on;
    }
    pc_unlock();
}
/* blocks, unheard, till Surge has its new sound in: it takes a patch some blocks after it is given (about ten), and
 * names its effects' controls for their types only then; with a Tone slot, till that slot's High Cut is named so (at
 * most 256 blocks, 190 ms), else 64 blocks */
static void kit_settle(int i)
{
    float l[PLUG_BLOCK], r[PLUG_BLOCK];
    char t[64];
    int b;
    snprintf(t, sizeof t, "FX %s Pre-Shaper - High Cut", kdr[i].slot[0]);
    for (b = 1; b <= 256; b++) {
        pc_lock();
        vh_process(kdr[i].inst, l, r, PLUG_BLOCK);
        pc_unlock();
        if (b % 8)
            continue;
        vh_sync(kdr[i].inst);
        if (!kdr[i].slot[0][0] ? b >= 64 : (vh_param_retitle(kdr[i].inst), vh_param_find(kdr[i].inst, t) >= 0))
            break;
    }
    vh_sync(kdr[i].inst);
}
static void kit_editors_close(void)
{
    int i;
    for (i = 0; i < KD; i++)
        if (kdr[i].inst)
            vh_editor_close(kdr[i].inst);
}
/* the kit name ("": the taiko), each drum from its file, or from st (a scene's sounds, any of them 0: the file's).
 * 0, or -1 (kit_err says why: the taiko plays) */
static int kit_load(const char *name, uint8_t *const *st, const int *st_len)
{
    int note[KD], rhythm, i;
    double gain[KD];
    char slot[KD][2][4];
    pc_lock();
    kit_hold = 1;
    en_desktop_kit_on(0);                         /* (meanwhile, and if it won't load: the taiko) */
    pc_unlock();
    kit_editors_close();
    kit_now[0] = 0, kit_err[0] = 0;
    for (i = 0; i < KD; i++)
        kdr[i].on = 0;
    if (!name || !*name)
        return 0;
    if (!kit_surge[0]) {
        snprintf(kit_err, sizeof kit_err, "%s: Surge XT is not in NightClaw's folder", name);
        return -1;
    }
    if (kit_read(name, note, gain, &rhythm, slot)) {
        snprintf(kit_err, sizeof kit_err, "%s: no such kit in %s", name, kit_dir);
        return -1;
    }
    if (kit_make())
        return -1;
    for (i = 0; i < KD; i++) {
        kit_drum *d = &kdr[i];
        char path[1200];
        uint8_t *s = 0;
        int len = 0, own = st && st[i] && st_len[i] > 0;
        if (!own) {
            snprintf(path, sizeof path, "%s/%s/%s.fxp", kit_dir, name, KD_FILE[i]);
            if (!(s = kit_fxp(path, &len))) {
                snprintf(kit_err, sizeof kit_err, "%s: its %s drum (%s.fxp) is missing or not a Surge patch", name,
                         KD_FILE[i], KD_FILE[i]);
                return -1;
            }
        }
        pc_lock();
        vh_note(d->inst, -1, 0, 0);
        pc_unlock();
        if (vh_set_state(d->inst, own ? st[i] : s, own ? st_len[i] : len)) {
            snprintf(kit_err, sizeof kit_err, "%s: Surge refused its %s drum", name, KD_FILE[i]);
            free(s);
            return -1;
        }
        free(s);
        memcpy(d->slot, slot[i], sizeof d->slot);
        kit_settle(i);
        kit_pull(i);
        pc_lock();
        d->note = note[i], d->gain = gain[i], d->g = powf(10.0f, (float)gain[i] / 20.0f);
        d->gate = 0, d->quiet = KIT_IDLE, d->edited = own, d->on = 1;
        pc_unlock();
    }
    snprintf(kit_now, sizeof kit_now, "%s", name);
    pc_lock();
    kit_hold = 0;
    en_desktop_kit_on(1);
    pc_unlock();
    return 0;
}
static void kit_states_free(int sc)
{
    int i;
    for (i = 0; i < KD; i++)
        free(kit_st[sc][i]), kit_st[sc][i] = 0, kit_st_len[sc][i] = 0;
}
/* the scene left: its drums' sounds if any was changed in its window (else as they were: the kit's files, or what the
 * project brought); its kit's name is kit_of's, set when it was chosen or opened, kept even if this PC hasn't it */
static void kit_keep(int sc)
{
    int i, edited = 0;
    if (sc < 0 || sc >= NPIECES)
        return;
    if (!kit_now[0] || strcmp(kit_of[sc], kit_now))
        return;                                   /* (the taiko, or its kit not in (not on this PC): as it was) */
    for (i = 0; i < KD; i++)
        edited |= kdr[i].on && kdr[i].edited;
    if (!edited)
        return;
    kit_states_free(sc);
    kit_rest(1);
    for (i = 0; i < KD; i++)
        if (vh_get_state(kdr[i].inst, &kit_st[sc][i], &kit_st_len[sc][i]))
            kit_st[sc][i] = 0, kit_st_len[sc][i] = 0;
    kit_rest(0);
}
static void kit_enter(int sc)                     /* (the scene entered: its kit, as it kept it) */
{
    int i, own = 0;
    if (sc < 0 || sc >= NPIECES)
        return;
    for (i = 0; i < KD; i++)
        own |= kit_st[sc][i] != 0;
    if (!own && !strcmp(kit_of[sc], kit_now)) {   /* (the same kit, as its files: already in) */
        int edited = 0;
        for (i = 0; i < KD; i++)
            edited |= kdr[i].on && kdr[i].edited;
        if (!edited)
            return;
    }
    kit_load(kit_of[sc], kit_st[sc], kit_st_len[sc]);
}
static void kits_clear(void)                      /* (a new project: every scene on the taiko, its own beat) */
{
    int s;
    en_desktop_kit(&KIT_OPS);
    for (s = 0; s < NPIECES; s++)
        kit_of[s][0] = 0, kit_states_free(s), pc_beat_of[s] = -1;
}
static void apply_beat(void)                      /* (after project_apply: the scene's PC beat, if it has one) */
{
    if (pc_beat_of[proj.piece] >= 0)
        en_drum_pattern(pc_beat_of[proj.piece]);
}

/* ---- the project file's (v12): after the plugins' part, "NCKT", the scene count, then each scene's kit name (its
 * length, then it), its PC beat (-1 none), and its four drums' sounds (each its length, then it; 0: the kit's file) */
static int kit_size(void)
{
    int s, i, n = 8;
    for (s = 0; s < NPIECES; s++) {
        n += 4 + (int)strlen(kit_of[s]) + 4;
        for (i = 0; i < KD; i++)
            n += 4 + kit_st_len[s][i];
    }
    return n;
}
static void kit_write(uint8_t *d)
{
    int s, i;
    memcpy(d, "NCKT", 4), d += 4;
    w32(&d, NPIECES);
    for (s = 0; s < NPIECES; s++) {
        const uint32_t nl = (uint32_t)strlen(kit_of[s]);
        w32(&d, nl), memcpy(d, kit_of[s], nl), d += nl;
        w32(&d, (uint32_t)(int32_t)pc_beat_of[s]);
        for (i = 0; i < KD; i++) {
            w32(&d, (uint32_t)kit_st_len[s][i]);
            if (kit_st_len[s][i])
                memcpy(d, kit_st[s][i], (size_t)kit_st_len[s][i]), d += kit_st_len[s][i];
        }
    }
}
typedef struct {
    char name[NPIECES][KIT_NAME];
    int beat[NPIECES];
    const uint8_t *st[NPIECES][KD];
    int len[NPIECES][KD];
} kit_read_t;
static int kit_parse(const uint8_t *d, int len, kit_read_t *out)   /* (checked whole: 0 good) */
{
    const uint8_t *e = d + len;
    int s, i;
    if (len < 8 || memcmp(d, "NCKT", 4) || r32(d + 4) != NPIECES)
        return -1;
    d += 8;
    for (s = 0; s < NPIECES; s++) {
        uint32_t nl, sl;
        int b, k;
        if (e - d < 4 || (nl = r32(d)) >= KIT_NAME || (uint32_t)(e - d - 4) < nl + 4)
            return -1;
        memcpy(out->name[s], d + 4, nl), out->name[s][nl] = 0, d += 4 + nl;
        for (k = 0; k < (int)nl; k++)
            if ((unsigned char)out->name[s][k] < 32 || strchr("/\\:*?\"<>|", out->name[s][k]))
                return -1;
        if (out->name[s][0] == '.')
            return -1;
        b = (int)(int32_t)r32(d), d += 4;
        if (b != -1 && (b < EN_NBEAT_HW || b >= EN_NBEAT))
            return -1;
        out->beat[s] = b;
        for (i = 0; i < KD; i++) {
            if (e - d < 4 || (uint32_t)(e - d - 4) < (sl = r32(d)) || (sl && !nl))
                return -1;
            out->st[s][i] = sl ? d + 4 : 0, out->len[s][i] = (int)sl, d += 4 + sl;
        }
    }
    return d == e ? 0 : -1;
}
static void kit_apply(const kit_read_t *in)      /* (the app's thread, the lock not held) */
{
    int s, i;
    for (s = 0; s < NPIECES; s++) {
        snprintf(kit_of[s], KIT_NAME, "%s", in ? in->name[s] : "");
        kit_states_free(s);
        pc_beat_of[s] = (int8_t)(in ? in->beat[s] : -1);
        for (i = 0; in && i < KD; i++)
            if (in->len[s][i] && (kit_st[s][i] = malloc((size_t)in->len[s][i])))
                memcpy(kit_st[s][i], in->st[s][i], (size_t)in->len[s][i]), kit_st_len[s][i] = in->len[s][i];
    }
    pc_lock();
    apply_beat();
    pc_unlock();
    kit_load(kit_of[proj.piece], kit_st[proj.piece], kit_st_len[proj.piece]);
}

/* ---- the app's */
/* the kits: Surge XT's path and the kits' folder ("Surge/NightClaw Kits"); how many kits it has */
API int pc_kits_start(const char *surge, const char *dir)
{
    snprintf(kit_surge, sizeof kit_surge, "%s", surge ? surge : "");
    snprintf(kit_dir, sizeof kit_dir, "%s", dir ? dir : "");
    kit_scan();
    if (kit_of[proj.piece][0] && strcmp(kit_of[proj.piece], kit_now))
        kit_load(kit_of[proj.piece], kit_st[proj.piece], kit_st_len[proj.piece]);
    return kit_count;
}
API int pc_kit_count(void) { return kit_count; }
API const char *pc_kit_name(int i) { return i >= 0 && i < kit_count ? kit_list[i] : ""; }
API int pc_kit_rhythm(int i) { return i >= 0 && i < kit_count ? kit_rhy[i] : -1; }   /* (the beat it suggests, -1) */
/* the scene's kit: its index, -1 the taiko, -2 one this PC hasn't (pc_kit_scene names it) */
API int pc_kit_current(void)
{
    const char *n = kit_of[proj.piece];
    return !n[0] ? -1 : kit_find(n) >= 0 ? kit_find(n) : -2;
}
API const char *pc_kit_scene(void) { return kit_of[proj.piece]; }
API int pc_kit_playing(void) { return kit_now[0] && !kit_hold; }   /* (1: a Surge kit plays the Skins now) */
API const char *pc_kit_error(void) { return kit_err; }
/* the scene's kit i (-1 the taiko), its drums from its files; and the beat it suggests, if it says one. 0, or -1 */
API int pc_kit_choose(int i)
{
    int r;
    if (i < -1 || i >= kit_count)
        return -1;
    kit_states_free(proj.piece);
    snprintf(kit_of[proj.piece], KIT_NAME, "%s", i < 0 ? "" : kit_list[i]);
    r = kit_load(kit_of[proj.piece], 0, 0);
    if (!r && i >= 0 && kit_rhy[i] >= 0)
        pc_beat_set(kit_rhy[i]);
    return r;
}
API const char *pc_kit_drum(int d)                /* (drum d's patch's name, "" none) */
{
    static char name[KD][96];
    uint8_t *s;
    int n, k;
    if (d < 0 || d >= KD)
        return "";
    name[d][0] = 0;
    if (kdr[d].on && !vh_get_state(kdr[d].inst, &s, &n)) {
        const char *key = "<meta name=\"";
        const int kl = (int)strlen(key);
        for (k = 0; k + kl < n && k < 4096; k++)
            if (!memcmp(s + k, key, (size_t)kl)) {
                int j = 0;
                for (k += kl; k < n && s[k] != '"' && j < (int)sizeof name[d] - 1; k++)
                    name[d][j++] = (char)s[k];
                name[d][j] = 0;
                break;
            }
        free(s);
    }
    return name[d];
}
API int pc_kit_editor_open(int d, void *parent, int *w, int *h)
{
    if (d < 0 || d >= KD || !kdr[d].on)
        return -1;
    kdr[d].edited = 1;
    return vh_editor_open(kdr[d].inst, parent, w, h);
}
API int pc_kit_editor_is_open(int d) { return d >= 0 && d < KD && kdr[d].inst && vh_editor_is_open(kdr[d].inst); }
API void pc_kit_editor_close(int d) { if (d >= 0 && d < KD && kdr[d].inst) vh_editor_close(kdr[d].inst); }
API void pc_kit_pull(int d) { if (d >= 0 && d < KD && kdr[d].on) kit_pull(d); }   /* (its window closed) */
/* (the tests': drum d's control by its title, normalised, as its controller has it; -1 none; its Tone's cutoff last
 * sent (scene A), its gain) */
API double pc_kit_value(int d, const char *title)
{
    const int k = d >= 0 && d < KD && kdr[d].on ? vh_param_find(kdr[d].inst, title) : -1;
    return k < 0 ? -1.0 : vh_param_get(kdr[d].inst, k);
}
API double pc_kit_sent(int d, int what)          /* (0 the Tone's cutoff last sent, 1 the Decay's first control's, 2 and 3
                                                   * theirs as made; 4 how many controls the Decay moves) */
{
    int sc;
    if (d < 0 || d >= KD)
        return -1.0;
    sc = kdr[d].kc[0] >= 0 ? 0 : 1;               /* (the first scene that has a Tone) */
    return what == 0 ? kdr[d].cs[sc] : what == 2 ? kdr[d].c0[sc] : what == 4 ? kdr[d].ne : !kdr[d].ne ? -1.0 :
           what == 1 ? kdr[d].es[0] : kdr[d].e0[0];
}
/* (the tests': drum d's control by title set as its window would set it: the drum then its own, kept with the scene) */
API int pc_kit_edit(int d, const char *title, double v)
{
    const int k = d >= 0 && d < KD && kdr[d].on ? vh_param_find(kdr[d].inst, title) : -1;
    if (k < 0)
        return -1;
    pc_lock();
    vh_param_live(kdr[d].inst, k, v, 0);
    kdr[d].edited = 1, kdr[d].quiet = 0;
    pc_unlock();
    vh_param_show(kdr[d].inst, k, v);
    kit_settle(d);
    return 0;
}
API int pc_kit_tone_found(int d) { return d >= 0 && d < KD && kdr[d].on ? (kdr[d].kc[0] >= 0) + (kdr[d].kc[1] >= 0) : 0; }
API int pc_kit_heard(int d) { int h = 0; if (d >= 0 && d < KD) { pc_lock(); h = kdr[d].heard; kdr[d].heard = 0; pc_unlock(); } return h; }
API void pc_kit_hit(int kind, int vel) { pc_lock(); kit_hit(kind, vel); pc_unlock(); }   /* (a hit now, as the beat's) */
API double pc_kit_gain(int d) { return d >= 0 && d < KD ? kdr[d].gain : 0.0; }
API int pc_kit_note(int d) { return d >= 0 && d < KD ? kdr[d].note : -1; }
/* a Skins knob's value as the kit takes it: the Tone in semitones from each drum's own, the Decay as times its own */
static int kit_param_text(int p, int v, char *out)
{
    if (!pc_kit_playing() || (p != P_SKTONE && p != P_SKDECAY))
        return 0;
    if (v == KIT_TONE0)
        snprintf(out, 32, "%s", "as made");
    else if (p == P_SKTONE)
        snprintf(out, 32, "%+.0f st", (double)(v - KIT_TONE0) * KIT_TONE_SEMIS);
    else
        snprintf(out, 32, "x%.2f", pow(2.0, (double)(v - KIT_TONE0) / KIT_DECAY_STEPS));
    return 1;
}
