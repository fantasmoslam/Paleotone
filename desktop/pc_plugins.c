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
    const int now = pt_is_plug(PT_LEAD) - 1;
    float l[PLUG_BLOCK], r[PLUG_BLOCK];
    int i;
    for (i = 0; i < NSLOT; i++)
        if (slots[i].inst && (all || i != now) && vh_pending(slots[i].inst))
            vh_process(slots[i].inst, l, r, PLUG_BLOCK);
}
static void plug_snapshot(void)
{
    int i;
    pc_lock();
    plug_idle(1);
    pc_unlock();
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
        n += 4 + 4 + 16 + 4 + (int)strlen(slots[i].path) + 4 + slots[i].snap_len;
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
    }
}
/* a file's plugin part, checked whole before anything is taken (0: good, its slots in out) */
typedef struct {
    int bend, gain;
    char label[16];
    char path[1024];
    const uint8_t *state;
    int len;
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
    }
    return d == e ? 0 : -1;
}
static void plug_apply(const plug_read *in)       /* (the app's thread, the lock not held: plugins load) */
{
    int i;
    for (i = 0; i < NSLOT; i++) {
        slot_load(i, in[i].path, in[i].state, in[i].len);
        pc_lock();
        slots[i].bend = in[i].bend, slots[i].gain = in[i].gain;
        memcpy(slots[i].label, in[i].label, sizeof slots[i].label);
        slot_gain(&slots[i]);
        slot_shown(i);
        pc_unlock();
    }
}
