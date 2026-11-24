/* SPDX-License-Identifier: GPL-3.0-only */
/* NightClaw PC: the Skins' PC beats (21 November 2026). The hardware has fourteen beats and a project keeps one in four
 * bits (proj.rsv); the PC has 24 more after them (taiko_rhythm.h: TRAIN .. STOMP, then the trip-hop, the sparse and the
 * laid-back beats), so each scene's beat past the fourteen is kept here, and the project keeps them (v12, its "NCKT"
 * part). The part was made for the Surge kits (step 4, taken out at Dylan's word the same day: "it's completely wrong
 * for the synth"); its layout is kept so projects saved with a kit still open (on the taiko, their beats kept): after
 * the plugins' part, "NCKT", the scene count, then each scene's kit name (its length, then it; written empty now), its
 * PC beat (-1 none), and four drums' sounds (each its length, then it; written 0 now). Included by pc_engine.c. */
static int8_t pc_beat_of[NPIECES];                /* (each scene's PC beat, 14 ..; -1: the project's own) */
static void beats_clear(void)                     /* (a new project: every scene its own beat) */
{
    int s;
    for (s = 0; s < NPIECES; s++)
        pc_beat_of[s] = -1;
}
static void apply_beat(void)                      /* (after project_apply, the lock held: the scene's PC beat, if any) */
{
    if (pc_beat_of[proj.piece] >= 0)
        en_drum_pattern(pc_beat_of[proj.piece]);
}
#define KD 4                                      /* (the part's four drum sounds a scene, from the kits) */
#define KIT_NAME 48
static int beats_size(void) { return 8 + NPIECES * (4 + 4 + 4 * KD); }
static void beats_write(uint8_t *d)
{
    int s, i;
    memcpy(d, "NCKT", 4), d += 4;
    w32(&d, NPIECES);
    for (s = 0; s < NPIECES; s++) {
        w32(&d, 0);                               /* (no kit) */
        w32(&d, (uint32_t)(int32_t)pc_beat_of[s]);
        for (i = 0; i < KD; i++)
            w32(&d, 0);
    }
}
typedef struct { int beat[NPIECES]; } beats_read_t;
static int beats_parse(const uint8_t *d, int len, beats_read_t *out)   /* (checked whole: 0 good) */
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
        for (k = 0; k < (int)nl; k++)            /* (a kit's name, as step 4 wrote it: no longer used) */
            if (d[4 + k] < 32 || strchr("/\\:*?\"<>|", d[4 + k]))
                return -1;
        if (nl && d[4] == '.')
            return -1;
        d += 4 + nl;
        b = (int)(int32_t)r32(d), d += 4;
        if (b != -1 && (b < EN_NBEAT_HW || b >= EN_NBEAT))
            return -1;
        out->beat[s] = b;
        for (i = 0; i < KD; i++) {               /* (a drum's sound: skipped) */
            if (e - d < 4 || (uint32_t)(e - d - 4) < (sl = r32(d)) || (sl && !nl))
                return -1;
            d += 4 + sl;
        }
    }
    return d == e ? 0 : -1;
}
static void beats_apply(const beats_read_t *in)  /* (the lock held) */
{
    int s;
    for (s = 0; s < NPIECES; s++)
        pc_beat_of[s] = (int8_t)(in ? in->beat[s] : -1);
    apply_beat();
}
#undef KD
#undef KIT_NAME
