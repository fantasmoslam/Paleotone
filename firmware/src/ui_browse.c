/* SPDX-License-Identifier: GPL-3.0-only */
/* PALEOTONE (FM-1): the sound browser. A PRESETS turn opens it over any page (but NOTES, where PRESETS zooms); the
 * turn that opens it changes nothing. Then:
 *   PRESETS (and KNOB 1)  the next / previous sound, loaded as soon as it is reached (the PRESETS list, ui.c)
 *   SELECT                the first sound of the next / previous type
 *   ALGORITHM             the track it fills (as on every page)
 *   KNOB 4                right adds the sound to the favourites, left takes it out (as the PRESETS page's)
 * The screen: the six tracks across the top (the one it fills lit), the types down the left with how many sounds each
 * has, the type's sounds on the right, the track and its sound at the bottom. The drum track: its kits (KITS, USER).
 * SETS, the first type: a whole band (paleo_sets.h, tools/gen_sets.py): four bars on all six tracks, their sounds, the
 * kit and the tempo. Reaching one loads nothing; KNOB 4 right arms it, right again within BRW_ARM_MS loads it over
 * the working pattern (every track's sound and notes: unsaved work there is gone).
 * It closes BRW_MS after the last touch, on HOME (eaten) or on any other button (which then does what it does; PLAY
 * plays and keeps it open). Main loop only: ui_input (brw_input, brw_open) and ui_draw (brw_draw). */
#define BRW_MS 4000u
#define BRW_NRUN 16u
#define BRW_Y0 30                                  /* the lists: rows 30 .. BRW_Y1 */
#define BRW_Y1 184
#define BRW_RH 22                                  /* a sound's row */
#define BRW_KH 17                                  /* a type's row */
#define BRW_LX 76                                  /* the types' column: 0 .. BRW_LX - 2 */
#define BRW_ARM_MS 3000u
typedef struct { uint16_t first, len; const char *name; } brw_run_t;
typedef struct {
    const char *name;
    uint8_t bpm, kit, snd[NPART], lvl[NPART];      /* the tempo, the drum kit, tracks 1..5's PRESETS list entries and
                                                     * levels (LVL: tools/gen_sets.py balances them) */
    const uint8_t (*ev)[5];                        /* the notes: track, step, length (steps), note, velocity */
    const uint8_t (*dr)[3];                        /* the drum hits: step, lane, level (LV_*) */
    uint16_t nev, ndr;
} pset_t;
#include "paleo_sets.h"
UI_SMALL static int on_notes_page(void);           /* (ui_input.c) */
static const char *const BRW_KIND[] = {"BASS", "KEYS", "ORGAN", "PAD", "LEAD", "PLUCK", "DRUM", "FX", "SAUR", "ROAR"};
_Static_assert(sizeof BRW_KIND / sizeof BRW_KIND[0] == sizeof BANK_KIND / sizeof BANK_KIND[0], "a name per kind");
static uint8_t brw_on, brw_sel, brw_in_sets, brw_set, brw_arm;
static uint32_t brw_t, brw_frame, brw_arm_t;

/* the list's runs of one type, in the list's order: the favourites, each kind, the user presets (the drum track: the
 * kits, then its user kits); returns how many, *total the entries */
#define BRW_S0 NPSETS                              /* the browser's entries: the sets, then the PRESETS list (or the kits) */
UI_SMALL static uint32_t brw_runs(brw_run_t *r, uint32_t *total)
{
    uint32_t b[FAV_N], nf, n = 1, i, j, nu;
    r[0].first = 0;
    r[0].len = NPSETS;
    r[0].name = "SETS";
    if (is_drum(TSEL)) {
        r[1].first = BRW_S0;
        r[1].len = DRUM_USR;
        r[1].name = "KITS";
        r[2].first = BRW_S0 + DRUM_USR;
        r[2].len = DRUM_KITS - DRUM_USR;
        r[2].name = "USER";
        *total = BRW_S0 + DRUM_KITS;
        return 3;
    }
    if (!bank_ready)
        bank_resolve();
    nf = fav_list(b);
    if (nf) {
        r[n].first = BRW_S0;
        r[n].len = (uint16_t)nf;
        r[n++].name = "FAV";
    }
    for (i = 0; i < NBANK && n < BRW_NRUN - 1u; i = j) {
        for (j = i; j < NBANK && BANK[j].kind == BANK[i].kind; j++)
            ;
        r[n].first = (uint16_t)(BRW_S0 + nf + i);
        r[n].len = (uint16_t)(j - i);
        r[n++].name = BRW_KIND[BANK[i].kind % (sizeof BRW_KIND / sizeof BRW_KIND[0])];
    }
    nu = up_count();
    if (nu) {
        r[n].first = (uint16_t)(BRW_S0 + nf + NBANK);
        r[n].len = (uint16_t)nu;
        r[n++].name = "USER";
    }
    *total = BRW_S0 + nf + NBANK + nu;
    return n;
}
UI_SMALL static uint32_t brw_cur(void)            /* the entry shown: the set picked, else what the track plays */
{
    uint32_t total;
    if (brw_in_sets)
        return brw_set;
    return BRW_S0 + (is_drum(TSEL) ? drum_kit() : preset_pos(&total));
}
UI_SMALL static uint32_t brw_run_of(const brw_run_t *r, uint32_t nr, uint32_t n)
{
    uint32_t i;
    for (i = 0; i < nr; i++)
        if (n >= r[i].first && n < (uint32_t)r[i].first + r[i].len)
            return i;
    return 0;
}
UI_SMALL static void brw_name(uint32_t n, char *b)  /* entry n's name (13 bytes) */
{
    uint32_t k, e;
    if (n < BRW_S0) {
        str_cpy(b, PSETS[n].name, 13);
        return;
    }
    n -= BRW_S0;
    if (is_drum(TSEL)) {
        str_cpy(b, DRUM_KIT_NAMES[n % DRUM_KITS], 13);
        return;
    }
    e = preset_at(n, &k);
    if (e == NENGINES)
        up_name(k, b);
    else
        str_cpy(b, ENGINES[e]->presets[k].name, 13);
}
UI_SMALL static void brw_go(uint32_t n)           /* entry n onto the selected track (a set: picked, not loaded) */
{
    brw_arm = 0;
    brw_in_sets = (uint8_t)(n < BRW_S0);
    ui.force = 1;
    if (brw_in_sets) {
        brw_set = (uint8_t)n;
        return;
    }
    n -= BRW_S0;
    if (is_drum(TSEL))
        TDRUM->p[P_E0] = (int16_t)clamp((int32_t)n, 0, DRUM_KITS - 1);
    else
        preset_go(n);
    ui.force = 1;
}

UI_SMALL static int brw_shown(void)
{
    return brw_on && fm1_ms - brw_t < BRW_MS && !ui.menu && ui.layer == LY_PLAY && !ui.hold_kind && !rec_wait &&
           !ft_on && !on_notes_page();
}
UI_SMALL static void brw_open(void)
{
    brw_on = 1;
    brw_in_sets = 0;
    brw_arm = 0;
    brw_t = fm1_ms;
    brw_sel = song.sel;
    ui.force = 1;
}
UI_SMALL static void brw_close(void) { brw_on = 0; }

/* set k over the working pattern: every track's sound, four bars of 1/16, the kit, the tempo (as TOOLS > DEMO's
 * sections: ui_input.c demo_fill) */
UI_SMALL static void pset_load(uint32_t k)
{
    const pset_t *ps = &PSETS[k % NPSETS];
    uint32_t i, j;
    for (i = 0; i < NPART; i++) {
        preset_go_to(&trk[i], ps->snd[i]);           /* (the engine switch fades the old sound out) */
        trk[i].p[P_LEVEL] = ps->lvl[i];
    }
    fm1_irq_off();
    for (i = 0; i < NTRK; i++) {
        steps_clear(&trk[i]);
        trk[i].p[P_SLEN] = 64;
        trk[i].p[P_SDIV] = 2;                          /* 1/16 */
    }
    for (i = 0; i < ps->nev; i++) {
        const uint8_t *e = ps->ev[i];
        track_t *t = &trk[e[0] % NPART];
        step_t *st = &t->step[e[1] % NSTEP];
        if (st->time != ST_NOTE || st->n >= 4u) {
            memset(st, 0, sizeof *st);
            st->time = ST_NOTE;
        }
        st->note[st->n++] = e[3];
        st->vel = e[4];
        for (j = 1; j < e[2] && e[1] + j < 64u; j++)
            if (t->step[e[1] + j].time == ST_REST)
                t->step[e[1] + j].time = ST_TIE;
    }
    for (i = 0; i < ps->ndr; i++) {
        const uint8_t *h = ps->dr[i];
        dstep_t *d = &TDRUM->dstep[h[0] % NSTEP];
        uint32_t lane = h[1] % DRUM_LANES;
        d->on[lane >> 3] |= (uint8_t)(1u << (lane & 7u));
        d->lvl[lane >> 2] = (uint8_t)((d->lvl[lane >> 2] & ~(3u << ((lane & 3u) * 2u))) | (h[2] & 3u) << ((lane & 3u) * 2u));
    }
    TDRUM->p[P_E0] = (int16_t)(ps->kit % DRUM_KITS);
    song.g[G_BPM] = (int16_t)clamp(ps->bpm, GP[G_BPM].min, GP[G_BPM].max);
    song.g[G_SWING] = 0;
    fm1_irq_on();
    sync_reload = 1;
    ui.force = 1;
}

/* the browser's input, before the page's (ui_input): its knobs taken, another button closes it; HOME tapped
 * (home_tap) closes it and returns 1: the tap is eaten */
UI_SMALL static int brw_input(uint32_t *pressed, int home_tap)
{
    brw_run_t r[BRW_NRUN];
    uint32_t nr, total, cur, ri;
    int32_t s = panel_enc(EN_PRESET) + panel_enc(EN_K1), sel = panel_enc(EN_SELECT), fav_s = panel_enc(EN_K4);
    panel_enc(EN_K2);                                   /* (KNOB 2 and 3: nothing; the page under it is out of sight) */
    panel_enc(EN_K3);
    enc_hold |= 1u << EN_PRESET | 1u << EN_SELECT | 15u << EN_K1;   /* (#102: a detent counted after these reads is not
                                                     * the page's this pass either) */
    if (home_tap) {
        brw_close();
        ui.force = 1;
        return 1;
    }
    if (*pressed & ~(1u << panel.btn[B_PLAY])) {
        brw_close();
        ui.force = 1;
        return 0;
    }
    if (brw_sel != song.sel) {                          /* ALGORITHM: another track */
        brw_sel = song.sel;
        brw_t = fm1_ms;
        ui.force = 1;
    }
    if (!s && !sel && !fav_s)
        return 0;
    brw_t = fm1_ms;
    nr = brw_runs(r, &total);
    if (!total)
        return 0;
    cur = brw_cur();
    if (sel) {                                          /* SELECT: the next / previous type's first sound */
        ri = (uint32_t)(((int32_t)brw_run_of(r, nr, cur) + sel % (int32_t)nr + (int32_t)nr) % (int32_t)nr);
        brw_go(r[ri].first);                            /* (every run has an entry: brw_runs adds no empty one) */
    } else if (s) {
        if (is_drum(TSEL))
            brw_go((uint32_t)clamp((int32_t)cur + s, 0, (int32_t)total - 1));
        else
            brw_go((uint32_t)(((int32_t)cur + s % (int32_t)total + (int32_t)total) % (int32_t)total));
    }
    if (fav_s && brw_in_sets) {                         /* a set: KNOB 4 right arms, right again loads */
        if (fav_s < 0) {
            brw_arm = 0;
        } else if (brw_arm && fm1_ms - brw_arm_t < BRW_ARM_MS) {
            brw_arm = 0;
            pset_load(brw_set);
            ui_message("SET LOADED");
        } else {
            brw_arm = 1;
            brw_arm_t = fm1_ms;
        }
        ui.force = 1;
    } else if (fav_s && !is_drum(TSEL)) {
        fav_toggle(fav_s > 0);
        ui.force = 1;
    }
    return 0;
}

/* the screen: drawn whole, top half then bottom half (cv_oy), when what it shows changed */
UI_SMALL static void brw_scene(const brw_run_t *r, uint32_t nr, uint32_t cur)
{
    uint32_t i, ri = brw_run_of(r, nr, cur), slot = TSLOT(song.sel), k0, nk, top, rows, pos;
    uint16_t tc = TE_COL[slot];
    char b[20];
    for (i = 0; i < NTRK; i++) {                        /* the tracks: the one it fills lit */
        char n[2] = {(char)('1' + i), 0};
        int32_t x = 2 + (int32_t)i * 40;
        uint16_t c = TE_COL[TSLOT(i)];
        if (i == song.sel || brw_in_sets)             /* (a set: all of them) */
            st_tab(x, 2, 36, 24, n, &FONT_M, c, C_BLACK);
        else
            st_tab(x, 2, 36, 24, n, &FONT_M, TE_DIM[TSLOT(i)], c);
    }
    cv_rect(0, 28, 240, 1, C_LINE);
    nk = (BRW_Y1 - BRW_Y0) / BRW_KH;                     /* the types: as many as fit, the current one in view */
    k0 = nr > nk && ri >= nk / 2u ? (ri - nk / 2u > nr - nk ? nr - nk : ri - nk / 2u) : 0u;
    for (i = k0; i < nr && i < k0 + nk; i++) {
        int32_t y = BRW_Y0 + (int32_t)(i - k0) * BRW_KH;
        int on = i == ri;
        if (on)
            cv_slab(0, y, BRW_LX - 3, BRW_KH - 1, 3, C_HI);
        st_text_m(4, y + BRW_KH / 2, &FONT_S, r[i].name, on ? C_BLACK : r[i].len ? C_GRAY : C_DIM);
        fmt_int(b, r[i].len);
        st_text_m(BRW_LX - 6 - text_w(&FONT_S, b), y + BRW_KH / 2, &FONT_S, b, on ? C_BLACK : C_DIM);
    }
    cv_rect(BRW_LX - 1, BRW_Y0, 1, BRW_Y1 - BRW_Y0, C_LINE);
    rows = (BRW_Y1 - BRW_Y0) / BRW_RH;                   /* the type's sounds, the current one in view */
    pos = cur - r[ri].first;
    top = r[ri].len > rows && pos >= rows / 2u ? (pos - rows / 2u > r[ri].len - rows ? r[ri].len - rows
                                                                                       : pos - rows / 2u) : 0u;
    for (i = top; i < r[ri].len && i < top + rows; i++) {
        int32_t y = BRW_Y0 + (int32_t)(i - top) * BRW_RH;
        const felucca_font_t *f = &FONT_M;
        int on = i == pos;
        brw_name(r[ri].first + i, b);
        if (text_w(f, b) > 240 - BRW_LX - 10)
            f = &FONT_S;
        if (on)
            cv_slab(BRW_LX + 2, y, 240 - BRW_LX - 2, BRW_RH - 2, 4, tc);
        st_text_m(BRW_LX + 7, y + BRW_RH / 2 - 1, f, b, on ? C_BLACK : C_AMB);
    }
    if (brw_arm && fm1_ms - brw_arm_t >= BRW_ARM_MS)
        brw_arm = 0;
    st_text_m(4, 195, &FONT_S, brw_in_sets ? (brw_arm ? "KNOB 4 AGAIN: LOAD" : "KNOB 4: LOAD SET") : "SELECT: TYPE",
              brw_arm ? C_WHITE : C_DIM);               /* how to move, how to load a set */
    fmt_int(b, (int32_t)pos + 1);
    str_cpy(b + str_len(b), "/", 2);
    fmt_int(b + str_len(b), r[ri].len);
    st_text_m(236 - text_w(&FONT_S, b), 195, &FONT_S, b, C_GRAY);
    if (!brw_in_sets && !is_drum(TSEL) && fav_has(fav_key()))
        st_text_m(120, 195, &FONT_S, "FAV", C_WHITE);
    cv_slab(0, 206, 240, 34, 6, brw_in_sets ? (brw_arm ? C_WHITE : C_HI) : tc);   /* the track and its sound */
    if (brw_in_sets) {
        str_cpy(b, brw_arm ? "REPLACE ALL?" : "ALL 6 TRACKS", sizeof b);
    } else {
        b[0] = (char)('1' + song.sel % NTRK);
        b[1] = ' ';
        brw_name(cur, b + 2);
    }
    st_text_m(8, 223, text_w(&FONT_L, b) <= 226 ? &FONT_L : &FONT_M, b, C_BLACK);
}
UI_SMALL static void brw_draw(void)
{
    static uint32_t shown;
    brw_run_t r[BRW_NRUN];
    uint32_t total, nr = brw_runs(r, &total), cur = total ? brw_cur() : 0u, sig, half, i;
    char nm[13];
    if (brw_frame + 1u != ui.frame) {                   /* another screen was up: all of it */
        lcd_fill(0, 0, 240, 240, C_BLACK);
        ui.force = 1;
    }
    brw_frame = ui.frame;
    brw_name(cur, nm);
    sig = cur * 7919u + song.sel * 131u + total * 3u + nr * 977u + (uint32_t)(!is_drum(TSEL) && fav_has(fav_key())) +
          brw_in_sets * 5u + (brw_arm && fm1_ms - brw_arm_t < BRW_ARM_MS) * 11u;
    for (i = 0; nm[i]; i++)
        sig = sig * 31u + (uint8_t)nm[i];
    if (!ui.force && sig == shown)
        return;
    shown = sig;
    if (!total)
        return;
    for (half = 0; half < 2u; half++) {
        cv_begin(240, 120, C_BLACK);
        cv_oy = -(int32_t)(half * 120u);
        brw_scene(r, nr, cur);
        cv_oy = 0;
        cv_blit(0, half * 120u);
    }
}
/* back from it (ui_draw): the page under it whole again */
UI_SMALL static int brw_left(void)
{
    if (brw_frame && brw_frame + 1u == ui.frame) {
        brw_frame = 0;
        brw_on = 0;
        return 1;
    }
    return 0;
}
