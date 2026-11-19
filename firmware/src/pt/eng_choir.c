/* SPDX-License-Identifier: GPL-3.0-only */
/* CHOIR (NightClaw PC only, EN_DESKTOP; 19 November 2026): the Singers, a wordless choir singing "oo" and "ah".
 * Our own small vocal tract, after the textbook source-filter voice (G. Fant, "Acoustic Theory of Speech Production",
 * 1960; D. H. Klatt, JASA 67, 1980) and J. Sundberg's work on the singing voice ("The Science of the Singing Voice",
 * 1987: the singer's formant, F1 tuned above a high note). CHIMERA (github.com/jamesondh/chimera-vocal-synth) was the
 * prompt for the idea; it has no licence, so nothing of its code is here. Each note is a section of three singers:
 *   source   a glottal flow pulse a period at a time (Rosenberg 1971: a raised-cosine opening, a quarter-cosine
 *            closing, then closed), its closing corner band-limited (a two-point polyBLAMP, Esqueda et al. 2016);
 *            breath noise, stronger while the glottis is open; a one-pole tilt. A harder note (its velocity, the
 *            Lead's key) is brighter: the folds close sooner and faster, less tilt, more ring
 *   tract    five resonators in cascade (Klatt's: y = a x + b y1 + c y2, unity at DC), F1..F5 of a sung vowel: the
 *            bass's, tenor's, alto's or soprano's table by the note's register (between two by the note), between
 *            "oo" and "ah" by the vowel; F1 never under 1.08 x the note (sung high, the mouth opens to it)
 *   ring     the singer's formant: a small resonance about 2.9 kHz beside the tract, more on "ah" than on "oo"
 *   lips     the radiation, a first difference
 *   singers  three a note, a few cents apart, each with its own vibrato (about 5.0, 5.35 and 5.7 Hz, coming in after
 *            0.45 s), slow drift and tract size (2.5 % apart); a fresh note scoops up into its pitch. They stand
 *            left, middle and right (a quarter of the way out, as in the audition): the engine's sum is the middle
 *            (mono, as every engine's), and cv_side[part] the left less the right, which pt_render_st hands to amb.c;
 *            summed to mono the three are as before
 * The vowel (pt_desktop_vowel): the Drone's Colour and the Lead's Tone, each moved by its Movement, glide it from "oo"
 * (an octave darker than the knob's middle) to "ah" (an octave brighter), eased over about 80 ms; the preset's VOWEL
 * moves it too. The vowel is the knob's whole work on the Singers: no low-pass after (amb.c leaves the Drone's
 * Colour filter out for them; Dylan, 19 November 2026, after the first build: "the warm tones from the example you
 * sent me are not present, it doesn't have half the presence": a low-pass on top of 'oo' took the ring away). The
 * Lead's Vibrato knob scales the vibrato (40: as designed), its Glide is the glide from note to note (legato), its key
 * velocity how hard. The track's ADSR, velocity, pitch bend and level come from voice.c as for every engine.
 * The formant tables are the sung vowels of the Csound manual's formant table (bass, tenor, alto and soprano "a" and
 * "u"), the usual published values. State: cv_vs[part][voice], floats; its random numbers its own (no shared state
 * with the other engines). */

#define CV_NS 3                              /* singers a note */
#define CV_NF 5                              /* formants */
#define CV_NH 96                             /* harmonics the level reckons with */
#define CV_REF 0.40f                         /* the level it is held at (the power's square root) */
#define CV_SIDE 0.199f                       /* a singer a quarter out: (cos - sin) / (cos + sin) of 5/32 of a turn */
typedef struct {
    float ph, vph, vhz, drift, dv, tilt, prev, y1[CV_NF], y2[CV_NF], r1, r2;
    float det, fsc;                          /* its cents from the note, its tract's size */
} cv_singer_t;
typedef struct {
    float f, t, vowel, scoop;                /* the pitch now (Hz, glided), seconds since the note began, the vowel heard
                                              * (0 'oo' .. 1 'ah'), the onset scoop (cents, decaying) */
    float gk[CV_NH], gcf, gain;              /* the source's harmonics' mean squares (at its closing share gcf), the level */
    uint32_t rng;
    cv_singer_t s[CV_NS];
} cv_voice_t;
static cv_voice_t cv_vs[NPART][NVOICE];
static int32_t cv_side[NPART][CTL];          /* each part's left less right this block (pt.c pt_render_st) */
static uint32_t cv_seed = 0x9E3779B9u;
static float cv_x_vowel[NPART] = {-1.0f, -1.0f, -1.0f, -1.0f, -1.0f};   /* pt_desktop_vowel's (-1: none set: "oo-ah") */
#ifdef EN_HOST
volatile float cv_heard[NPART];              /* (a test's: the vowel last heard on each part) */
#endif
void pt_desktop_vowel(int layer, float oct)
{
    if ((unsigned)layer >= NPART)
        return;
    oct = 0.5f + 0.5f * oct;
    cv_x_vowel[layer] = oct < 0.0f ? 0.0f : oct > 1.0f ? 1.0f : oct;
}

static float cv_rand(uint32_t *r)            /* -1 .. 1 */
{
    *r = *r * 1664525u + 1013904223u;
    return (float)(int32_t)*r * (1.0f / 2147483648.0f);
}

/* the sung vowels (Hz): {F1..F5}, {B1..B5}, for 'oo' and 'ah', by voice: bass, tenor, alto, soprano */
static const float CV_F[4][2][2][CV_NF] = {
    {{{350, 600, 2400, 2675, 2950}, {40, 80, 100, 120, 120}}, {{600, 1040, 2250, 2450, 2750}, {60, 70, 110, 120, 130}}},
    {{{350, 600, 2700, 2900, 3300}, {40, 60, 100, 120, 120}}, {{650, 1080, 2650, 2900, 3250}, {80, 90, 120, 130, 140}}},
    {{{350, 600, 2700, 3800, 4950}, {50, 60, 170, 180, 200}}, {{800, 1150, 2800, 3500, 4950}, {80, 90, 120, 130, 140}}},
    {{{325, 700, 2700, 3800, 4950}, {50, 60, 170, 180, 200}}, {{800, 1150, 2900, 3900, 4950}, {80, 90, 120, 130, 140}}},
};
static const float CV_TYPE_NOTE[4] = {40.0f, 52.0f, 62.0f, 72.0f};   /* where each voice's table is all of it (MIDI) */

/* a singer's tract this block: the five resonators (Klatt's, unity at DC) and the ring beside them, from the voices'
 * tables by register (w), the vowel (vt), its size, the note (F1 over it), the ring's amount */
typedef struct { float a[CV_NF], b[CV_NF], c[CV_NF], as, bs, cs; } cv_tract_t;
static void cv_tract(cv_tract_t *z, const float *w, float vt, float size, float f0, float ring)
{
    int k, ty;
    float rs;
    for (k = 0; k < CV_NF; k++) {
        float F = 0.0f, B = 0.0f, r;
        for (ty = 0; ty < 4; ty++)
            if (w[ty] > 0.0f) {
                F += w[ty] * (CV_F[ty][0][0][k] + (CV_F[ty][1][0][k] - CV_F[ty][0][0][k]) * vt);
                B += w[ty] * (CV_F[ty][0][1][k] + (CV_F[ty][1][1][k] - CV_F[ty][0][1][k]) * vt);
            }
        F *= size;
        if (k == 0 && F < f0 * 1.08f) {              /* sung high: F1 follows the note, at the same Q (no boom on the
                                                      * fundamental) */
            B *= f0 * 1.08f / F;
            F = f0 * 1.08f;
        }
        F = fminf(F, (float)FS * 0.45f);
        r = expf(-3.14159265f * B / (float)FS);
        z->b[k] = 2.0f * r * cosf(6.28318531f * F / (float)FS);
        z->c[k] = -r * r;
        z->a[k] = 1.0f - z->b[k] - z->c[k];
    }
    rs = expf(-3.14159265f * 380.0f / (float)FS);      /* the ring, 2.9 kHz x its size, 380 Hz wide */
    z->bs = 2.0f * rs * cosf(6.28318531f * fminf(2900.0f * size, (float)FS * 0.45f) / (float)FS);
    z->cs = -rs * rs;
    z->as = (1.0f - rs) * ring;
}

/* the source at phase ph (one period 0..1, the step dph a sample): the glottal flow pulse (its opening a raised cosine
 * over 1 - cf of the open phase oq, its closing a quarter cosine), the closing's corner band-limited by a two-point
 * polyBLAMP (blamp 0: the naive pulse, for a test); D the slope the closing leaves */
static inline float cv_pulse(float ph, float dph, float oq, float cf, float D, int blamp)
{
    float e = 0.0f, tt;
    if (ph < oq) {
        const float u = ph / oq;
        e = u < 1.0f - cf ? 0.5f * (1.0f - cosf(3.14159265f * u / (1.0f - cf))) : cosf(1.5707963f * (u - (1.0f - cf)) / cf);
    }
    if (!blamp)
        return e;
    tt = ph - oq;
    if (tt < 0.0f)
        tt += 1.0f;
    if (tt < dph) {
        const float q = tt / dph - 1.0f;
        e += D * dph * (-q * q * q * (1.0f / 3.0f));
    } else if (tt > 1.0f - dph) {
        const float q = (tt - 1.0f) / dph + 1.0f;
        e += D * dph * (q * q * q * (1.0f / 3.0f));
    }
    return e;
}
#ifdef EN_HOST
void cv_source(float f0, float oq, float cf, int blamp, float *out, int n)   /* (a test's: the source alone) */
{
    const float dph = f0 / (float)FS, D = 1.5707963f / (cf * oq);
    float ph = 0.0f;
    int i;
    for (i = 0; i < n; i++) {
        out[i] = cv_pulse(ph, dph, oq, cf, D, blamp);
        ph += dph;
        if (ph >= 1.0f)
            ph -= 1.0f;
    }
}
#endif

/* the source's harmonics (one period of the pulse, its closing share cf, open quotient oq): each one's mean square */
static void cv_harmonics(float *gk, float oq, float cf)
{
    enum { NP = 512 };
    float x[NP];
    int i, h;
    for (i = 0; i < NP; i++)
        x[i] = cv_pulse((float)i / NP, 0.0f, oq, cf, 0.0f, 0);
    for (h = 0; h < CV_NH; h++) {
        float re = 0.0f, im = 0.0f;
        for (i = 0; i < NP; i++) {
            const float a = 6.28318531f * (float)(h + 1) * (float)i / NP;
            re += x[i] * cosf(a), im -= x[i] * sinf(a);
        }
        gk[h] = 2.0f * (re * re + im * im) / ((float)NP * NP);
    }
}

/* the voice's power gain at w (radians a sample): the tilt (one-pole), the tract and the ring beside it, the lips */
static float cv_resp2(const cv_tract_t *z, float w, float tilt)
{
    const float c1 = cosf(w), s1 = sinf(w), c2 = cosf(2.0f * w), s2 = sinf(2.0f * w);
    float hr = 1.0f, hi = 0.0f, dr, di, m, rr, ri;
    int k;
    for (k = 0; k < CV_NF; k++) {                    /* a / (1 - b e^-jw - c e^-2jw) */
        float nr, ni;
        dr = 1.0f - z->b[k] * c1 - z->c[k] * c2;
        di = z->b[k] * s1 + z->c[k] * s2;
        m = z->a[k] / (dr * dr + di * di);
        nr = (hr * dr + hi * di) * m;
        ni = (hi * dr - hr * di) * m;
        hr = nr, hi = ni;
    }
    dr = 1.0f - z->bs * c1 - z->cs * c2;
    di = z->bs * s1 + z->cs * s2;
    m = z->as / (dr * dr + di * di);
    rr = hr + dr * m, ri = hi - di * m;
    dr = 1.0f - (1.0f - tilt) * c1;
    di = (1.0f - tilt) * s1;
    return (rr * rr + ri * ri) * tilt * tilt / (dr * dr + di * di) * (2.0f - 2.0f * c1);
}

/* the mean square the voice puts out: its harmonics at f0 (Hz), each through cv_resp2, and the breath (noise of mean
 * square nms, flat), so the level can be held whatever the note, the vowel and the breath (the lips lift a high
 * note's harmonics, the tract passes more of 'ah' than of 'oo', a low note's harmonics crowd under the formants) */
static float cv_power(const cv_tract_t *z, const float *gk, float f0, float tilt, float nms)
{
    float pw = 0.0f;
    int h;
    for (h = 0; h < CV_NH; h++) {
        const float w = 6.28318531f * f0 * (float)(h + 1) / (float)FS;
        if (w > 3.14159265f * 0.9f)
            break;
        pw += gk[h] * cv_resp2(z, w, tilt);
    }
    if (nms > 0.0f) {                                /* (the noise: its mean over the band, 48 points) */
        float a = 0.0f;
        for (h = 0; h < 48; h++)
            a += cv_resp2(z, 3.14159265f * ((float)h + 0.5f) / 48.0f, tilt);
        pw += nms * a / 48.0f;
    }
    return pw;
}

static void cv_note_on(track_t *t, voice_t *v)
{
    const uint32_t part = (uint32_t)(t - trk) % NPART, vi = (uint32_t)(v - t->v) % NVOICE;
    cv_voice_t *s = &cv_vs[part][vi];
    const int16_t *p = t->p;
    int j;
    if (v->env || v->env_out)                /* sounding (a retrigger): its singers go on, no scoop, no click */
        return;
    memset(s, 0, sizeof *s);
    cv_seed = cv_seed * 747796405u + 2891336453u + (uint32_t)v->note * 2654435761u;
    s->rng = cv_seed ^ (part << 24) ^ (vi << 16);
    s->vowel = -1.0f;                        /* (taken as it is at the first block) */
    s->scoop = -35.0f * (float)p[P_E6] / 64.0f;
    for (j = 0; j < CV_NS; j++) {
        cv_singer_t *g = &s->s[j];
        g->det = ((float)j - 1.0f) * 7.0f * (float)p[P_E2] / 64.0f + 2.0f * cv_rand(&s->rng);
        g->fsc = 1.0f + 0.025f * ((float)j - 1.0f);
        g->ph = 0.5f + 0.3f * cv_rand(&s->rng);   /* (in the closed part: the first opening from rest) */
        if (g->ph < 0.61f)
            g->ph = 0.61f;
        g->vph = 3.14159265f * (1.0f + cv_rand(&s->rng));
        g->vhz = 5.0f + 0.35f * (float)j;
    }
}

static void cv_render(track_t *t, voice_t *v, int32_t *out, uint32_t n, const vmod_t *m)
{
    const uint32_t part = (uint32_t)(t - trk) % NPART, vi = (uint32_t)(v - t->v) % NVOICE;
    cv_voice_t *s = &cv_vs[part][vi];
    const int16_t *p = t->p;
    const float dt = (float)n / (float)FS, ftarget = (float)m->inc * ((float)FS / 4294967296.0f);
    float acc[CTL], sd[CTL], vt, w[4], vel, oq, cf, tilt, breath, vib, ring, gain, vtarget, note, size;
    uint32_t i;
    int j, k;
    if (n > CTL)
        return;
    /* the pitch: glided as the modelled Lead's (its Glide knob; 0: at once) */
    if (s->f <= 0.0f || md_x_glide[part] <= 0.0f)
        s->f = ftarget;
    else
        s->f += (ftarget - s->f) * (1.0f - expf(-dt / (md_x_glide[part] * 0.001f)));
    note = 69.0f + 12.0f * log2f(fmaxf(s->f, 20.0f) / 440.0f);
    /* the vowel: the knob's (or 'oo-ah' when none), the preset's VOWEL, eased */
    vtarget = (cv_x_vowel[part] < 0.0f ? 0.5f : cv_x_vowel[part]) + ((float)p[P_E0] - 64.0f) / 64.0f;
    vtarget = fminf(fmaxf(vtarget, 0.0f), 1.0f);
    if (s->vowel < 0.0f)
        s->vowel = vtarget;
    else
        s->vowel += (vtarget - s->vowel) * (1.0f - expf(-dt / 0.08f));
    vt = s->vowel;
#ifdef EN_HOST
    cv_heard[part] = vt;
#endif
    /* the voice by register: between two tables by the note */
    for (k = 0; k < 4; k++)
        w[k] = 0.0f;
    if (note <= CV_TYPE_NOTE[0])
        w[0] = 1.0f;
    else if (note >= CV_TYPE_NOTE[3])
        w[3] = 1.0f;
    else
        for (k = 0; k < 3; k++)
            if (note < CV_TYPE_NOTE[k + 1]) {
                const float x = (note - CV_TYPE_NOTE[k]) / (CV_TYPE_NOTE[k + 1] - CV_TYPE_NOTE[k]);
                w[k] = 1.0f - x, w[k + 1] = x;
                break;
            }
    /* how hard: the note's velocity and the Lead's key; harder, brighter */
    vel = fminf((float)v->vel / 127.0f * md_x_vel[part], 1.0f);
    /* (at a usual velocity, ~90, the audition's voice: closing 0.28, open 0.6, tilt 0.8, the ring 0.6 + 2.2 x the
     * vowel; its breath halved, Dylan: "very breathy") */
    cf = 0.36f - 0.11f * vel;                    /* the closing's share of the open phase */
    oq = 0.68f - 0.11f * vel;                    /* the open quotient: a harder note's folds close sooner */
    tilt = 0.55f + 0.35f * vel;                  /* the tilt's one-pole: softer, darker */
    breath = (float)p[P_E1] / 64.0f * 0.06f;
    ring = (float)p[P_E4] / 64.0f * (0.6f + 2.2f * vt) * (0.6f + 0.55f * vel);   /* (a harder note rings more) */
    {   /* the vibrato's depth (cents): the preset's, x the Lead's knob / 40; in after 0.45 s, over 0.9 s */
        float d = 32.0f * (float)p[P_E3] / 64.0f, vk = md_x_vib[part];
        if (vk >= 0.0f)
            d *= vk / 40.0f;
        vib = d * fminf(fmaxf((s->t - 0.45f) / 0.9f, 0.0f), 1.0f);
    }
    size = 1.0f + ((float)p[P_E5] - 64.0f) * (0.3f / 64.0f);
    {   /* the level: held whatever the note, the vowel and how hard (the power the tract puts out, reckoned at the
         * note without vibrato, the middle singer's size), eased; then the three singers' sum */
        cv_tract_t z;
        float pw, gt;
        if (fabsf(cf - s->gcf) > 0.004f) {   /* (cf and oq both follow vel) */
            cv_harmonics(s->gk, oq, cf);
            s->gcf = cf;
        }
        cv_tract(&z, w, vt, size, s->f, ring);
        pw = cv_power(&z, s->gk, s->f, tilt, breath * breath * (1.0f / 3.0f) * (oq + (1.0f - oq) * 0.09f));
        gt = CV_REF / sqrtf(pw > 1e-12f ? pw : 1e-12f);
        s->gain = s->gain > 0.0f ? s->gain + (gt - s->gain) * (1.0f - expf(-dt / 0.03f)) : gt;
        gain = s->gain * (1.0f / CV_NS);
    }
    for (i = 0; i < n; i++)
        acc[i] = sd[i] = 0.0f;
    for (j = 0; j < CV_NS; j++) {
        const float side = j == 0 ? 1.0f : j == CV_NS - 1 ? -1.0f : 0.0f;   /* (left, middle, right) */
        cv_singer_t *g = &s->s[j];
        cv_tract_t tr;
        float f0, dph, cents, D;
        float ph = g->ph, tl = g->tilt, pv = g->prev, r1 = g->r1, r2 = g->r2;
        /* its pitch this block: the note, its own cents, vibrato, drift, the scoop */
        g->vph += 6.28318531f * g->vhz * dt;
        if (g->vph > 6.28318531f) {
            g->vph -= 6.28318531f;
            g->vhz = (5.0f + 0.35f * (float)j) * (1.0f + 0.04f * cv_rand(&s->rng));
        }
        {
            const float a2 = 1.0f - expf(-dt * 6.28318531f * 0.25f);   /* (the drift: a slow wander, 0.25 Hz) */
            g->dv += (cv_rand(&s->rng) * 2.2f - g->dv) * a2;
            g->drift += (g->dv - g->drift) * a2;
        }
        cents = g->det + vib * sinf(g->vph) + 6.0f * g->drift * (float)p[P_E7] / 64.0f + s->scoop;
        f0 = s->f * powf(2.0f, cents * (1.0f / 1200.0f));
        dph = f0 * (1.0f / (float)FS);
        if (dph > 0.45f)
            dph = 0.45f;
        cv_tract(&tr, w, vt, size * g->fsc, f0, ring);
        D = 1.5707963f / (cf * oq);                 /* the slope the closing leaves (per period) */
        for (i = 0; i < n; i++) {
            float e = cv_pulse(ph, dph, oq, cf, D, 1), x, y;
            if (breath > 0.0f)
                e += breath * cv_rand(&s->rng) * (ph < oq ? 1.0f : 0.3f);
            tl += (e - tl) * tilt;
            x = tl;
            for (k = 0; k < CV_NF; k++) {
                y = tr.a[k] * x + tr.b[k] * g->y1[k] + tr.c[k] * g->y2[k];
                g->y2[k] = g->y1[k];
                g->y1[k] = y;
                x = y;
            }
            y = tr.as * tl + tr.bs * r1 + tr.cs * r2;   /* the ring beside the tract */
            r2 = r1;
            r1 = y;
            x += y;
            acc[i] += x - pv;                       /* the lips */
            sd[i] += side * (x - pv);
            pv = x;
            ph += dph;
            if (ph >= 1.0f)
                ph -= 1.0f;
        }
        g->ph = ph, g->tilt = tl, g->prev = pv, g->r1 = r1, g->r2 = r2;
    }
    s->t += dt;
    s->scoop *= expf(-dt / 0.08f);
    for (i = 0; i < n; i++) {
        float y = acc[i] * gain * 20000.0f;
        y = fminf(fmaxf(y, -2000000.0f), 2000000.0f);
        out[i] += voice_amp(soft_knee((int32_t)y, 26000), m, i) << 1;
        /* the side: a singer a quarter of the way out (constant power, as the audition's pan) is 0.199 of its middle
         * in the side; under the knee (the side is small) */
        y = sd[i] * gain * (20000.0f * CV_SIDE);
        y = fminf(fmaxf(y, -26000.0f), 26000.0f);
        cv_side[part][i] += voice_amp((int32_t)y, m, i) << 1;
    }
}

static void cv_block(track_t *t)             /* (before the part's voices: its side from silence) */
{
    memset(cv_side[(uint32_t)(t - trk) % NPART], 0, sizeof cv_side[0]);
}

static const preset_t CHOIR_PRESETS[] = {
    /* name, {VOWEL, BRTH, SPRD, VIB | RING, SIZE, SCOOP, DRIFT}, {A D S R}, fenv, mono, fx, pat. Started dark and
     * quiet, as the audition Dylan heard (19 November 2026: "especially the chorus and deeper versions"). The Drone's:
     * a section holding chords, a slow swell. The Lead's (mono, legato): the same section singing the line */
    {"SINGERS", {64, 64, 64, 64, 64, 64, 64, 64}, {60, 90, 127, 90}, 0, 0, FX(0, 0, 10, 110), PAT(17)},
    {"SINGERS LEAD", {64, 64, 64, 64, 64, 64, 64, 64}, {20, 90, 127, 60}, 0, 1, FX(0, 0, 15, 95), PAT(4)},
};

static const engine_t ENG_CHOIR = {
    .name = "CHOIR",
    .page_title = {"VOICE", "SECTION"},
    .edit = {
        {"VOWEL", F_INT, 0, 127, 64, 0, 0},
        {"BRTH", F_PCT, 0, 127, 64, 0, 0},
        {"SPRD", F_INT, 0, 127, 64, 0, 0},
        {"VIB", F_PCT, 0, 127, 64, 0, 0},
        {"RING", F_PCT, 0, 127, 64, 0, 0},
        {"SIZE", F_INT, 0, 127, 64, 0, 0},
        {"SCOOP", F_PCT, 0, 127, 64, 0, 0},
        {"DRIFT", F_PCT, 0, 127, 64, 0, 0},
    },
    .presets = CHOIR_PRESETS,
    .npresets = NELEM(CHOIR_PRESETS),
    .fil_page = -1,
    .note_on = cv_note_on,
    .render = cv_render,
    .block = cv_block,
    .color = 0x8410,
    .macro = {P_E0, P_E1, P_E3, P_E4},
};
