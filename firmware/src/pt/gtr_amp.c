/* SPDX-License-Identifier: GPL-3.0-only */
/* The Lead guitars' amps and cabinets (NightClaw PC only, EN_DESKTOP; 20 November 2026). The electric guitars on the
 * Lead's list (eng_model.c's EGTR models, measured from guitars recorded direct) each play into a rig of their own
 * (GA_RIG), as a guitar plays into its amp: the string at the key's velocity into the preamp; the track's ADSR, its
 * tremolo and the velocity again (by its square root) after the preamp, as a volume pedal in the amp's loop (voice.c,
 * pt_post_lvl: through this much gain a swell into the amp would be flattened); the Lead's Tone there too, as the
 * amp's treble; then LEVEL (the amp's master) and the layer's echo and plate (amb.c), the effects after the amp.
 * Every rig is the same circuit, set differently:
 *   - the input: a low cut (a tight bottom before the gain) and a boost in front, as a lead player's pedal;
 *   - two gain stages run four times oversampled (no aliasing from the clipping): the first biased (even harmonics, as
 *     a triode) or not (a fuzz's hard, symmetric square), the coupling's low cut after it (high: the second stage
 *     clips the mids, low notes stay tight; low: woolly) and a low-pass after each, as the preamp's own;
 *   - the tone stack, fixed: a low shelf down and a broad presence lift. The cabinets are close mic'd dark mixes, whose
 *     low resonance (about 125 Hz) would otherwise bury the notes in boom; through each rig a guitar's A3 centres
 *     between 0.5 and 1.6 kHz, darker than a bright recorded high-gain lead (Bread's distortion guitar, 2.4 kHz):
 *     dark, not muffled;
 *   - the Lead's Tone (24 dB an octave, eng_model.c's on the string as well) and the loop's level;
 *   - the power amp: a soft saturation, driven harder in the rigs whose power amp works (the plexi, the class A);
 *   - the cabinet (gtr_cab.h: five measured cabinets, 200 ms), by uniformly partitioned convolution in the frequency
 *     domain, 32 samples a partition: the block's own 32 come out at once, no latency.
 * After the last note the amp runs on silence until the cabinet's tail has rung out, then rests (state cleared). */
#include "gtr_cab.h"

#define GA_OS 4                                  /* oversampling */
#define GA_TAPS 96                               /* the oversampling low-pass (24 a phase) */
#define GA_B 32                                  /* a partition (= CTL) */
#define GA_NFFT (2 * GA_B)
#define GA_NBIN (GA_B + 1)
#define GA_NPART ((GTR_CAB_N + GA_B - 1) / GA_B)
#define GA_TAIL (GTR_CAB_N + 4410)               /* samples after the last sound: the cabinet and 100 ms more */
_Static_assert(GA_B == CTL, "gtr_amp: a partition is a block");

typedef struct { float b0, b1, b2, a1, a2, z1, z2; } ga_bq_t;
static struct {
    int ready;
    float h[GA_TAPS];                            /* the oversampling low-pass */
    float up[GA_TAPS / GA_OS];                   /* the input's last samples (for the interpolation) */
    float dn[GA_TAPS];                           /* the oversampled stream's last samples (for the decimation) */
    int dpos;
    float lcut_x, lcut_y;                        /* the input's low cut (one pole) */
    int rig;                                     /* GA_RIG's: the guitar's own amp and cabinet */
    float a_lc, a_dc, k1, k2, tb1, tb2;          /* (the rig's: its filters' coefficients, its stages' offsets) */
    ga_bq_t push, stack, pres;
    float tz[2][2];                              /* the Tone's low-pass (after the preamp: the amp's treble) */
    float dc1_x, dc1_y, lp1, lp2;                /* between the stages (at the oversampled rate): the coupling's low cut,
                                                  * the two low-passes */
    float cr[GA_NBIN], ci[GA_NBIN];              /* (the FFT's twiddles) */
    float Hr[GTR_NCAB][GA_NPART][GA_NBIN], Hi[GTR_NCAB][GA_NPART][GA_NBIN];   /* the cabinets' partitions, in
                                                                                * frequency */
    float Xr[GA_NPART][GA_NBIN], Xi[GA_NPART][GA_NBIN];   /* the last inputs' spectra (a ring) */
    int xpos;
    float prev[GA_B];                            /* the block before (overlap-save) */
    uint32_t tail;                               /* samples left to ring after the last sound (0: resting) */
} ga;

/* each guitar's rig (Dylan, 20 November 2026: "they all sound identical"; through one rig at high gain the five
 * guitars' own tones were mostly lost, so each plays its own amp and cabinet, as real players' differ) */
typedef struct {
    const char *preset;                          /* the guitar (pt.c's LEAD_SND) */
    float lcut;                                  /* the input's low cut, Hz */
    float push_hz, push_q, push_db;              /* the boost in front */
    float g1, b1, couple, lp1;                   /* the first stage: gain, bias (0: symmetric), the coupling's low cut
                                                  * after it, its low-pass (Hz) */
    float g2, b2, lp2;                           /* the second */
    float low_hz, low_db, pres_hz, pres_q, pres_db;   /* the tone stack: the lows' shelf, the presence */
    float power;                                 /* the power amp's drive */
    float out;                                   /* out of the amp */
    int cab;                                     /* gtr_cab.h's */
} ga_rig_t;
static const ga_rig_t GA_RIG[] = {
    /* MetalGtr: a modern high-gain head, tight, the boost in front, into a Bogner 4x12 with Vintage 30s */
    {"MD EGTR METAL L", 110.0f, 800.0f, 0.9f, 5.0f, 40.0f, 0.25f, 700.0f, 7500.0f, 8.0f, 0.15f, 6000.0f,
     500.0f, -12.0f, 2800.0f, 0.8f, 10.0f, 1.4f, 0.7f, GTR_CAB_BOUTIQUE},
    /* Std Gtr: a cranked plexi, less preamp gain, the power amp working, fuller lows, into a Marshall 1960 */
    {"MD EGTR STD L", 70.0f, 1000.0f, 0.7f, 6.0f, 2.5f, 0.15f, 250.0f, 9000.0f, 1.5f, 0.05f, 6500.0f,
     250.0f, -6.0f, 2200.0f, 0.7f, 10.0f, 2.2f, 0.7f, GTR_CAB_STRAIGHT},
    /* Emily Gtr: a fuzz (symmetric, hard, woolly lows) into a Marshall with Greenbacks */
    {"MD EGTR EMILY L", 60.0f, 1000.0f, 0.7f, 0.0f, 120.0f, 0.0f, 150.0f, 6000.0f, 3.0f, 0.1f, 6000.0f,
     250.0f, -6.0f, 1800.0f, 0.9f, 7.0f, 1.6f, 0.7f, GTR_CAB_GREENBACK},
    /* Shiny Gtr: a class A chime, mid gain, more even harmonics and a sagging power amp, into an alnico 2x12 */
    {"MD EGTR SHINY L", 70.0f, 1500.0f, 0.8f, 5.0f, 2.5f, 0.3f, 300.0f, 10000.0f, 1.5f, 0.25f, 9000.0f,
     200.0f, -4.0f, 3000.0f, 0.7f, 10.0f, 2.5f, 0.7f, GTR_CAB_ALNICO},
    /* DI Gtr: a hot-rodded British head with a mid boost in front, tight and scooped, into a checkerboard 4x12 */
    {"MD EGTR DI L", 120.0f, 700.0f, 1.2f, 7.0f, 25.0f, 0.2f, 900.0f, 7000.0f, 5.0f, 0.2f, 6000.0f,
     600.0f, -14.0f, 2500.0f, 0.8f, 9.0f, 1.6f, 0.7f, GTR_CAB_CHECKER},
};
#define GA_NRIG ((int)(sizeof GA_RIG / sizeof GA_RIG[0]))

/* a radix-2 FFT in place, n = GA_NFFT (inv: the inverse, unscaled) */
static float ga_tw_r[GA_NFFT / 2], ga_tw_i[GA_NFFT / 2];
static void ga_fft(float *re, float *im, int inv)
{
    int i, j, k, len;
    for (i = 1, j = 0; i < GA_NFFT; i++) {
        int bit = GA_NFFT >> 1;
        for (; j & bit; bit >>= 1)
            j ^= bit;
        j ^= bit;
        if (i < j) {
            float t = re[i]; re[i] = re[j]; re[j] = t;
            t = im[i]; im[i] = im[j]; im[j] = t;
        }
    }
    for (len = 2; len <= GA_NFFT; len <<= 1) {
        const int half = len >> 1, step = GA_NFFT / len;
        for (i = 0; i < GA_NFFT; i += len)
            for (k = 0; k < half; k++) {
                const float wr = ga_tw_r[k * step], wi = inv ? -ga_tw_i[k * step] : ga_tw_i[k * step];
                const float xr = re[i + k + half] * wr - im[i + k + half] * wi;
                const float xi = re[i + k + half] * wi + im[i + k + half] * wr;
                re[i + k + half] = re[i + k] - xr, im[i + k + half] = im[i + k] - xi;
                re[i + k] += xr, im[i + k] += xi;
            }
    }
}

static void ga_bq_peak(ga_bq_t *q, float f, float qv, float db)      /* (RBJ's cookbook) */
{
    const float A = powf(10.0f, db / 40.0f), w = 6.28318531f * f / (float)FS, al = sinf(w) / (2.0f * qv);
    const float a0 = 1.0f + al / A;
    q->b0 = (1.0f + al * A) / a0, q->b1 = -2.0f * cosf(w) / a0, q->b2 = (1.0f - al * A) / a0;
    q->a1 = -2.0f * cosf(w) / a0, q->a2 = (1.0f - al / A) / a0;
}
static void ga_bq_lowshelf(ga_bq_t *q, float f, float db)
{
    const float A = powf(10.0f, db / 40.0f), w = 6.28318531f * f / (float)FS, cw = cosf(w);
    const float al = sinf(w) / 2.0f * sqrtf(2.0f), sa = 2.0f * sqrtf(A) * al;
    const float a0 = (A + 1.0f) + (A - 1.0f) * cw + sa;
    q->b0 = A * ((A + 1.0f) - (A - 1.0f) * cw + sa) / a0;
    q->b1 = 2.0f * A * ((A - 1.0f) - (A + 1.0f) * cw) / a0;
    q->b2 = A * ((A + 1.0f) - (A - 1.0f) * cw - sa) / a0;
    q->a1 = -2.0f * ((A - 1.0f) + (A + 1.0f) * cw) / a0;
    q->a2 = ((A + 1.0f) + (A - 1.0f) * cw - sa) / a0;
}
static inline float ga_bq(ga_bq_t *q, float x)
{
    const float y = q->b0 * x + q->z1;
    q->z1 = q->b1 * x - q->a1 * y + q->z2;
    q->z2 = q->b2 * x - q->a2 * y;
    return y;
}

static void ga_clear(void)                       /* the amp at rest: nothing held, nothing ringing */
{
    memset(ga.up, 0, sizeof ga.up);
    memset(ga.dn, 0, sizeof ga.dn);
    memset(ga.Xr, 0, sizeof ga.Xr);
    memset(ga.Xi, 0, sizeof ga.Xi);
    memset(ga.prev, 0, sizeof ga.prev);
    ga.dpos = ga.xpos = 0;
    ga.lcut_x = ga.lcut_y = ga.dc1_x = ga.dc1_y = ga.lp1 = ga.lp2 = 0.0f;
    ga.push.z1 = ga.push.z2 = ga.stack.z1 = ga.stack.z2 = ga.pres.z1 = ga.pres.z2 = 0.0f;
    memset(ga.tz, 0, sizeof ga.tz);
    ga.tail = 0;
}

static double ga_i0(double x)                    /* the Bessel function I0 (for the Kaiser window) */
{
    double sum = 1.0, term = 1.0;
    int k;
    for (k = 1; k < 30; k++) {
        term *= (x / (2.0 * k)) * (x / (2.0 * k));
        sum += term;
    }
    return sum;
}

static void ga_init(void)
{
    int i, p, c;
    const double fc = 18000.0 / (double)(FS * GA_OS);      /* the oversampling low-pass: 18 kHz, Kaiser (beta 8) */
    double sum = 0.0;
    for (i = 0; i < GA_NFFT / 2; i++)
        ga_tw_r[i] = cosf(6.28318531f * (float)i / GA_NFFT), ga_tw_i[i] = -sinf(6.28318531f * (float)i / GA_NFFT);
    for (i = 0; i < GA_TAPS; i++) {
        const double m = i - (GA_TAPS - 1) * 0.5, r = 2.0 * i / (GA_TAPS - 1) - 1.0;
        const double sinc = m == 0.0 ? 2.0 * fc : sin(6.283185307179586 * fc * m) / (3.141592653589793 * m);
        ga.h[i] = (float)(sinc * ga_i0(8.0 * sqrt(1.0 - r * r)) / ga_i0(8.0));
        sum += ga.h[i];
    }
    for (i = 0; i < GA_TAPS; i++)
        ga.h[i] = (float)(ga.h[i] / sum);
    for (c = 0; c < GTR_NCAB; c++)
        for (p = 0; p < GA_NPART; p++) {         /* each cabinet in frequency: each partition zero-padded to GA_NFFT */
            float re[GA_NFFT], im[GA_NFFT];
            for (i = 0; i < GA_NFFT; i++) {
                const int n = p * GA_B + i;
                re[i] = i < GA_B && n < GTR_CAB_N ? GTR_CAB[c][n] : 0.0f;
                im[i] = 0.0f;
            }
            ga_fft(re, im, 0);
            for (i = 0; i < GA_NBIN; i++)
                ga.Hr[c][p][i] = re[i], ga.Hi[c][p][i] = im[i];
        }
    ga.ready = 1;
}
/* the guitar's rig (its LEAD_SND preset; 0, the first, for any other), from rest */
static void ga_rig(const char *preset)
{
    const ga_rig_t *r;
    int k;
    if (!ga.ready)
        ga_init();
    for (k = GA_NRIG - 1; k > 0; k--) {
        const char *a = preset, *b = GA_RIG[k].preset;
        while (*a && *a == *b)
            a++, b++;
        if (*a == *b)
            break;
    }
    r = &GA_RIG[k];
    ga.rig = k;
    ga.a_lc = 1.0f / (1.0f + 6.28318531f * r->lcut / (float)FS);
    ga.a_dc = 1.0f / (1.0f + 6.28318531f * r->couple / (float)(FS * GA_OS));
    ga.k1 = 1.0f - expf(-6.28318531f * r->lp1 / (float)(FS * GA_OS));
    ga.k2 = 1.0f - expf(-6.28318531f * r->lp2 / (float)(FS * GA_OS));
    ga.tb1 = tanhf(r->b1), ga.tb2 = tanhf(r->b2);
    ga_bq_peak(&ga.push, r->push_hz, r->push_q, r->push_db);
    ga_bq_lowshelf(&ga.stack, r->low_hz, r->low_db);
    ga_bq_peak(&ga.pres, r->pres_hz, r->pres_q, r->pres_db);
    ga_clear();
}

/* one sample through the preamp (input, oversampling, the two stages, back down) */
static inline float ga_pre(float x)
{
    const ga_rig_t *r = &GA_RIG[ga.rig];
    const float a_lc = ga.a_lc, a_dc = ga.a_dc, k1 = ga.k1, k2 = ga.k2, tb = ga.tb1, tb2 = ga.tb2;
    float y, acc;
    int p, j;
    y = a_lc * (ga.lcut_y + x - ga.lcut_x);                    /* the low cut */
    ga.lcut_x = x, ga.lcut_y = y;
    y = ga_bq(&ga.push, y);
    for (j = GA_TAPS / GA_OS - 1; j > 0; j--)
        ga.up[j] = ga.up[j - 1];
    ga.up[0] = y;
    for (p = 0; p < GA_OS; p++) {                              /* up: each phase of the low-pass, then the stages */
        float u = 0.0f, s;
        for (j = 0; j < GA_TAPS / GA_OS; j++)
            u += ga.h[p + GA_OS * j] * ga.up[j];
        u *= (float)GA_OS;
        s = tanhf(r->g1 * u + r->b1) - tb;                     /* the first stage (biased: asymmetric) */
        {
            const float d = a_dc * (ga.dc1_y + s - ga.dc1_x);  /* (the coupling: its offset and lows taken away) */
            ga.dc1_x = s, ga.dc1_y = d;
            s = d;
        }
        ga.lp1 += k1 * (s - ga.lp1);
        s = tanhf(r->g2 * ga.lp1 + r->b2) - tb2;               /* the second */
        ga.lp2 += k2 * (s - ga.lp2);
        ga.dn[ga.dpos] = ga.lp2;
        ga.dpos = (ga.dpos + 1) % GA_TAPS;
    }
    acc = 0.0f;                                                /* down: the low-pass at the last of the four */
    for (j = 0; j < GA_TAPS; j++)
        acc += ga.h[j] * ga.dn[(ga.dpos - 1 - j + 2 * GA_TAPS) % GA_TAPS];
    return acc;
}

/* a block (GA_B samples) through the preamp, the tone stack, the Lead's Tone (fc Hz, 24 dB an octave, as
 * eng_model.c's on the string; 0: open), the loop's level (l0 at the block's start to l1 at its end: the track's
 * envelope) and the power amp, in place. (The Tone on the string alone moves the sound little through this much gain:
 * the clipping makes the highs again, as a guitar's own tone knob into a high-gain amp. After the preamp it is the
 * amp's treble, and works as it does on the other sounds) */
static void ga_amp(float *x, float l0, float l1, float fc)
{
    static const float TK[2] = {1.8477591f, 0.76536686f};   /* (a fourth-order Butterworth: its two 1/Q) */
    const float tg = fc > 0.0f ? tanf(3.14159265f * (fc < 0.45f * FS ? fc : 0.45f * FS) / (float)FS) : 0.0f;
    const float pw = GA_RIG[ga.rig].power;
    int i, q;
    for (i = 0; i < GA_B; i++) {
        float y = ga_bq(&ga.pres, ga_bq(&ga.stack, ga_pre(x[i])));
        if (tg > 0.0f)
            for (q = 0; q < 2; q++) {                /* TPT state-variable low-passes */
                const float hp = (y - (TK[q] + tg) * ga.tz[q][0] - ga.tz[q][1]) / (1.0f + tg * (tg + TK[q]));
                const float bp = tg * hp + ga.tz[q][0], lp = tg * bp + ga.tz[q][1];
                ga.tz[q][0] = tg * hp + bp;
                ga.tz[q][1] = tg * bp + lp;
                y = lp;
            }
        y *= l0 + (l1 - l0) * (float)(i + 1) / GA_B;
        x[i] = tanhf(pw * y) * (1.0f / pw);
    }
}

/* a block through the cabinet, in place: x convolved with GTR_CAB (this block and the GA_NPART - 1 before) */
static void ga_cab(float *x)
{
    float re[GA_NFFT], im[GA_NFFT], yr[GA_NBIN], yi[GA_NBIN];
    int i, p;
    for (i = 0; i < GA_B; i++) {                               /* this block and the one before */
        re[i] = ga.prev[i], re[i + GA_B] = x[i];
        im[i] = im[i + GA_B] = 0.0f;
        ga.prev[i] = x[i];
    }
    ga_fft(re, im, 0);
    ga.xpos = (ga.xpos + GA_NPART - 1) % GA_NPART;
    for (i = 0; i < GA_NBIN; i++)
        ga.Xr[ga.xpos][i] = re[i], ga.Xi[ga.xpos][i] = im[i], yr[i] = yi[i] = 0.0f;
    for (p = 0; p < GA_NPART; p++) {                           /* each partition against the input it is due */
        const int q = (ga.xpos + p) % GA_NPART;
        const float *hr = ga.Hr[GA_RIG[ga.rig].cab][p], *hi = ga.Hi[GA_RIG[ga.rig].cab][p], *xr = ga.Xr[q], *xi = ga.Xi[q];
        for (i = 0; i < GA_NBIN; i++) {
            yr[i] += xr[i] * hr[i] - xi[i] * hi[i];
            yi[i] += xr[i] * hi[i] + xi[i] * hr[i];
        }
    }
    for (i = 0; i < GA_NBIN; i++)
        re[i] = yr[i], im[i] = yi[i];
    for (i = GA_NBIN; i < GA_NFFT; i++)                        /* (a real signal's spectrum: the rest mirrors it) */
        re[i] = yr[GA_NFFT - i], im[i] = -yi[GA_NFFT - i];
    ga_fft(re, im, 1);
    for (i = 0; i < GA_B; i++)                                 /* overlap-save: the second half is this block's */
        x[i] = re[i + GA_B] * (1.0f / GA_NFFT);
}

/* a block (GA_B samples) through the amp and cabinet, in place; live: the guitar sounded in it; l0, l1: the loop's
 * level over it (the track's envelope, 0..1); fc: the Lead's Tone (Hz; 0 open). Returns 1 while anything sounds (the guitar, or the amp's and cabinet's
 * tail); 0: silent, the amp at rest */
volatile int ga_off;                             /* (the tests: 1 plays the guitars straight, as any other model:
                                                  * pt.c and voice.c pass them by) */
static int ga_block(float *x, int live, float l0, float l1, float fc)
{
    int i;
    if (!ga.ready)
        ga_rig(GA_RIG[0].preset);
    if (live)
        ga.tail = GA_TAIL;
    else if (!ga.tail)
        return 0;
    else
        ga.tail = ga.tail > GA_B ? ga.tail - GA_B : 0;
    ga_amp(x, l0, l1, fc);
    ga_cab(x);
    for (i = 0; i < GA_B; i++)
        x[i] *= GA_RIG[ga.rig].out;
    if (!live && !ga.tail) {
        ga_clear();
        return 0;
    }
    return 1;
}
