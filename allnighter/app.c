/* SPDX-License-Identifier: MPL-2.0 */
/* ALL NIGHTER 2: the FM-1 as Strudel's controller, "Nuit d'extase". The computer makes the sound (Strudel, the
 * player's own samples); the FM-1 mixes it and plays it by hand, Digitakt-like: eight tracks (a Strudel orbit each),
 * their mutes, solos, filters, sends and macros, their variations, scenes and a morph between two, the performance
 * effects on the black keys, sixteen pads. The kit on the computer (allnighter/strudel/fm1ctl.js, on the site) does
 * the sound: what this firmware sends it acts at once on Strudel's own audio graph (a console strip on each orbit).
 *
 *   MIDI out  track n on channel n (1..8): CC 7 LEVEL, 74 FILTER (64 open), 13 ECHO, 91 REVERB, 16..19 MACRO 1..4,
 *             20 MUTE, 21 SOLO, 22 VARIATION (0..7), 24 MUTE AT THE BAR, 25 LFO. Channel 16: CC 1 FILTER, 2 ECHO, 3
 *             REVERB, 4 DRIVE, 5 ECHO TIME, 6 FEEDBACK, 8 REVERB SIZE, 9 LFO RATE, 10..13 the pads' LEVEL, PITCH, CUT,
 *             ECHO, 30..40 the black keys (127 held, 0 let go), 102 SECTION, 103 VARIATION, 110 PLAY, 111 REC;
 *             notes 36..51 the pads
 *   SysEx in  F0 7D 41 4E, then 10 hello (the whole state goes out: dump), 11 a name (tracks 0..8, pads 16..31,
 *             macros 32 + 4 x track + n), 12 the meters, 13 the beat (step, bar, tempo, section, the variations
 *             playing), 14 a text to show
 *   SysEx out F0 7D 41 4E 50 major minor: the answer to hello
 *
 * No sound here (app_render is silence): no audio deadline, flash writes free. The pages and the controls: ui/screen.c.
 * Part of the unity build (device/unity.c, host/plat_host.c), after the platform: gfx.c and announce.c are in scope. */
#include "art_data.h"                    /* the photos (tools/make_allnighter_art.py) */

#define AN_MAJOR 2u
#define AN_MINOR 0u
#define NTR 8u                           /* the tracks (Strudel's orbits 101..108) */
enum { TP_LEVEL, TP_FILTER, TP_ECHO, TP_REVERB, TP_M1, TP_M2, TP_M3, TP_M4, TP_LFO, NTP };   /* a track's values */
static const uint8_t TP_CC[NTP] = {7u, 74u, 13u, 91u, 16u, 17u, 18u, 19u, 25u};
static const char *const TP_NAME[NTP] = {"LEVEL", "FILTER", "ECHO", "REVERB", "M1", "M2", "M3", "M4", "LFO"};
enum { GP_FILTER, GP_ECHO, GP_REVERB, GP_DRIVE, GP_ETIME, GP_EFB, GP_RSIZE, GP_LRATE, GP_PLEVEL, GP_PPITCH, GP_PCUT,
       GP_PECHO, NGP };                  /* the master's, the FX's and the pads' */
static const uint8_t GP_CC[NGP] = {1u, 2u, 3u, 4u, 5u, 6u, 8u, 9u, 10u, 11u, 12u, 13u};
static const char *const GP_NAME[NGP] = {"FILTER", "ECHO", "REVERB", "DRIVE", "TIME", "FEEDBACK", "SIZE", "LFO RATE",
                                         "LEVEL", "PITCH", "CUT", "ECHO"};
enum { CC_MUTE = 20, CC_SOLO = 21, CC_VAR = 22, CC_MUTEQ = 24, CC_BLACK = 30, CC_SECTION = 102, CC_VARIATION = 103,
       CC_PLAY = 110, CC_REC = 111 };
#define NBK 11u
#define NPADS 16u
#define PAD_NOTE 36u

/* ------------------------------------------------------------- settings --- */
#define SET_MAGIC 0x334E4C41u            /* "ALN3": ALL NIGHTER 2's (1's settings are not read) */
#define NSCENES 16u
typedef struct {
    uint8_t used, mutes, solos, rsv;
    uint8_t tp[NTR][NTP];
    uint8_t var[NTR];
    uint8_t g[NGP];
} scene_t;                               /* 96 bytes */
typedef struct {
    uint32_t magic;
    uint8_t scene;                       /* the scene recalled last, 1..16 (0: none) */
    uint8_t morph_a, morph_b;            /* PRESET's morph: from scene A to scene B (0..15) */
    uint8_t mute_bar;                    /* 1: a mute waits for the bar line */
    scene_t cur;                         /* what plays now */
    scene_t sc[NSCENES];
} settings_t;
_Static_assert(sizeof(settings_t) <= 3840u, "a store object");
static settings_t set;
static uint8_t set_dirty;                /* changed since the last save: SAVE is lit */

static void scene_defaults(scene_t *c)
{
    static const uint8_t D_TP[NTP] = {100u, 64u, 0u, 0u, 64u, 64u, 64u, 64u, 0u};
    static const uint8_t D_G[NGP] = {64u, 100u, 100u, 0u, 50u, 60u, 64u, 50u, 100u, 64u, 127u, 0u};
    uint32_t t, k;
    for (t = 0; t < NTR; t++) {
        for (k = 0; k < NTP; k++)
            c->tp[t][k] = D_TP[k];
        c->var[t] = 0u;
    }
    for (k = 0; k < NGP; k++)
        c->g[k] = D_G[k];
    c->mutes = c->solos = c->rsv = 0u;
    c->used = 1u;
}

static void settings_defaults(void)
{
    uint32_t i;
    set.magic = SET_MAGIC;
    set.scene = 0u;
    set.morph_a = 0u;
    set.morph_b = 1u;
    set.mute_bar = 0u;
    scene_defaults(&set.cur);
    for (i = 0; i < NSCENES; i++)
        set.sc[i].used = 0u;
}

/* ------------------------------------------------------- what Strudel says --- */
static struct {
    char name[NTR + 1u][11];             /* the tracks' names (8: the pads' bus), from the code */
    char pad[NPADS][9];
    char macro[NTR][4][9];
    uint8_t nvar[NTR];                   /* the variations each track has (1..8) */
    uint8_t meter[NTR + 2u];             /* 0..127: the tracks, the pads, the master */
    uint8_t step, playing, section, var[NTR];   /* the 16th in the bar, the section and variations playing */
    uint32_t bar, bpm10;                 /* the bar, the tempo x 10 */
    uint32_t seen_ms, beat_ms, beats;    /* the kit's last word, the last beat, the beats so far */
} pc;

static uint32_t midi_seen, midi_out_n;   /* messages in, out (the SET page) */
static uint32_t mq_wait[NTR];            /* a mute waiting for the bar: bar + 1 when asked (0: none) */
static uint8_t section_v;               /* the SECTION (OCT- / OCT+) */

/* ------------------------------------------------------------- MIDI out --- */
#define OQ 512u                          /* what waits for room in the USB queue (a dump, a morph) */
static uint32_t oq[OQ], oq_w, oq_r;
static void midi_put(uint32_t st, uint32_t d1, uint32_t d2)
{
    uint32_t pkt = (st >> 4) | st << 8 | (d1 & 0x7Fu) << 16 | (d2 & 0x7Fu) << 24;
    if (oq_w - oq_r >= OQ)
        oq_r++;                          /* (full: the oldest goes; the state is sent whole at the next hello) */
    oq[oq_w++ % OQ] = pkt;
}
static void midi_flush(void)
{
    uint32_t room = plat_midi_out_room(TO_USB);
    while (oq_r != oq_w && room) {
        plat_midi_send(oq[oq_r++ % OQ], TO_USB);
        midi_out_n++;
        room--;
    }
    if (!plat_usb_session())
        oq_r = oq_w;                     /* (no computer: nothing waits; hello sends it all again) */
}
static void cc_track(uint32_t t, uint32_t cc, uint32_t v) { midi_put(0xB0u | t, cc, v); }
static void cc_glob(uint32_t cc, uint32_t v) { midi_put(0xBFu, cc, v); }
static void send_tp(uint32_t t, uint32_t k) { cc_track(t, TP_CC[k], set.cur.tp[t][k]); }
static void send_g(uint32_t k) { cc_glob(GP_CC[k], set.cur.g[k]); }
static void send_mute(uint32_t t, int at_bar)
{
    cc_track(t, at_bar ? CC_MUTEQ : CC_MUTE, set.cur.mutes >> t & 1u ? 127u : 0u);
}
static void send_solo(uint32_t t) { cc_track(t, CC_SOLO, set.cur.solos >> t & 1u ? 127u : 0u); }
static void send_var(uint32_t t) { cc_track(t, CC_VAR, set.cur.var[t]); }
static void send_track(uint32_t t)
{
    uint32_t k;
    for (k = 0; k < NTP; k++)
        send_tp(t, k);
    send_mute(t, 0);
    send_solo(t);
    send_var(t);
}
static void send_all(void)               /* the whole state (hello, a scene) */
{
    uint32_t t, k;
    for (t = 0; t < NTR; t++)
        send_track(t);
    for (k = 0; k < NGP; k++)
        send_g(k);
}
static void send_changes(const scene_t *was)   /* only what differs from was (the morph, a recall) */
{
    uint32_t t, k;
    const scene_t *c = &set.cur;
    for (t = 0; t < NTR; t++) {
        for (k = 0; k < NTP; k++)
            if (c->tp[t][k] != was->tp[t][k])
                send_tp(t, k);
        if ((c->mutes ^ was->mutes) >> t & 1u)
            send_mute(t, 0);
        if ((c->solos ^ was->solos) >> t & 1u)
            send_solo(t);
        if (c->var[t] != was->var[t])
            send_var(t);
    }
    for (k = 0; k < NGP; k++)
        if (c->g[k] != was->g[k])
            send_g(k);
}

/* ---------------------------------------------------------------- SysEx --- */
static void ui_said(const char *s);      /* (ui/screen.c) */
static void sx_text(char *d, uint32_t max, const uint8_t *p, uint32_t n)
{
    uint32_t i, k = 0;
    for (i = 0; i < n && k + 1u < max; i++)
        if (p[i] >= 32u && p[i] < 127u)
            d[k++] = (char)p[i];
    d[k] = 0;
}

int app_sysex(const uint8_t *p, uint32_t n)
{
    uint32_t i;
    if (n < 4u || p[0] != 0x7Du || p[1] != 0x41u || p[2] != 0x4Eu)
        return 0;
    pc.seen_ms = plat_ms();
    switch (p[3]) {
    case 0x10: {                         /* hello: our answer, then everything */
        static const uint8_t R[] = {0xF0u, 0x7Du, 0x41u, 0x4Eu, 0x50u, AN_MAJOR, AN_MINOR, 0xF7u};
        (void)plat_sysex_send(R, sizeof R);
        send_all();
        ui_said("STRUDEL OK");
        break;
    }
    case 0x11:                           /* a name: index, the variations (tracks), its letters */
        if (n < 6u)
            break;
        i = p[4];
        if (i <= NTR) {
            sx_text(pc.name[i], sizeof pc.name[i], p + 6, n - 6u);
            if (i < NTR)
                pc.nvar[i] = (uint8_t)(p[5] >= 1u && p[5] <= 8u ? p[5] : 1u);
        } else if (i >= 16u && i < 16u + NPADS)
            sx_text(pc.pad[i - 16u], sizeof pc.pad[0], p + 6, n - 6u);
        else if (i >= 32u && i < 32u + 4u * NTR)
            sx_text(pc.macro[(i - 32u) / 4u][(i - 32u) % 4u], sizeof pc.macro[0][0], p + 6, n - 6u);
        break;
    case 0x12:                           /* the meters */
        for (i = 0; i < NTR + 2u && i + 4u < n; i++)
            pc.meter[i] = p[4u + i];
        break;
    case 0x13:                           /* the beat: step, bar (14 bits), tempo x 10 (14), section, variations */
        if (n < 10u)
            break;
        if (p[4] > 15u) {                /* Strudel stopped */
            pc.playing = 0u;
            memset(mq_wait, 0, sizeof mq_wait);
            break;
        }
        pc.playing = 1u;
        pc.step = p[4];
        pc.bar = (uint32_t)p[5] | (uint32_t)p[6] << 7;
        pc.bpm10 = (uint32_t)p[7] | (uint32_t)p[8] << 7;
        pc.section = p[9];
        for (i = 0; i < NTR && 10u + i < n; i++)
            pc.var[i] = p[10u + i] & 7u;
        if (!(pc.step & 3u)) {
            pc.beat_ms = plat_ms();
            pc.beats++;
        }
        for (i = 0; i < NTR; i++)        /* a mute asked for at the bar line has landed */
            if (mq_wait[i] && pc.bar + 1u != mq_wait[i])
                mq_wait[i] = 0u;
        break;
    case 0x14: {                         /* a text to show */
        char t[26];
        sx_text(t, sizeof t, p + 4, n - 4u);
        ui_said(t);
        break;
    }
    default:
        return 0;
    }
    return 1;
}

/* ------------------------------------------------------------- the sound --- */
void app_render(int32_t *lr, uint32_t n, uint32_t master_q12)   /* the computer makes it: silence */
{
    (void)master_q12;
    memset(lr, 0, n * 2u * sizeof lr[0]);
}
void app_panic(void) {}

void app_init(void)
{
    if (plat_store_load(OBJ_SETTINGS, &set, sizeof set) != (int)sizeof set || set.magic != SET_MAGIC)
        settings_defaults();
    set.scene %= NSCENES + 1u;
    set.morph_a %= NSCENES;
    set.morph_b %= NSCENES;
    set.mute_bar &= 1u;
    {
        uint32_t t;
        for (t = 0; t < NTR; t++)
            pc.nvar[t] = 1u;
    }
}

static void midi_in(void)                /* main loop: what comes in (the computer may play the pads' notes too) */
{
    uint32_t pkt;
    int port;
    while (plat_midi_in(&pkt, &port))
        if ((pkt >> 8 & 0xFFu) < 0xF0u)
            midi_seen++;
}

#include "ui/screen.c"                   /* the pages and the controls */
