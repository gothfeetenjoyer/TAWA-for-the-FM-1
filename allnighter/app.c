/* SPDX-License-Identifier: MPL-2.0 */
/* ALL NIGHTER: the FM-1 as Strudel's sound module, "Nuit d'extase". Strudel writes the set and sends notes over
 * USB-MIDI; the FM-1 plays them with TAWA's sounds (app/dsp, shared) and keeps the live controls, Digitakt-like.
 *
 *   MIDI in   channel 10: 36 kick, 38 snare, 39 clap, 42 / 44 hat, 46 open hat. Channel 1 the bass, 2 the acid (notes,
 *             held: legato glides; velocity over 100 an accent). Channel 3 VOX 1, 4 VOX 2: notes 60..75 the voices
 *             1..16 (ui/vox.c). CC on any channel: 20 + 4 x track + n the track's knob n (TP_NAME), 52 + track its mute
 *             (64 and up: muted), 74 the FILTER, 75 the ECHO. The clock, if any, sets the echo's time
 *   MIDI out  channel 16, for Strudel's midin: CC 102 the SECTION (OCT- / OCT+), CC 103 the VARIATION (ALGORITHM on
 *             LIVE), and everything touched as the CC above (the FM-1 as Strudel's controller), the black keys CC 60..70
 *   USB audio the computer plays through the FM-1 (Strudel's own sounds: the hybrid), mixed after the render at LIVE K3's
 *             level; KILL VOX+PC and BLACKOUT cut it at once (plat_usb_play_gain)
 *   Alone     PLAY: SOLO, TAWA's generator (bass, acid, drums, now and then a voice); Strudel's first note stops it,
 *             for good, until PLAY again: it never plays over Strudel
 *
 * The tracks: KICK SNARE CLAP HATS BASS ACID VOX 1 VOX 2, each four knobs (tp, 0..127). Scenes: the mutes, the knobs
 * and the FX, 16 of them. The pages and the controls: ui/screen.c. The render runs in the audio interrupt: the main
 * loop sets single bytes (set.cur) and queues; the render reads them once a block.
 * Part of the unity build (device/unity.c, host/plat_host.c), after the platform: gfx.c and announce.c are in scope. */
#include "kick.h"
#include "perc.h"
#include "teuf.h"
#include "brk_math.h"
#include "../app/samples_data.h"         /* TAWA's sampled kicks (tools/make_samples.py) */
#include "art_data.h"                    /* the photos (tools/make_allnighter_art.py) */

enum { TR_KICK, TR_SNARE, TR_CLAP, TR_HATS, TR_BASS, TR_ACID, TR_VOX1, TR_VOX2, NTR };
static const char *const TR_NAME[NTR] = {"KICK", "SNARE", "CLAP", "HATS", "BASS", "ACID", "VOX 1", "VOX 2"};
static const char *const TP_NAME[NTR][4] = {
    {"LEVEL", "PITCH", "TAIL", "DRIVE"},  {"LEVEL", "TUNE", "DECAY", "TONE"},  {"LEVEL", "TUNE", "DECAY", "TONE"},
    {"LEVEL", "TUNE", "DECAY", "TONE"},   {"LEVEL", "FILTER", "DRIVE", "SOUND"}, {"LEVEL", "CUTOFF", "ECHO", "SOUND"},
    {"LEVEL", "PITCH", "LENGTH", "ECHO"}, {"LEVEL", "PITCH", "LENGTH", "ECHO"}};
enum { G_FILTER, G_ECHO, G_TIME, G_FEED, G_LFO, NG };   /* the FX: 64 the FILTER open; the rest 0..127 */
static const char *const G_NAME[NG] = {"FILTER", "ECHO", "TIME", "FEEDBACK", "LFO"};
enum { SO_ENERGY, SO_ACID, SO_KEY, SO_STYLE, NSO };     /* SOLO's generator */
static const char *const SO_NAME[NSO] = {"ENERGY", "ACID", "KEY", "GROOVE"};
static const char *const BASS_SOUND[TFM_N] = {"SAW", "REESE", "FM"};
static const char *const ACID_SOUND[TFA_N] = {"303", "RAVE", "FM", "SUPER"};
static const char *const TIME_NAME[4] = {"1/8", "3/16", "1/4", "3/8"};
static const float TIME_BEATS[4] = {0.5f, 0.75f, 1.0f, 1.5f};
static const char *const KEY_NAME[12] = {"A", "A#", "B", "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#"};

/* the kicks: TAWA's four samples, then synthesised ones (kick.h presets) */
#define NKICKS (TF_KICKS + 4u)
static const uint8_t KICK_SYNTH[4] = {8u, 0u, 3u, 9u};   /* 909 DRIVE, 909, ROTTERDAM, GABBER */
static const char *kick_name(uint32_t i)
{
    return i < TF_KICKS ? TF_SMP[i].name : KICK_PRESET_NAME[KICK_SYNTH[(i - TF_KICKS) % 4u]];
}

/* ------------------------------------------------------------- settings --- */
#define SET_MAGIC 0x324E4C41u            /* "ALN2" (ALN1, 0.0's: its tempo kept) */
#define NSCENES 16u
typedef struct {
    uint8_t used, mutes, g[NG], tp[NTR][4];
    uint8_t pc_att;                      /* the computer's sound (USB), turned down by this much: 0 as it comes, 127 off */
} scene_t;                               /* 40 bytes */
typedef struct {
    uint32_t magic;
    uint16_t bpm;                        /* SOLO's tempo, and the echo's when no clock comes */
    uint8_t kick;                        /* the kick's sound, 0..NKICKS-1 */
    uint8_t scene;                       /* the scene recalled last, 1..16 (0: none) */
    uint8_t so[NSO];                     /* SOLO's knobs */
    uint32_t seed;                       /* SOLO's track */
    scene_t cur;                         /* what plays now */
    scene_t sc[NSCENES];
} settings_t;
_Static_assert(sizeof(settings_t) <= 3840u, "a store object");
static settings_t set;
static uint8_t set_dirty;                /* changed since the last save: SAVE is lit */
static uint8_t snd_dirty;                /* the sounds to send to the engines (apply) */

static void track_defaults(scene_t *c)
{
    static const uint8_t D[NTR][4] = {{110, 64, 127, 0}, {100, 0, 0, 0}, {100, 0, 0, 0}, {95, 0, 0, 0},
                                      {105, 70, 64, 0},  {95, 70, 30, 0}, {110, 64, 127, 40}, {110, 64, 127, 40}};
    perc_t p;
    uint32_t t, k, pv;
    perc_defaults(&p);
    for (t = 0; t < NTR; t++)
        for (k = 0; k < 4u; k++)
            c->tp[t][k] = D[t][k];
    for (t = TR_SNARE; t <= TR_HATS; t++) {   /* the drums from their 909 presets */
        pv = t == TR_SNARE ? PV_SNARE : t == TR_CLAP ? PV_CLAP : PV_HAT;
        c->tp[t][1] = (uint8_t)(p.v[pv].tune * 127.0f + 0.5f);
        c->tp[t][2] = (uint8_t)(p.v[pv].decay * 127.0f + 0.5f);
        c->tp[t][3] = (uint8_t)(p.v[pv].tone * 127.0f + 0.5f);
    }
    c->mutes = 0u;
    c->g[G_FILTER] = 64u;
    c->g[G_ECHO] = 40u;
    c->g[G_TIME] = 40u;                  /* 3/16 */
    c->g[G_FEED] = 60u;
    c->g[G_LFO] = 0u;
    c->pc_att = 0u;
    c->used = 1u;
}

static void settings_defaults(uint32_t bpm)
{
    uint32_t i;
    set.magic = SET_MAGIC;
    set.bpm = (uint16_t)(bpm >= 100u && bpm <= 200u ? bpm : 150u);
    set.kick = 0u;
    set.scene = 0u;
    set.so[SO_ENERGY] = 80u;
    set.so[SO_ACID] = 70u;
    set.so[SO_KEY] = 9u;                 /* F# */
    set.so[SO_STYLE] = 0u;
    set.seed = 0x2E1Fu;
    track_defaults(&set.cur);
    for (i = 0; i < NSCENES; i++)
        set.sc[i].used = 0u;
}

/* ------------------------------------------------------------- the sound --- */
/* main loop -> render: single bytes and words */
static volatile uint8_t solo;            /* SOLO playing */
static volatile uint8_t solo_restart;    /* PLAY: from its first step */
static volatile uint8_t strudel;         /* Strudel's notes came in: SOLO gave way */
static volatile uint32_t last_note_blk;  /* the render's block of the last note from MIDI */
static volatile uint8_t kill;            /* the black keys held: bit TR_* silenced now */
enum { FH_LP = 1, FH_HP = 2, FH_THROW = 4, FH_FILL = 8, FH_LFO = 16 };
static volatile uint8_t fx_hold;         /* FH_*: the black keys' effects held, and the LFO switched on */
static volatile uint8_t pad_req[NTR];    /* the white keys' hits (counts), VOX's: pad_slot */
static volatile uint8_t pad_slot[2];
static volatile uint32_t hits[NTR];      /* each track's hits so far (the screen lights what plays) */
static volatile uint32_t blocks;         /* the render's blocks so far */
static volatile uint8_t sq_step;         /* SOLO's 16th in four bars, 0..63 (the screen) */
static volatile uint32_t sq_bars;        /* SOLO's bars so far (the main loop's variations) */
static volatile float clk_bpm;           /* the MIDI clock's tempo, 0 none */
static volatile uint32_t clk_blk;        /* the block of its last tick */
#define CCQ 32u
static volatile uint32_t cc_q[CCQ], cc_w;   /* CC from MIDI, for the main loop: (cc << 8) | value */
static uint32_t cc_r;
static volatile uint32_t midi_seen;      /* messages in (the MIDI page) */
static volatile uint32_t midi_last;

/* SOLO's drums, double-buffered as tf_pattern: the main loop writes the back one, the render swaps at a bar line */
static tf_drums_t sq_dr[2];
static volatile uint8_t sq_front, sq_pend, sq_busy;
static tf_pat_t sq_bass, sq_acid;        /* SOLO's bass and acid as generated (the engine has its own copy) */

#include "ui/vox.c"                      /* the voices: their store, their SysEx, their players */

#define LAT APP_BLOCK                    /* MIDI's notes a block late, where they landed in it: no jitter */
static uint16_t k_at[8], p_at[16], t_off[4];
static uint8_t p_who[16], t_idx[4];
static uint32_t k_n, p_n, t_n;

static void add_kick(uint32_t at)
{
    uint32_t i;
    if (k_n >= 8u)
        return;
    for (i = k_n++; i && k_at[i - 1u] > at; i--)   /* (rising, as kick_render wants them) */
        k_at[i] = k_at[i - 1u];
    k_at[i] = (uint16_t)at;
}
static void add_perc(uint32_t at, uint8_t who)
{
    uint32_t i;
    for (i = 0; i < p_n; i++)
        if (p_at[i] == at) {
            p_who[i] |= who;
            return;
        }
    if (p_n >= 16u)
        return;
    for (i = p_n++; i && p_at[i - 1u] > at; i--) {
        p_at[i] = p_at[i - 1u];
        p_who[i] = p_who[i - 1u];
    }
    p_at[i] = (uint16_t)at;
    p_who[i] = who;
}
static void drum_hit(uint32_t tr, uint32_t at, int open)
{
    if ((set.cur.mutes | kill) >> tr & 1u)
        return;
    if (tr == TR_KICK)
        add_kick(at);
    else
        add_perc(at, (uint8_t)(1u << (tr == TR_SNARE ? PV_SNARE : tr == TR_CLAP ? PV_CLAP : open ? PV_STAB : PV_HAT)));
    hits[tr]++;
}

static void midi_in(void)                /* audio interrupt: the packets that came in */
{
    static uint32_t ck_n, ck_t0;
    uint32_t pkt, now = plat_ticks24();
    int port;
    while (plat_midi_in(&pkt, &port)) {
        uint32_t st = pkt >> 8 & 0xFFu, d1 = pkt >> 16 & 0x7Fu, d2 = pkt >> 24 & 0x7Fu, ch = st & 0x0Fu;
        uint32_t age = (now - plat_midi_in_t24()) / 544u, at = age >= LAT ? 0u : LAT - 1u - age;   /* (544 ticks a
                                          * sample at 24 MHz) */
        if (st == 0xF8u) {               /* the clock: its tempo over each 24 ticks (a beat) */
            uint32_t t = plat_midi_in_t24();
            if (blocks - clk_blk > 100u)
                ck_n = 0u;
            clk_blk = blocks;
            if (!ck_n)
                ck_t0 = t;
            if (++ck_n > 24u) {
                float b = 1.44e9f / (float)(t - ck_t0 ? t - ck_t0 : 1u);   /* (60 s x 24 MHz over a beat's ticks) */
                clk_bpm = b > 40.0f && b < 300.0f ? b : 0.0f;
                ck_n = 1u;
                ck_t0 = t;
            }
            continue;
        }
        if (st >= 0xF0u)
            continue;
        midi_seen++;
        midi_last = pkt;
        if ((st & 0xF0u) == 0xB0u) {     /* CC: to the main loop */
            if (cc_w - cc_r < CCQ) {
                cc_q[cc_w % CCQ] = d1 << 8 | d2;
                cc_w++;
            }
            continue;
        }
        if ((st & 0xF0u) == 0x80u || ((st & 0xF0u) == 0x90u && !d2)) {
            if (ch == 0u || ch == 1u)
                tf_note_off(ch == 0u ? TF_BASS : TF_ACID, (int32_t)d1);
            continue;
        }
        if ((st & 0xF0u) != 0x90u)
            continue;
        strudel = 1u;                    /* a note: Strudel has the set now */
        solo = 0u;
        last_note_blk = blocks;
        if (ch == 9u) {
            uint32_t tr = d1 == 35u || d1 == 36u ? TR_KICK : d1 == 38u || d1 == 40u ? TR_SNARE : d1 == 39u ? TR_CLAP
                        : d1 == 42u || d1 == 44u || d1 == 46u ? TR_HATS : NTR;
            if (tr < NTR)
                drum_hit(tr, at, d1 == 46u);
        } else if (ch == 0u || ch == 1u) {
            uint32_t tr = ch == 0u ? TR_BASS : TR_ACID;
            if (!((set.cur.mutes | kill) >> tr & 1u)) {
                tf_note_on(ch == 0u ? TF_BASS : TF_ACID, (int32_t)d1, d2);
                hits[tr]++;
            }
        } else if ((ch == 2u || ch == 3u) && d1 >= 60u && d1 < 76u)
            vox_start(ch - 2u, d1 - 60u, at);
    }
}

/* SOLO: TAWA's generator on its own 16ths; the kick four to the floor, the drums from sq_dr, a voice now and then */
static float sq_until;
static uint32_t sq_q, sq_rnd = 0x9E3779B9u;
static void solo_steps(uint32_t n, float sp16)
{
    float t = sq_until;
    if (solo_restart) {
        solo_restart = 0u;
        t = 0.0f;
        sq_q = 0u;
    }
    while (t < (float)n && t_n < 4u) {
        uint32_t q = sq_q, s = q & 15u, bar = q >> 4, at = (uint32_t)t;
        const tf_drums_t *d;
        if (!s && sq_pend && !sq_busy) { /* a bar line: SOLO's next drums come in */
            sq_front ^= 1u;
            sq_pend = 0u;
        }
        d = &sq_dr[sq_front & 1u];
        if (!s)
            sq_bars++;
        if (!(s & 3u))
            drum_hit(TR_KICK, at, 0);
        if (d->hat[bar] >> s & 1u)
            drum_hit(TR_HATS, at, 0);
        if (d->oh >> s & 1u)
            drum_hit(TR_HATS, at, 1);
        if (d->clap[bar] >> s & 1u)
            drum_hit(TR_CLAP, at, 0);
        if ((d->snare[bar] >> s & 1u) || (fx_hold & FH_FILL))
            drum_hit(TR_SNARE, at, 0);
        if (!s && !(sq_bars & 7u)) {     /* every 8 bars, one time in two: a voice, if there are any */
            sq_rnd = sq_rnd * 1664525u + 1013904223u;
            if (sq_rnd >> 31)
                vox_start(0u, vox_pick(sq_rnd >> 8), at);
        }
        if ((sq_bass.fl[q % (sq_bass.len ? sq_bass.len : 16u)] & TF_ON) && !((set.cur.mutes | kill) >> TR_BASS & 1u))
            hits[TR_BASS]++;             /* (the screen's: what the patterns play, read where the main loop keeps them) */
        if ((sq_acid.fl[q % (sq_acid.len ? sq_acid.len : 16u)] & TF_ON) && !((set.cur.mutes | kill) >> TR_ACID & 1u))
            hits[TR_ACID]++;
        t_off[t_n] = (uint16_t)at;
        t_idx[t_n++] = (uint8_t)q;
        sq_step = (uint8_t)q;
        sq_q = (q + 1u) & 63u;
        t += sp16;
    }
    sq_until = t - (float)n;
}

/* the FX on the mix: the DJ filter (its LFO), the dub echo (int16 line in the pool) */
#define ECHO_N 32768u
static int16_t echo_buf[ECHO_N] PLAT_POOL;
static uint32_t echo_w;
static float echo_d = 10000.0f, echo_lp, echo_hp, f_now, f1, f2, lfo_ph;
static float kbuf[APP_BLOCK], pbuf[APP_BLOCK], sbuf[APP_BLOCK], vbuf[2][APP_BLOCK], gain_now, bus[5];

static float tempo_now(void) { return clk_bpm > 0.0f && blocks - clk_blk < 200u ? clk_bpm : (float)set.bpm; }

void app_render(int32_t *lr, uint32_t n, uint32_t master_q12)
{
    static uint8_t pad_seen[NTR];
    const scene_t *c = &set.cur;
    uint32_t i, t, kl = kill, fh = fx_hold;
    float gain = (float)master_q12 / 4096.0f * 8300000.0f, bpm = tempo_now(), sp16 = 44100.0f * 15.0f / bpm;
    float want[5], send[5], fb, mix, fk, fa1, fa2, fa3, fkk = 1.1f, ft, dt;
    k_n = p_n = t_n = 0u;
    midi_in();
    for (t = 0; t < NTR; t++)            /* the white keys' hits */
        if (pad_req[t] != pad_seen[t]) {
            pad_seen[t] = pad_req[t];
            if (t >= TR_VOX1)
                vox_start(t - TR_VOX1, pad_slot[t - TR_VOX1], 0u);
            else if (t < TR_BASS)
                drum_hit(t, 0u, 0);
        }
    if (solo)
        solo_steps(n, sp16);
    blocks++;
    kick_render(kbuf, n, k_at, k_n);
    perc_render(pbuf, n, p_at, p_who, p_n);
    for (i = 0; i < n; i++)
        sbuf[i] = 0.0f;
    tf_render(sbuf, n, t_off, t_idx, t_n, sp16, solo);
    vox_render(vbuf[0], vbuf[1], n);
    /* the buses: KICK, DRUMS (snare clap hats), SYNTH (bass acid: their mutes the engine's), VOX 1, VOX 2; a black key
     * fades its bus out at once */
    want[0] = kl >> TR_KICK & 1u ? 0.0f : 0.9f;
    want[1] = (kl & (1u << TR_SNARE | 1u << TR_CLAP | 1u << TR_HATS)) == (1u << TR_SNARE | 1u << TR_CLAP | 1u << TR_HATS)
              ? 0.0f : 0.75f;
    want[2] = 1.0f;
    want[3] = (kl >> TR_VOX1 & 1u) ? 0.0f : (float)c->tp[TR_VOX1][0] * (1.0f / 127.0f);
    want[4] = (kl >> TR_VOX2 & 1u) ? 0.0f : (float)c->tp[TR_VOX2][0] * (1.0f / 127.0f);
    send[0] = 0.0f;
    send[1] = 0.0f;
    send[2] = (float)c->tp[TR_ACID][2] * (1.0f / 127.0f);
    send[3] = (float)c->tp[TR_VOX1][3] * (1.0f / 127.0f);
    send[4] = (float)c->tp[TR_VOX2][3] * (1.0f / 127.0f);
    if (fh & FH_THROW)                   /* ECHO THROW: everything into the echo, it feeding back long */
        for (t = 0; t < 5u; t++)
            send[t] = 1.0f;
    fb = fh & FH_THROW ? 0.86f : (float)c->g[G_FEED] * (0.82f / 127.0f);
    mix = fh & FH_THROW ? 0.9f : (float)c->g[G_ECHO] * (1.0f / 127.0f);
    dt = 44100.0f * 60.0f / bpm * TIME_BEATS[c->g[G_TIME] * 4u / 128u];
    dt = dt > (float)(ECHO_N - 4u) ? (float)(ECHO_N - 4u) : dt;
    /* the filter: FILTER's knob, the black keys' sweeps, the LFO (a low-pass breathing over two bars) */
    ft = ((float)c->g[G_FILTER] - 64.0f) * (1.0f / 63.0f);
    if (fh & FH_LP)
        ft = -0.75f;
    else if (fh & FH_HP)
        ft = 0.65f;
    else if ((fh & FH_LFO) && c->g[G_LFO]) {
        lfo_ph += (float)n / (sp16 * 32.0f);
        lfo_ph -= lfo_ph >= 1.0f ? 1.0f : 0.0f;
        ft -= (float)c->g[G_LFO] * (0.7f / 127.0f) * (0.5f + 0.5f * brk_sin_turns(lfo_ph));
    }
    ft = brk_clampf(ft, -1.0f, 1.0f);
    f_now += (ft - f_now) * (fh & (FH_LP | FH_HP) ? 0.08f : 0.25f);   /* (the sweeps take a moment: a sweep) */
    fk = f_now < 0.0f ? 18000.0f * brk_exp2f(f_now * 8.0f) : 20.0f * brk_exp2f(f_now * 9.0f);
    fk = brk_tan_pi(brk_clampf(fk, 20.0f, 18000.0f) / 44100.0f);
    fa1 = 1.0f / (1.0f + fk * (fk + fkk));
    fa2 = fk * fa1;
    fa3 = fk * fa2;
    for (i = 0; i < n; i++) {
        float x[5], dry = 0.0f, ein = 0.0f, y, v1, v2, v3, r, e;
        uint32_t ri;
        x[0] = kbuf[i];
        x[1] = pbuf[i];
        x[2] = sbuf[i];
        x[3] = vbuf[0][i];
        x[4] = vbuf[1][i];
        for (t = 0; t < 5u; t++) {
            bus[t] += (want[t] - bus[t]) * 0.003f;
            dry += x[t] * bus[t];
            ein += x[t] * bus[t] * send[t];
        }
        echo_d += (dt - echo_d) * 0.0002f;   /* (a new time glides there: tape) */
        r = (float)(echo_w & (ECHO_N - 1u)) - echo_d;
        r += r < 0.0f ? (float)ECHO_N : 0.0f;
        ri = (uint32_t)r;
        e = (float)echo_buf[ri & (ECHO_N - 1u)] + (r - (float)ri) *
            (float)(echo_buf[(ri + 1u) & (ECHO_N - 1u)] - echo_buf[ri & (ECHO_N - 1u)]);
        e *= 1.0f / 16000.0f;
        echo_lp += (e - echo_lp) * 0.35f;    /* (dub: darker, thinner each time round) */
        echo_hp += (echo_lp - echo_hp) * 0.03f;
        v1 = brk_soft(ein + (echo_lp - echo_hp) * fb);
        echo_buf[echo_w & (ECHO_N - 1u)] = (int16_t)(v1 * 16000.0f);
        echo_w++;
        y = dry + e * mix;
        if (f_now < -0.01f || f_now > 0.01f) {   /* the filter (Zavalishin's SVF): low-pass left, high-pass right */
            v3 = y - f2;
            v1 = fa1 * f1 + fa2 * v3;
            v2 = f2 + fa2 * f1 + fa3 * v3;
            f1 = 2.0f * v1 - f1;
            f2 = 2.0f * v2 - f2;
            y = f_now < 0.0f ? v2 : y - fkk * v1 - v2;
        } else
            f1 = f2 = 0.0f;
        y = brk_clampf(y, -3.0f, 3.0f);
        y = y * (27.0f + y * y) / (27.0f + 9.0f * y * y);   /* soft clip (tanh's Padé) */
        gain_now += (gain - gain_now) * 0.004f;
        lr[2 * i] = lr[2 * i + 1] = (int32_t)(y * gain_now);
    }
    if (!(f1 > -50.0f && f1 < 50.0f && f2 > -50.0f && f2 < 50.0f))
        f1 = f2 = 0.0f;                  /* (a guard: no NaN or runaway stays) */
    if (!(echo_lp > -10.0f && echo_lp < 10.0f && echo_hp > -10.0f && echo_hp < 10.0f))
        echo_lp = echo_hp = 0.0f;
}

void app_panic(void)
{
    solo = 0u;
    kill = 0xFFu;
    vox_panic();
}

/* main loop: the knobs to the engines */
static kick_t kick_base;
static void kick_choose(void)
{
    uint32_t i = set.kick % NKICKS;
    if (i < TF_KICKS) {
        kick_defaults(&kick_base);
        kick_set_sample(TF_SMP[i].pcm, TF_SMP[i].len, 1.0f);
    } else {
        kick_set_sample(0, 0u, 1.0f);
        kick_preset(&kick_base, KICK_SYNTH[i - TF_KICKS]);
    }
    snd_dirty = 1u;
}
static void apply(void)
{
    const scene_t *c = &set.cur;
    kick_t k = kick_base;
    int8_t syn[KS_N] = {0};
    perc_t p;
    tf_sound_t s = {0};
    uint32_t t;
    float f;
    snd_dirty = 0u;
    k.volume = (float)c->tp[TR_KICK][0] * (1.0f / 127.0f);
    syn[KS_DROP] = (int8_t)(((int32_t)c->tp[TR_KICK][1] - 64) * 50 / 64);
    f = (float)c->tp[TR_KICK][2] * (1.0f / 127.0f);
    if (set.kick < TF_KICKS) {           /* a sample: TAIL its length, DRIVE a soft clip (kick.c's sample path) */
        k.intensity = (float)c->tp[TR_KICK][3] * (1.0f / 127.0f);
        KICK_TERROR(&k) = 0u;
        k.l[KL_SUB].decay = 0.5f * f;
    } else {                             /* a synthesised kick: TAIL its sub's decay, DRIVE on top of its own */
        k.l[KL_SUB].decay = brk_clampf(kick_base.l[KL_SUB].decay * (0.3f + 1.4f * f), 0.0f, 1.0f);
        k.intensity += (1.0f - k.intensity) * (float)c->tp[TR_KICK][3] * (1.0f / 127.0f);
    }
    kick_set(&k);
    kick_set_synth(syn);
    perc_defaults(&p);
    for (t = TR_SNARE; t <= TR_HATS; t++) {
        perc_voice_t *v = &p.v[t == TR_SNARE ? PV_SNARE : t == TR_CLAP ? PV_CLAP : PV_HAT];
        v->level = (float)c->tp[t][0] * (1.0f / 127.0f);
        v->tune = (float)c->tp[t][1] * (1.0f / 127.0f);
        v->decay = (float)c->tp[t][2] * (1.0f / 127.0f);
        v->tone = (float)c->tp[t][3] * (1.0f / 127.0f);
    }
    p.v[PV_STAB] = p.v[PV_HAT];          /* the open hat: the hat, longer */
    p.v[PV_STAB].decay = brk_clampf(p.v[PV_HAT].decay + 0.35f, 0.0f, 1.0f);
    p.volume = 0.9f;
    perc_set(&p);
    s.level[TF_BASS] = (float)c->tp[TR_BASS][0] * (1.0f / 127.0f);
    s.bass = (float)c->tp[TR_BASS][1] * (1.0f / 127.0f);
    s.energy = (float)c->tp[TR_BASS][2] * (1.0f / 127.0f);
    s.bmodel = (uint8_t)(c->tp[TR_BASS][3] * TFM_N / 128u);
    s.level[TF_ACID] = (float)c->tp[TR_ACID][0] * (1.0f / 127.0f);
    s.acid = (float)c->tp[TR_ACID][1] * (1.0f / 127.0f);
    s.amodel = (uint8_t)(c->tp[TR_ACID][3] * TFA_N / 128u);
    s.root = (int8_t)(set.so[SO_KEY] % 12u);
    s.mute = (uint8_t)(((c->mutes | kill) >> TR_BASS & 1u) << TF_BASS | ((c->mutes | kill) >> TR_ACID & 1u) << TF_ACID);
    tf_set(&s);
}

/* SOLO's music from its seed and knobs (main loop): a new track, or one part of it new */
enum { GEN_ALL, GEN_BASS, GEN_ACID, GEN_DRUMS };
static tf_drums_t sq_drums;
static void solo_drums(const tf_drums_t *d)
{
    sq_busy = 1u;
    sq_dr[(sq_front & 1u) ^ 1u] = *d;
    __asm__ volatile("" ::: "memory");
    sq_pend = 1u;
    sq_busy = 0u;
}
static void solo_gen(uint32_t what)
{
    float e = (float)set.so[SO_ENERGY] * (1.0f / 127.0f);
    uint32_t sd = set.seed;
    if (what == GEN_ALL || what == GEN_BASS) {
        tf_gen_bass(&sq_bass, sd * 3u + 1u, e, set.so[SO_STYLE] % TFB_N);
        tf_pattern(TF_BASS, &sq_bass);
    }
    if (what == GEN_ALL || what == GEN_ACID) {
        tf_gen_acid(&sq_acid, sd * 5u + 2u, (float)set.so[SO_ACID] * (1.0f / 127.0f));
        tf_pattern(TF_ACID, &sq_acid);
    }
    if (what == GEN_ALL || what == GEN_DRUMS) {
        tf_gen_drums(&sq_drums, sd * 7u + 3u, e, (sd >> 4) & 0x3Fu);
        solo_drums(&sq_drums);
    }
}
static void solo_vary(void)              /* every 8 bars: a few notes and hits changed, always from the seed's */
{
    static uint32_t rnd = 0x1234567u;
    tf_pat_t b = sq_bass, a = sq_acid;
    tf_drums_t d = sq_drums;
    float amt = 0.2f + 0.6f * (float)set.so[SO_ENERGY] * (1.0f / 127.0f);
    tf_mutate(&b, TF_BASS, &rnd, amt);
    tf_mutate(&a, TF_ACID, &rnd, amt);
    tf_mutate_drums(&d, &rnd, amt);
    tf_pattern(TF_BASS, &b);
    tf_pattern(TF_ACID, &a);
    solo_drums(&d);
}

void app_init(void)
{
    uint32_t old[2];
    if (plat_store_load(OBJ_SETTINGS, &set, sizeof set) != (int)sizeof set || set.magic != SET_MAGIC
        || set.bpm < 100u || set.bpm > 200u) {
        uint32_t bpm = 150u;             /* (0.0's settings: its tempo) */
        if (plat_store_load(OBJ_SETTINGS, old, sizeof old) == 8 && old[0] == 0x314E4C41u)
            bpm = old[1] & 0xFFFFu;
        settings_defaults(bpm);
    }
    set.kick %= NKICKS;
    set.scene %= NSCENES + 1u;
    kick_init();
    perc_init();
    tf_init();
    kick_choose();
    apply();
    solo_gen(GEN_ALL);
    vox_init();
}

static void main_cc(void)                /* main loop: Strudel's CC */
{
    while (cc_r != cc_w) {
        uint32_t m = cc_q[cc_r % CCQ], c = m >> 8, v = m & 0x7Fu;
        cc_r++;
        if (c >= 20u && c < 20u + 4u * NTR)
            set.cur.tp[(c - 20u) / 4u][(c - 20u) % 4u] = (uint8_t)v;
        else if (c >= 52u && c < 52u + NTR)
            set.cur.mutes = (uint8_t)(v >= 64u ? set.cur.mutes | 1u << (c - 52u) : set.cur.mutes & ~(1u << (c - 52u)));
        else if (c == 74u)
            set.cur.g[G_FILTER] = (uint8_t)v;
        else if (c == 75u)
            set.cur.g[G_ECHO] = (uint8_t)v;
        else
            continue;
        snd_dirty = 1u;
    }
}

#include "ui/screen.c"                   /* the pages and the controls */
