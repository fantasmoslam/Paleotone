/* SPDX-License-Identifier: GPL-3.0-only */
/* NightClaw PC (20 November 2026): each melodic track's Surge (pt.h PT_NPL: the last of the Drone's, Sequence's, Lead's
 * and Sequence 2's lists; slot l is layer l's), a VST3 instrument (vst_host.c) with the app's own settings around it: a
 * label (its name on the track's list, 9 characters), its Gain (dB, -24..+12: a patch levelled against the others) and
 * its bend range (the plugin's own, in semitones: pitch bend reaches it as that much of the plugin's bend). Kept with
 * the project (v11), its patch and every setting as the plugin keeps them. A slot whose plugin won't load (not on this
 * PC) keeps what was saved, and saves it again as it was. Part of pc_engine.c (its lock, its project). */
#include <stdio.h>
#include <stdlib.h>
#include "vst_host.h"
#define NSLOT PT_NLAYER                           /* (slot l: layer l's, pt.h: the Drone, Sequence, Lead, Sequence 2) */
#define PLUG_BLOCK 32                             /* (pt.c's CTL) */
typedef struct {
    vh_inst *inst;
    char path[1024];
    char label[16];                               /* (the user's; "": the plugin's own name, else "Plugin n") */
    char shown[16];                               /* (as the list shows it) */
    char err[256];
    int bend;                                     /* 1..48 */
    int gain;                                     /* dB, -24..12 */
    float g;
    uint8_t *saved;                               /* (a slot that would not load: its saved state, kept) */
    int saved_len;
    uint8_t *snap;                                /* (pc_save_size's: the state pc_save writes) */
    int snap_len;
    uint8_t *sc[NPIECES];                         /* (each scene's sound: its state when the scene was last left or saved;
                                                   * 0: none kept, the sound plays on as it was) */
    int sc_len[NPIECES];
} plug_slot;
static plug_slot slots[NSLOT];

static void slot_shown(int i)
{
    plug_slot *s = &slots[i];
    const char *n = s->label[0] ? s->label : s->inst ? vh_name(s->inst) : "";
    int k = 0;
    while (n[k] && k < 9)
        s->shown[k] = n[k], k++;
    while (k && s->shown[k - 1] == ' ')
        k--;
    s->shown[k] = 0;
}
static void slot_gain(plug_slot *s) { s->g = powf(10.0f, (float)s->gain / 20.0f); }

/* pt.c's view of them (the engine's thread, under the lock) */
static void op_note(int i, int note, int vel, int on) { if (i >= 0 && i < NSLOT) vh_note(slots[i].inst, note, vel, on); }
static void op_bend(int i, float semis) { if (i >= 0 && i < NSLOT && slots[i].inst) vh_bend(slots[i].inst, semis / (float)slots[i].bend); }
static void op_tempo(int i, int bpm) { if (i >= 0 && i < NSLOT) vh_tempo(slots[i].inst, (double)bpm); }
static void op_reset(int i) { if (i >= 0 && i < NSLOT) vh_reset(slots[i].inst); }
static int op_render(int i, float *l, float *r, int n)
{
    int k, on;
    if (i < 0 || i >= NSLOT || !slots[i].inst)
        return 0;
    on = vh_process(slots[i].inst, l, r, n);
    for (k = 0; k < n; k++)
        l[k] *= slots[i].g, r[k] *= slots[i].g;
    return on;
}
static const char *op_name(int i) { return i >= 0 && i < NSLOT ? slots[i].shown : ""; }
static const pt_plug_ops_t PLUG_OPS = {op_note, op_bend, op_tempo, op_reset, op_render, op_name};

static void scenes_free(plug_slot *s)
{
    int k;
    for (k = 0; k < NPIECES; k++)
        free(s->sc[k]), s->sc[k] = 0, s->sc_len[k] = 0;
}
static void slot_free(int i)                      /* (the app's thread; the lock taken around the swap) */
{
    plug_slot *s = &slots[i];
    vh_inst *old;
    pc_lock();
    old = s->inst;
    s->inst = 0;
    pc_unlock();
    vh_destroy(old);
    free(s->saved), s->saved = 0, s->saved_len = 0;
    free(s->snap), s->snap = 0, s->snap_len = 0;
    scenes_free(s);
}
static void plugins_init(void)                    /* (a new project: every slot empty) */
{
    int i;
    pt_plug_ops(&PLUG_OPS);
    for (i = 0; i < NSLOT; i++) {
        slot_free(i);
        memset(&slots[i], 0, sizeof slots[i]);
        slots[i].bend = 2, slots[i].gain = 0;
        slot_gain(&slots[i]);
        slot_shown(i);
    }
}
/* the slot's plugin: path's (0: none); state its saved patch (0: the plugin's own first sound). 0, or -1 and its error */
static int slot_load(int i, const char *path, const uint8_t *state, int len)
{
    plug_slot *s = &slots[i];
    vh_inst *p, *old;
    char err[256];
    if (!path || !*path) {
        slot_free(i);
        s->path[0] = s->err[0] = 0;
        slot_shown(i);
        return 0;
    }
    vh_editor_close(s->inst);
    if (strcmp(path, s->path))
        scenes_free(s);                           /* (another plugin: the scenes' sounds were the old one's) */
    p = vh_create(path, PLUG_BLOCK, err, sizeof err);
    if (p && state && len > 0 && vh_set_state(p, state, len)) {
        snprintf(err, sizeof err, "%s", "its saved sound would not load into it");
        vh_destroy(p);
        p = 0;
    }
    pc_lock();
    old = s->inst;
    s->inst = p;
    if (p)
        vh_tempo(p, (double)proj.par[P_TEMPO]);
    slot_shown(i);
    pc_unlock();
    vh_destroy(old);
    free(s->snap), s->snap = 0, s->snap_len = 0;
    free(s->saved), s->saved = 0, s->saved_len = 0;
    snprintf(s->path, sizeof s->path, "%s", path);
    if (!p) {
        snprintf(s->err, sizeof s->err, "%s", err);
        if (state && len > 0 && (s->saved = malloc((size_t)len)))   /* (kept as it was, to be saved again) */
            memcpy(s->saved, state, (size_t)len), s->saved_len = len;
        return -1;
    }
    s->err[0] = 0;
    return 0;
}

API int pc_plug_slots(void) { return NSLOT; }
/* Surge as the engine (20 November 2026): path, the Surge XT bundle beside NightClaw (its SurgeXTData folder beside it,
 * Surge's portable layout), loaded into every slot that has nothing yet, then every melodic track plays its slot
 * (amb.c en_desktop_surge). Returns how many slots have no plugin after it (0: all four play Surge) */
static int surge_engine;
static char surge_path[1024];
static void slot_settle(int i);
static const char *base_name(const char *p)
{
    const char *b = p;
    for (; *p; p++)
        if ((*p == '/' || *p == '\\') && p[1])
            b = p + 1;
    return b;
}
/* each track's first Surge patch, from Surge's factory set (Dylan, 21 November 2026: Surge's own first sound, Init Saw,
 * a bare saw, buzzed): dark ones, chosen by measuring a held note (above 2 kHz against below, against Init Saw's -27 dB:
 * Pad 1 -35, Calm -32, Classical -46, Sub 1 -44); nobody has heard them in the music yet */
static const char *const SURGE_FIRST[NSLOT] = {"Pads/Pad 1", "Sequences/Calm", "Leads/Classical", "Basses/Sub 1"};
API int pc_plug_preset(int i, const char *path);
static void surge_first(int i)                    /* (no file there: Surge's own first sound stays) */
{
    char fx[1200];
    const char *a = strrchr(surge_path, '/'), *b = strrchr(surge_path, '\\');
    const char *slash = !a ? b : !b ? a : a > b ? a : b;
    if (!slash)
        return;
    snprintf(fx, sizeof fx, "%.*s/SurgeXTData/patches_factory/%s.fxp", (int)(slash - surge_path), surge_path, SURGE_FIRST[i]);
    pc_plug_preset(i, fx);
}
static int surge_fill(void)                       /* (every empty slot Surge, on its first patch; a Surge saved
                                                   * elsewhere, this one) */
{
    int i, missing = 0;
    for (i = 0; i < NSLOT; i++) {
        plug_slot *s = &slots[i];
        if (!s->inst && !s->path[0]) {
            if (!slot_load(i, surge_path, 0, 0))
                surge_first(i);
        }
        else if (!s->inst && !strcmp(base_name(s->path), base_name(surge_path)) && strcmp(s->path, surge_path)) {
            uint8_t *keep = s->saved;              /* (a project from another folder: its Surge, its sound, here) */
            const int n = s->saved_len;
            s->saved = 0, s->saved_len = 0;
            if (slot_load(i, surge_path, keep, n) && !s->saved)
                s->saved = keep, s->saved_len = n;
            else
                free(keep);
        }
        missing += !s->inst;
    }
    return missing;
}
API int pc_surge_start(const char *path)
{
    snprintf(surge_path, sizeof surge_path, "%s", path ? path : "");
    surge_engine = 1;
    en_desktop_surge(1);
    return surge_fill();
}
/* a Surge patch file (.fxp: "CcnK", "FPCh", "cjs3", 60 bytes, then the patch as Surge keeps it) as the slot's sound:
 * the app's thread, the lock not held. 0, or -1 (no plugin, not a Surge patch, or it refused it) */
API int pc_plug_preset(int i, const char *path)
{
    FILE *f;
    long n;
    uint8_t *h = 0, *o = 0;
    int r = -1;
    if (i < 0 || i >= NSLOT || !slots[i].inst || !path || !(f = fopen(path, "rb")))
        return -1;
    if (!fseek(f, 0, SEEK_END) && (n = ftell(f)) > 60 && n < (64L << 20) && !fseek(f, 0, SEEK_SET) &&
        (h = malloc((size_t)n)) && fread(h, 1, (size_t)n, f) == (size_t)n) {
        const uint32_t cs = (uint32_t)h[56] << 24 | (uint32_t)h[57] << 16 | (uint32_t)h[58] << 8 | h[59];
        if (!memcmp(h, "CcnK", 4) && !memcmp(h + 8, "FPCh", 4) && !memcmp(h + 16, "cjs3", 4) && cs > 0 &&
            cs <= (uint32_t)n - 60 && (o = malloc((size_t)cs + 16))) {   /* (NCV3, version 1, the patch, no controller) */
            memcpy(o, "NCV3", 4);
            o[4] = 1, o[5] = o[6] = o[7] = 0;
            o[8] = (uint8_t)cs, o[9] = (uint8_t)(cs >> 8), o[10] = (uint8_t)(cs >> 16), o[11] = (uint8_t)(cs >> 24);
            memcpy(o + 12, h + 60, cs);
            memset(o + 12 + cs, 0, 4);
            vh_note(slots[i].inst, -1, 0, 0);
            r = vh_set_state(slots[i].inst, o, (int)cs + 16);
            slot_settle(i);
        }
    }
    free(o);
    free(h);
    fclose(f);
    return r;
}
/* the slot's patch's name, as Surge keeps it in its patch (<meta name="...">); "" for another plugin or none */
API const char *pc_plug_patch(int i)
{
    static char name[NSLOT][96];
    uint8_t *d;
    int n, k;
    if (i < 0 || i >= NSLOT)
        return "";
    name[i][0] = 0;
    if (slots[i].inst && !vh_get_state(slots[i].inst, &d, &n)) {
        const char *key = "<meta name=\"";
        const int kl = (int)strlen(key);
        for (k = 0; k + kl < n && k < 4096; k++)
            if (!memcmp(d + k, key, (size_t)kl)) {
                int j = 0;
                for (k += kl; k < n && d[k] != '"' && j < (int)sizeof name[i] - 1; k++)
                    name[i][j++] = (char)d[k];
                name[i][j] = 0;
                break;
            }
        free(d);
    }
    return name[i];
}
API int pc_surge_engine(void) { return surge_engine; }
API void pc_surge_stop(void)                      /* (the tracks back on their own voices; the slots keep their plugins) */
{
    surge_engine = 0;
    en_desktop_surge(0);
}
static const int SLOT_OWN[NSLOT] = {EN_NCV, EN_NSV, EN_NBV, EN_NS2V};   /* (each layer's own voices, before its pt.c list) */
static const int SLOT_PARAM[NSLOT] = {P_CVOICE, P_SVOICE, P_LVOICE, P_S2VOICE};
API int pc_plug_voice(int i) { return i >= 0 && i < NSLOT ? SLOT_OWN[i] + PT_N[i] - 1 : -1; }   /* (its track's voice value) */
API int pc_plug_param(int i) { return i >= 0 && i < NSLOT ? SLOT_PARAM[i] : -1; }   /* (its track's voice parameter) */
API int pc_plug_load(int i, const char *path) { return i >= 0 && i < NSLOT ? slot_load(i, path, 0, 0) : -1; }
API void pc_plug_clear(int i) { if (i >= 0 && i < NSLOT) slot_load(i, 0, 0, 0); }
/* 0 empty, 1 playing a plugin, 2 a plugin that would not load (pc_plug_error says why; its saved sound kept) */
API int pc_plug_status(int i) { return i < 0 || i >= NSLOT || !slots[i].path[0] ? 0 : slots[i].inst ? 1 : 2; }
API const char *pc_plug_path(int i) { return i >= 0 && i < NSLOT ? slots[i].path : ""; }
API const char *pc_plug_name(int i) { return i >= 0 && i < NSLOT && slots[i].inst ? vh_name(slots[i].inst) : ""; }
API const char *pc_plug_vendor(int i) { return i >= 0 && i < NSLOT && slots[i].inst ? vh_vendor(slots[i].inst) : ""; }
API const char *pc_plug_error(int i) { return i >= 0 && i < NSLOT ? slots[i].err : ""; }
API const char *pc_plug_label(int i) { return i >= 0 && i < NSLOT ? slots[i].label : ""; }
API const char *pc_plug_shown(int i) { return i >= 0 && i < NSLOT ? pt_name(i, PT_N[i] - 1) : ""; }
API void pc_plug_label_set(int i, const char *t)
{
    int k = 0;
    if (i < 0 || i >= NSLOT)
        return;
    pc_lock();
    while (t && t[k] && k < 9 && (unsigned char)t[k] >= 32 && (unsigned char)t[k] < 127)   /* (the screen's characters) */
        slots[i].label[k] = t[k], k++;
    slots[i].label[k] = 0;
    slot_shown(i);
    pc_unlock();
}
API int pc_plug_bend_get(int i) { return i >= 0 && i < NSLOT ? slots[i].bend : 0; }
API void pc_plug_bend_set(int i, int v) { if (i >= 0 && i < NSLOT) { pc_lock(); slots[i].bend = v < 1 ? 1 : v > 48 ? 48 : v; pc_unlock(); } }
API int pc_plug_gain_get(int i) { return i >= 0 && i < NSLOT ? slots[i].gain : 0; }
API void pc_plug_gain_set(int i, int v) { if (i >= 0 && i < NSLOT) { pc_lock(); slots[i].gain = v < -24 ? -24 : v > 12 ? 12 : v; slot_gain(&slots[i]); pc_unlock(); } }
API int pc_plug_has_bend(int i) { return i >= 0 && i < NSLOT && vh_has_bend(slots[i].inst); }
/* the mod wheel (the MPK's joystick up: CC 1), 0..127, to every slot's plugin */
API void pc_plug_mod(int v)
{
    int i;
    pc_lock();
    for (i = 0; i < NSLOT; i++)
        vh_mod(slots[i].inst, (float)(v < 0 ? 0 : v > 127 ? 127 : v) / 127.0f);
    pc_unlock();
}
/* its editor in the window parent (Windows: an HWND); 0 and its size */
static void (*editor_resize_cb)(void *, int, int);
static void editor_resize(void *parent, int w, int h) { if (editor_resize_cb) editor_resize_cb(parent, w, h); }
API void pc_plug_editor_resized(void (*fn)(void *, int, int)) { editor_resize_cb = fn; vh_editor_resized(editor_resize); }
API int pc_plug_editor_open(int i, void *parent, int *w, int *h) { return i >= 0 && i < NSLOT ? vh_editor_open(slots[i].inst, parent, w, h) : -1; }
API void pc_plug_editor_close(int i) { if (i >= 0 && i < NSLOT) vh_editor_close(slots[i].inst); }

/* ---- the project file's: after the fixed part, "NCPL", the slot count, then each slot's bend range, gain, label (16),
 * path (its length, then it), state (its length, then it). The state is the plugin's (vh_get_state) or, for a slot that
 * would not load, what it was saved with */
/* a slot's editor's edits to its processor, though the Lead isn't playing it (a block of it, unheard): the engine's
 * thread, under the lock, after each render; and before its state is taken */
static void plug_idle(int all)
{
    float l[PLUG_BLOCK], r[PLUG_BLOCK];
    int i;
    for (i = 0; i < NSLOT; i++)                   /* (slot i plays when its track plays its Surge) */
        if (slots[i].inst && (all || pt_is_plug(i) - 1 != i) && vh_pending(slots[i].inst))
            vh_process(slots[i].inst, l, r, PLUG_BLOCK);
}
/* a sound just set (a patch, a scene's): one block of the slot, unheard, under the lock, so the plugin takes it now
 * (Surge takes a new patch at its next block, and a note in that same block would be lost) and reads of it after see it */
static void slot_settle(int i)
{
    float l[PLUG_BLOCK], r[PLUG_BLOCK];
    if (i < 0 || i >= NSLOT || !slots[i].inst)
        return;
    pc_lock();
    vh_process(slots[i].inst, l, r, PLUG_BLOCK);
    pc_unlock();
}
/* the scenes' sounds (the app's thread, the lock not held: a plugin's state in or out can take a while, and the engine
 * plays on meanwhile; setState and getState are the app thread's by VST3's rules): the scene left keeps each slot's
 * sound as it is now; the scene entered plays the sound it kept, if it kept one */
static void scene_keep(int sc)
{
    int i;
    if (sc < 0 || sc >= NPIECES)
        return;
    pc_lock();
    plug_idle(1);
    pc_unlock();
    for (i = 0; i < NSLOT; i++) {
        plug_slot *s = &slots[i];
        uint8_t *d;
        int n;
        if (s->inst && !vh_get_state(s->inst, &d, &n)) {
            free(s->sc[sc]);
            s->sc[sc] = d, s->sc_len[sc] = n;
        }
    }
}
static void scene_enter(int sc)
{
    int i;
    if (sc < 0 || sc >= NPIECES)
        return;
    for (i = 0; i < NSLOT; i++) {
        plug_slot *s = &slots[i];
        if (s->inst && s->sc[sc]) {
            if (vh_set_state(s->inst, s->sc[sc], s->sc_len[sc]))
                snprintf(s->err, sizeof s->err, "%s", "this scene's sound would not load into it");
            slot_settle(i);
        }
    }
}
static void plug_snapshot(void)
{
    int i;
    scene_keep(proj.piece);                       /* (the scene playing: as it sounds now) */
    for (i = 0; i < NSLOT; i++) {
        plug_slot *s = &slots[i];
        free(s->snap), s->snap = 0, s->snap_len = 0;
        if (s->inst)
            vh_get_state(s->inst, &s->snap, &s->snap_len);
        else if (s->saved && (s->snap = malloc((size_t)s->saved_len)))
            memcpy(s->snap, s->saved, (size_t)s->saved_len), s->snap_len = s->saved_len;
    }
}
static int plug_size(void)
{
    int i, n = 8;
    for (i = 0; i < NSLOT; i++)
    {
        int k;
        n += 4 + 4 + 16 + 4 + (int)strlen(slots[i].path) + 4 + slots[i].snap_len + 4;
        for (k = 0; k < NPIECES; k++)
            n += 4 + slots[i].sc_len[k];
    }
    return n;
}
static void w32(uint8_t **d, uint32_t v) { (*d)[0] = (uint8_t)v, (*d)[1] = (uint8_t)(v >> 8), (*d)[2] = (uint8_t)(v >> 16), (*d)[3] = (uint8_t)(v >> 24); *d += 4; }
static uint32_t r32(const uint8_t *d) { return d[0] | (uint32_t)d[1] << 8 | (uint32_t)d[2] << 16 | (uint32_t)d[3] << 24; }
static void plug_write(uint8_t *d)
{
    int i;
    memcpy(d, "NCPL", 4), d += 4;
    w32(&d, NSLOT);
    for (i = 0; i < NSLOT; i++) {
        const plug_slot *s = &slots[i];
        const uint32_t pl = (uint32_t)strlen(s->path);
        w32(&d, (uint32_t)s->bend);
        w32(&d, (uint32_t)(int32_t)s->gain);
        memset(d, 0, 16), memcpy(d, s->label, strlen(s->label)), d += 16;
        w32(&d, pl), memcpy(d, s->path, pl), d += pl;
        w32(&d, (uint32_t)s->snap_len);
        if (s->snap_len)
            memcpy(d, s->snap, (size_t)s->snap_len), d += s->snap_len;
        w32(&d, NPIECES);                         /* (each scene's sound) */
        {
            int k;
            for (k = 0; k < NPIECES; k++) {
                w32(&d, (uint32_t)s->sc_len[k]);
                if (s->sc_len[k])
                    memcpy(d, s->sc[k], (size_t)s->sc_len[k]), d += s->sc_len[k];
            }
        }
    }
}
/* a file's plugin part, checked whole before anything is taken (0: good, its slots in out) */
typedef struct {
    int bend, gain;
    char label[16];
    char path[1024];
    const uint8_t *state;
    int len;
    const uint8_t *sc[NPIECES];
    int sc_len[NPIECES];
} plug_read;
static int plug_parse(const uint8_t *d, int len, plug_read *out)
{
    const uint8_t *e = d + len;
    int i, k;
    if (len < 8 || memcmp(d, "NCPL", 4) || r32(d + 4) != NSLOT)
        return -1;
    d += 8;
    for (i = 0; i < NSLOT; i++) {
        uint32_t pl, sl;
        if (e - d < 28)
            return -1;
        out[i].bend = (int)r32(d), out[i].gain = (int)(int32_t)r32(d + 4);
        if (out[i].bend < 1 || out[i].bend > 48 || out[i].gain < -24 || out[i].gain > 12)
            return -1;
        memcpy(out[i].label, d + 8, 16);
        if (out[i].label[15])
            return -1;
        for (k = 0; out[i].label[k]; k++)
            if ((unsigned char)out[i].label[k] < 32 || (unsigned char)out[i].label[k] >= 127 || k >= 9)
                return -1;
        pl = r32(d + 24), d += 28;
        if (pl >= sizeof out[i].path || (uint32_t)(e - d) < pl + 4)
            return -1;
        memcpy(out[i].path, d, pl), out[i].path[pl] = 0, d += pl;
        if (strlen(out[i].path) != pl)
            return -1;
        sl = r32(d), d += 4;
        if ((uint32_t)(e - d) < sl || (sl && !pl))
            return -1;
        out[i].state = sl ? d : 0, out[i].len = (int)sl, d += sl;
        if (e - d < 4 || r32(d) != NPIECES)
            return -1;
        d += 4;
        for (k = 0; k < NPIECES; k++) {
            if (e - d < 4)
                return -1;
            sl = r32(d), d += 4;
            if ((uint32_t)(e - d) < sl || (sl && !pl))
                return -1;
            out[i].sc[k] = sl ? d : 0, out[i].sc_len[k] = (int)sl, d += sl;
        }
    }
    return d == e ? 0 : -1;
}
static void plug_apply(const plug_read *in)       /* (the app's thread, the lock not held: plugins load) */
{
    int i;
    for (i = 0; i < NSLOT; i++) {
        int k;
        slot_load(i, in[i].path, in[i].state, in[i].len);
        scenes_free(&slots[i]);
        for (k = 0; k < NPIECES; k++)
            if (in[i].sc_len[k] && (slots[i].sc[k] = malloc((size_t)in[i].sc_len[k])))
                memcpy(slots[i].sc[k], in[i].sc[k], (size_t)in[i].sc_len[k]), slots[i].sc_len[k] = in[i].sc_len[k];
        pc_lock();
        slots[i].bend = in[i].bend, slots[i].gain = in[i].gain;
        memcpy(slots[i].label, in[i].label, sizeof slots[i].label);
        slot_gain(&slots[i]);
        slot_shown(i);
        pc_unlock();
    }
    if (surge_engine)
        surge_fill();                             /* (a track the project left empty, or its Surge elsewhere: Surge) */
}
