/* SPDX-License-Identifier: MPL-2.0 */
/* ALL NIGHTER: the FM-1 as Strudel's sound module, "Nuit d'extase". Strudel sends notes over USB-MIDI (channel 10:
 * 36 the kick, 38 the snare, 39 the clap, 42 / 44 the hat, 46 the open hat); the FM-1 plays them with TAWA's sounds
 * (app/dsp, shared). Alone, PLAY starts a groove of its own (SOLO); the first note from Strudel stops it, for good,
 * until PLAY again: it never plays over Strudel. The first eight white keys mute the eight tracks (KICK SNARE CLAP
 * HATS BASS ACID VOX 1 VOX 2; the last four to come), whoever plays them. K1 the tempo, SAVE keeps it.
 * Part of the unity build (device/unity.c, host/plat_host.c), after the platform: gfx.c and announce.c are in scope. */
#include "kick.h"
#include "perc.h"
#include "../app/samples_data.h"         /* TAWA's sampled kicks (tools/make_samples.py) */
#include "art_data.h"                    /* the photos (tools/make_allnighter_art.py) */

#define SET_MAGIC 0x314E4C41u            /* "ALN1" */
typedef struct {
    uint32_t magic;
    uint16_t bpm;                        /* SOLO's tempo, 100..200 */
    uint8_t rsv[2];
} settings_t;
static settings_t set;
static uint8_t set_dirty;

enum { TR_KICK, TR_SNARE, TR_CLAP, TR_HATS, TR_BASS, TR_ACID, TR_VOX1, TR_VOX2, NTR };
static const char *const TR_NAME[NTR] = {"KICK", "SNARE", "CLAP", "HATS", "BASS", "ACID", "VOX 1", "VOX 2"};

/* ------------------------------------------------------------------ sound --- */
/* the main loop sets these (single words), the audio interrupt reads them once a block */
static volatile uint32_t mutes;          /* bit TR_*: muted */
static volatile uint8_t solo;            /* the groove of its own playing */
static volatile uint8_t solo_restart;    /* PLAY: from its first step */
static volatile uint8_t strudel;         /* a note came in over MIDI: Strudel plays, SOLO gave way */
static volatile float solo_bpm = 150.0f;
static volatile uint32_t hits[NTR];      /* each track's hits so far (the screen lights what plays) */
static volatile uint8_t solo_step;       /* the 16th SOLO is on (the screen's bar) */

/* SOLO's pattern, a bit per 16th: four to the floor, the hats on the offbeats, the clap on 2 and 4 */
#define SOLO_KICK 0x1111u
#define SOLO_HAT 0x4444u
#define SOLO_CLAP 0x1010u

static void drum_note(uint32_t note)     /* audio interrupt: a drum note from MIDI (channel 10) */
{
    int32_t tr = note == 35u || note == 36u ? TR_KICK : note == 38u || note == 40u ? TR_SNARE : note == 39u ? TR_CLAP
               : note == 42u || note == 44u || note == 46u ? TR_HATS : -1;
    if (tr < 0 || (mutes >> tr & 1u))
        return;
    if (tr == TR_KICK)
        kick_hit();
    else
        perc_hit(tr == TR_SNARE ? PV_SNARE : tr == TR_CLAP ? PV_CLAP : note == 46u ? PV_STAB : PV_HAT);
    hits[tr]++;
}

static void midi_in(void)                /* audio interrupt: the packets that came in */
{
    uint32_t pkt;
    int port;
    while (plat_midi_in(&pkt, &port)) {
        uint32_t st = pkt >> 8 & 0xFFu, d1 = pkt >> 16 & 0x7Fu, d2 = pkt >> 24 & 0x7Fu;
        if ((st & 0xF0u) != 0x90u || !d2)
            continue;
        strudel = 1u;                    /* any note: Strudel has the set now */
        solo = 0u;
        if ((st & 0x0Fu) == 9u)
            drum_note(d1);
    }
}

static float kbuf[APP_BLOCK], pbuf[APP_BLOCK], gain_now;
static float solo_until;                 /* samples to SOLO's next 16th */
static uint32_t solo_at;                 /* the 16th that comes next */

void app_render(int32_t *lr, uint32_t n, uint32_t master_q12)
{
    uint16_t kat[4], pat[4];
    uint8_t pwho[4];
    uint32_t i, nk = 0, np = 0, m;
    float gain = (float)master_q12 / 4096.0f * 8300000.0f;
    midi_in();
    m = mutes;
    if (solo_restart) {
        solo_restart = 0u;
        solo_until = 0.0f;
        solo_at = 0u;
    }
    if (solo) {                          /* the 16ths that fall in this block (one at most, from 41 BPM up) */
        float t = solo_until, sp16 = 44100.0f * 15.0f / solo_bpm;
        while (t < (float)n && nk < 4u && np < 4u) {
            uint32_t s = solo_at, at = (uint32_t)t;
            uint8_t w = 0u;
            if ((SOLO_KICK >> s & 1u) && !(m >> TR_KICK & 1u)) {
                kat[nk++] = (uint16_t)at;
                hits[TR_KICK]++;
            }
            if ((SOLO_HAT >> s & 1u) && !(m >> TR_HATS & 1u)) {
                w |= 1u << PV_HAT;
                hits[TR_HATS]++;
            }
            if ((SOLO_CLAP >> s & 1u) && !(m >> TR_CLAP & 1u)) {
                w |= 1u << PV_CLAP;
                hits[TR_CLAP]++;
            }
            if (w) {
                pat[np] = (uint16_t)at;
                pwho[np++] = w;
            }
            solo_step = (uint8_t)s;
            solo_at = (s + 1u) & 15u;
            t += sp16;
        }
        solo_until = t - (float)n;
    }
    kick_render(kbuf, n, kat, nk);
    perc_render(pbuf, n, pat, pwho, np);
    for (i = 0; i < n; i++) {
        float s = kbuf[i] * 0.9f + pbuf[i] * 0.7f;
        s = s > 3.0f ? 3.0f : s < -3.0f ? -3.0f : s;
        s = s * (27.0f + s * s) / (27.0f + 9.0f * s * s);   /* soft clip (tanh's Padé) */
        gain_now += (gain - gain_now) * 0.004f;
        lr[2 * i] = lr[2 * i + 1] = (int32_t)(s * gain_now);
    }
}

void app_panic(void)
{
    solo = 0u;
    mutes = 0xFFu;
}

static void sound_init(void)
{
    kick_t k;
    perc_t p;
    kick_init();
    kick_defaults(&k);
    k.intensity = 0.0f;                  /* the sampled kick neutral (TAWA's kick_pre_go): no DRIVE, no DISTO, all of it */
    KICK_TERROR(&k) = 0u;
    k.l[KL_SUB].decay = 1.0f;
    k.volume = 0.9f;
    kick_set(&k);
    kick_set_sample(TF_SMP[0].pcm, TF_SMP[0].len, 1.0f);   /* HARDTEK */
    perc_init();
    perc_defaults(&p);
    perc_set(&p);
}

void app_init(void)
{
    if (plat_store_load(OBJ_SETTINGS, &set, sizeof set) != (int)sizeof set || set.magic != SET_MAGIC
        || set.bpm < 100u || set.bpm > 200u) {
        set.magic = SET_MAGIC;
        set.bpm = 150u;
    }
    solo_bpm = (float)set.bpm;
    sound_init();
}

/* ----------------------------------------------------------------- screen --- */
enum { PG_BOOT, PG_LIVE };
static struct {
    uint8_t page, redraw;
    uint32_t boot_t, drawn_t;
    char msg[24];
    uint32_t msg_until;
    uint32_t keys, btn;
    uint32_t seen[NTR], lit_t[NTR];      /* the hits last seen, when a track last sounded */
    uint32_t lit;                        /* the tracks drawn as playing */
    uint32_t shown;                      /* what the screen shows (solo, strudel, step, mutes): a change redraws */
} ui;

static const uint16_t AN_GREY[4] = {C_BLACK, RGB(85, 85, 85), RGB(170, 170, 170), C_WHITE};

static void photo(const uint8_t *pic)    /* the whole canvas */
{
    uint16_t g[4];
    uint32_t i;
    for (i = 0; i < 4u; i++)
        g[i] = swap16(AN_GREY[i]);
    for (i = 0; i < 240u * 240u; i++)
        cv_px[i] = g[pic[i >> 2] >> ((i & 3u) * 2u) & 3u];
}

/* a box with torn edges (each edge eaten 0..3 pixels, AN_NOISE, the same each time for the same seed); ring: only its
 * border, that many pixels wide (0: filled) */
static void rough(int32_t x, int32_t y, int32_t w, int32_t h, uint16_t c, uint32_t seed, int32_t ring)
{
    int32_t r, q;
    for (r = 0; r < h; r++) {
        int32_t l = AN_NOISE[(seed * 37u + (uint32_t)r) & 255u], e = w - AN_NOISE[(seed * 37u + (uint32_t)r + 101u) & 255u];
        for (q = l; q < e; q++) {
            int32_t t = AN_NOISE[(seed * 53u + (uint32_t)q + 17u) & 255u], b = h - AN_NOISE[(seed * 53u + (uint32_t)q + 151u) & 255u];
            if (r < t || r >= b)
                continue;
            if (ring && q >= l + ring && q < e - ring && r >= t + ring && r < b - ring)
                continue;
            cv_pset(x + q, y + r, c);
        }
    }
}

static void int_text(int32_t v, char *b)
{
    char t[12];
    int k = 0;
    uint32_t u = (uint32_t)(v < 0 ? -v : v);
    do
        t[k++] = (char)('0' + u % 10u);
    while ((u /= 10u) && k < 11);
    if (v < 0)
        *b++ = '-';
    while (k)
        *b++ = t[--k];
    *b = 0;
}

static const char *mode_word(void) { return solo ? "SOLO" : strudel ? "STRUDEL" : "PAUSE"; }

static void draw_boot(void)
{
    char t[8];
    photo(AN_BOOT);
    rough(9, 9, 20 + text_w(&FONT_XS, "NUIT D'EXTASE - FM-1"), 20, C_BLACK, 1, 0);
    cv_text(19, 13, &FONT_XS, "NUIT D'EXTASE - FM-1", C_WHITE);
    rough(-3, 215, 246, 28, C_WHITE, 2, 0);
    cv_text(10, 222, &FONT_XS, "PLAY POUR LANCER", C_BLACK);
    int_text(set.bpm, t);
    cv_text(230 - text_w(&FONT_XS, t), 222, &FONT_XS, t, C_BLACK);
}

static void draw_live(void)
{
    char t[12];
    uint32_t i, now = plat_ms();
    const char *w = mode_word();
    photo(AN_LIVE);
    rough(7, 7, 226, 20, C_BLACK, 3, 0);  /* the top tape: the name (or a message), the tempo */
    cv_text(14, 11, &FONT_XS, now < ui.msg_until ? ui.msg : APP_NAME, C_WHITE);
    int_text(set.bpm, t);
    cv_text(226 - text_w(&FONT_XS, t), 11, &FONT_XS, t, C_WHITE);
    rough(7, 88, 22 + text_w(&FONT_L, w), 44, C_BLACK, 4, 0);   /* who plays, big */
    cv_text(18, 94, &FONT_L, w, C_WHITE);
    rough(7, 136, 226, 8, C_BLACK, 5, 0);  /* SOLO's bar */
    if (solo)
        cv_rect(8, 138, (int32_t)(224u * (solo_step + 1u) / 16u), 4, C_WHITE);
    for (i = 0; i < NTR; i++) {          /* the tracks: white playing, grey silent, an outline muted */
        int32_t x = 7 + (int32_t)(i % 4u) * 57, y = 163 + (int32_t)(i / 4u) * 37, bw = 53, bh = 33;
        int muted = (int)(mutes >> i & 1u), on = !muted && (ui.lit >> i & 1u);
        const felucca_font_t *f = text_w(&FONT_S, TR_NAME[i]) <= bw - 8 ? &FONT_S : &FONT_XS;
        rough(x, y, bw, bh, on ? C_WHITE : muted ? C_BLACK : AN_GREY[1], 10u + i, 0);
        if (muted)
            rough(x, y, bw, bh, C_WHITE, 10u + i, 2);
        cv_text(x + (bw - text_w(f, TR_NAME[i])) / 2, y + (bh - f->h) / 2, f, TR_NAME[i], on ? C_BLACK : C_WHITE);
    }
}

static void draw(void)
{
    cv_begin(240, 240, C_BLACK);
    if (ui.page == PG_BOOT)
        draw_boot();
    else
        draw_live();
    cv_blit(0, 0);
}

void app_say(const char *a, const char *b)
{
    uint32_t i = 0, j = 0;
    char t[48];
    for (; i < 23u && a && a[i]; i++)
        ui.msg[i] = a[i];
    if (b && b[0] && i < 22u)
        ui.msg[i++] = ' ';
    for (; i < 23u && b && b[j]; i++, j++)
        ui.msg[i] = b[j];
    ui.msg[i] = 0;
    ui.msg_until = plat_ms() + 1300u;
    ui.redraw = 1;
    if (ann_on()) {
        for (i = 0; ui.msg[i] && i < sizeof t - 1u; i++)
            t[i] = ui.msg[i];
        t[i] = 0;
        ann_say(t, 0, ANN_NOW);
    }
}

static void speak(void)                  /* a screen reader that has just started listening hears the screen */
{
    char t[64], n[8];
    if (ann_on() && ann_where()) {
        int_text(set.bpm, n);
        const char *part[5] = {APP_NAME ". ", mode_word(), ". ", n, " BPM"};
        uint32_t i, j, k = 0;
        for (i = 0; i < 5u; i++)
            for (j = 0; part[i][j] && k < sizeof t - 1u; j++)
                t[k++] = part[i][j];
        t[k] = 0;
        ann_say(t, 0, ANN_NOW);
    }
    ann_tick(plat_ms());
}

/* ------------------------------------------------------------------ input --- */
static void live_page(void)
{
    if (ui.page != PG_LIVE) {
        ui.page = PG_LIVE;
        ui.redraw = 1;
    }
}

static void input(void)
{
    static const uint8_t WK[16] = PLAT_WHITE_KEYS;
    uint32_t keys = plat_keys(), btn = plat_buttons(), k, lit_keys = 0;
    int32_t e;
    for (k = 0; k < 16u; k++) {          /* the white keys: the first eight mute the tracks */
        uint32_t bit = 1u << WK[k];
        if (!(keys & bit) || (ui.keys & bit))
            continue;
        if (ui.page == PG_BOOT) {
            live_page();
            continue;
        }
        if (k < NTR) {
            mutes ^= 1u << k;
            app_say(TR_NAME[k], mutes >> k & 1u ? "MUTE" : "ON");
        }
    }
    for (k = 0; k < NB; k++) {
        uint32_t bit = 1u << k;
        if (!(btn & bit) || (ui.btn & bit))
            continue;
        if (k == B_PLAY) {               /* SOLO on (Strudel set aside until its next note), or off */
            live_page();
            if (solo)
                solo = 0u;
            else {
                strudel = 0u;
                solo_restart = 1u;
                solo = 1u;
            }
            app_say(solo ? "SOLO" : "STOP", "");
        } else if (k == B_SAVE) {
            if (plat_store_save(OBJ_SETTINGS, &set, sizeof set) == 0) {
                set_dirty = 0;
                app_say("SAVED", "");
            } else
                app_say("SAVE", "FAILED");
        } else
            live_page();
    }
    if ((e = plat_enc(EN_K1)) != 0) {    /* K1: the tempo */
        int32_t b = clamp((int32_t)set.bpm + e, 100, 200);
        char t[8];
        set.bpm = (uint16_t)b;
        solo_bpm = (float)b;
        set_dirty = 1;
        int_text(b, t);
        app_say("TEMPO", t);
    }
    ui.keys = keys;
    ui.btn = btn;
    for (k = 0; k < NTR && k < 16u; k++) /* the keys of the tracks that play lit */
        if (!(mutes >> k & 1u))
            lit_keys |= 1u << WK[k];
    plat_glow(1);
    plat_leds((solo ? 1u << B_PLAY : 0u) | (set_dirty ? 1u << B_SAVE : 0u), lit_keys);
}

void app_input_only(void) { input(); }

void app_ui_init(void)
{
    ui.page = PG_BOOT;
    ui.boot_t = plat_ms();
    ui.redraw = 1;
}

void app_frame(void)
{
    uint32_t i, now = plat_ms(), lit = 0, shown;
    input();
    speak();
    if (ui.page == PG_BOOT && now - ui.boot_t > 3000u)
        live_page();
    for (i = 0; i < NTR; i++) {          /* a track plays while it was hit in the last second and a half */
        uint32_t h = hits[i];
        if (h != ui.seen[i]) {
            ui.seen[i] = h;
            ui.lit_t[i] = now;
        }
        if (ui.lit_t[i] && now - ui.lit_t[i] < 1500u)
            lit |= 1u << i;
    }
    shown = (uint32_t)solo | (uint32_t)strudel << 1 | (uint32_t)solo_step << 2 | (mutes & 0xFFu) << 6;
    if (lit != ui.lit || shown != ui.shown || (ui.msg_until && now >= ui.msg_until)) {
        ui.lit = lit;
        ui.shown = shown;
        if (now >= ui.msg_until)
            ui.msg_until = 0;
        ui.redraw = 1;
    }
    if (ui.redraw && now - ui.drawn_t >= 50u) {   /* shortcut: the whole screen each time, 20 a second at most;
                                                   * redraw bands if the device's frame rate suffers */
        ui.redraw = 0;
        ui.drawn_t = now;
        draw();
    }
}

#ifdef PLAT_HOST
int app_expect(const char *what, int *got)
{
    if (!strcmp(what, "page"))
        *got = ui.page;
    else if (!strcmp(what, "solo"))
        *got = solo;
    else if (!strcmp(what, "strudel"))
        *got = strudel;
    else if (!strcmp(what, "mutes"))
        *got = (int)mutes;
    else if (!strcmp(what, "bpm"))
        *got = set.bpm;
    else if (!strncmp(what, "hits", 4))  /* hitsN: track N's hits */
        *got = (int)hits[atoi(what + 4) % NTR];
    else
        return 0;
    return 1;
}
#endif
