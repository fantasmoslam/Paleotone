/* SPDX-License-Identifier: GPL-3.0-only */
/* T-WRECKS: Paleotone's sounds as voices for the layers (pt.c). Each layer that has one is a Paleotone part: its
 * sound one of its list (PT_N[layer]), its notes the layer's, its output read as floats (mono, about +-1 at a full
 * voice). Everything here runs where amb.c's render runs (the audio interrupt), after pt_init. */
#pragma once
#include <stdint.h>

enum { PT_DRONE, PT_SEQ, PT_LEAD, PT_SEQ2, PT_NLAYER };
enum { PT_CALLS = PT_NLAYER, PT_NPART };
#ifdef EN_DESKTOP                               /* (NightClaw PC: SAURUS's other twelve creatures after the eight, then
                                                 * Layered SAURUS 2's twenty-two, then Big Rex) */
#define PT_NCALL 43
#else
#define PT_NCALL 8
#endif
/* the sounds each layer offers (pt.c PT_LIST's); a layer's voice knob has them after its own voices */
#ifdef EN_DESKTOP                               /* NightClaw PC: the modelled instruments after them (pt.c) */
#define PT_NMD_DRONE 8
#define PT_NMD_SEQ 18
#define PT_NMD_LEAD 19
#else
#define PT_NMD_DRONE 0
#define PT_NMD_SEQ 0
#define PT_NMD_LEAD 0
#endif
#ifdef EN_DESKTOP                               /* NightClaw PC: the playable dinosaur voices (Layered SAURUS 2), last */
#define PT_NDN_DRONE 1
#define PT_NDN_LEAD 1
#else
#define PT_NDN_DRONE 0
#define PT_NDN_LEAD 0
#endif
#define PT_NDRONE (30 + PT_NMD_DRONE + PT_NDN_DRONE)
#define PT_NSEQ (26 + PT_NMD_SEQ)
#define PT_NLEAD (22 + PT_NMD_LEAD + PT_NDN_LEAD)
#define PT_NSEQ2 (38 + PT_NMD_SEQ)
extern const uint8_t PT_N[PT_NPART];

void pt_init(void);
void pt_clean_organ(int on); /* clean Temple support in the approved taiko scene */
const char *pt_name(int layer, int k);          /* its name as the screen shows it (9 characters at most) */
int pt_mono(int layer, int k);                  /* 1: a mono sound (one note at a time) */
void pt_sound(int layer, int k);                /* the layer plays sound k of its list; k < 0: none (its own voice) */
int pt_is(int layer);                           /* the sound the layer plays + 1, 0: none */
/* a note (MIDI 0..127, velocity 1..127); gate: samples until it lets go by itself (0: until pt_note_off) */
void pt_note_on(int layer, int note, int vel, uint32_t gate);
void pt_note_off(int layer, int note);
#ifdef EN_DESKTOP
void pt_bend(int layer, float semis);            /* NightClaw PC: pitch bend, semitones */
/* NightClaw PC: what the modelled instruments (MODEL) take from the layer: its Tone (1 at the knob's middle, moved by
 * its Movement; 0: none, the Drone's Colour filters it as every Drone sound), the Lead's Vibrato knob (-1: none), its
 * glide (ms), its key velocity (0..1). Other sounds ignore it */
void pt_desktop_expr(int layer, float tone, float vib, float glide_ms, float vel);
int pt_is_model(int layer);                     /* 1: the layer plays a modelled instrument */
#endif
void pt_notes_off(int layer);                   /* everything it holds let go (its tails ring on) */
void pt_quiet(int layer);                       /* everything it plays, now (a voice change, a panic) */
/* the next n samples of the layer into out (written, not added); 0: nothing sounds (out left as it was) */
int pt_render(int layer, float *out, uint32_t n);
int pt_voices(void);                            /* Paleotone's voices sounding now, every layer's (of 8) */

/* Original TRIBE kit's BOOM, SKIN and LOG models, independent of melodic voices. */
void pt_skin_hit(int lane, int velocity, int tone, int decay);
int pt_skin_render(float *out, uint32_t n);
void pt_skin_quiet(void);

void pt_envelope(int layer,int stage,int value);
int pt_envelope_value(int layer,int stage);
uint32_t pt_envelope_ms10(int value);
#ifdef EN_DESKTOP
/* NightClaw PC: SAURUS's controls on a layer playing a SAURUS voice (pt.c): CALL SIZE SWOOP LEN GROWL BRTH MOUTH WILD,
 * the LFO's RATE WAVE SYNC FADE, its depth to the pitch, the mouth and the level, the envelope's to the mouth */
enum { PT_NSAU = 16, PT_SAU_OWN = -32768 };
int pt_is_saurus(int layer);                    /* 1: it plays a SAURUS voice (Classic or SAURUS 2) */
void pt_saurus(int layer, int k, int value);    /* set control k (PT_SAU_OWN: the voice's own again) */
int pt_saurus_value(int layer, int k);          /* what it plays now */
int pt_saurus_own(int layer, int k);            /* the voice's own */
void pt_saurus_range(int layer, int snd, int k, int *lo, int *hi);   /* for sound snd of the layer's list */
void pt_saurus_text(int layer, int snd, int k, int value, char *out);   /* as SAURUS shows it (12 bytes) */
int pt_saurus_preset(int layer, int k, int ctl); /* sound k's own control ctl, PT_SAU_OWN: not a SAURUS voice */
void pt_lfo_tempo(int bpm);                     /* the scene's tempo, for an LFO's SYNC */
#endif
