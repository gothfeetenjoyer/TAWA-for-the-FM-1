/* SPDX-License-Identifier: MPL-2.0 */
/* ALL NIGHTER 2's pages and controls (app.c's unity). "Nuit d'extase": the photos in 4 greys under everything, the
 * boxes torn (rough).
 *
 *   Pages     HOME MIX · EDIT PISTE · SEQ MOTIFS · ARP PADS · ENV MACROS · FX FX · GLO SET (SELECT turns through them)
 *   MIX       white 1-8: a tap mutes (at the bar line if SET says so), held + K1..K4 its LEVEL FILTER ECHO REVERB;
 *             9-16 the solos. K1..K4 the master's FILTER ECHO REVERB DRIVE. ALGORITHM the VARIATION (CC 103)
 *   PISTE     1-8 the track, 9-16 its variations A..H (in at the bar line), K1..K4 LEVEL FILTER ECHO REVERB
 *   MOTIFS    every track's variations; 1-8 the track, 9-16 its variation, K1..K4 its macros
 *   PADS      the 16 white keys play the pads (notes 36..51), K1..K4 their LEVEL PITCH CUT ECHO
 *   MACROS    the track's four macros, named by the code; 1-8 the track, 9-16 the mutes
 *   FX        K1..K4 ECHO TIME, FEEDBACK, REVERB SIZE, LFO RATE; the black keys' map. White keys as MIX's
 *   SET       the 16 scenes (a tap recalls, held 1.5 s stores); K1 the mutes INSTANT / AT THE BAR, K2 K3 the
 *             morph's scenes A and B
 *   Anywhere  SEL + a white key: a scene (held 1.5 s: stored). PRESET: the morph from scene A to B. PLAY: Strudel
 *             on / off. REC: the pads recorded for a bar. LFO: the track's filter breathing. OCT- / OCT+: the
 *             SECTION. SAVE: everything kept. Black keys, held: LOW-PASS, HIGH-PASS, ECHO THROW, ROLL 1/4, 1/8,
 *             1/16, TAPE STOP, KILL LOW, MID, HIGH, BLACKOUT */
enum { PG_BOOT, PG_MIX, PG_TRACK, PG_PAT, PG_PADS, PG_MACRO, PG_FX, PG_SET, NPG };
static const char *const PG_NAME[NPG] = {"", "MIX", "PISTE", "MOTIFS", "PADS", "MACROS", "FX", "SET"};
static const char *const BK_NAME[NBK] = {"LOW-PASS", "HIGH-PASS", "ECHO THROW", "ROLL 1/4", "ROLL 1/8", "ROLL 1/16",
                                         "TAPE STOP", "KILL LOW", "KILL MID", "KILL HIGH", "BLACKOUT"};
static const char *const ETIME_NAME[6] = {"1/16", "1/8", "3/16", "1/4", "3/8", "1/2"};
static const char *const LRATE_NAME[6] = {"1/4 BAR", "1/2 BAR", "1 BAR", "2 BARS", "4 BARS", "8 BARS"};
#define LFO_ON 90u

static struct {
    uint8_t page, redraw, track, held, turned, stored, morph;
    uint16_t black;                      /* the black keys held (bits) */
    uint32_t boot_t, drawn_t, msg_until, keys, btn, kt[16], pads_down, shown, beats_seen;
    char msg[28];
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
static void filter_text(uint32_t v, char *b)   /* (b: 12 bytes) */
{
    b[0] = 0;
    if (v >= 62u && v <= 66u)
        cat(b, 12u, "OPEN");
    else {
        cat(b, 12u, v < 64u ? "LP " : "HP ");
        int_text((int32_t)(v < 64u ? 64u - v : v - 64u) * 100 / 64, b + 3);
    }
}
static void tp_text(uint32_t k, uint32_t v, char *b)   /* a track's value as the screen says it (b: 12 bytes) */
{
    if (k == TP_FILTER)
        filter_text(v, b);
    else if (k == TP_LEVEL) {
        int_text((int32_t)v, b);         /* (100: as Strudel made it, 0 dB) */
        cat(b, 12u, "%");
    } else
        pct_text(v, b);
}
static void g_text(uint32_t k, char *b)
{
    uint32_t v = set.cur.g[k];
    b[0] = 0;
    if (k == GP_FILTER)
        filter_text(v, b);
    else if (k == GP_ETIME)
        cat(b, 12u, ETIME_NAME[v * 6u / 128u]);
    else if (k == GP_LRATE)
        cat(b, 12u, LRATE_NAME[v * 6u / 128u]);
    else if (k == GP_RSIZE) {            /* 0.4 .. 6.0 s */
        uint32_t ds = 4u + v * 56u / 127u;
        int_text((int32_t)(ds / 10u), b);
        cat(b, 12u, ".");
        int_text((int32_t)(ds % 10u), b + slen(b));
        cat(b, 12u, " S");
    } else if (k == GP_PPITCH) {
        int32_t s = ((int32_t)v - 64) * 12 / 64;
        if (s > 0) {
            b[0] = '+';
            int_text(s, b + 1);
        } else
            int_text(s, b);
    } else if (k == GP_PCUT && v >= 124u)
        cat(b, 12u, "FULL");
    else if (k == GP_ECHO || k == GP_REVERB || k == GP_PLEVEL) {
        int_text((int32_t)v, b);
        cat(b, 12u, "%");
    } else
        pct_text(v, b);
}
static const char *track_name(uint32_t t)   /* the code's name, else its number */
{
    static char n[NTR][4];
    if (pc.name[t][0])
        return pc.name[t];
    n[t][0] = (char)('1' + t);
    n[t][1] = 0;
    return n[t];
}
static const char *macro_name(uint32_t t, uint32_t k)
{
    return pc.macro[t][k][0] ? pc.macro[t][k] : TP_NAME[TP_M1 + k];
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
static void ui_said(const char *s) { app_say(s, ""); }

static int pc_here(void) { return pc.seen_ms && plat_ms() - pc.seen_ms < 3000u; }

static void speak(void)                  /* a screen reader that has just started listening hears the screen */
{
    char t[64];
    if (ann_on() && ann_where()) {
        t[0] = 0;
        cat(t, sizeof t, APP_NAME ". ");
        cat(t, sizeof t, PG_NAME[ui.page]);
        cat(t, sizeof t, ". ");
        cat(t, sizeof t, pc_here() ? (pc.playing ? "STRUDEL PLAY" : "STRUDEL STOP") : "NO STRUDEL");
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
    centred(x, y + 3, w, text_w(&FONT_XS, a) <= w - 4 ? &FONT_XS : &FONT_XS, a, fg);
    centred(x, y + h - FONT_B.h - 9, w, text_w(&FONT_B, b) <= w - 4 ? &FONT_B : &FONT_S, b, fg);
}

static void tape(const char *left)       /* the top tape: the page (or a message), Strudel's tempo and bar */
{
    char t[24], n[8];
    uint32_t now = plat_ms();
    rough(7, 7, 226, 20, C_BLACK, 3, 0);
    cv_text(14, 10, &FONT_XS, now < ui.msg_until ? ui.msg : left, C_WHITE);
    t[0] = 0;
    if (!pc_here())
        cat(t, sizeof t, "PAS DE PC");
    else if (!pc.playing)
        cat(t, sizeof t, "STOP");
    else {
        int_text((int32_t)((pc.bpm10 + 5u) / 10u), t);
        cat(t, sizeof t, "  ");
        int_text((int32_t)(pc.bar % 1000u + 1u), n);
        cat(t, sizeof t, n);
        cat(t, sizeof t, ".");
        int_text((int32_t)(pc.step / 4u + 1u), n);
        cat(t, sizeof t, n);
    }
    cv_text(226 - text_w(&FONT_XS, t), 10, &FONT_XS, t, C_WHITE);
    if (pc.playing && now - pc.beat_ms < 90u)   /* the beat, a white spot */
        rough(226 - text_w(&FONT_XS, t) - 14, 12, 9, 9, C_WHITE, 9, 0);
}

static void title(int32_t y, const char *w)   /* a big word on a torn black block */
{
    const felucca_font_t *f = text_w(&FONT_L, w) <= 200 ? &FONT_L : &FONT_B;
    rough(7, y, 22 + text_w(f, w), 44, C_BLACK, 4, 0);
    cv_text(18, y + 6 + (FONT_L.h - f->h) / 2, f, w, C_WHITE);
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

static int blink(void) { return (plat_ms() / 160u) & 1u; }
static int mute_pending(uint32_t t) { return mq_wait[t] != 0u; }
static int var_pending(uint32_t t) { return pc.playing && pc_here() && pc.var[t] != set.cur.var[t]; }

static void tracks(int32_t y, int32_t h, int sel)   /* the eight tracks: their names, their meters; white soloed or
                                                       * picked, an outline muted; blinking: waiting for the bar */
{
    uint32_t i, any = set.cur.solos;
    for (i = 0; i < NTR; i++) {
        int32_t x = 7 + (int32_t)(i % 4u) * 57, yy = y + (int32_t)(i / 4u) * (h + 4);
        uint32_t m = set.cur.mutes >> i & 1u, s = set.cur.solos >> i & 1u, k;
        if (mute_pending(i) && blink())
            m ^= 1u;
        k = sel >= 0 ? (i == (uint32_t)sel ? BX_ON : m ? BX_OUT : BX_GREY)
          : s ? BX_ON : (m || (any && !s)) ? BX_OUT : BX_GREY;
        box(x, yy, 53, h, 10u + i, k, track_name(i), 0);
        if (pc_here() && pc.meter[i])
            cv_rect(x + 5, yy + h - 7, (int32_t)(43u * pc.meter[i] / 127u), 3, k == BX_ON ? C_BLACK : C_WHITE);
    }
}

static void draw_boot(void)
{
    photo(AN_BOOT);
    rough(9, 9, 20 + text_w(&FONT_XS, "NUIT D'EXTASE - FM-1"), 20, C_BLACK, 1, 0);
    cv_text(19, 12, &FONT_XS, "NUIT D'EXTASE - FM-1", C_WHITE);
    rough(-3, 215, 246, 28, C_WHITE, 2, 0);
    cv_text(10, 221, &FONT_XS, pc_here() ? "STRUDEL OK" : "OUVRE STRUDEL SUR LE PC", C_BLACK);
}

static void status(char *t, uint32_t max)   /* SCENE, SECTION, VARIATION */
{
    char n[8];
    t[0] = 0;
    if (set.scene) {
        cat(t, max, "SCENE ");
        int_text(set.scene, n);
        cat(t, max, n);
        cat(t, max, "  ");
    }
    cat(t, max, "SEC ");
    int_text(pc_here() && pc.playing ? pc.section : section_v, n);
    cat(t, max, n);
}

static void draw_mix(void)
{
    char t[40], v[4][12];
    uint8_t lvl[4];
    uint32_t k;
    photo(AN_LIVE);
    status(t, sizeof t);
    tape(t);
    if (ui.held < NTR) {                 /* a track held: its strip */
        static const char *const NM[4] = {"LEVEL", "FILTER", "ECHO", "REVERB"};
        for (k = 0; k < 4u; k++) {
            tp_text(k, set.cur.tp[ui.held][k], v[k]);
            lvl[k] = set.cur.tp[ui.held][k];
        }
        knobs(34, NM, v, lvl);
        title(90, track_name(ui.held));
    } else {
        static const char *const NM[4] = {"FILTER", "ECHO", "REVERB", "DRIVE"};
        for (k = 0; k < 4u; k++) {
            g_text(k, v[k]);
            lvl[k] = set.cur.g[k];
        }
        knobs(34, NM, v, lvl);
        title(90, "MIX");
        if (pc_here() && pc.meter[NTR + 1u])   /* the master's meter */
            cv_rect(140, 128, (int32_t)(90u * pc.meter[NTR + 1u] / 127u), 4, C_WHITE);
    }
    tracks(142, 44, -1);
}

static void variations(int32_t y, uint32_t t)   /* A..H: white playing, blinking asked for, dark absent */
{
    uint32_t i, n = pc_here() ? pc.nvar[t] : 8u;
    char l[2] = {0, 0};
    for (i = 0; i < 8u; i++) {
        uint32_t k = i >= n ? BX_OUT : i == (pc_here() && pc.playing ? pc.var[t] : set.cur.var[t]) ? BX_ON : BX_GREY;
        if (i == set.cur.var[t] && var_pending(t) && blink())
            k = BX_ON;
        l[0] = (char)('A' + i);
        box(7 + (int32_t)(i % 4u) * 57, y + (int32_t)(i / 4u) * 30, 53, 26, 60u + i, k, l, 0);
    }
}

static void draw_track(void)
{
    static const char *const NM[4] = {"LEVEL", "FILTER", "ECHO", "REVERB"};
    char v[4][12];
    uint8_t lvl[4];
    uint32_t k, t = ui.track;
    photo(AN_PAGE);
    tape(PG_NAME[ui.page]);
    title(34, track_name(t));
    for (k = 0; k < 4u; k++) {
        tp_text(k, set.cur.tp[t][k], v[k]);
        lvl[k] = set.cur.tp[t][k];
    }
    knobs(84, NM, v, lvl);
    variations(142, t);
    if (pc_here() && pc.meter[t])
        cv_rect(7, 136, (int32_t)(226u * pc.meter[t] / 127u), 3, C_WHITE);
    {
        uint32_t m = set.cur.mutes >> t & 1u, s = set.cur.solos >> t & 1u, l = set.cur.tp[t][TP_LFO];
        char w[24] = "";
        if (m)
            cat(w, sizeof w, "MUTE ");
        if (s)
            cat(w, sizeof w, "SOLO ");
        if (l)
            cat(w, sizeof w, "LFO");
        if (w[0]) {
            rough(7, 206, 16 + text_w(&FONT_XS, w), 22, C_BLACK, 8, 0);
            cv_text(14, 210, &FONT_XS, w, C_WHITE);
        }
    }
}

static void macro_knobs(int32_t y, uint32_t t)
{
    const char *nm[4];
    char v[4][12];
    uint8_t lvl[4];
    uint32_t k;
    for (k = 0; k < 4u; k++) {
        nm[k] = macro_name(t, k);
        pct_text(set.cur.tp[t][TP_M1 + k], v[k]);
        lvl[k] = set.cur.tp[t][TP_M1 + k];
    }
    knobs(y, nm, v, lvl);
}

static void draw_pat(void)               /* every track's variations, a row each */
{
    uint32_t t, i;
    photo(AN_PAGE);
    tape(PG_NAME[ui.page]);
    macro_knobs(34, ui.track);
    rough(7, 90, 226, 146, C_BLACK, 7, 0);
    for (t = 0; t < NTR; t++) {
        int32_t y = 94 + (int32_t)t * 17;
        uint32_t n = pc_here() ? pc.nvar[t] : 8u;
        char nm[8];
        const char *s = track_name(t);
        for (i = 0; i < 7u && s[i]; i++)
            nm[i] = s[i];
        nm[i] = 0;
        if (t == ui.track)
            rough(9, y - 1, 88, 16, C_WHITE, 70u + t, 0);
        cv_text(14, y, &FONT_XS, nm, t == ui.track ? C_BLACK : (set.cur.mutes >> t & 1u) ? AN_GREY[1] : C_WHITE);
        for (i = 0; i < n && i < 8u; i++) {
            char l[2] = {(char)('A' + i), 0};
            int32_t x = 100 + (int32_t)i * 16;
            uint32_t play = i == (pc_here() && pc.playing ? pc.var[t] : set.cur.var[t]),
                     ask = i == set.cur.var[t] && var_pending(t);
            if (play || (ask && blink()))
                rough(x, y - 1, 14, 16, C_WHITE, 80u + i + t * 8u, 0);
            cv_text(x + 3, y, &FONT_XS, l, play || (ask && blink()) ? C_BLACK : AN_GREY[2]);
        }
    }
}

static void draw_macro(void)
{
    photo(AN_PAGE);
    tape(PG_NAME[ui.page]);
    title(34, track_name(ui.track));
    macro_knobs(84, ui.track);
    tracks(146, 40, (int)ui.track);
}

static void draw_pads(void)
{
    static const char *const NM[4] = {"LEVEL", "PITCH", "CUT", "ECHO"};
    char v[4][12], n[4];
    uint8_t lvl[4];
    uint32_t k;
    photo(AN_PAGE);
    tape(PG_NAME[ui.page]);
    for (k = 0; k < 4u; k++) {
        g_text(GP_PLEVEL + k, v[k]);
        lvl[k] = set.cur.g[GP_PLEVEL + k];
    }
    knobs(34, NM, v, lvl);
    for (k = 0; k < NPADS; k++) {
        int_text((int32_t)k + 1, n);
        box(7 + (int32_t)(k % 4u) * 57, 92 + (int32_t)(k / 4u) * 36, 53, 32, 50u + k,
            ui.pads_down >> k & 1u ? BX_ON : pc.pad[k][0] ? BX_DARK : BX_OUT, pc.pad[k][0] ? pc.pad[k] : n, 0);
    }
}

static void draw_fx(void)
{
    static const char *const NM[4] = {"ECHO TIME", "FEEDBACK", "REV SIZE", "LFO RATE"};
    char v[4][12];
    uint8_t lvl[4];
    uint32_t k;
    photo(AN_PAGE);
    tape(PG_NAME[ui.page]);
    for (k = 0; k < 4u; k++) {
        g_text(GP_ETIME + k, v[k]);
        lvl[k] = set.cur.g[GP_ETIME + k];
    }
    knobs(34, NM, v, lvl);
    rough(7, 92, 226, 142, C_BLACK, 6, 0);   /* the black keys, as they lie */
    cv_text(14, 97, &FONT_XS, "TOUCHES NOIRES (MAINTENUES)", AN_GREY[2]);
    for (k = 0; k < NBK; k++)
        cv_text(14 + (int32_t)(k % 2u) * 110, 118 + (int32_t)(k / 2u) * 19, &FONT_XS, BK_NAME[k],
                ui.black >> k & 1u ? C_WHITE : AN_GREY[2]);
}

static void draw_set(void)
{
    static const char *const NM[4] = {"MUTES", "MORPH A", "MORPH B", "MORPH"};
    char v[4][12], n[4], t[40];
    uint8_t lvl[4];
    uint32_t i;
    photo(AN_PAGE);
    tape(PG_NAME[ui.page]);
    v[0][0] = 0;
    cat(v[0], 12u, set.mute_bar ? "BAR" : "NOW");
    int_text(set.morph_a + 1, v[1]);
    int_text(set.morph_b + 1, v[2]);
    pct_text(ui.morph, v[3]);
    lvl[0] = set.mute_bar ? 127u : 0u;
    lvl[1] = (uint8_t)(set.morph_a * 127u / 15u);
    lvl[2] = (uint8_t)(set.morph_b * 127u / 15u);
    lvl[3] = ui.morph;
    knobs(34, NM, v, lvl);
    for (i = 0; i < NSCENES; i++) {
        int_text((int32_t)i + 1, n);
        box(7 + (int32_t)(i % 4u) * 57, 90 + (int32_t)(i / 4u) * 31, 53, 27, 40u + i,
            set.scene == i + 1u ? BX_ON : set.sc[i].used ? BX_GREY : BX_OUT, n, 0);
    }
    t[0] = 0;
    cat(t, sizeof t, pc_here() ? "STRUDEL OK" : "PAS DE STRUDEL");
    cat(t, sizeof t, "  IN ");
    int_text((int32_t)(midi_seen % 10000u), t + slen(t));
    cat(t, sizeof t, " OUT ");
    int_text((int32_t)(midi_out_n % 100000u), t + slen(t));
    rough(7, 216, 20 + text_w(&FONT_XS, t), 20, C_BLACK, 11, 0);
    cv_text(14, 219, &FONT_XS, t, C_WHITE);
}

static void draw(void)
{
    cv_begin(240, 240, C_BLACK);
    switch (ui.page) {
    case PG_BOOT: draw_boot(); break;
    case PG_MIX: draw_mix(); break;
    case PG_TRACK: draw_track(); break;
    case PG_PAT: draw_pat(); break;
    case PG_PADS: draw_pads(); break;
    case PG_MACRO: draw_macro(); break;
    case PG_FX: draw_fx(); break;
    default: draw_set(); break;
    }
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

static void scene_recall(uint32_t i)
{
    char n[4];
    scene_t was = set.cur;
    int_text((int32_t)i + 1, n);
    if (!set.sc[i].used) {
        app_say("SCENE", "VIDE");
        return;
    }
    set.cur = set.sc[i];
    set.scene = (uint8_t)(i + 1u);
    if (i == set.morph_a)
        ui.morph = 0u;
    else if (i == set.morph_b)
        ui.morph = 127u;
    memset(mq_wait, 0, sizeof mq_wait);
    send_changes(&was);
    set_dirty = 1u;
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
    cat(n, sizeof n, " GARDEE");
    app_say("SCENE", n);
}

static void morph(int32_t e)             /* PRESET: from scene A to scene B, every value in between */
{
    const scene_t *a = &set.sc[set.morph_a], *b = &set.sc[set.morph_b];
    scene_t was = set.cur;
    uint32_t t, k, m;
    char n[8];
    if (!a->used || !b->used) {
        app_say("MORPH", "SCENE VIDE");
        return;
    }
    ui.morph = (uint8_t)clamp((int32_t)ui.morph + e * 4, 0, 127);
    m = ui.morph;
    for (t = 0; t < NTR; t++) {
        for (k = 0; k < NTP; k++)
            set.cur.tp[t][k] = (uint8_t)((a->tp[t][k] * (127u - m) + b->tp[t][k] * m + 63u) / 127u);
        set.cur.var[t] = m < 64u ? a->var[t] : b->var[t];
    }
    for (k = 0; k < NGP; k++)
        set.cur.g[k] = (uint8_t)((a->g[k] * (127u - m) + b->g[k] * m + 63u) / 127u);
    set.cur.mutes = m < 64u ? a->mutes : b->mutes;
    set.cur.solos = m < 64u ? a->solos : b->solos;
    send_changes(&was);
    set_dirty = 1u;
    pct_text(m, n);
    app_say("MORPH", n);
}

static uint8_t turn(uint8_t v, int32_t e, int32_t step) { return (uint8_t)clamp((int32_t)v + e * step, 0, 127); }

static void track_knob(uint32_t t, uint32_t k, int32_t e)
{
    char v[12], a[24] = "";
    uint8_t n = turn(set.cur.tp[t][k], e, k == TP_FILTER ? 2 : 3);
    if (k == TP_FILTER && ((set.cur.tp[t][k] < 64u && n > 64u) || (set.cur.tp[t][k] > 64u && n < 64u)))
        n = 64u;                         /* (the filter stops at OPEN on its way across) */
    set.cur.tp[t][k] = n;
    send_tp(t, k);
    set_dirty = 1u;
    if (k >= TP_M1 && k <= TP_M4) {
        pct_text(n, v);
        cat(a, sizeof a, macro_name(t, k - TP_M1));
    } else {
        tp_text(k, n, v);
        cat(a, sizeof a, track_name(t));
        cat(a, sizeof a, " ");
        cat(a, sizeof a, TP_NAME[k]);
    }
    app_say(a, v);
}
static void global_knob(uint32_t k, int32_t e)
{
    char v[12];
    uint8_t n = turn(set.cur.g[k], e, k == GP_FILTER ? 2 : k == GP_ETIME || k == GP_LRATE ? 8 : 3);
    if (k == GP_FILTER && ((set.cur.g[k] < 64u && n > 64u) || (set.cur.g[k] > 64u && n < 64u)))
        n = 64u;
    set.cur.g[k] = n;
    send_g(k);
    set_dirty = 1u;
    g_text(k, v);
    app_say(GP_NAME[k], v);
}

static void mute_toggle(uint32_t t)
{
    int at_bar = set.mute_bar && pc_here() && pc.playing;
    set.cur.mutes ^= (uint8_t)(1u << t);
    send_mute(t, at_bar);
    mq_wait[t] = at_bar ? pc.bar + 1u : 0u;
    set_dirty = 1u;
    app_say(track_name(t), set.cur.mutes >> t & 1u ? (at_bar ? "MUTE A LA MESURE" : "MUTE") : at_bar ? "ON A LA MESURE"
                                                                                                     : "ON");
}
static void solo_toggle(uint32_t t)
{
    set.cur.solos ^= (uint8_t)(1u << t);
    send_solo(t);
    set_dirty = 1u;
    app_say(track_name(t), set.cur.solos >> t & 1u ? "SOLO" : "SOLO OFF");
}
static void var_pick(uint32_t t, uint32_t v)
{
    char l[16] = "VARIATION ";
    char c[2] = {(char)('A' + v), 0};
    if (pc_here() && v >= pc.nvar[t]) {
        cat(l, sizeof l, c);
        app_say(track_name(t), "PAS DE VARIATION");
        return;
    }
    set.cur.var[t] = (uint8_t)v;
    send_var(t);
    set_dirty = 1u;
    cat(l, sizeof l, c);
    app_say(track_name(t), l);
}
static void pad(uint32_t k, int on)
{
    midi_put(on ? 0x9Fu : 0x8Fu, PAD_NOTE + k, on ? 100u : 0u);
    ui.pads_down = on ? ui.pads_down | 1u << k : ui.pads_down & ~(1u << k);
    ui.redraw = 1;
}
static uint32_t cur_track(void) { return ui.page == PG_MIX && ui.held < NTR ? ui.held : ui.track; }

static void white_down(uint32_t k, uint32_t sel)
{
    uint32_t p = ui.page;
    ui.stored = 0u;
    if (p == PG_BOOT) {
        go(PG_MIX);
        return;
    }
    if (sel || p == PG_SET)              /* (on release: a tap recalls; held, it stores, in input) */
        return;
    if (p == PG_PADS) {
        pad(k, 1);
        return;
    }
    if (k >= 8u) {
        if (p == PG_TRACK || p == PG_PAT)
            var_pick(ui.track, k - 8u);
        else if (p == PG_MACRO)
            mute_toggle(k - 8u);
        else
            solo_toggle(k - 8u);
        return;
    }
    if (p == PG_TRACK || p == PG_PAT || p == PG_MACRO) {
        ui.track = (uint8_t)k;
        ui.redraw = 1;
    } else {                             /* MIX, FX: held, its knobs (MIX); let go untouched, a mute */
        ui.held = (uint8_t)k;
        ui.turned = 0u;
        ui.redraw = 1;
    }
}
static void white_up(uint32_t k, uint32_t sel)
{
    if ((sel || ui.page == PG_SET) && !ui.stored)
        scene_recall(k);
    if (ui.page == PG_PADS && (ui.pads_down >> k & 1u))
        pad(k, 0);
    if (ui.held == k) {
        if (!ui.turned)
            mute_toggle(k);
        ui.held = 0xFFu;
        ui.redraw = 1;
    }
}

static void input(void)
{
    static const uint8_t WK[16] = PLAT_WHITE_KEYS, BKW[11] = PLAT_BLACK_KEYS;
    uint32_t keys = plat_keys(), btn = plat_buttons(), now = plat_ms(), k, sel = btn >> B_SEL & 1u, bl = 0u, lk = 0u;
    int32_t e;
    for (k = 0; k < 16u; k++) {          /* the white keys */
        uint32_t bit = 1u << WK[k];
        if ((keys & bit) && !(ui.keys & bit)) {
            ui.kt[k] = now;
            white_down(k, sel);
        } else if (!(keys & bit) && (ui.keys & bit))
            white_up(k, sel);
        else if ((keys & bit) && (sel || ui.page == PG_SET) && !ui.stored && now - ui.kt[k] >= 1500u) {
            scene_store(k);              /* (held 1.5 s: stored) */
            ui.stored = 1u;
        }
    }
    for (k = 0; k < NBK; k++)            /* the black keys, held: to the computer, at once */
        if (keys >> BKW[k] & 1u)
            bl |= 1u << k;
    if (bl != ui.black) {
        for (k = 0; k < NBK; k++)
            if ((bl ^ ui.black) >> k & 1u) {
                cc_glob(CC_BLACK + k, bl >> k & 1u ? 127u : 0u);
                if (bl >> k & 1u)
                    app_say(BK_NAME[k], "");
            }
        ui.black = (uint16_t)bl;
        ui.redraw = 1;
    }
    for (k = 0; k < NB; k++) {
        uint32_t bit = 1u << k;
        if (!(btn & bit) || (ui.btn & bit))
            continue;
        if (ui.page == PG_BOOT && k != B_PLAY) {
            go(PG_MIX);
            continue;
        }
        switch (k) {
        case B_PLAY:                     /* Strudel on / off (the kit presses its button) */
            if (ui.page == PG_BOOT)
                go(PG_MIX);
            cc_glob(CC_PLAY, 127u);
            cc_glob(CC_PLAY, 0u);
            app_say(pc.playing ? "STOP" : "PLAY", pc_here() ? "" : "(PAS DE PC)");
            break;
        case B_SAVE:
            if (plat_store_save(OBJ_SETTINGS, &set, sizeof set) == 0) {
                set_dirty = 0;
                app_say("SAVED", "");
            } else
                app_say("SAVE", "FAILED");
            break;
        case B_HOME: go(PG_MIX); break;
        case B_EDIT: go(PG_TRACK); break;
        case B_SEQ: go(PG_PAT); break;
        case B_ARP: go(PG_PADS); break;
        case B_ENV: go(PG_MACRO); break;
        case B_FX: go(PG_FX); break;
        case B_GLO: go(PG_SET); break;
        case B_REC:
            cc_glob(CC_REC, 127u);
            cc_glob(CC_REC, 0u);
            app_say("REC", "LA MESURE SUIVANTE");
            break;
        case B_LFO: {
            uint32_t t = cur_track();
            set.cur.tp[t][TP_LFO] = set.cur.tp[t][TP_LFO] ? 0u : LFO_ON;
            send_tp(t, TP_LFO);
            set_dirty = 1u;
            app_say(track_name(t), set.cur.tp[t][TP_LFO] ? "LFO ON" : "LFO OFF");
            break;
        }
        case B_OCTDN:
        case B_OCTUP: {
            char t[4];
            section_v = (uint8_t)clamp((int32_t)section_v + (k == B_OCTUP ? 1 : -1), 0, 15);
            cc_glob(CC_SECTION, section_v);
            int_text(section_v, t);
            app_say("SECTION", t);
            break;
        }
        default: break;
        }
    }
    if ((e = plat_enc(EN_SELECT)) != 0)   /* SELECT: the pages */
        go((uint32_t)((int32_t)ui.page - 1 + (int32_t)(NPG - 1u) * 8 + e) % (NPG - 1u) + 1u);
    if ((e = plat_enc(EN_PRESET)) != 0)   /* PRESET: the morph */
        morph(e);
    if ((e = plat_enc(EN_ALGO)) != 0) {
        if (ui.page == PG_MIX || ui.page == PG_PADS || ui.page == PG_FX || ui.page == PG_SET) {
            static uint8_t variation;    /* the VARIATION, to Strudel */
            char t[8];
            variation = (uint8_t)clamp((int32_t)variation + e * 4, 0, 127);
            cc_glob(CC_VARIATION, variation);
            int_text(variation, t);
            app_say("VARIATION", t);
        } else {
            ui.track = (uint8_t)((ui.track + NTR * 4u + (uint32_t)e) % NTR);
            ui.redraw = 1;
        }
    }
    for (k = 0; k < 4u; k++) {           /* K1..K4 */
        if ((e = plat_enc((int)(EN_K1 + k))) == 0)
            continue;
        switch (ui.page) {
        case PG_TRACK: track_knob(ui.track, TP_LEVEL + k, e); break;
        case PG_PAT:
        case PG_MACRO: track_knob(ui.track, TP_M1 + k, e); break;
        case PG_PADS: global_knob(GP_PLEVEL + k, e); break;
        case PG_FX: global_knob(GP_ETIME + k, e); break;
        case PG_SET:
            if (k == 0u) {
                set.mute_bar = e > 0 ? 1u : 0u;
                app_say("MUTES", set.mute_bar ? "A LA MESURE" : "TOUT DE SUITE");
            } else if (k == 3u)
                morph(e);
            else {
                uint8_t *s = k == 1u ? &set.morph_a : &set.morph_b;
                char n[4];
                *s = (uint8_t)((*s + NSCENES * 4u + (uint32_t)e) % NSCENES);
                int_text(*s + 1, n);
                app_say(k == 1u ? "MORPH A" : "MORPH B", n);
            }
            set_dirty = 1u;
            ui.redraw = 1;
            break;
        default:
            if (ui.held < NTR) {
                ui.turned = 1u;
                track_knob(ui.held, TP_LEVEL + k, e);
            } else
                global_knob(GP_FILTER + k, e);
            break;
        }
    }
    ui.keys = keys;
    ui.btn = btn;
    /* the lights: the page's button, PLAY while Strudel plays, SAVE to save, LFO on the track; the keys: the tracks
     * playing and the solos (MIX, FX), the track and its variation (PISTE, MOTIFS), the pads named (PADS), the scenes
     * kept (SET) */
    if (ui.page == PG_SET) {
        for (k = 0; k < 16u; k++)
            if (set.sc[k].used)
                lk |= 1u << WK[k];
    } else if (ui.page == PG_PADS) {
        for (k = 0; k < 16u; k++)
            if (pc.pad[k][0] || (ui.pads_down >> k & 1u))
                lk |= 1u << WK[k];
    } else
        for (k = 0; k < NTR; k++) {
            int picked = ui.page == PG_TRACK || ui.page == PG_PAT || ui.page == PG_MACRO;
            if (picked ? k == ui.track : !(set.cur.mutes >> k & 1u))
                lk |= 1u << WK[k];
            if (picked && ui.page != PG_MACRO ? k == set.cur.var[ui.track] && !(var_pending(ui.track) && blink())
                                              : ui.page == PG_MACRO ? !(set.cur.mutes >> k & 1u)
                                                                    : set.cur.solos >> k & 1u)
                lk |= 1u << WK[k + 8u];
        }
    {
        static const uint8_t PB[NPG] = {0, B_HOME, B_EDIT, B_SEQ, B_ARP, B_ENV, B_FX, B_GLO};
        plat_glow(1);
        plat_leds((pc.playing && pc_here() ? 1u << B_PLAY : 0u) | (set_dirty ? 1u << B_SAVE : 0u) |
                  (set.cur.tp[cur_track()][TP_LFO] ? 1u << B_LFO : 0u) | (ui.page ? 1u << PB[ui.page] : 0u), lk);
    }
}

void app_input_only(void)
{
    input();
    midi_flush();
}

void app_ui_init(void)
{
    ui.page = PG_BOOT;
    ui.boot_t = plat_ms();
    ui.held = 0xFFu;
    ui.redraw = 1;
}

void app_frame(void)
{
    uint32_t now = plat_ms(), shown, i, m = 0;
    midi_in();
    input();
    midi_flush();
    speak();
    if (ui.page == PG_BOOT && now - ui.boot_t > 3000u)
        go(PG_MIX);
    for (i = 0; i < NTR + 2u; i++)       /* the meters, coarse (a redraw when one moves a step) */
        m = m * 31u + pc.meter[i] / 16u;
    shown = m ^ (uint32_t)pc_here() << 1 ^ (uint32_t)pc.playing << 2 ^ pc.beats << 3 ^ (pc.section << 20) ^
            (ui.page == PG_SET ? midi_seen + midi_out_n : 0u);
    for (i = 0; i < NTR; i++)
        if (mute_pending(i) || var_pending(i))
            shown ^= (uint32_t)blink() << 30;
    if (shown != ui.shown || (ui.msg_until && now >= ui.msg_until) || (pc.playing && now - pc.beat_ms < 120u)) {
        ui.shown = shown;
        if (now >= ui.msg_until)
            ui.msg_until = 0;
        ui.redraw = 1;
    }
    if (ui.redraw && now - ui.drawn_t >= 50u) {   /* the whole screen each time, 20 a second at most */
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
    else if (!strcmp(what, "mutes"))
        *got = set.cur.mutes;
    else if (!strcmp(what, "solos"))
        *got = set.cur.solos;
    else if (!strcmp(what, "scene"))
        *got = set.scene;
    else if (!strcmp(what, "section"))
        *got = section_v;
    else if (!strcmp(what, "track"))
        *got = ui.track;
    else if (!strcmp(what, "black"))
        *got = ui.black;
    else if (!strcmp(what, "morph"))
        *got = ui.morph;
    else if (!strcmp(what, "mute_bar"))
        *got = set.mute_bar;
    else if (!strcmp(what, "pc"))
        *got = pc_here();
    else if (!strcmp(what, "playing"))
        *got = pc.playing;
    else if (!strcmp(what, "bar"))
        *got = (int)pc.bar;
    else if (!strcmp(what, "bpm10"))
        *got = (int)pc.bpm10;
    else if (!strcmp(what, "pending"))   /* the mutes waiting for the bar (bits) */
    {
        uint32_t t, b = 0;
        for (t = 0; t < NTR; t++)
            b |= (uint32_t)mute_pending(t) << t;
        *got = (int)b;
    } else if (!strncmp(what, "var", 3) && what[3] >= '0' && what[3] <= '7')   /* varT: track T's variation asked */
        *got = set.cur.var[what[3] - '0'];
    else if (!strncmp(what, "nvar", 4))  /* nvarT: its variations, as the code says */
        *got = pc.nvar[(what[4] - '0') & 7];
    else if (!strncmp(what, "meter", 5))
        *got = pc.meter[atoi(what + 5) % (int)(NTR + 2u)];
    else if (!strncmp(what, "tp", 2))    /* tpTK: track T's value K */
        *got = set.cur.tp[(what[2] - '0') & 7][(uint32_t)(what[3] - '0') % NTP];
    else if (!strncmp(what, "g", 1) && what[1] >= '0' && what[1] <= '9')   /* gN: the global value N */
        *got = set.cur.g[(uint32_t)atoi(what + 1) % NGP];
    else if (!strncmp(what, "name", 4))  /* nameT: the first letter of track T's name */
        *got = (unsigned char)pc.name[(what[4] - '0') % (NTR + 1u)][0];
    else
        return 0;
    return 1;
}
#endif
