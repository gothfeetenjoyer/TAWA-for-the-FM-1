/* SPDX-License-Identifier: MPL-2.0 */
/* TAWA: the player's voices, eight, cut and sent by the PC's page (app.c VO_AT): IMA ADPCM read where it lies in the
 * flash as it plays, one at a time, repitched by its speed as a sampler's, a low-pass or a high-pass, its level under
 * the kick's envelope. The app says when (a key, a step) and mixes it (its echo, the synths stepping back under it) */
#pragma once
#include <stdint.h>

#define TV_N 8u
#define TV_BLOCK 256u                   /* (the most samples a render) */
/* a voice's settings: TUNE (semitones, -12..12), FILTER (-50..-1 low-pass, 0 none, 1..50 high-pass), ECHO (its send,
 * %), LEVEL (%): the four a step can have its own of (TV_FREE: the voice's); then DIP (how far the synths step back, %)
 * and MODE: bits 0-1 how a key plays it (TV_ONCE ..), 2-3 where it starts (TV_NOW ..) */
enum { TV_TUNE, TV_FLT, TV_ECHO, TV_LVL, TV_LOCKS, TV_DIP = TV_LOCKS, TV_MODE, TV_SET };
enum { TV_ONCE, TV_GATE, TV_LOOP };
enum { TV_NOW, TV_BEAT, TV_BAR };
#define TV_FREE (-128)

void tv_sets(const int8_t (*s)[TV_SET]);   /* the eight's settings, read where they lie, once a block */
void tv_sample(uint32_t v, const uint8_t *adpcm, uint32_t n, uint32_t rate);   /* n 0: none; stops it if it sounds */
/* the render's: voice v from sample `at` of the next block, instead of the one sounding; lock: its own TV_LOCKS (a step's)
 * or 0; key: a key's, which holds it as MODE says (a step's plays through) */
void tv_start(uint32_t v, const int8_t *lock, int key, uint32_t at);
/* the block's samples into out (0 where nothing sounds), duck (0..1) taking its level down; held: its key still down;
 * speed: the tape's (1). 0: silence, out left alone */
int tv_render(float *out, const float *duck, uint32_t n, float speed, int held);
float tv_echo(void);                     /* the one sounding: its ECHO, its DIP, 0..1 (0 none) */
float tv_dip(void);
uint32_t tv_playing(void);               /* the one sounding + 1 in bits 0-7, how far in 8-15 (0..255); 0 none */
float tv_flt_hz(int32_t flt);            /* FILTER's cutoff */
