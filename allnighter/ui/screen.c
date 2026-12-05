/* SPDX-License-Identifier: MPL-2.0 */
/* ALL NIGHTER's pages and controls (app.c's unity). "Nuit d'extase": the photos in 4 greys under everything, the
 * boxes torn (rough).
 *
 *   Pages     HOME LIVE · EDIT TRACK · SEQ SCENES · ARP VOX · ENV SOLO · FX FX · GLO MIDI (SELECT turns through them)
 *   PLAY      SOLO on / off          SAVE  everything kept (settings, scenes)      REC  tap the tempo
 *   LFO       the filter breathing: off, light, deep, full, off        OCT- / OCT+  the SECTION to Strudel (CC 102)
 *   PRESET    the kick's sound       ALGORITHM  LIVE: the VARIATION to Strudel (CC 103); TRACK: the track; SOLO: GROOVE
 *   White 1-8 the tracks. LIVE: a tap mutes, held + K1..K4 its knobs (Digitakt). TRACK: picks it. SOLO: 1-4 new
 *             TRACK, BASS, ACID, DRUMS. SCENES: 1-16 the scenes (a tap recalls, held 1.5 s stores; SEL + a key the
 *             same on any page). VOX: 1-16 the voices heard
 *   To Strudel (channel 16, for midin): everything touched, as the CC it reads in (mutes 52-59, the track knobs 20-51,
 *             FILTER 74, ECHO 75), the black keys (CC 60 + key: 127 held, 0 let go); HOME on LIVE (and a scene) the
 *             whole state again
 *   White 9-16 pads: KICK SNARE CLAP HATS, VOX 1's voices 1..4 (not on SCENES and VOX)
 *   Black     held: LOW-PASS, HIGH-PASS, ECHO THROW, KILL KICK, BASS, ACID, DRUMS, VOX, BREAKDOWN, FILL, BLACKOUT
 *   K1..K4    LIVE: FILTER, ECHO, PC (the computer's sound, USB), TEMPO (a track held: its knobs). TRACK: its knobs. SOLO: ENERGY, ACID, KEY,
 *             GROOVE. FX: FILTER, ECHO, TIME, FEEDBACK. VOX: VOX 1's knobs. SCENES, MIDI: as LIVE */
enum { PG_BOOT, PG_LIVE, PG_TRACK, PG_SCENES, PG_VOX, PG_SOLO, PG_FX, PG_MIDI, NPG };
static const char *const PG_NAME[NPG] = {"", "LIVE", "TRACK", "SCENES", "VOX", "SOLO", "FX", "MIDI"};
#define NBK 11u
static const char *const BK_NAME[NBK] = {"LOW-PASS", "HIGH-PASS", "ECHO THROW", "KILL KICK", "KILL BASS", "KILL ACID",
                                         "KILL DRUMS", "KILL VOX+PC", "BREAKDOWN", "FILL", "BLACKOUT"};
#define BK_PC (1u << 7 | 1u << 10)        /* the black keys that cut the computer's sound too */
static const uint8_t BK_KILL[NBK] = {0u, 0u, 0u, 1u << TR_KICK, 1u << TR_BASS, 1u << TR_ACID,
                                     1u << TR_SNARE | 1u << TR_CLAP | 1u << TR_HATS, 1u << TR_VOX1 | 1u << TR_VOX2,
                                     1u << TR_KICK | 1u << TR_BASS, 0u, 0xFFu};
static const uint8_t BK_FX[NBK] = {FH_LP, FH_HP, FH_THROW, 0u, 0u, 0u, 0u, 0u, 0u, FH_FILL, 0u};
static const char *const SOLO_KEY_NAME[4] = {"NEW TRACK", "NEW BASS", "NEW ACID", "NEW DRUMS"};
static const char *const SOLO_KEY_BOX[4] = {"+TRACK", "+BASS", "+ACID", "+DRUMS"};

static struct {
    uint8_t page, redraw, track, held, turned, lfo, section, variation, stored;
    uint32_t boot_t, drawn_t, msg_until, keys, btn, kt[16];
    char msg[28];
    uint32_t seen[NTR], lit_t[NTR], lit, shown, bars_seen, tap_t[2], taps;
} ui = {.held = 0xFFu};

static const uint16_t AN_GREY[4] = {C_BLACK, RGB(85, 85, 85), RGB(170, 170, 170), C_WHITE};

/* ------------------------------------------------------------------ text --- */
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
static uint32_t slen(const char *s)       /* (no strlen on the device) */
{
    uint32_t n = 0;
    while (s[n])
        n++;
    return n;
}
static void cat(char *d, uint32_t max, const char *s)   /* d's bytes counted: max with its 0 */
{
    uint32_t i = 0;
    while (d[i] && i < max - 1u)
        i++;
    while (*s && i < max - 1u)
        d[i++] = *s++;
    d[i] = 0;
}
static void pct_text(uint32_t v, char *b) { int_text((int32_t)(v * 100u / 127u), b); }
static void signed_text(int32_t v, char *b)
{
    if (v > 0) {
        b[0] = '+';
        int_text(v, b + 1);
    } else
        int_text(v, b);
}
static void tp_text(uint32_t t, uint32_t k, char *b)     /* a track's knob as the screen says it (b: 12 bytes) */
{
    uint32_t v = set.cur.tp[t][k];
    if (k == 1u && (t == TR_KICK || t == TR_VOX1 || t == TR_VOX2))
        signed_text(((int32_t)v - 64) * 12 / 64, b);
    else if (k == 3u && t == TR_BASS)
        cat((b[0] = 0, b), 12u, BASS_SOUND[v * TFM_N / 128u]);
    else if (k == 3u && t == TR_ACID)
        cat((b[0] = 0, b), 12u, ACID_SOUND[v * TFA_N / 128u]);
    else
        pct_text(v, b);
}
static void g_text(uint32_t k, char *b)
{
    uint32_t v = set.cur.g[k];
    b[0] = 0;
    if (k == G_FILTER) {
        if (v >= 62u && v <= 66u)
            cat(b, 12u, "OPEN");
        else {
            cat(b, 12u, v < 64u ? "LP " : "HP ");
            int_text((int32_t)(v < 64u ? 64u - v : v - 64u) * 100 / 63, b + 3);
        }
    } else if (k == G_TIME)
        cat(b, 12u, TIME_NAME[v * 4u / 128u]);
    else
        pct_text(v, b);
}
static void so_text(uint32_t k, char *b)
{
    b[0] = 0;
    if (k == SO_KEY)
        cat(b, 12u, KEY_NAME[set.so[k] % 12u]);
    else if (k == SO_STYLE)
        cat(b, 12u, TFB_NAME[set.so[k] % TFB_N]);
    else
        pct_text(set.so[k], b);
}

void app_say(const char *a, const char *b)
{
    ui.msg[0] = 0;
    cat(ui.msg, sizeof ui.msg, a ? a : "");
    if (b && b[0]) {
        cat(ui.msg, sizeof ui.msg, " ");
        cat(ui.msg, sizeof ui.msg, b);
    }
    ui.msg_until = plat_ms() + 1300u;
    ui.redraw = 1;
    if (ann_on())
        ann_say(ui.msg, 0, ANN_NOW);
}
static void vox_said(const char *a, const char *b) { app_say(a, b); }

static const char *mode_word(void) { return solo ? "SOLO" : strudel ? "STRUDEL" : "PAUSE"; }

static void speak(void)                  /* a screen reader that has just started listening hears the screen */
{
    char t[64], n[8];
    if (ann_on() && ann_where()) {
        t[0] = 0;
        int_text(set.bpm, n);
        cat(t, sizeof t, APP_NAME ". ");
        cat(t, sizeof t, PG_NAME[ui.page]);
        cat(t, sizeof t, ". ");
        cat(t, sizeof t, mode_word());
        cat(t, sizeof t, ". ");
        cat(t, sizeof t, n);
        cat(t, sizeof t, " BPM");
        ann_say(t, 0, ANN_NOW);
    }
    ann_tick(plat_ms());
}

/* ------------------------------------------------------------------- draw --- */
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
            int32_t t = AN_NOISE[(seed * 53u + (uint32_t)q + 17u) & 255u],
                    b = h - AN_NOISE[(seed * 53u + (uint32_t)q + 151u) & 255u];
            if (r < t || r >= b)
                continue;
            if (ring && q >= l + ring && q < e - ring && r >= t + ring && r < b - ring)
                continue;
            cv_pset(x + q, y + r, c);
        }
    }
}

static void centred(int32_t x, int32_t y, int32_t w, const felucca_font_t *f, const char *s, uint16_t c)
{
    cv_text(x + (w - text_w(f, s)) / 2, y, f, s, c);
}

enum { BX_GREY, BX_ON, BX_OUT, BX_DARK };
static void box(int32_t x, int32_t y, int32_t w, int32_t h, uint32_t seed, uint32_t kind, const char *a, const char *b)
{   /* a torn box: GREY, ON (white), OUT (black, an outline: muted, empty), DARK (black); a its label, b a value */
    uint16_t fg = kind == BX_ON ? C_BLACK : C_WHITE;
    const felucca_font_t *f = text_w(&FONT_S, a) <= w - 6 ? &FONT_S : &FONT_XS;
    rough(x, y, w, h, kind == BX_ON ? C_WHITE : kind == BX_GREY ? AN_GREY[1] : C_BLACK, seed, 0);
    if (kind == BX_OUT)
        rough(x, y, w, h, C_WHITE, seed, 2);
    if (!b) {
        centred(x, y + (h - f->h) / 2, w, f, a, fg);
        return;
    }
    centred(x, y + 3, w, &FONT_XS, a, fg);
    centred(x, y + h - FONT_B.h - 9, w, &FONT_B, b, fg);
}

static void tape(const char *left)        /* the top tape: the page (or a message), the tempo */
{
    char t[16];
    uint32_t now = plat_ms();
    float b = tempo_now();
    rough(7, 7, 226, 20, C_BLACK, 3, 0);
    cv_text(14, 10, &FONT_XS, now < ui.msg_until ? ui.msg : left, C_WHITE);
    t[0] = 0;
    if (clk_bpm > 0.0f && blocks - clk_blk < 200u)
        cat(t, sizeof t, "CLK ");
    int_text((int32_t)(b + 0.5f), t + (t[0] ? 4 : 0));
    cv_text(226 - text_w(&FONT_XS, t), 10, &FONT_XS, t, C_WHITE);
}

static void title(int32_t y, const char *w)   /* a big word on a torn black block */
{
    rough(7, y, 22 + text_w(&FONT_L, w), 44, C_BLACK, 4, 0);
    cv_text(18, y + 6, &FONT_L, w, C_WHITE);
}

static void knobs(int32_t y, const char *const name[4], char val[4][12], const uint8_t lvl[4])
{
    uint32_t k;
    for (k = 0; k < 4u; k++) {
        int32_t x = 7 + (int32_t)k * 57;
        box(x, y, 53, 50, 20u + k, BX_DARK, name[k], val[k]);
        if (lvl)
            cv_rect(x + 6, y + 43, (int32_t)(41u * lvl[k] / 127u), 3, C_WHITE);
    }
}

static void tracks(int32_t y, int sel)   /* the eight tracks: white playing, grey silent, an outline muted */
{
    uint32_t i;
    for (i = 0; i < NTR; i++) {
        uint32_t m = (set.cur.mutes | kill) >> i & 1u, k = m ? BX_OUT : sel >= 0 ? (i == (uint32_t)sel ? BX_ON : BX_GREY)
                   : (ui.lit >> i & 1u) ? BX_ON : BX_GREY;
        box(7 + (int32_t)(i % 4u) * 57, y + (int32_t)(i / 4u) * 37, 53, 33, 10u + i, k, TR_NAME[i], 0);
    }
}

static void draw_boot(void)
{
    char t[8];
    photo(AN_BOOT);
    rough(9, 9, 20 + text_w(&FONT_XS, "NUIT D'EXTASE - FM-1"), 20, C_BLACK, 1, 0);
    cv_text(19, 12, &FONT_XS, "NUIT D'EXTASE - FM-1", C_WHITE);
    rough(-3, 215, 246, 28, C_WHITE, 2, 0);
    cv_text(10, 221, &FONT_XS, "PLAY POUR LANCER", C_BLACK);
    int_text(set.bpm, t);
    cv_text(230 - text_w(&FONT_XS, t), 221, &FONT_XS, t, C_BLACK);
}

static void draw_live(void)
{
    char t[28], v[4][12];
    uint32_t k;
    photo(AN_LIVE);
    t[0] = 0;
    if (set.scene) {
        cat(t, sizeof t, "SCENE ");
        int_text(set.scene, t + 6);
        cat(t, sizeof t, "  ");
    }
    if (ui.section) {
        cat(t, sizeof t, "SEC ");
        int_text(ui.section, t + slen(t));
    }
    tape(t[0] ? t : APP_NAME);
    if (ui.held < NTR) {                 /* a track held: its knobs */
        for (k = 0; k < 4u; k++)
            tp_text(ui.held, k, v[k]);
        knobs(36, TP_NAME[ui.held], v, set.cur.tp[ui.held]);
        title(88, TR_NAME[ui.held]);
    } else
        title(88, mode_word());
    rough(7, 136, 226, 8, C_BLACK, 5, 0);   /* SOLO's four bars */
    if (solo)
        cv_rect(8, 138, (int32_t)(224u * ((sq_step >> 2) + 1u) / 16u), 4, C_WHITE);   /* (a beat at a time: a
                                          * whole screen drawn per beat, not per 16th) */
    tracks(163, -1);
}

static void draw_page(void)              /* TRACK, SOLO, FX, SCENES, MIDI: the profiles under them */
{
    char v[4][12], t[40], n[12];
    uint8_t lvl[4];
    uint32_t k, i;
    photo(AN_PAGE);
    tape(PG_NAME[ui.page]);
    if (ui.page == PG_TRACK) {
        title(36, TR_NAME[ui.track]);
        for (k = 0; k < 4u; k++)
            tp_text(ui.track, k, v[k]);
        knobs(92, TP_NAME[ui.track], v, set.cur.tp[ui.track]);
        tracks(163, ui.track);
    } else if (ui.page == PG_SOLO) {
        title(36, solo ? "SOLO" : "SOLO OFF");
        for (k = 0; k < 4u; k++) {
            so_text(k, v[k]);
            lvl[k] = (uint8_t)(k == SO_KEY ? set.so[k] % 12u * 127u / 11u : k == SO_STYLE ? set.so[k] % TFB_N * 127u / 4u
                                                                                           : set.so[k]);
        }
        knobs(92, SO_NAME, v, lvl);
        for (i = 0; i < 4u; i++)
            box(7 + (int32_t)i * 57, 163, 53, 33, 30u + i, BX_DARK, SOLO_KEY_BOX[i], 0);
        for (i = 4u; i < NTR; i++) {
            uint32_t m = (set.cur.mutes | kill) >> i & 1u;
            box(7 + (int32_t)(i - 4u) * 57, 200, 53, 33, 10u + i, m ? BX_OUT : (ui.lit >> i & 1u) ? BX_ON : BX_GREY,
                TR_NAME[i], 0);
        }
    } else if (ui.page == PG_FX) {
        static const char *const NM[4] = {"FILTER", "ECHO", "TIME", "FEEDBACK"};
        title(36, ui.lfo ? "FX  LFO" : "FX");
        for (k = 0; k < 4u; k++) {
            g_text(k, v[k]);
            lvl[k] = set.cur.g[k];
        }
        knobs(92, NM, v, lvl);
        rough(7, 152, 226, 82, C_BLACK, 6, 0);   /* the black keys, as they lie */
        for (i = 0; i < NBK; i++) {
            uint32_t on = 0u, b = 0u;
            static const uint8_t BKW[11] = PLAT_BLACK_KEYS;
            on = plat_keys() >> BKW[i] & 1u;
            (void)b;
            cv_text(14 + (int32_t)(i % 3u) * 72, 158 + (int32_t)(i / 3u) * 18, &FONT_XS, BK_NAME[i],
                    on ? C_WHITE : AN_GREY[2]);
        }
    } else if (ui.page == PG_SCENES) {
        title(36, "SCENES");
        for (i = 0; i < NSCENES; i++) {
            int_text((int32_t)i + 1, n);
            box(7 + (int32_t)(i % 4u) * 57, 88 + (int32_t)(i / 4u) * 37, 53, 33, 40u + i,
                set.scene == i + 1u ? BX_ON : set.sc[i].used ? BX_GREY : BX_OUT, n, 0);
        }
    } else {                             /* MIDI: what goes where */
        static const char *const L[] = {"CH10  36 KICK  38 SNARE  39 CLAP", "      42 HAT  46 OPEN HAT",
                                        "CH1 BASS   CH2 ACID   (NOTES)", "CH3 VOX 1  CH4 VOX 2  NOTES 60-75",
                                        "CC 20-51 KNOBS   52-59 MUTES", "CC 74 FILTER   75 ECHO",
                                        "OUT CH16  CC 102 SEC  103 VAR",
                                        "OUT CH16  ALL YOU TOUCH  BLACK 60-70"};
        static const char HEX[] = "0123456789ABCDEF";
        title(36, "MIDI");
        rough(7, 86, 226, 148, C_BLACK, 7, 0);
        for (i = 0; i < sizeof L / sizeof L[0]; i++)
            cv_text(14, 91 + (int32_t)i * 16, &FONT_XS, L[i], C_WHITE);
        t[0] = 0;
        cat(t, sizeof t, "IN ");
        int_text((int32_t)(midi_seen % 100000u), t + 3);
        if (midi_seen) {
            uint32_t m = midi_last, b;
            cat(t, sizeof t, "   LAST ");
            for (b = 0; b < 3u; b++) {
                char h[4] = {HEX[(m >> (12u + 8u * b)) & 15u], HEX[(m >> (8u + 8u * b)) & 15u], ' ', 0};
                cat(t, sizeof t, h);
            }
        }
        cv_text(14, 91 + 8 * 16, &FONT_XS, t, AN_GREY[2]);
    }
}

static void draw_vox(void)
{
    char t[28], n[8];
    uint32_t i, f = vox_free() * 10u / VX_RATE, used = vox_used();
    photo(AN_VOX);
    t[0] = 0;
    int_text((int32_t)(f / 10u), t);
    cat(t, sizeof t, ",");
    int_text((int32_t)(f % 10u), t + slen(t));
    cat(t, sizeof t, " S LIBRES");
    tape(t);
    for (i = 0; i < VX_N; i++) {
        const char *nm = vx_dir.e[i].name;
        char s[8];
        uint32_t j;
        for (j = 0; j < 6u && nm[j]; j++)
            s[j] = nm[j] >= 'a' && nm[j] <= 'z' ? (char)(nm[j] - 32) : nm[j];
        s[j] = 0;
        int_text((int32_t)i + 1, n);
        box(7 + (int32_t)(i % 4u) * 57, 120 + (int32_t)(i / 4u) * 29, 53, 26, 50u + i,
            used >> i & 1u ? BX_DARK : BX_OUT, used >> i & 1u && s[0] ? s : n, 0);
    }
}

static void draw(void)
{
    cv_begin(240, 240, C_BLACK);
    if (ui.page == PG_BOOT)
        draw_boot();
    else if (ui.page == PG_LIVE)
        draw_live();
    else if (ui.page == PG_VOX)
        draw_vox();
    else
        draw_page();
    cv_blit(0, 0);
}

/* ------------------------------------------------------------------ input --- */
static void go(uint32_t p)
{
    if (ui.page != p) {
        ui.page = (uint8_t)p;
        ui.held = 0xFFu;
        ui.redraw = 1;
    }
}

static void cc_out(uint32_t cc, uint32_t v)   /* to Strudel: channel 16 */
{
    plat_midi_send(0x0Bu | 0xBFu << 8 | cc << 16 | (v & 0x7Fu) << 24, TO_USB);
}

static void state_out(void)              /* everything the FM-1 holds, to Strudel (a scene recalled, HOME on LIVE) */
{
    uint32_t t, k;
    for (t = 0; t < NTR; t++) {
        cc_out(52u + t, set.cur.mutes >> t & 1u ? 127u : 0u);
        for (k = 0; k < 4u; k++)
            cc_out(20u + 4u * t + k, set.cur.tp[t][k]);
    }
    cc_out(74u, set.cur.g[G_FILTER]);
    cc_out(75u, set.cur.g[G_ECHO]);
}

static void scene_recall(uint32_t i)
{
    char n[4];
    int_text((int32_t)i + 1, n);
    if (!set.sc[i].used) {
        app_say("SCENE", "EMPTY");
        return;
    }
    set.cur = set.sc[i];
    set.scene = (uint8_t)(i + 1u);
    snd_dirty = set_dirty = 1u;
    state_out();
    app_say("SCENE", n);
}
static void scene_store(uint32_t i)
{
    char n[12];
    set.sc[i] = set.cur;
    set.sc[i].used = 1u;
    set.scene = (uint8_t)(i + 1u);
    set_dirty = 1u;
    int_text((int32_t)i + 1, n);
    cat(n, sizeof n, " STORED");
    app_say("SCENE", n);
}

static uint8_t turn(uint8_t v, int32_t e, int32_t step) { return (uint8_t)clamp((int32_t)v + e * step, 0, 127); }

static void solo_knob(uint32_t k, int32_t e)
{
    char t[12];
    if (k == SO_KEY)
        set.so[k] = (uint8_t)((set.so[k] + 12u + (uint32_t)(e % 12 + 12)) % 12u);
    else if (k == SO_STYLE)
        set.so[k] = (uint8_t)((set.so[k] + TFB_N * 4u + (uint32_t)(e % (int32_t)TFB_N + (int32_t)TFB_N)) % TFB_N);
    else
        set.so[k] = turn(set.so[k], e, 3);
    if (k == SO_ENERGY)
        solo_gen(GEN_ALL);
    else if (k == SO_ACID)
        solo_gen(GEN_ACID);
    else if (k == SO_STYLE)
        solo_gen(GEN_BASS);
    snd_dirty = set_dirty = 1u;
    so_text(k, t);
    app_say(SO_NAME[k], t);
}

static void global_knob(uint32_t k, int32_t e)   /* LIVE's K1..K4: FILTER, ECHO, PC, TEMPO */
{
    char t[12];
    if (k == 2u) {                       /* the computer's sound */
        set.cur.pc_att = (uint8_t)(127u - turn((uint8_t)(127u - set.cur.pc_att), e, 4));
        pct_text(127u - set.cur.pc_att, t);
        app_say("PC", t);
    } else if (k == 3u) {
        set.bpm = (uint16_t)clamp((int32_t)set.bpm + e, 100, 200);
        int_text(set.bpm, t);
        app_say("TEMPO", t);
    } else {
        uint32_t g = k == 0u ? G_FILTER : G_ECHO;
        set.cur.g[g] = turn(set.cur.g[g], e, 3);
        cc_out(g == G_FILTER ? 74u : 75u, set.cur.g[g]);
        g_text(g, t);
        app_say(G_NAME[g], t);
    }
    snd_dirty = set_dirty = 1u;
}

static void track_knob(uint32_t tr, uint32_t k, int32_t e)
{
    char t[24];
    set.cur.tp[tr][k] = turn(set.cur.tp[tr][k], e, k == 3u && (tr == TR_BASS || tr == TR_ACID) ? 16 : 3);
    cc_out(20u + 4u * tr + k, set.cur.tp[tr][k]);
    tp_text(tr, k, t);
    snd_dirty = set_dirty = 1u;
    {
        char a[16] = "";
        cat(a, sizeof a, TR_NAME[tr]);
        cat(a, sizeof a, " ");
        cat(a, sizeof a, TP_NAME[tr][k]);
        app_say(a, t);
    }
}

static void white_down(uint32_t k, uint32_t sel)
{
    uint32_t p = ui.page;
    ui.stored = 0u;
    if (p == PG_BOOT) {
        go(PG_LIVE);
        return;
    }
    if (sel || p == PG_SCENES)           /* (on release: a tap recalls; held, it stores, in white_held) */
        return;
    if (p == PG_VOX) {
        pad_slot[0] = (uint8_t)k;
        pad_req[TR_VOX1]++;
        if (!vx_dir.e[k].len)
            app_say("VOX", "EMPTY");
        return;
    }
    if (k >= 8u) {                       /* the pads */
        if (k >= 12u) {
            pad_slot[0] = (uint8_t)(k - 12u);
            pad_req[TR_VOX1]++;
        } else
            pad_req[k - 8u]++;
        return;
    }
    if (p == PG_TRACK) {
        ui.track = (uint8_t)k;
        ui.redraw = 1;
    } else if (p == PG_SOLO && k < 4u) {
        if (k == 0u)
            set.seed = set.seed * 1664525u + 1013904223u + plat_ms();
        solo_gen(k == 0u ? GEN_ALL : k == 1u ? GEN_BASS : k == 2u ? GEN_ACID : GEN_DRUMS);
        if (k != 0u)
            set.seed += 0x9E37u;         /* (the next NEW of this part a new one) */
        set_dirty = 1u;
        app_say(SOLO_KEY_NAME[k], "");
    } else {                             /* a track: held, its knobs; let go untouched, a mute */
        ui.held = (uint8_t)k;
        ui.turned = 0u;
        ui.redraw = 1;
    }
}
static void white_up(uint32_t k, uint32_t sel)
{
    if ((sel || ui.page == PG_SCENES) && !ui.stored)
        scene_recall(k);
    if (ui.held == k) {
        if (!ui.turned) {
            set.cur.mutes ^= (uint8_t)(1u << k);
            snd_dirty = set_dirty = 1u;
            cc_out(52u + k, set.cur.mutes >> k & 1u ? 127u : 0u);
            app_say(TR_NAME[k], set.cur.mutes >> k & 1u ? "MUTE" : "ON");
        }
        ui.held = 0xFFu;
        ui.redraw = 1;
    }
}

static void tap_tempo(void)
{
    uint32_t now = plat_ms(), d = now - ui.tap_t[1];
    char t[8];
    if (ui.taps && d > 250u && d < 1500u) {
        uint32_t b = 60000u / d;
        if (ui.taps > 1u)
            b = 120000u / (now - ui.tap_t[0]);
        set.bpm = (uint16_t)clamp((int32_t)b, 100, 200);
        set_dirty = 1u;
        int_text(set.bpm, t);
        app_say("TAP", t);
    } else {
        ui.taps = 0u;
        app_say("TAP", "...");
    }
    ui.tap_t[0] = ui.tap_t[1];
    ui.tap_t[1] = now;
    ui.taps++;
}

static void input(void)
{
    static const uint8_t WK[16] = PLAT_WHITE_KEYS, BKW[11] = PLAT_BLACK_KEYS;
    uint32_t keys = plat_keys(), btn = plat_buttons(), now = plat_ms(), k, sel = btn >> B_SEL & 1u, kl = 0u, fh, lk = 0u;
    int32_t e;
    for (k = 0; k < 16u; k++) {          /* the white keys */
        uint32_t bit = 1u << WK[k];
        if ((keys & bit) && !(ui.keys & bit)) {
            ui.kt[k] = now;
            white_down(k, sel);
        } else if (!(keys & bit) && (ui.keys & bit))
            white_up(k, sel);
        else if ((keys & bit) && (sel || ui.page == PG_SCENES) && !ui.stored && now - ui.kt[k] >= 1500u) {
            scene_store(k);              /* (held 1.5 s: stored) */
            ui.stored = 1u;
        }
    }
    for (k = 0; k < NBK; k++) {          /* the black keys, held; to Strudel too (CC 60 + key: 127 held, 0 let go) */
        if (keys >> BKW[k] & 1u) {
            kl |= BK_KILL[k];
            if (!(ui.keys >> BKW[k] & 1u)) {
                app_say(BK_NAME[k], "");
                cc_out(60u + k, 127u);
            }
        } else if (ui.keys >> BKW[k] & 1u)
            cc_out(60u + k, 0u);
    }
    fh = 0u;
    for (k = 0; k < NBK; k++)
        if (keys >> BKW[k] & 1u)
            fh |= BK_FX[k];
    fh |= ui.lfo ? (uint32_t)FH_LFO : 0u;
    if (kl != kill) {
        kill = (uint8_t)kl;
        snd_dirty = 1u;                  /* (the bass and the acid: their engine's mutes) */
        ui.redraw = 1;
    }
    {                                    /* the computer's sound: its level, cut at once by KILL VOX+PC and BLACKOUT */
        static uint32_t pc_q12 = 4096u;
        uint32_t q = 0u;
        for (k = 0; k < NBK; k++)
            if ((keys >> BKW[k] & 1u) && (BK_PC >> k & 1u))
                break;
        if (k >= NBK)
            q = (127u - set.cur.pc_att) * 4096u / 127u;
        if (q != pc_q12) {
            pc_q12 = q;
            plat_usb_play_gain(q);
        }
    }
    if (fh != fx_hold) {
        fx_hold = (uint8_t)fh;
        ui.redraw = 1;
    }
    for (k = 0; k < NB; k++) {
        uint32_t bit = 1u << k;
        if (!(btn & bit) || (ui.btn & bit))
            continue;
        if (ui.page == PG_BOOT && k != B_PLAY) {
            go(PG_LIVE);
            continue;
        }
        switch (k) {
        case B_PLAY:                     /* SOLO on (Strudel set aside until its next note), or off */
            if (ui.page == PG_BOOT)
                go(PG_LIVE);
            if (solo)
                solo = 0u;
            else {
                strudel = 0u;
                solo_restart = 1u;
                solo = 1u;
            }
            app_say(solo ? "SOLO" : "STOP", "");
            break;
        case B_SAVE:
            if (plat_store_save(OBJ_SETTINGS, &set, sizeof set) == 0) {
                set_dirty = 0;
                app_say("SAVED", "");
            } else
                app_say("SAVE", "FAILED");
            break;
        case B_HOME:                     /* (already on LIVE: everything sent to Strudel again) */
            if (ui.page == PG_LIVE) {
                state_out();
                app_say("SENT", "TO STRUDEL");
            }
            go(PG_LIVE);
            break;
        case B_EDIT: go(PG_TRACK); break;
        case B_SEQ: go(PG_SCENES); break;
        case B_ARP: go(PG_VOX); break;
        case B_ENV: go(PG_SOLO); break;
        case B_FX: go(PG_FX); break;
        case B_GLO: go(PG_MIDI); break;
        case B_REC: tap_tempo(); break;
        case B_LFO: {                    /* off, light, deep, full, off */
            static const uint8_t D[4] = {0u, 40u, 80u, 127u};
            static const char *const N[4] = {"OFF", "LIGHT", "DEEP", "FULL"};
            uint32_t i = ui.lfo ? (set.cur.g[G_LFO] < 60u ? 2u : set.cur.g[G_LFO] < 100u ? 3u : 0u) : 1u;
            ui.lfo = (uint8_t)(i != 0u);
            if (i)
                set.cur.g[G_LFO] = D[i];
            set_dirty = 1u;
            app_say("LFO", N[i]);
            break;
        }
        case B_OCTDN:
        case B_OCTUP: {
            char t[4];
            ui.section = (uint8_t)clamp((int32_t)ui.section + (k == B_OCTUP ? 1 : -1), 0, 15);
            cc_out(102u, ui.section);
            int_text(ui.section, t);
            app_say("SECTION", t);
            break;
        }
        default: break;
        }
    }
    if ((e = plat_enc(EN_SELECT)) != 0)   /* SELECT: the pages */
        go((uint32_t)((int32_t)ui.page - 1 + (int32_t)(NPG - 1u) * 8 + e) % (NPG - 1u) + 1u);
    if ((e = plat_enc(EN_PRESET)) != 0) { /* PRESET: the kick */
        set.kick = (uint8_t)((set.kick + NKICKS * 8u + (uint32_t)(e % (int32_t)NKICKS + (int32_t)NKICKS)) % NKICKS);
        kick_choose();
        set_dirty = 1u;
        app_say("KICK", kick_name(set.kick));
    }
    if ((e = plat_enc(EN_ALGO)) != 0) {
        char t[8];
        if (ui.page == PG_TRACK) {
            ui.track = (uint8_t)((ui.track + NTR * 4u + (uint32_t)e) % NTR);
            ui.redraw = 1;
        } else if (ui.page == PG_SOLO)
            solo_knob(SO_STYLE, e);
        else {                           /* the VARIATION, to Strudel */
            ui.variation = (uint8_t)clamp((int32_t)ui.variation + e * 4, 0, 127);
            cc_out(103u, ui.variation);
            int_text(ui.variation, t);
            app_say("VARIATION", t);
        }
    }
    for (k = 0; k < 4u; k++) {           /* K1..K4 */
        if ((e = plat_enc((int)(EN_K1 + k))) == 0)
            continue;
        if (ui.page == PG_TRACK)
            track_knob(ui.track, k, e);
        else if (ui.page == PG_VOX)
            track_knob(TR_VOX1, k, e);
        else if (ui.page == PG_SOLO)
            solo_knob(k, e);
        else if (ui.page == PG_FX) {
            char t[12];
            set.cur.g[k] = turn(set.cur.g[k], e, 3);
            if (k < 2u)
                cc_out(k ? 75u : 74u, set.cur.g[k]);
            g_text(k, t);
            app_say(G_NAME[k], t);
            snd_dirty = set_dirty = 1u;
        } else if (ui.held < NTR) {
            ui.turned = 1u;
            track_knob(ui.held, k, e);
        } else
            global_knob(k, e);
    }
    ui.keys = keys;
    ui.btn = btn;
    /* the lights: the page's button, PLAY in SOLO, SAVE to save, LFO on; the keys: the tracks playing (LIVE), the
     * track (TRACK), the scenes kept (SCENES), the voices there (VOX) */
    if (ui.page == PG_SCENES || ui.page == PG_VOX) {
        for (k = 0; k < 16u; k++)
            if (ui.page == PG_SCENES ? set.sc[k].used : vx_dir.e[k].len)
                lk |= 1u << WK[k];
    } else
        for (k = 0; k < NTR; k++)
            if (ui.page == PG_TRACK ? k == ui.track : !((set.cur.mutes >> k) & 1u))
                lk |= 1u << WK[k];
    {
        static const uint8_t PB[NPG] = {0, B_HOME, B_EDIT, B_SEQ, B_ARP, B_ENV, B_FX, B_GLO};
        plat_glow(1);
        plat_leds((solo ? 1u << B_PLAY : 0u) | (set_dirty ? 1u << B_SAVE : 0u) | (ui.lfo ? 1u << B_LFO : 0u) |
                  (ui.page ? 1u << PB[ui.page] : 0u), lk);
    }
}

void app_input_only(void) { input(); }

void app_ui_init(void)
{
    ui.page = PG_BOOT;
    ui.boot_t = plat_ms();
    ui.held = 0xFFu;
    ui.redraw = 1;
}

void app_frame(void)
{
    uint32_t i, now = plat_ms(), lit = 0, shown, b;
    input();
    speak();
    main_cc();
    if (snd_dirty)
        apply();
    if (ui.page == PG_BOOT && now - ui.boot_t > 3000u)
        go(PG_LIVE);
    b = sq_bars;                         /* SOLO: a variation every 8 bars (in at the next bar line) */
    if (solo && b != ui.bars_seen) {
        ui.bars_seen = b;
        if ((b & 7u) == 7u)
            solo_vary();
    }
    for (i = 0; i < NTR; i++) {          /* a track plays while it was hit in the last second and a half */
        uint32_t h = hits[i];
        if (h != ui.seen[i]) {
            ui.seen[i] = h;
            ui.lit_t[i] = now;
        }
        if (ui.lit_t[i] && now - ui.lit_t[i] < 1500u)
            lit |= 1u << i;
    }
    shown = (uint32_t)solo | (uint32_t)strudel << 1 | (uint32_t)(solo && ui.page == PG_LIVE ? sq_step >> 2 : 0u) << 2 |
            (uint32_t)(set.cur.mutes | kill) << 8 | (uint32_t)(ui.page == PG_MIDI ? midi_seen & 0xFFu : 0u) << 16 |
            (uint32_t)(clk_bpm > 0.0f) << 24;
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
        *got = set.cur.mutes;
    else if (!strcmp(what, "kill"))
        *got = kill;
    else if (!strcmp(what, "bpm"))
        *got = set.bpm;
    else if (!strcmp(what, "kick"))
        *got = set.kick;
    else if (!strcmp(what, "scene"))
        *got = set.scene;
    else if (!strcmp(what, "section"))
        *got = ui.section;
    else if (!strcmp(what, "vox"))       /* the slots with a voice (bits) */
        *got = (int)vox_used();
    else if (!strcmp(what, "vox_free"))
        *got = (int)vox_free();
    else if (!strncmp(what, "hits", 4))  /* hitsN: track N's hits */
        *got = (int)hits[atoi(what + 4) % NTR];
    else if (!strncmp(what, "tp", 2))    /* tpTK: track T's knob K */
        *got = set.cur.tp[(what[2] - '0') % NTR][(what[3] - '0') & 3];
    else if (!strncmp(what, "g", 1) && what[1] >= '0' && what[1] <= '9')   /* gN: the FX's knob N */
        *got = set.cur.g[(what[1] - '0') % NG];
    else
        return 0;
    return 1;
}
#endif
