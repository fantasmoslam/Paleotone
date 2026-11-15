/* SPDX-License-Identifier: GPL-3.0-only */
/* Recorded instruments (desktop only). The engine's own notes for the Drone, Sequence, Lead and
 * Sequence 2 (the note stream it would send to MIDI out on channels 1-4) also play a sampled
 * instrument chosen for that track in this scene. Each track's recording goes through the engine
 * the track's way (amb.c desktop_layers): its Tone and Movement, its reverb and echo sends, its
 * mutes, the Lead's glide, vibrato, bend and key velocity, and then the master effects, as the
 * synth does. The track's Attack, Decay, Sustain and Release shape it (Voice: the instrument's own
 * profile). With no instrument chosen nothing here runs, so the synth renders exactly as before.
 *
 * An instrument is a folder under the samples directory holding regions.txt, one line per
 * sample: "file root_midi tune_cents offset loop_start loop_end [velocity_layer]" (root 60 =
 * middle C, frames, 0 0 = no loop), and optionally profile.txt with "key value" lines:
 * attack, decay and release in ms, sustain 0-100, gain 0-100, octave -2..2. WAVs are PCM,
 * 16 or 24 bit, mono or stereo, any rate. An instrument is read from disk when a track first
 * selects it. */
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#ifdef _WIN32
#include <windows.h>
#define SM_API __declspec(dllexport)
#else
#include <dirent.h>
#define SM_API
#endif

void pc_lock(void);
void pc_unlock(void);
extern void (*en_desktop_note_hook)(uint32_t, uint32_t, uint32_t);
extern void (*en_desktop_layer_hook)(int, float *, float *, uint32_t, float);
void en_desktop_heard(int layer, int on);
int project_envelope(int layer, int stage);   /* the track's ADSR on its page: -1 "Voice" (the instrument's own) */
uint32_t pt_envelope_ms10(int value);

#define SM_TRACKS 4
#define SM_MAXINST 32
#define SM_MAXREG 160
#define SM_VOICES 48
#define SM_SR 44100.0
#define SM_SCENES 32
#define SM_MIX 1.25f   /* (the engine's output stage takes 0.75 of the mix: about where it sat before the effects) */

typedef struct { int16_t *d; long n, offset, ls, le; int root, tune, vel; double rate; } sm_region;
typedef struct {
    char name[32];
    sm_region *r; int nr, maxvel, loaded, failed;
    float att_ms, dec_ms, sus, rel_ms, gain; int oct;
} sm_inst;
typedef struct {
    const sm_region *r; const sm_inst *in;
    double pos, step; float g, env, a_inc, d_k, sus, r_k;
    int stage, track, note; long age;     /* stage 0 attack, 1 decay/sustain, 2 release; -1 free */
} sm_voice;

static char sm_dir[1024];
static sm_inst sm_inst_list[SM_MAXINST];
static int sm_ninst;
static int sm_scene_inst[SM_SCENES][SM_TRACKS], sm_scene_level[SM_SCENES][SM_TRACKS], sm_scene, sm_ready;
#define sm_track_inst sm_scene_inst[sm_scene]     /* (this scene's choice and level, as the synth's voice and level) */
#define sm_track_level sm_scene_level[sm_scene]
static sm_voice sm_vo[SM_VOICES];
static long sm_age;
static int sm_active;

static uint32_t rd32(const unsigned char *p) { return p[0] | p[1] << 8 | p[2] << 16 | (uint32_t)p[3] << 24; }

static int16_t *sm_load_wav(const char *path, long *frames, double *rate)
{
    FILE *f = fopen(path, "rb"); unsigned char h[12], c[8], fmt[16]; int16_t *out = NULL;
    int ch = 0, bits = 0, have_fmt = 0; uint32_t sz;
    if (!f) return NULL;
    if (fread(h, 1, 12, f) != 12 || memcmp(h, "RIFF", 4) || memcmp(h + 8, "WAVE", 4)) { fclose(f); return NULL; }
    while (fread(c, 1, 8, f) == 8) {
        sz = rd32(c + 4);
        if (!memcmp(c, "fmt ", 4) && sz >= 16) {
            if (fread(fmt, 1, 16, f) != 16) break;
            ch = fmt[2] | fmt[3] << 8; *rate = (double)rd32(fmt + 4); bits = fmt[14] | fmt[15] << 8;
            have_fmt = (fmt[0] == 1 || fmt[0] == 0xFE) && (ch == 1 || ch == 2) && (bits == 16 || bits == 24) && *rate > 1000;
            fseek(f, (long)(sz - 16 + (sz & 1)), SEEK_CUR);
        } else if (!memcmp(c, "data", 4) && have_fmt) {
            const int bpf = ch * bits / 8; long n = (long)(sz / (uint32_t)bpf), i;
            unsigned char *raw = malloc(sz ? sz : 1);
            if (!raw) break;
            n = (long)(fread(raw, 1, sz, f) / (size_t)bpf);
            out = malloc((size_t)(n ? n : 1) * 2 * sizeof *out);
            if (out) for (i = 0; i < n; i++) {
                int k;
                for (k = 0; k < 2; k++) {
                    const unsigned char *s = raw + i * bpf + (ch == 2 ? k : 0) * (bits / 8);
                    out[2 * i + k] = bits == 16 ? (int16_t)(s[0] | s[1] << 8) : (int16_t)(s[1] | s[2] << 8);
                }
            }
            free(raw); *frames = n;
            break;
        } else fseek(f, (long)(sz + (sz & 1)), SEEK_CUR);
    }
    fclose(f);
    return out;
}

static void sm_profile(sm_inst *I)
{
    char path[1200], key[32]; float v; FILE *f;
    I->att_ms = 30; I->dec_ms = 400; I->sus = 0.8f; I->rel_ms = 300; I->gain = 0.6f; I->oct = 0;
    snprintf(path, sizeof path, "%s/%s/profile.txt", sm_dir, I->name);
    if (!(f = fopen(path, "r"))) return;
    while (fscanf(f, "%31s %f", key, &v) == 2) {
        if (!strcmp(key, "attack")) I->att_ms = v < 1 ? 1 : v > 5000 ? 5000 : v;
        else if (!strcmp(key, "decay")) I->dec_ms = v < 1 ? 1 : v > 20000 ? 20000 : v;
        else if (!strcmp(key, "sustain")) I->sus = (v < 0 ? 0 : v > 100 ? 100 : v) / 100.0f;
        else if (!strcmp(key, "release")) I->rel_ms = v < 5 ? 5 : v > 20000 ? 20000 : v;
        else if (!strcmp(key, "gain")) I->gain = (v < 0 ? 0 : v > 100 ? 100 : v) / 100.0f;
        else if (!strcmp(key, "octave")) I->oct = v < -2 ? -2 : v > 2 ? 2 : (int)v;
    }
    fclose(f);
}

static int sm_load_inst(sm_inst *I)
{
    char path[1200], line[1024], name[512]; FILE *f;
    if (I->loaded) return 1;
    if (I->failed) return 0;
    snprintf(path, sizeof path, "%s/%s/regions.txt", sm_dir, I->name);
    if (!(f = fopen(path, "r"))) { I->failed = 1; return 0; }
    I->r = calloc(SM_MAXREG, sizeof *I->r); I->nr = 0; I->maxvel = 1;
    while (I->r && fgets(line, sizeof line, f) && I->nr < SM_MAXREG) {
        sm_region *s = &I->r[I->nr]; int got;
        memset(s, 0, sizeof *s);
        if (line[0] == '#') continue;
        got = sscanf(line, "%511s %d %d %ld %ld %ld %d", name, &s->root, &s->tune, &s->offset, &s->ls, &s->le, &s->vel);
        if (got < 6) continue;
        if (got < 7 || s->vel < 1) s->vel = 1;
        snprintf(path, sizeof path, "%s/%s/%s", sm_dir, I->name, name);
        if (!(s->d = sm_load_wav(path, &s->n, &s->rate)) || s->n < 2) { free(s->d); continue; }
        if (s->le > s->n - 1) s->le = s->n - 1;
        if (s->le <= s->ls + 16) s->ls = s->le = 0;
        if (s->offset < 0 || s->offset >= s->n - 1) s->offset = 0;
        if (s->vel > I->maxvel) I->maxvel = s->vel;
        I->nr++;
    }
    fclose(f);
    if (!I->nr) { free(I->r); I->r = NULL; I->failed = 1; return 0; }
    sm_profile(I);
    I->loaded = 1;
    return 1;
}

static void sm_free_inst(sm_inst *I)
{
    int i;
    if (I->r) for (i = 0; i < I->nr; i++) free(I->r[i].d);
    free(I->r); I->r = NULL; I->nr = 0; I->loaded = I->failed = 0;
}

static const sm_region *sm_pick(const sm_inst *I, int note, int vel)
{
    const sm_region *b = NULL; int i, bd = 1 << 30;
    const int want = 1 + (vel * I->maxvel) / 128;
    for (i = 0; i < I->nr; i++) {
        const int d = abs(I->r[i].root - note) * 16 + abs(I->r[i].vel - want);
        if (d < bd) { bd = d; b = &I->r[i]; }
    }
    return b;
}

static void sm_defaults(void)
{
    int a, t;
    for (a = 0; a < SM_SCENES; a++) for (t = 0; t < SM_TRACKS; t++) { sm_scene_inst[a][t] = -1; sm_scene_level[a][t] = 50; }
    sm_ready = 1;
}

void pc_sampler_note(uint32_t st, uint32_t d1, uint32_t d2);
void pc_sampler_layer(int layer, float *l, float *r, uint32_t n, float semis);
static void sm_refresh_active(void)
{
    int t; sm_active = 0;
    for (t = 0; t < SM_TRACKS; t++) { if (sm_track_inst[t] >= 0) sm_active = 1; en_desktop_heard(t, sm_track_inst[t] >= 0); }
    en_desktop_note_hook = sm_active ? pc_sampler_note : NULL;
    en_desktop_layer_hook = sm_active ? pc_sampler_layer : NULL;
}

/* frees instruments no scene uses (an instrument any scene uses stays in memory: a scene change never waits on the disk) */
static void sm_collect(void)
{
    int k, a, t;
    for (k = 0; k < sm_ninst; k++) {
        int used = 0;
        for (a = 0; a < SM_SCENES; a++) for (t = 0; t < SM_TRACKS; t++) used |= sm_scene_inst[a][t] == k;
        if (!used && sm_inst_list[k].loaded) sm_free_inst(&sm_inst_list[k]);
    }
}

/* the track's Attack, Decay, Sustain and Release sliders (this scene's), read live; "Voice" keeps the
 * instrument's own profile */
static void sm_env(sm_voice *v)
{
    const sm_inst *I = v->in; const int t = v->track;
    const int ea = project_envelope(t, 0), ed = project_envelope(t, 1), es = project_envelope(t, 2), er = project_envelope(t, 3);
    float att = ea >= 0 ? (float)pt_envelope_ms10(ea) * 0.1f : I->att_ms, dec = ed >= 0 ? (float)pt_envelope_ms10(ed) * 0.1f : I->dec_ms;
    float rel = er >= 0 ? (float)pt_envelope_ms10(er) * 0.1f : I->rel_ms;
    att = att < 1 ? 1 : att; dec = dec < 1 ? 1 : dec; rel = rel < 5 ? 5 : rel;
    v->a_inc = 1.0f / (att * 0.001f * (float)SM_SR);
    v->d_k = 1.0f - expf(-1.0f / (dec * 0.001f * (float)SM_SR / 4.6f));   /* about -40 dB over the decay time */
    v->sus = es >= 0 ? (float)es / 127.0f : I->sus;
    v->r_k = 1.0f - expf(-1.0f / (rel * 0.001f * (float)SM_SR / 4.6f));
}

/* the engine's note stream, called from inside en_render (the render already holds pc_lock) */
void pc_sampler_note(uint32_t st, uint32_t d1, uint32_t d2)
{
    const int type = (int)(st & 0xF0), track = (int)(st & 15);
    int i;
    if (track >= SM_TRACKS) return;
    if (type == 0x90 && d2) {
        const int k = sm_track_inst[track]; const sm_inst *I; const sm_region *r; sm_voice *v = NULL; int note;
        if (k < 0 || !sm_inst_list[k].loaded) return;
        I = &sm_inst_list[k]; note = (int)d1 + 12 * I->oct;
        if (!(r = sm_pick(I, note, (int)d2))) return;
        for (i = 0; i < SM_VOICES; i++) { if (sm_vo[i].stage < 0) { v = &sm_vo[i]; break; } if (!v || sm_vo[i].age < v->age) v = &sm_vo[i]; }
        v->r = r; v->in = I; v->pos = (double)r->offset;
        v->step = pow(2.0, (note - r->root) / 12.0 + r->tune / 1200.0) * r->rate / SM_SR;
        v->g = I->gain * (0.35f + 0.65f * (float)d2 / 127.0f) * (1.0f / 32768.0f);
        v->env = 0; v->stage = 0; v->track = track;
        sm_env(v);
        v->note = (int)d1; v->age = ++sm_age;
    } else if (type == 0x80 || type == 0x90 || (type == 0xB0 && (d1 == 123 || d1 == 120))) {
        for (i = 0; i < SM_VOICES; i++)
            if (sm_vo[i].stage >= 0 && sm_vo[i].stage < 2 && sm_vo[i].track == track && (type == 0xB0 || sm_vo[i].note == (int)d1))
                sm_vo[i].stage = 2;
    }
}

/* the engine asks for one track's recording, n stereo frames into l and r (from inside en_render, which holds
 * pc_lock); semis: the track's pitch movement now (the Lead: glide, vibrato, bend; others 0) */
void pc_sampler_layer(int layer, float *l, float *r, uint32_t n, float semis)
{
    const double pm = semis != 0.0f ? pow(2.0, semis / 12.0) : 1.0;
    const float lv = (float)sm_track_level[layer] / 100.0f, vg = lv * lv * SM_MIX;   /* (the Recorded level, live) */
    int i; uint32_t j;
    for (i = 0; i < SM_VOICES; i++) {
        sm_voice *v = &sm_vo[i]; const sm_region *rg = v->r; double step;
        if (v->stage < 0 || !rg || v->track != layer) continue;
        sm_env(v);   /* (a slider moved while the note sounds) */
        step = v->step * pm;
        for (j = 0; j < n; j++) {
            const long p = (long)v->pos; const float fr = (float)(v->pos - (double)p), g = v->g * v->env * vg;
            if (p + 1 >= rg->n) { v->stage = -1; break; }
            l[j] += g * ((1 - fr) * rg->d[2 * p] + fr * rg->d[2 * p + 2]);
            r[j] += g * ((1 - fr) * rg->d[2 * p + 1] + fr * rg->d[2 * p + 3]);
            if (v->stage == 0) { v->env += v->a_inc; if (v->env >= 1) { v->env = 1; v->stage = 1; } }
            else if (v->stage == 1) v->env += (v->sus - v->env) * v->d_k;
            else { v->env -= v->env * v->r_k; if (v->env < 1e-4f) { v->stage = -1; break; } }
            v->pos += step;
            if (rg->le && v->pos >= (double)rg->le) v->pos -= (double)(rg->le - rg->ls);
        }
    }
}

/* every voice off at once (start, panic, scene change, load) */
void pc_sampler_silence(void) { int i; for (i = 0; i < SM_VOICES; i++) { sm_vo[i].stage = -1; sm_vo[i].r = NULL; } }
/* a new project: no recorded instrument anywhere, levels 50 (pc_init) */
void pc_sampler_reset(void) { pc_sampler_silence(); sm_defaults(); sm_collect(); sm_refresh_active(); }
/* the scene changed: its own recorded instruments (the engine holds pc_lock) */
void pc_sampler_scene(int scene)
{
    if (!sm_ready) sm_defaults();
    pc_sampler_silence();
    sm_scene = scene >= 0 && scene < SM_SCENES ? scene : 0;
    sm_refresh_active();
}
int pc_sampler_scene_get(int scene, int track) { return scene >= 0 && scene < SM_SCENES && track >= 0 && track < SM_TRACKS ? sm_scene_inst[scene][track] : -1; }
int pc_sampler_scene_level(int scene, int track) { return scene >= 0 && scene < SM_SCENES && track >= 0 && track < SM_TRACKS ? sm_scene_level[scene][track] : 0; }
/* a loaded project's choice for one scene's track (by index, -1 none; the engine holds pc_lock); 0, or -1 unreadable */
int pc_sampler_scene_set(int scene, int track, int inst, int level)
{
    if (scene < 0 || scene >= SM_SCENES || track < 0 || track >= SM_TRACKS) return -1;
    if (!sm_ready) sm_defaults();
    sm_scene_level[scene][track] = level < 0 ? 0 : level > 100 ? 100 : level;
    if (inst >= sm_ninst || (inst >= 0 && !sm_load_inst(&sm_inst_list[inst]))) inst = -1;
    sm_scene_inst[scene][track] = inst < 0 ? -1 : inst;
    return 0;
}
void pc_sampler_commit(void) { sm_collect(); sm_refresh_active(); }

static int sm_cmp(const void *a, const void *b) { return strcmp(((const sm_inst *)a)->name, ((const sm_inst *)b)->name); }

/* the samples directory (UTF-8); lists its instrument folders. Returns how many. */
SM_API int pc_samples_dir(const char *dir)
{
    int i, a;
    pc_lock();
    if (!sm_ready) sm_defaults();
    for (a = 0; a < SM_SCENES; a++) for (i = 0; i < SM_TRACKS; i++) sm_scene_inst[a][i] = -1;   /* (indices change with the folder) */
    sm_refresh_active(); pc_sampler_silence();
    for (i = 0; i < sm_ninst; i++) sm_free_inst(&sm_inst_list[i]);
    sm_ninst = 0;
    snprintf(sm_dir, sizeof sm_dir, "%s", dir ? dir : "");
#ifdef _WIN32
    {
        char pat[1100]; WIN32_FIND_DATAA fd; HANDLE h;
        snprintf(pat, sizeof pat, "%s\\*", sm_dir);
        h = FindFirstFileA(pat, &fd);
        if (h != INVALID_HANDLE_VALUE) {
            do {
                char probe[1400]; FILE *f;
                if (!(fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) || fd.cFileName[0] == '.' || strlen(fd.cFileName) >= 32) continue;
                snprintf(probe, sizeof probe, "%s/%s/regions.txt", sm_dir, fd.cFileName);
                if (!(f = fopen(probe, "r"))) continue;
                fclose(f);
                memset(&sm_inst_list[sm_ninst], 0, sizeof sm_inst_list[0]);
                strcpy(sm_inst_list[sm_ninst++].name, fd.cFileName);
            } while (sm_ninst < SM_MAXINST && FindNextFileA(h, &fd));
            FindClose(h);
        }
    }
#else
    {
        DIR *D = opendir(sm_dir); struct dirent *e;
        while (D && (e = readdir(D)) && sm_ninst < SM_MAXINST) {
            char probe[1400]; FILE *f;
            if (e->d_name[0] == '.' || strlen(e->d_name) >= 32) continue;
            snprintf(probe, sizeof probe, "%s/%s/regions.txt", sm_dir, e->d_name);
            if (!(f = fopen(probe, "r"))) continue;
            fclose(f);
            memset(&sm_inst_list[sm_ninst], 0, sizeof sm_inst_list[0]);
            strcpy(sm_inst_list[sm_ninst++].name, e->d_name);
        }
        if (D) closedir(D);
    }
#endif
    qsort(sm_inst_list, (size_t)sm_ninst, sizeof sm_inst_list[0], sm_cmp);
    pc_unlock();
    return sm_ninst;
}
SM_API int pc_sample_count(void) { return sm_ninst; }
SM_API const char *pc_sample_name(int i) { return i >= 0 && i < sm_ninst ? sm_inst_list[i].name : ""; }
SM_API int pc_sample_find(const char *name)
{
    int i;
    for (i = 0; name && name[0] && i < sm_ninst; i++) if (!strcmp(sm_inst_list[i].name, name)) return i;
    return -1;
}
/* track 0-3 (Drone, Sequence, Lead, Sequence 2) plays instrument i (-1: none). Loads it on
 * first use; returns 0, or -1 when the instrument can't be read. */
SM_API int pc_sample_set(int track, int i)
{
    int ok = 0, k;
    if (track < 0 || track >= SM_TRACKS || i < -1 || i >= sm_ninst) return -1;
    pc_lock();
    if (!sm_ready) sm_defaults();
    if (i >= 0 && !sm_load_inst(&sm_inst_list[i])) ok = -1;
    else {
        for (k = 0; k < SM_VOICES; k++) if (sm_vo[k].stage >= 0 && sm_vo[k].track == track) sm_vo[k].stage = -1;
        sm_track_inst[track] = i;
        sm_collect();
        sm_refresh_active();
    }
    pc_unlock();
    return ok;
}
SM_API int pc_sample_get(int track) { return sm_ready && track >= 0 && track < SM_TRACKS ? sm_track_inst[track] : -1; }
SM_API void pc_sample_level(int track, int level)
{
    if (track < 0 || track >= SM_TRACKS) return;
    if (!sm_ready) sm_defaults();
    pc_lock(); sm_track_level[track] = level < 0 ? 0 : level > 100 ? 100 : level; pc_unlock();
}
SM_API int pc_sample_level_get(int track) { return track >= 0 && track < SM_TRACKS ? (sm_ready ? sm_track_level[track] : 50) : 0; }
/* the note the newest recorded voice plays (MIDI number, after the instrument's octave; -1 none): for the tests */
SM_API int pc_sample_last_note(void) { int i, n = -1; long a = -1; for (i = 0; i < SM_VOICES; i++) if (sm_vo[i].stage >= 0 && sm_vo[i].r && sm_vo[i].age > a) { a = sm_vo[i].age; n = sm_vo[i].note + 12 * sm_vo[i].in->oct; } return n; }
SM_API int pc_sample_voices(void) { int i, n = 0; for (i = 0; i < SM_VOICES; i++) n += sm_vo[i].stage >= 0; return n; }
