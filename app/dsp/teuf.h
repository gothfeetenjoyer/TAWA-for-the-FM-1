/* SPDX-License-Identifier: MPL-2.0 */
/* TEUF: the free party layer. A rolling bass and a 303 acid line on the loop's 16ths, and the generator that writes
 * them (and the hats, the clap, the snare) from a seed, against the kick, then lets them mutate as the loop goes round.
 * Platform-free, as the rest of app/dsp: settings from the main loop (tf_set, tf_pattern), the steps from the break
 * engine's clock (brk_step_events) in the render. */
#pragma once
#include <stdint.h>

#define TF_STEPS 32u                     /* a pattern: up to two bars of 16ths */
#define TF_ON 1u                         /* a step's flags: it plays */
#define TF_ACC 2u                        /* accented: louder, its filter opened further */
#define TF_SLIDE 4u                      /* held into the next step, which glides in without a new envelope */
enum { TF_BASS, TF_ACID, TF_VOICES };
enum { TFM_SAW, TFM_REESE, TFM_FM, TFM_N };
enum { TFA_SAW, TFA_FOLD, TFA_FM, TFA_SUPER, TFA_N };
/* TAWA's SYNTH page: fine settings over the ACID and BASS macros, each -50..50 (0: the macro alone) */
enum { TFX_ACUT, TFX_ARES, TFX_AENV, TFX_ADEC, TFX_BCUT, TFX_BPUNCH, TFX_BDEC, TFX_BDRV, TFX_N };
/* its LFO: the shape, where it goes, its rate (a 16th to 32 bars, on the clock) */
enum { TFL_SINE, TFL_TRI, TFL_SAW, TFL_RAMP, TFL_SQUARE, TFL_RANDOM, TFL_N };
enum { TFD_ACUT, TFD_ARES, TFD_AENV, TFD_BCUT, TFD_N };
#define TF_LFO_RATES 10u                 /* 1/16, 1/8, 1/4, 1/2, 1, 2, 4, 8, 16, 32 bars */
typedef struct {
    int8_t note[TF_STEPS];               /* semitones over the key's root */
    uint8_t fl[TF_STEPS];                /* TF_ON, TF_ACC, TF_SLIDE */
    uint8_t len;                         /* steps before it goes round, 1..TF_STEPS (the acid's 12, 14, 15: across the
                                          * bar, round again every four bars) */
} tf_pat_t;

/* the sound, from the main loop (read once a block) */
#define TF_HOLD_OCT 1u                   /* the one-button tweaks held: the acid an octave up, */
#define TF_HOLD_SQUELCH 2u               /* its filter wide open and screaming, */
#define TF_HOLD_SLIDE 4u                 /* every acid step slid into the next */
typedef struct {
    float energy;                        /* ÉNERGIE 0..1: the drive and the grit */
    float acid;                          /* ACID 0..1: its cutoff, resonance and envelope together */
    float bass;                          /* BASS 0..1: the bass's filter and punch */
    float level[TF_VOICES];              /* 0..1 */
    int8_t root;                         /* the key: semitones over A, 0..11 */
    uint8_t mute;                        /* bit v: voice v faded out */
    uint8_t hold;                        /* TF_HOLD_* */
    uint8_t rsv;
    int8_t prog[4];                      /* the bass transposed bar by bar over the four (a composition's chords) */
    uint8_t bmodel;                      /* the bass's oscillator: TFM_SAW, TFM_REESE (two saws apart), TFM_FM */
    uint8_t amodel;                      /* the acid's: TFA_SAW (the 303's), TFA_FOLD (a folded triangle, the rave's),
                                          * TFA_FM (a lead), TFA_SUPER (two saws apart) */
    int8_t syn[TFX_N];                   /* the SYNTH page's, -50..50 (all 0: the sound of the macros alone) */
    uint8_t lrate, ldepth, ldest, lshape;   /* its LFO: rate 0..TF_LFO_RATES-1, depth 0..100 (0: none), TFD_*, TFL_* */
    float bend;                          /* both voices bent, semitones (a PITCH UP build) */
} tf_sound_t;
extern const float tf_ulaw[256];         /* a mu-law byte as -1..1 (the sampled kick's too) */

void tf_init(void);
void tf_set(const tf_sound_t *s);
void tf_set_next(const tf_sound_t *s);  /* in at the next bar line, with the patterns waiting (tf_set before it: never) */
/* the audio interrupt, before tf_render: the speed the voices play at (1; a VINYL BREAK slowing: less), their pitch */
void tf_speed(float sp);
/* the same, before tf_render: the bass silent on these 16ths of the bar (bit s: step s; KICK VAR's added kicks) */
void tf_rests(uint32_t steps);
/* main loop: voice v's pattern, in at the next bar line (at once while stopped) */
void tf_pattern(uint32_t v, const tf_pat_t *p);
/* main loop: voice v's pattern playing (to show it) */
const tf_pat_t *tf_playing(uint32_t v);
/* the audio interrupt: n samples ADDED into out; the steps begun in this block at off[] (rising), their place in four
 * bars idx[] (0..63, as brk_step_events gives them); step_len a 16th in samples */
void tf_render(float *out, uint32_t n, const uint16_t *off, const uint8_t *idx, uint32_t ne, float step_len,
               int playing);

/* ALL NIGHTER: voice v played as a sound module, in the audio interrupt before tf_render (playing 0: the patterns
 * stay out): MIDI note m at velocity vel (1..127; over 100 an accent), held until tf_note_off (m -1: whatever is
 * held). A note while one is held is legato: no new envelope, the acid gliding there */
void tf_note_on(uint32_t v, int32_t m, uint32_t vel);
void tf_note_off(uint32_t v, int32_t m);

/* the generator: the same seed, the same music */
enum { TFB_AUTO, TFB_ROLL, TFB_OFF, TFB_GALLOP, TFB_BOUNCE, TFB_N };
extern const char *const TFB_NAME[TFB_N];
void tf_gen_bass(tf_pat_t *p, uint32_t seed, float energy, uint32_t style);
void tf_gen_acid(tf_pat_t *p, uint32_t seed, float energy);
/* a few steps of voice v's pattern changed (amount 0..1: one to four), the rest kept */
void tf_mutate(tf_pat_t *p, uint32_t v, uint32_t *rnd, float amount);
/* the drums, bar by bar of four (bit s: step s): the closed hat, the clap, the snare; the open hat on every bar */
typedef struct {
    uint16_t hat[4], clap[4], snare[4];
    uint16_t oh;
} tf_drums_t;
/* kind: the hats (bits 0-1: 0 by the energy, 1 the open one alone, 2 tss-ts, 3 rolling), the snare (2-3: 0 a fill at
 * high energy, 1 tribal 3-3-2, 2 the pickups, 3 tribal and a fill), the clap (4-5: 0 by the energy, 1 none, 2 on 2 and
 * 4, 3 on 4); 0 as TEUF 0.1 */
void tf_gen_drums(tf_drums_t *d, uint32_t seed, float energy, uint32_t kind);
void tf_mutate_drums(tf_drums_t *d, uint32_t *rnd, float amount);

/* KICK VAR: a bar's kicks in place of four to the floor, as measured on free party records: everything as it was but the
 * phrase's last beat (the last two at most), where kicks are added, never one taken away (a pause is BREAKDOWN's), the
 * bass out under those alone. Only over a bass on every other 16th, no tribal snare, does the kick itself go off the beat
 * (3-3-2) */
typedef struct {
    uint8_t at;                          /* where in the bar: thirds of a 16th, 0..47 (TF_KSTEP a 16th) */
    uint8_t lvl;                         /* its level, % */
    int8_t semi;                         /* its pitch, semitones over the kick's */
    uint8_t drv;                         /* its drive, % */
} tf_khit_t;
#define TF_KSTEP 3u
#define TF_KHITS 9u
typedef struct {
    uint8_t n;
    uint16_t rest;                       /* the bass silent on these 16ths (tf_rests) */
    tf_khit_t h[TF_KHITS];               /* rising */
} tf_kvar_t;
enum { TFK_BOUNCE, TFK_ROLL, TFK_OFF, TFK_TRIBAL, TFK_N };   /* (OFF: an offbeat or a galloping bass) */
#define TF_KVARS 8u                      /* a kind's: four small, two of the 8th bars, two of the 16th */
const tf_kvar_t *tf_kick_bar(uint32_t kind, uint32_t v);
uint32_t tf_kick_kind(const tf_pat_t *bass, uint32_t snare);   /* (snare: a bar of the groove's, not its fill's) */
/* bar (since the pattern began) of the track seed, varied every 8, 4 or 2 bars (0: never): its variation + 1, 0 none */
uint32_t tf_kick_var(uint32_t seed, uint32_t bar, uint32_t every);
uint32_t tf_kick_held(uint32_t n);       /* its key's nth one + 1: the four strong ones round */
