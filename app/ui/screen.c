/* SPDX-License-Identifier: MPL-2.0 */
/* CHOPPAH: the start screen, the header, the break's waveform and the slice blocks. (Part of app.c's unity:
 * included there in order.) */

#define INTRO_STEP 55u                   /* ms between two blocks dropping in */
#define INTRO_HOLD 900u                  /* ms the finished screen stays before the slicer opens */

/* the mark: sixteen bars like a break's hits, two of them chopped out of line */
/* the break in the header: its name, a split's two ("AMEN10 + FOCUZ": the first word of each, 0.9.71) */
static const char *hdr_brk_name(void)
{
    static char t[24];
    const char *n;
    uint32_t k = 0u, j;
    if (n_breaks <= 1u) {                /* (TEUF: no break to name: the track, its key and its seed) */
        char n[12];
        t[0] = 0;
        text_cat(t, "TAWA ");
        text_cat(t, TF_KEY_NAME[set2.tf[TS_ROOT] % 12u]);
        text_cat(t, " ");
        int_text((int32_t)tf_seed(), n);
        text_cat(t, n);
        return t;
    }
    if (!split_on())
        return break_name(set.brk);
    for (n = break_name(set.brk), j = 0; n[j] && n[j] != ' ' && k < 8u; j++)
        t[k++] = n[j];
    t[k++] = '+';
    for (n = break_name(split_b_of(set.brk)), j = 0; n[j] && n[j] != ' ' && k < 19u; j++)
        t[k++] = n[j];
    t[k] = 0;
    return t;
}
static const uint8_t MARK_H[16] = {30, 12, 26, 10, 34, 14, 11, 20, 12, 22, 28, 24, 34, 10, 13, 22};
static void mark(int32_t y0, uint32_t shown, const uint8_t (*px)[BLK_W])
{
    uint32_t k, c;
    for (k = 0; k < 16u && k < shown; k++) {
        int32_t x = 8 + (int32_t)k * 14, lift = (k == 5u || k == 11u) ? -10 : 0;
        uint16_t col = (k == 5u || k == 11u) ? C_WHITE : C_BLOCK_HI;
        if (px) {                        /* the loaded break: each slice's own shape */
            for (c = 0; c < 12u; c++) {
                int32_t h = px[k][c * BLK_W / 12u] * 2 + 1;
                cv_rect(x + (int32_t)c, y0 + lift + 20 - h / 2, 1, h, col);
            }
        } else                           /* the splash, before any break is in: the drawn mark */
            cv_rect(x, y0 + lift + 20 - MARK_H[k] / 2, 12, MARK_H[k], col);
    }
}

/* the platform's own screens' faces (APP_SYS_TEXT, device/sys_text.c): the body FONT_XS, a heading FONT_B, the big
 * one FONT_B doubled (the device's: the simulator draws none of them) */
#ifndef PLAT_HOST
static int32_t app_sys_h(int face)
{
    return face == SYS_BIG ? 2 * (int32_t)FONT_B.h : face == SYS_B ? FONT_B.h : FONT_XS.h;
}
static int32_t app_sys_w(int face, const char *s)
{
    return face == SYS_BIG ? text2_w(&FONT_B, s) : text_w(face == SYS_B ? &FONT_B : &FONT_XS, s);
}
static void app_sys_text(int32_t x, int32_t y, int face, const char *s, uint16_t c)
{
    if (face == SYS_BIG)
        cv_text2(x, y, &FONT_B, s, c);
    else
        cv_text(x, y, face == SYS_B ? &FONT_B : &FONT_XS, s, c);
}
#endif

static void title(int32_t y)             /* the name and the tagline, centred, into the current strip */
{
    cv_text2((240 - text2_w(&FONT_B, APP_NAME)) / 2, y, &FONT_B, APP_NAME, C_WHITE);
#if CH_TAGLINE
    cv_text((240 - text_w(&FONT_XS, "AMEN CHOPPER  FOR THE FM-1")) / 2, y + 36, &FONT_XS,
            "AMEN CHOPPER  FOR THE FM-1", C_HI);
#endif
}

/* the version, as the screens show it: "V0.7" (a release), "DEV" (any other build) */
static void version_text(char *t)
{
    t[0] = 0;                            /* (GLOUPI BREAKS: the number alone, no "V") */
    text_cat(t, CH_VERSION);
}


/* the start-up glitch (splash_draw) */
static int32_t gl_amt;                   /* LOAF BREAKER TEST: the start-up glitch: how far rows jump (0: none), its seed */
static uint32_t gl_seed;
static int32_t gl_shift(int32_t row)     /* a band of rows: shifted, or not (a third of the bands) */
{
    uint32_t h = ((uint32_t)row / 5u + gl_seed) * 2654435761u;
    if (!gl_amt || (h >> 28) % 3u)
        return 0;
    return (int32_t)((h >> 8) % (uint32_t)(2 * gl_amt + 1)) - gl_amt;
}



/* TAWA: a word of art_data.h's (Rubik Wet Paint) at x, y in colour c */
static void cv_word(int32_t x, int32_t y, uint32_t wd, uint16_t c)
{
    uint32_t r, k, w = WORD[wd].w, bpr = (w + 7u) >> 3;
    const uint8_t *p = WORD_BITS + WORD[wd].at;
    for (r = 0; r < WORD[wd].h; r++)
        for (k = 0; k < w; k++)
            if (p[r * bpr + (k >> 3)] & 0x80u >> (k & 7u))
                cv_pset(x + (int32_t)k, y + (int32_t)r, c);
}
static int word_of(const char *s)        /* (the header's word for a domain, -1 none) */
{
    static const char *const N[WD_TAWA] = {"LIVE", "SONG", "SOUNDS", "MIX", "EFFECTS", "SYSTEM", "PATTERN", "ARP",
                                           "KICK", "DRUMS"};
    uint32_t i, k;
    for (i = 0; i < WD_TAWA; i++) {
        for (k = 0; N[i][k] && N[i][k] == s[k]; k++)
            ;
        if (!N[i][k] && !s[k])
            return (int)i;
    }
    return -1;
}
/* fm1-base's first screen at power-on (APP_SPLASH): TAWA's picture (art_data.h SPLASH_4B: the starburst, the hands,
 * the mouth, the rose, the name dripping), the version at the top right; held 1.5 s (app_frame), its rows jumping as
 * it settles, its red off */
static uint32_t splash_t;                /* when it was drawn (0: gone) */
static void splash_draw(uint32_t age)
{
    uint32_t r, x, band;
    int32_t amt = age < 700u ? (int32_t)((700u - age) * 12u / 700u) : 0;
    gl_amt = amt;
    gl_seed = age / 40u;
    sfx_splash_d = (uint8_t)(amt ? 2 + amt / 4 : 255);
    for (band = 0; band < 4u; band++) {
        cv_begin(240, 60, C_BLACK);
        for (r = 0; r < 60u; r++) {
            uint32_t y = band * 60u + r;
            int32_t g = gl_shift((int32_t)y);
            for (x = 0; x < 240u; x++) {
                int32_t sx = (int32_t)x - g;
                cv_px[r * 240u + x] = swap16(ART_PAL[sx < 0 || sx >= 240 ? A_BLOOD0 : art4(SPLASH_4B, 240u, (uint32_t)sx, y)]);
            }
        }
        if (!band) {
            char t[24];
            version_text(t);
            cv_text(234 - text_w(&FONT_T, t), 1, &FONT_T, t, C_GRAY);
        }
        cv_blit(0, band * 60u);
    }
    gl_amt = 0;
    sfx_splash_d = 0u;
}
static void splash_glitch(uint32_t age) { splash_draw(age); }
void app_splash(void)
{
    splash_draw(0u);
    splash_t = plat_ms() | 1u;
}

static void intro_draw(uint32_t now)       /* TAWA: PRESS PLAY, the name dripping over the lips' relic */
{
    char t[32];
    (void)now;
    if (!ui.intro_drawn || ui.redraw & RG_HEAD) {
        uint32_t band;
        ui.intro_drawn = 16u;
        for (band = 0; band < 4u; band++) {
            int32_t y0 = (int32_t)band * 60;
            cv_begin(240, 60, C_BLACK);
            cv_oy = -y0;
            version_text(t);
            cv_text((240 - text_w(&FONT_T, t)) / 2, 34, &FONT_T, t, C_GRAY);
            cv_word((240 - (int32_t)WORD[WD_TAWA].w) / 2 + 3, 66, WD_TAWA, ART_PAL[A_BLOOD0]);
            cv_word((240 - (int32_t)WORD[WD_TAWA].w) / 2, 62, WD_TAWA, C_HI);
            cv_text((240 - text_w(&FONT_XS, "FREE PARTY TECHNO")) / 2, 150, &FONT_XS, "FREE PARTY TECHNO", C_WHITE);
            cv_text((240 - text_w(&FONT_B, "PRESS PLAY")) / 2, 172, &FONT_B, "PRESS PLAY", C_HI);
            cv_text((240 - text_w(&FONT_T, "BUILT ON LOAF BREAKER BY FLEXOR")) / 2, 222, &FONT_T,
                    "BUILT ON LOAF BREAKER BY FLEXOR", C_DIM);
            cv_oy = 0;
            cv_blit(0, (uint32_t)y0);
        }
        ui.redraw = 0u;
    }
}

/* RESET ALL's screen: a brain seen from the side, an ice pick in through the eye socket, the frontal lobe gone grey,
 * a flatline under it, LOBOTOMIZED. Drawn whole, in four strips of 60 rows, from shapes (no picture in flash) */
#define LB_PINK RGB(255, 140, 160)
#define LB_FOLD RGB(190, 70, 100)
#define LB_EDGE RGB(120, 30, 60)
#define LB_DEAD RGB(96, 96, 104)
static int lobo_in(int32_t x, int32_t y)  /* inside the brain: the cerebrum (flat-bottomed), the cerebellum, the stem */
{
    float dx = (float)(x - 126) * (1.0f / 92.0f), dy = (float)(y - 88) * (1.0f / 60.0f);
    float cx = (float)(x - 176) * (1.0f / 36.0f), cy = (float)(y - 132) * (1.0f / 19.0f);
    if (dx * dx + dy * dy < 1.0f && dy < 0.66f)
        return 1;
    if (cx * cx + cy * cy < 1.0f)
        return 1;
    return x >= 146 && x < 162 && y >= 120 && y < 168;
}
static void draw_lobotomy(void)
{
    uint32_t band;
    for (band = 0; band < 4u; band++) {
        int32_t top = (int32_t)band * 60, y, x, i;
        cv_begin(240, 60, C_BLACK);
        cv_oy = -top;                    /* (draw in screen rows: the canvas shows top..top + 59) */
        for (y = top; y < top + 60 && y < 172; y++)
            for (x = 30; x < 222; x++) {
                float d, ex, ey;
                uint16_t c;
                if (!lobo_in(x, y))
                    continue;
                ex = (float)(x - 58);    /* the pick's tip, in the frontal lobe */
                ey = (float)(y - 96);
                if (!lobo_in(x - 1, y) || !lobo_in(x + 1, y) || !lobo_in(x, y - 1) || !lobo_in(x, y + 1))
                    c = LB_EDGE;
                else {                   /* the folds: two wavy fields crossing */
                    d = brk_sin_turns((float)x * 0.045f + 0.35f * brk_sin_turns((float)y * 0.03f + (float)x * 0.01f)) +
                        brk_sin_turns((float)y * 0.06f + 0.3f * brk_sin_turns((float)x * 0.025f));
                    c = brk_absf(d) < 0.14f ? LB_FOLD : LB_PINK;
                    if (x >= 140 && y >= 118)            /* the cerebellum: finer, level folds */
                        c = brk_sin_turns((float)y * 0.28f) > 0.6f ? LB_FOLD : LB_PINK;
                }
                if (ex * ex + ey * ey < 576.0f)          /* what the pick took: gone grey */
                    c = c == LB_PINK ? LB_DEAD : c == LB_FOLD ? RGB(52, 52, 58) : c;
                cv_rect(x, y, 1, 1, c);
            }
        for (i = 0; i <= 120; i++) {     /* the pick: a handle, then the shaft up to the tip */
            int32_t px = 4 + (58 - 4) * i / 120, py = 196 - (196 - 96) * i / 120;
            if (i < 40)
                cv_rect(px - 2, py - 2, 5, 5, C_AMB);
            else
                cv_rect(px, py, 2, 2, i > 112 ? C_WHITE : C_GRAY);
        }
        for (x = 96; x < 236; x++) {     /* the flatline, one last blip */
            int32_t b = x >= 112 && x < 124 ? (x < 116 ? -(x - 112) * 4 : x < 120 ? -16 + (x - 116) * 6 : 8 - (x - 120) * 2) : 0;
            cv_rect(x, 182 + b, 1, 2, x < 124 ? C_HI : C_GRAY);
        }
        cv_text2((240 - text2_w(&FONT_B, "LOBOTOMIZED")) / 2, 194, &FONT_B, "LOBOTOMIZED", C_HI);
        cv_text((240 - text_w(&FONT_XS, "ALL SETTINGS CLEARED")) / 2, 226, &FONT_XS, "ALL SETTINGS CLEARED", C_GRAY);
        cv_oy = 0;
        cv_blit(0, (uint32_t)top);
    }
}

/* the start screen's lights: a comet runs through the buttons as the break drops in (OCT- and OCT+, the top row left
 * to right, the bottom row back), a tail of mid-lit buttons behind it and the ones it passed glowing; then all flash
 * as the mark completes, and PLAY blinks green with PRESS PLAY. Returns 0 once the start screen is over */
/* the buttons' comet's way round: OCT- and OCT+, the top row left to right, the bottom row back (the demo's too) */
static const uint8_t PATH[NB] = {B_OCTDN, B_OCTUP, B_FX, B_SEL, B_ENV, B_LFO, B_EDIT, B_GLO,
                                 B_REC, B_PLAY, B_SEQ, B_ARP, B_SAVE, B_HOME};
static int intro_leds(uint32_t now)
{
    uint32_t t = now - ui.intro_t0, run = 16u * INTRO_STEP, b = 0u, mid = 0u, dim = 0u, i;
    if (!ui.intro)
        return 0;
    if (t < run) {                       /* the comet */
        uint32_t head = t * (NB + 2u) / run;   /* (+2: its tail runs out too) */
        for (i = 0; i < NB; i++)
            if (i == head)
                b |= 1u << PATH[i];
            else if (i + 2u >= head && i < head)
                mid |= 1u << PATH[i];
            else if (i < head)
                dim |= 1u << PATH[i];
    } else if (t < run + 160u)           /* the mark complete: all flash */
        b = ((1u << NB) - 1u) | LED_PLAY_GREEN;
    else {                               /* PRESS PLAY: PLAY blinks green, the rest glow */
        dim = ((1u << NB) - 1u) & ~(1u << B_PLAY);
        if ((t - run - 160u) % 500u < 250u)
            b = LED_PLAY_GREEN;
    }
    plat_lights(b, 0u, dim, 0u, 1);
    plat_lights_mid(mid, 0u);
    return 1;
}

static void intro_end(void)
{
    ui.intro = 0u;
    lcd_fill(0, 0, 240, 240, C_BLACK);
    ui.redraw = RG_ALL;
}

/* the header's level meter: what leaves, left and right, -48..0 dBFS in 18 steps of 2.7 dB; amber from -8 dB, the
 * top white near full scale */
static void draw_meter(void)
{
    float lv[2];
    uint32_t c;
    int32_t h;
    lv[0] = meter_l;
    lv[1] = meter_r;
    cv_begin(8, 20, C_BLACK);
    for (c = 0; c < 2u; c++) {
        for (h = 0; h < 18; h++)         /* the steps it is above: -48 dB + 2.67 dB each (2^(dB / 6.02)) */
            if (lv[c] < brk_exp2f(((float)h * (48.0f / 18.0f) - 48.0f) * (1.0f / 6.0206f)))
                break;
        cv_rect((int32_t)c * 4, 1, 3, 18, C_BLOCK);
        if (h)
            cv_rect((int32_t)c * 4, 19 - h, 3, h, h >= 18 ? C_WHITE : h >= 15 ? C_AMB : C_HI);
    }
    cv_blit(ui.meter_x, 4);
}

/* the header: the break and the tempo, a play / stop mark; or a message for a moment */
/* the battery (CHOPPAH 1.0's, plat_battery): three bars from the foot, red at one or none, a USB host powering the
 * FM-1 shows a bolt instead. 9 wide, rows 4..20 (the header's canvas); -1 (not read yet): nothing */
#define BATT_W 9                         /* the body's width (the nub 3 wide on top of it) */
#define BATT_LOW RGB(255, 104, 72)       /* one bar or none: red */
static void draw_batt(int32_t x, int b)
{
    uint16_t c = b >= 0 && b <= 1 ? BATT_LOW : C_DIM;
    int32_t i;
    if (b < 0)
        return;
    cv_rect(x + 3, 4, 3, 2, c);           /* the nub */
    cv_rect(x, 6, BATT_W, 14, c);         /* the body's frame */
    cv_rect(x + 1, 7, BATT_W - 2, 12, C_BLACK);
    if (b == 4) {                        /* a USB host powers the FM-1: a bolt */
        cv_line(x + 5, 7, x + 2, 12, C_HI);
        cv_line(x + 2, 12, x + 6, 12, C_HI);
        cv_line(x + 6, 12, x + 3, 18, C_HI);
        return;
    }
    for (i = 0; i < b && i < 3; i++)      /* the bars from the foot up */
        cv_rect(x + 2, 15 - i * 4, BATT_W - 4, 3, b <= 1 ? BATT_LOW : C_HI);
}

static void page_name(char *t);
static const char *dom_name(void);
static int32_t text_fit(int32_t x, int32_t y, int32_t room, const char *s, uint16_t c)   /* (FONT_B, or XS, or cut) */
{
    char u[48];
    uint32_t n = 0u;
    if (text_w(&FONT_B, s) <= room)
        return cv_text(x, y, &FONT_B, s, c);
    while (s[n] && n < sizeof u - 1u) {
        u[n] = s[n];
        n++;
    }
    u[n] = 0;
    while (n && text_w(&FONT_XS, u) > room)
        u[--n] = 0;
    return cv_text(x, y + 3, &FONT_XS, u, c);
}

/* the header (TAWA): on the rotten wood, the domain's word dripping, the page and its part in bile; or a message for a
 * moment; the tempo at the right, a play mark, the level meter (draw_meter) between */
static void draw_head(const brk_status_t *st, const brk_break_t *b, uint32_t now)
{
    char t[48];
    (void)b;
    cv_begin(240, 28, C_BLACK);
    ui.meter_x = 126;
    if (now < ui.msg_until) {
        int32_t x = text_fit(6, 6, 118, ui.msg[0], C_WHITE);
        if (x < 118)
            text_fit(x + 6, 6, 120 - x, ui.msg[1], C_HI);
    } else {
        int w = word_of(dom_name());
        int32_t x = 5;
        if (w >= 0) {
            int32_t y = (28 - (int32_t)WORD[w].h) / 2;
            cv_word(x + 1, y + 1, (uint32_t)w, ART_PAL[A_BLOOD0]);   /* (its shadow: it reads on the wood) */
            cv_word(x, y, (uint32_t)w, C_WHITE);
            x += (int32_t)WORD[w].w + 6;
        }
        page_name(t);
        text_fit(x, 6, 122 - x, t, C_HI);
    }
    if (st->playing) {                   /* a play triangle, or a stop square */
        int32_t r;
        for (r = 0; r < 6; r++)
            cv_rect(138 + r, 8 + r, 1, 13 - 2 * r, C_HI);
    } else
        cv_rect(138, 9, 9, 10, C_DIM);
    cv_text(149, 10, &FONT_T, ext_active() ? "EXT" : "BPM", ext_active() ? C_AMB : C_GRAY);
    tenths_text(set.tempo_x10, t);
    cv_text(224 - text_w(&FONT_B, t), 6, &FONT_B, t,
            st->playing && st->bar16 >= 0 && !(st->bar16 & 3) ? C_HI : C_WHITE);   /* (bile on each beat) */
    draw_batt(229, plat_battery());      /* LOAF BREAKER: the battery (CHOPPAH 1.0's), always at the right end */
    cv_rect(0, 27, 240, 1, now - ui.kick_t < 90u ? C_HI : ART_PAL[A_BLOOD0]);   /* (lit on each kick) */
    if (st->playing && st->bar16 >= 0)   /* (the bar's beats, four ticks, the one now lit) */
        cv_rect(2 + (st->bar16 >> 2) * 60, 26, 56, 1, C_GRAY);
    cv_blit(0, 0);
}

/* TAWA: what plays, under the tabs (44 rows; the break's waveform was here, empty since the break is the clock alone):
 * a line of what the track is (its key, the bass's groove, the sounds, the pattern, a track, REC; at the right a build,
 * the drop to come, or the bar), and the last two bars and the next one rolling under a playhead: the kick, the hats,
 * the claps and snares, the bass, the acid at its notes (accents taller, slides joined); played bright, to come dark */
static void draw_wave(const brk_status_t *st, const brk_break_t *b)
{
    static const int32_t HEAD = 158, SW = 5;   /* (the playhead's x, a step's width) */
    char t[40], u[12];
    int32_t d, now = st->bar64 >= 0 ? st->bar64 : 0;
    uint32_t f = set2.tf[TS_FLAGS];
    const tf_pat_t *pb = tf_playing(TF_BASS), *pa = tf_playing(TF_ACID);
    (void)b;
    cv_begin(240, 44, C_BLACK);
    t[0] = 0;
    if (tf_pc_shows()) {                 /* (TAWA: a track from the PC's set: its name) */
        text_cat(t, tg.pc.name);
        text_cat(t, " / ");
        text_cat(t, TF_KEY_NAME[set2.tf[TS_ROOT] % 12u]);
    } else {
        text_cat(t, TF_KEY_NAME[set2.tf[TS_ROOT] % 12u]);
        text_cat(t, " / ");
        text_cat(t, TFB_NAME[set2.tf[TS_STYLE] % TFB_N]);
        text_cat(t, " / ");
        text_cat(t, f & TFF_ACID_OFF ? "NO ACID" : TF_ASND_NAME[set2.tf[TS_SMP] >> 6]);
    }
    text_cat(t, " / P");
    int_text((int32_t)pat_cur() + 1, t + text_n(t));
    if (pat_next >= 0)
        text_cat(t, ">");
    if (ui.trk_on) {
        text_cat(t, " / T");
        int_text((int32_t)set.trk + 1, t + text_n(t));
    }
    cv_text(4, 0, &FONT_T, t, C_GRAY);
    u[0] = 0;
    if (build_p >= 0.0f) {
        text_cat(u, "BUILD ");
        int_text((int32_t)(build_p * 100.0f), u + text_n(u));
        text_cat(u, "%");
    } else if (ui.rec)
        text_cat(u, "REC");
    else if (tg.pc.on >= 2u && st->playing) {   /* (TAWA: the PC's next, its bar lines to come) */
        text_cat(u, tg.gl.on == 2u ? "GLIDE " : tg.pc.on == 2u ? "NEXT IN " : "DROP IN ");
        int_text(tf_pc_left() > 99 ? 99 : tf_pc_left(), u + text_n(u));
    } else if (st->playing) {
        int_text((int32_t)(st->bar % 999u) + 1, u);
        text_cat(u, ".");
        int_text(st->bar16 >= 0 ? st->bar16 / 4 + 1 : 1, u + text_n(u));
    }
    cv_text(236 - text_w(&FONT_T, u), 0, &FONT_T, u, build_p >= 0.0f || ui.rec ? C_HI : C_WHITE);
    for (d = -HEAD / SW; d <= (240 - HEAD) / SW; d++) {
        uint32_t n = (uint32_t)(now + d + 6400) & 63u, s = n & 15u, bar = n >> 4, ab, bs;
        int32_t x = HEAD + d * SW;
        int past = d <= 0 && st->playing;
        if (drum_now[DR_KICK][bar] >> s & 1u)
            cv_rect(x, 13, 4, 4, past ? C_WHITE : C_LINE);
        if (drum_now[DR_HAT][bar] >> s & 1u)
            cv_rect(x + 1, 19, 2, 3, past ? C_GRAY : C_LINE);
        if ((drum_now[DR_CLAP][bar] | drum_now[DR_SNARE][bar]) >> s & 1u)
            cv_rect(x, 23, 4, 3, past ? ART_PAL[A_FLESH] : C_LINE);
        bs = pb->len >= 1u && pb->len <= TF_STEPS ? n % pb->len : s;
        if (!(f & TFF_BASS_OFF) && pb->fl[bs] & TF_ON)
            cv_rect(x, 28, SW - 1, 3, past ? ART_PAL[A_RUST] : ART_PAL[A_BORD2]);
        ab = pa->len >= 1u && pa->len <= TF_STEPS ? n % pa->len : s;
        if (!(f & TFF_ACID_OFF) && pa->fl[ab] & TF_ON) {
            int32_t nt = pa->note[ab], y = 41 - (nt < -12 ? -12 : nt > 24 ? 24 : nt + 12) / 4;
            int acc = (pa->fl[ab] & TF_ACC) != 0u;
            cv_rect(x, y - acc, pa->fl[ab] & TF_SLIDE ? SW : SW - 1, 2 + acc,
                    past ? (acc ? C_HI : ART_PAL[A_PUS]) : ART_PAL[A_BILE2]);
        }
    }
    cv_rect(HEAD + SW, 12, 1, 32, C_HI);   /* (the playhead: after the step now) */
    cv_blit(0, 44);
}

static void draw_blocks(const brk_status_t *st, uint32_t keys)
{
    uint32_t row, k, c;
    char t[4];
    for (row = 0; row < 2u; row++) {
        cv_begin(240, 52, C_BLACK);
        for (k = row * 8u; k < row * 8u + 8u; k++) {
            int32_t x = 1 + (int32_t)(k % 8u) * 30, held = (keys >> WK[k]) & 1u;
            int on = ui.rec && !st->playing ? k == rec_step % 16u   /* LOAF BREAKER: REC stopped, the step the
                                          * next key writes (its half: REC STEP's popup) */
                                            : st->slice == (int32_t)k, have = k < blk_n;
            uint16_t ground = on ? C_BLOCK_HI : C_BLOCK, ink = on ? C_BLACK : have ? C_GRAY : C_LINE;
            cv_rect(x, 0, 28, 50, held ? C_WHITE : ground);
            if (held)
                cv_rect(x + 2, 2, 24, 46, ground);
            if (have)
                for (c = 0; c < BLK_W - 4u; c++) {   /* the slice's shape, 22 columns of its 26 */
                    int32_t h = blk_px[k][c * BLK_W / (BLK_W - 4u)];
                    cv_rect(x + 3 + (int32_t)c, 19 - h / 2, 1, h + 1, ink);
                }
            int_text((int32_t)k + 1, t);
            cv_text(x + 3, 35, &FONT_T, t, on ? C_BLACK : have ? C_AMB : C_LINE);
        }
        cv_blit(0, 88u + row * 52u);
    }
}
