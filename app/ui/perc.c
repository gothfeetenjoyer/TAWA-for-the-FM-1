/* SPDX-License-Identifier: MPL-2.0 */
/* CHOPPAH: the SNARE / HAT page (ENV). (Part of app.c's unity: included there in order.) */

/* ---- the SNARE / HAT page (ENV): ALGORITHM the voice, ENV again SOUND or SHAPE, PRESETS its presets */
static const char *const PERC_KNOB[PERC_VOICES][4][4] = {
    {{"LEVEL", "TUNE", "DECAY", "TONE"}, {"SNAP", "DRIVE", "PRESET", "DIRT"}, {"DROP", "TIME", "LIFT", "ROOM"},
     {"PRESET", "FX", "LEVEL", "DECAY"}},
    {{"LEVEL", "TUNE", "DECAY", "METAL/NZ"}, {"CUT", "DRIVE", "PRESET", "DIRT"}, {"OH DECAY", "OH LEVEL", "LIFT", "ROOM"},
     {"PRESET", "FX", "LEVEL", "DECAY"}},
    {{"LEVEL", "TUNE", "DECAY", "TONE"}, {"SPREAD", "DRIVE", "PRESET", "DIRT"}, {"", "", "LIFT", "ROOM"},
     {"PRESET", "FX", "LEVEL", "DECAY"}},
    {{"", "", "", ""}, {"", "", "", ""}, {"", "", "", ""}, {"", "", "", ""}}};   /* (LOAF BREAKER: the clap's; SHAPE's
                                          * K3 PRESET, the memory back to a built-in sound; the fourth, the MELODY's,
                                          * gone in 0.209; 0.225: SHAPE's K4 DIRT, MORE (DROP, TIME, LIFT, ROOM), and
                                          * BEGINNER's one page: PRESET, FX, LEVEL, TUNE; 0.229 DECAY for TUNE) */
static const char *const PPAGE_NAME[4] = {"SOUND", "SHAPE", "SPACE", "PRESET"};
static uint32_t perc_pg(void) { return set.novice ? 3u : ui.ppage % 3u; }
static const char *perc_kname(uint32_t v, uint32_t pg, int i) { return PERC_KNOB[v % PERC_VOICES][pg & 3u][i & 3]; }

/* LOAF BREAKER (11 Nov 2026): the drums' presets: the four built-in sounds of each, then FLEXOR's picks (the industrial
 * snares, chosen by ear on the listening pages, docs/sounds/PERC_PRESETS.md), each with the FX it was chosen with.
 * BEGINNER's FX (PX_FX) on top of the preset: DRY (no room), ROOM, CRUSH (5 bits), SMASH (twice the drive, the tail
 * lifted, a longer room), SMASH+BITS */
#define PFX_N 5u
enum { PFX_DRY, PFX_ROOM, PFX_CRUSH, PFX_SMASH, PFX_SMASHB };
static const char *const PFX_NAME[PFX_N] = {"DRY", "ROOM", "CRUSH", "SMASH", "SMASH+BITS"};
typedef struct {
    const char *name;
    uint8_t p[6];                        /* level, tune, decay, tone, snap, drive (0..100) */
    uint8_t x[5];                        /* PX_DROP .. PX_ROOM */
    uint8_t fx;                          /* the FX it was chosen with */
} ppre_t;
static const ppre_t PP_SN[] = {
    {"SHRAPNEL", {85, 64, 31, 80, 45, 86}, {74, 18, DIRT_FOLD, 35, 0}, PFX_ROOM},
    {"GRINDER", {85, 38, 50, 45, 50, 86}, {44, 55, DIRT_HARD, 55, 0}, PFX_ROOM},
    {"PISTON", {85, 34, 40, 35, 35, 68}, {77, 49, DIRT_HARD, 20, 0}, PFX_SMASHB},
    {"CONCRETE", {85, 19, 56, 10, 30, 45}, {30, 60, DIRT_SOFT, 60, 0}, PFX_SMASHB},
    {"BUNKER", {85, 29, 73, 10, 45, 45}, {30, 64, DIRT_HARD, 70, 0}, PFX_SMASHB},
    {"SHRAP CRUSH", {85, 64, 31, 80, 75, 58}, {53, 18, DIRT_FOLD, 20, 0}, PFX_SMASHB},
    {"GRIND CRUSH", {85, 38, 50, 45, 65, 58}, {30, 55, DIRT_HARD, 40, 0}, PFX_SMASHB},
    {"CONCR SMASH", {85, 19, 56, 10, 30, 45}, {30, 60, DIRT_SOFT, 60, 0}, PFX_SMASH},
    {"GABBER BITS", {85, 55, 45, 60, 75, 85}, {0, 0, DIRT_BITS, 0, 0}, PFX_DRY},
    /* (0.9.99, FLEXOR: "rajoute tous les presets" of his Drums Lab DnB & crossbreed,
     * https://claude.ai/artifact/39HJdwyqZhs5C739TwZNz3, store labdnb/choix; each LEVEL set to the 909's loudness) */
    {"DNB TIGHT", {100, 46, 30, 75, 80, 30}, {40, 15, DIRT_SOFT, 30, 0}, PFX_DRY},
    {"ROLLER", {82, 50, 34, 85, 90, 45}, {55, 10, DIRT_HARD, 45, 20}, PFX_DRY},
    {"DNB FAT", {82, 38, 50, 62, 68, 25}, {30, 25, DIRT_SOFT, 40, 35}, PFX_DRY},
    {"AMEN SNAP", {100, 62, 26, 90, 85, 20}, {20, 8, DIRT_SOFT, 20, 15}, PFX_DRY},
    {"CROSS", {58, 40, 45, 70, 75, 75}, {60, 20, DIRT_HARD, 55, 30}, PFX_DRY},
    {"CROSS FOLD", {64, 42, 40, 80, 72, 65}, {50, 18, DIRT_FOLD, 50, 25}, PFX_DRY},
    {"CROSS SMASH", {68, 44, 38, 78, 80, 40}, {50, 14, DIRT_HARD, 30, 0}, PFX_SMASH},
    /* (TEUF: the free party's) */
    {"TEK RIM", {80, 85, 12, 85, 85, 30}, {0, 0, DIRT_HARD, 0, 0}, PFX_DRY},
    {"TRIBE TOM", {85, 15, 55, 15, 25, 20}, {60, 40, DIRT_SOFT, 20, 0}, PFX_ROOM},
    {"TEK SMACK", {85, 50, 35, 70, 80, 60}, {30, 15, DIRT_HARD, 30, 0}, PFX_DRY},
    {"WAREHOUSE", {80, 40, 50, 55, 60, 40}, {20, 20, DIRT_SOFT, 40, 60}, PFX_ROOM}};
static const ppre_t PP_CP[] = {
    {"BUNKER CLAP", {80, 20, 70, 30, 50, 60}, {0, 0, DIRT_HARD, 70, 0}, PFX_SMASH},
    {"FURNACE CLAP", {80, 30, 60, 35, 60, 45}, {0, 0, DIRT_FOLD, 50, 0}, PFX_SMASH},
    {"DNB CLAP", {73, 52, 30, 70, 30, 30}, {0, 0, DIRT_SOFT, 30, 20}, PFX_DRY},   /* (0.9.99: the Drums Lab) */
    {"CROSS CLAP", {47, 45, 40, 65, 40, 60}, {0, 0, DIRT_HARD, 50, 30}, PFX_DRY},
    {"TEK CLAP", {80, 55, 25, 65, 35, 55}, {0, 0, DIRT_HARD, 30, 0}, PFX_DRY},   /* (TEUF: the free party's) */
    {"RAVE CLAP", {80, 40, 55, 50, 75, 35}, {0, 0, DIRT_SOFT, 40, 50}, PFX_ROOM},
    {"FREE CLAP", {85, 30, 40, 40, 55, 75}, {0, 0, DIRT_FOLD, 50, 20}, PFX_SMASH}};
static const ppre_t PP_HH[] = {          /* (0.9.99: the Drums Lab's hats, the hat's first presets past the four) */
    {"DNB HAT", {83, 80, 12, 85, 82, 10}, {0, 0, DIRT_SOFT, 0, 0}, PFX_DRY},
    {"DNB METAL", {100, 75, 15, 40, 75, 5}, {0, 0, DIRT_SOFT, 0, 0}, PFX_DRY},
    {"CROSS HAT", {30, 78, 14, 80, 80, 50}, {0, 0, DIRT_HARD, 20, 0}, PFX_DRY},
    {"TEK HAT", {75, 85, 10, 90, 85, 25}, {0, 0, DIRT_HARD, 0, 0}, PFX_DRY},   /* (TEUF: the free party's) */
    {"TRIBE SHAKER", {65, 60, 20, 50, 40, 10}, {0, 0, DIRT_SOFT, 20, 0}, PFX_DRY}};
#define N_SN (sizeof PP_SN / sizeof PP_SN[0])
#define N_CP (sizeof PP_CP / sizeof PP_CP[0])
#define N_HH (sizeof PP_HH / sizeof PP_HH[0])
static uint32_t pp_nb(uint32_t v) { return PERC_PRESETS + (v == PV_SNARE ? N_SN : v == PV_CLAP ? N_CP : N_HH); }
/* LOAF BREAKER (0.9.45, FLEXOR: the site's IMPORT page): a drum with its own sample has one PRESET more, the last, its
 * name: the sample (PX_RSV PX_SAMPLE) in place of the synthesis */
static uint32_t pp_n(uint32_t v) { return pp_nb(v) + (kit_has >> (v % 3u) & 1u); }
static int perc_smp(uint32_t v) { return perc_x(v)[PX_RSV] == PX_SAMPLE && kit_has >> (v % 3u) & 1u; }
static float perc_dms(uint32_t v, const perc_voice_t *pv)   /* (its decay, ms: the sample's fade, or its length) */
{
    const kit_ent_t *e = kit_ent(v);
    float f;
    if (!perc_smp(v) || !e)
        return perc_decay_ms(v, pv->decay);
    f = perc_sample_ms(pv->decay);
    return f > 0.0f ? f : (float)e->len * 1000.0f / (float)e->rate / brk_exp2f_c((pv->tune - 0.5f) * 2.0f);
}
static const ppre_t *pp_ext(uint32_t v, uint32_t i)   /* (i past the built-in four) */
{
    i -= PERC_PRESETS;
    return v == PV_SNARE ? &PP_SN[i % N_SN] : v == PV_CLAP ? &PP_CP[i % N_CP] : &PP_HH[i % N_HH];
}
static const char *pp_name(uint32_t v, uint32_t i)
{
    static char t[13];
    if (i >= pp_nb(v) || perc_x(v)[PX_RSV] == PX_SAMPLE) {   /* (its sample: its name) */
        kit_name(v, t);
        return t[0] ? t : "NO SAMPLE";
    }
    i %= pp_n(v);
    return i < PERC_PRESETS ? PERC_PRESET_NAME[v % PERC_VOICES][i] : pp_ext(v, i)->name;
}
static void pp_apply(uint32_t v, uint32_t i, int fx)   /* the drum's memory playing: preset i, with fx (-1: its own) */
{
    perc_voice_t *pv = perc_voice(v);
    uint8_t *x = perc_x(v);
    uint32_t j, own = PFX_DRY;
    i %= pp_n(v);
    x[PX_RSV] = 0u;
    if (i >= pp_nb(v)) {                 /* (0.9.45: its sample, as recorded: level, no fade, the tone open, dry) */
        static const float SP[6] = {0.85f, 0.5f, 1.0f, 0.5f, 0.5f, 0.0f};
        float *P[6] = {&pv->level, &pv->tune, &pv->decay, &pv->tone, &pv->snap, &pv->drive};
        for (j = 0; j < 6u; j++)
            *P[j] = SP[j];
        for (j = 0; j <= PX_ROOM; j++)
            x[j] = 0u;
        x[PX_RSV] = PX_SAMPLE;
    } else if (i < PERC_PRESETS) {
        perc_preset(pv, v, i);
        for (j = 0; j <= PX_ROOM; j++)
            x[j] = 0u;
    } else {
        const ppre_t *e = pp_ext(v, i);
        float *P[6] = {&pv->level, &pv->tune, &pv->decay, &pv->tone, &pv->snap, &pv->drive};
        for (j = 0; j < 6u; j++)
            *P[j] = (float)e->p[j] * 0.01f;
        for (j = 0; j <= PX_ROOM; j++)
            x[j] = e->x[j];
        own = e->fx;
    }
    x[PX_PRE] = (uint8_t)i;
    x[PX_FX] = (uint8_t)(fx < 0 ? own : (uint32_t)fx % PFX_N);
    switch (x[PX_FX]) {
    case PFX_ROOM:
        x[PX_ROOM] = 30u;
        break;
    case PFX_CRUSH:
        x[PX_DIRT] = DIRT_BITS;
        x[PX_ROOM] = 30u;
        break;
    case PFX_SMASH:
    case PFX_SMASHB:                     /* (twice the drive's gain: 1 + 15 d^2 doubled) */
        pv->drive = brk_clampf(brk_exp2f_c(0.5f * brk_log2f_c((1.0f + 30.0f * pv->drive * pv->drive) * (1.0f / 15.0f))), 0.0f, 1.0f);
        x[PX_LIFT] = (uint8_t)(x[PX_LIFT] + 35u > 100u ? 100u : x[PX_LIFT] + 35u);
        x[PX_ROOM] = 45u;
        if (x[PX_FX] == PFX_SMASHB)
            x[PX_DIRT] = DIRT_BITS;
        break;
    default:
        break;
    }
}

/* LOAF BREAKER: the snare's, the hat's and the clap's memories, as the kick's (kick_mem_turn): SNARE 1..10, the one
 * playing kept as it is, the next as it was left (PRESETS on EDIT, SELECT on the drum's SEQ lane) */
static void perc_mem_turn(uint32_t v, int32_t d)
{
    uint8_t *s = perc_slot(v);
    char t[4];
    v %= PERC_VOICES;
    *perc_mem(v, *s) = *perc_voice(v);
    *s = (uint8_t)((*s % PERC_MEMS + (d > 0 ? 1u : PERC_MEMS - 1u)) % PERC_MEMS);
    *perc_voice(v) = *perc_mem(v, *s);
    int_text((int32_t)*s + 1, t);
    app_say(PERC_VOICE_NAME[v], t);
    ui.redraw |= RG_BLOCKS | RG_FOOT;
    changed();
}
static float *perc_param(int i)
{
    perc_voice_t *v = perc_voice(ui.pvoice);
    float *P[6] = {&v->level, &v->tune, &v->decay, &v->tone, &v->snap, &v->drive};
    uint32_t pg = perc_pg();
    if (pg == 3u)                        /* (BEGINNER: K3 LEVEL, K4 DECAY; 0.229, FLEXOR: TUNE out) */
        return i == 2 ? P[0] : i == 3 ? P[2] : 0;
    return pg == 0u ? P[i & 3] : pg == 1u && i < 2 ? P[4 + i] : 0;
}
static uint8_t *perc_xknob(int i)        /* (LOAF BREAKER: MORE's K1-K4: the drum's extras; the snare alone drops) */
{
    if (perc_pg() != 2u || (i < 2 && ui.pvoice != PV_SNARE))
        return 0;
    return &perc_x(ui.pvoice)[i == 0 ? PX_DROP : i == 1 ? PX_DTIME : i == 2 ? PX_LIFT : PX_ROOM];
}
static void perc_value(int i, char *t)
{
    float *p = perc_param(i);
    uint8_t *x = perc_x(ui.pvoice), *xk = perc_xknob(i);
    uint32_t pg = perc_pg(), v = ui.pvoice % PERC_VOICES;
    t[0] = 0;
    if (pg == 2u && i < 2 && v == PV_HAT) {   /* (0.9.97: the hat open, OH: its DECAY, its LEVEL against the hat's) */
        if (i == 0) {
            int_text((int32_t)(perc_decay_ms(PV_HAT, (float)oh_dec() * 0.01f) + 0.5f), t);
            text_cat(t, " MS");
        } else {
            int_text((int32_t)oh_lvl(), t);
            text_cat(t, "%");
        }
        return;
    }
    if ((pg == 1u && i == 2) || (pg == 3u && i == 0)) {   /* PRESET: the built-in sound it last put back */
        text_cat(t, pp_name(v, x[PX_PRE]));
        return;
    }
    if (pg == 3u && i == 1) {
        text_cat(t, PFX_NAME[x[PX_FX] % PFX_N]);
        return;
    }
    if (pg == 1u && i == 3) {
        text_cat(t, DIRT_NAME[x[PX_DIRT] % DIRT_N]);
        return;
    }
    if (xk && perc_smp(v) && i < 2) {    /* (0.9.45: DROP, TIME: the snare's synthesis, nothing on a sample) */
        text_cat(t, "-");
        return;
    }
    if (xk) {                            /* (MORE: OFF, or its value) */
        if (!*xk)
            text_cat(t, "OFF");
        else if (i == 0) {               /* (the drop: x1.7 .. x6, the body's start over its note) */
            text_cat(t, "X");
            tenths_text((int32_t)(17.0f + 0.43f * (float)*xk + 0.5f), t + 1);
        } else if (i == 1) {
            int_text((int32_t)(3.0f * brk_exp2f_c((float)*xk * (1.0f / 18.0f)) + 0.5f), t);
            text_cat(t, " MS");
        } else {
            int_text(*xk, t);
            text_cat(t, "%");
        }
        return;
    }
    if (perc_smp(v) && (pg == 0u || pg == 3u) && p) {   /* (0.9.45: the sample's TUNE, DECAY, TONE) */
        if (pg == 0u && i == 1) {        /* (semitones, +-12) */
            int32_t st = (int32_t)((*p - 0.5f) * 24.0f + (*p < 0.5f ? -0.5f : 0.5f));
            if (st > 0)
                text_cat(t, "+");
            int_text(st, t + (st > 0));
            text_cat(t, " ST");
            return;
        }
        if ((pg == 0u && i == 2) || (pg == 3u && i == 3)) {
            float ms = perc_sample_ms(*p);
            if (ms <= 0.0f)
                text_cat(t, "FULL");
            else {
                int_text((int32_t)(ms + 0.5f), t);
                text_cat(t, " MS");
            }
            return;
        }
        if (pg == 0u && i == 3) {        /* (left a low-pass, right a high-pass) */
            if (*p < 0.48f) {
                text_cat(t, "LP ");
                hz_text(400.0f * brk_exp2f_c(*p * 11.4f), t + 3);
            } else if (*p > 0.52f) {
                text_cat(t, "HP ");
                hz_text(20.0f * brk_exp2f_c((*p - 0.52f) * 15.0f), t + 3);
            } else
                text_cat(t, "OPEN");
            return;
        }
    }
    if (perc_smp(v) && ((pg == 1u && i == 0) || (pg == 2u && i < 2))) {   /* (SNAP, CUT, SPREAD, DROP, TIME: the
                                          * synthesis's, nothing on a sample) */
        text_cat(t, "-");
        return;
    }
    if (!p)
        return;
    if (pg == 0u && i == 1)
        hz_text(perc_tune_hz(v, *p), t);
    else if ((pg == 0u && i == 2) || (pg == 3u && i == 3)) {
        int_text((int32_t)(perc_decay_ms(v, *p) + 0.5f), t);
        text_cat(t, " MS");
    } else
        pct_text(*p, t);
}
static void perc_turn(int i, int32_t d)
{
    float *p = perc_param(i);
    uint8_t *x = perc_x(ui.pvoice), *xk = perc_xknob(i);
    uint32_t pg = perc_pg(), v = ui.pvoice % PERC_VOICES;
    char t[16];
    if ((pg == 1u && i == 2) || (pg == 3u && i < 2)) {   /* PRESET (no undo); BEGINNER's FX on it */
        perc_voice_t *pv = perc_voice(v);
        float lvl = pv->level, dec = pv->decay;
        uint32_t n = pp_n(v);
        if (i == 0 || pg == 1u)
            pp_apply(v, (x[PX_PRE] % n + (d > 0 ? 1u : n - 1u)) % n, -1);
        else {                           /* (FX: the preset again, with the next; its LEVEL and DECAY kept) */
            pp_apply(v, x[PX_PRE], (int)clamp((int32_t)x[PX_FX] + (d > 0 ? 1 : -1), 0, PFX_N - 1));
            pv->level = lvl;
            pv->decay = dec;
        }
        ui.ppreset[v] = x[PX_PRE];
        perc_value(i, t);
        app_say(i == 1 && pg == 3u ? "FX" : "PRESET", t);
        ui.redraw |= RG_BLOCKS | RG_FOOT;
        changed();
        return;
    }
    if (pg == 2u && i < 2 && v == PV_HAT) {   /* (0.9.97: OH DECAY, OH LEVEL, 2 % a detent) */
        uint8_t *o = i ? &set2.ohl : &set2.ohd;
        *o = (uint8_t)(1 + clamp((int32_t)(i ? oh_lvl() : oh_dec()) + d * 2, 0, 100));
        perc_value(i, t);
        app_say(i ? "OH LEVEL" : "OH DECAY", t);
        set_dirty = 1u;
        ui.redraw |= RG_BLOCKS | RG_FOOT;
        changed();
        return;
    }
    if (pg == 1u && i == 3) {            /* DIRT: SOFT, HARD, FOLD, BITS */
        x[PX_DIRT] = (uint8_t)clamp((int32_t)x[PX_DIRT] + (d > 0 ? 1 : -1), 0, DIRT_N - 1);
        perc_value(i, t);
        app_say("DIRT", t);
        ui.redraw |= RG_BLOCKS | RG_FOOT;
        changed();
        return;
    }
    if (xk) {
        *xk = (uint8_t)clamp((int32_t)*xk + d * 2, 0, 100);
        perc_value(i, t);
        app_say(perc_kname(v, pg, i), t);
        ui.redraw |= RG_BLOCKS | RG_FOOT;
        changed();
        return;
    }
    if (!p)
        return;
    *p = knob_f(*p, d, 0.02f, 0.0f, 1.0f);
    perc_value(i, t);
    app_say(perc_kname(v, pg, i), t);
    ui.redraw |= RG_BLOCKS;
    changed();
}

/* LOAF BREAKER: the drums' big view (SELECT turned on the KICK menu's big view: the kick, then the snare, the hat, the
 * clap, the hoover, each in it; SEL + EDIT: the classic view, as ever): as the
 * KICK menu, the drum's hit drawn large over its level (its window ~1.4 times its decay, the decay marked in amber), its
 * name, memory and tune; the five drums along the bottom, the one edited lit (stopped: their keys 1-5 play them); under
 * it the part's knobs as cards */
#define PW_W 232u
#define PW_MID 66                        /* (0.9.82, FLEXOR: the picture larger, as the kick's: KV_PH rows, its middle, */
#define PW_AMP 48                        /* the wave's height each way; 50 and 34 before) */
static uint8_t pw_px[PW_W];
static int8_t pw_wave[PW_W];
static uint32_t pw_sig = 1u, pw_ms = 300u;
static float perc_knob_f(int i)          /* the part's knob i, 0..1 (its card's bar) */
{
    float *p = perc_param(i);
    uint8_t *x = perc_x(ui.pvoice), *xk = perc_xknob(i);
    uint32_t pg = perc_pg(), n = pp_n(ui.pvoice % PERC_VOICES);
    if ((pg == 1u && i == 2) || (pg == 3u && i == 0))
        return (float)(x[PX_PRE] % n) / (float)(n - 1u);
    if (pg == 3u && i == 1)
        return (float)(x[PX_FX] % PFX_N) / (float)(PFX_N - 1u);
    if (pg == 1u && i == 3)
        return (float)(x[PX_DIRT] % DIRT_N) / (float)(DIRT_N - 1u);
    if (xk)
        return (float)*xk * 0.01f;
    return p ? *p : 0.0f;
}
static void perc_picture(const brk_status_t *st, int32_t top)
{
    const perc_voice_t *v = perc_voice(ui.pvoice);
    uint32_t i;
    float dms = perc_dms(ui.pvoice, v);
    int32_t dx = 4 + (int32_t)(dms / (float)pw_ms * (float)PW_W);
    char t[24], u[8];
    cv_oy = -top;
    cv_rect(4, PW_MID, PW_W, 1, C_LINE);   /* (the middle) */
    if (ui.kview == 0u) {                /* LOAF BREAKER (0.231): the RGB view, as the KICK menu's (kv_rgb, the kick's
                                          * buffer: the two never on the screen together) */
        uint32_t pk = 1u;
        for (i = 0; i < PW_W; i++)
            pk = kv_rgb[i][3] > pk ? kv_rgb[i][3] : pk;
        for (i = 0; i < PW_W; i++) {
            const uint8_t *c = kv_rgb[i];
            uint32_t m = c[0] > c[1] ? c[0] : c[1], h = (uint32_t)c[3] * (uint32_t)PW_AMP / pk, br;
            m = c[2] > m ? c[2] : m;
            if (!m || !h)
                continue;
            br = 120u + (uint32_t)c[3] * 135u / pk;
            wave_col(4 + (int32_t)i, PW_MID, (int32_t)h, c[0], c[1], c[2], br, ws_style(), 1);   /* (WAVE TYPE, 0.9.70) */
        }
    } else
    for (i = 0; i < PW_W; i++) {         /* the hit: its level (dim, mirrored), its wave over it */
        int32_t h = pw_px[i], w = pw_wave[i];
        if (h)
            cv_rect(4 + (int32_t)i, PW_MID - h, 1, 2 * h + 1, C_BLOCK);
        if (w > 0)
            cv_rect(4 + (int32_t)i, PW_MID - w, 1, w, C_HI);
        else if (w < 0)
            cv_rect(4 + (int32_t)i, PW_MID + 1, 1, -w, C_HI);
    }
    if (dx < 4 + (int32_t)PW_W) {        /* its DECAY, where it has gone (-40 dB) */
        int32_t y;
        for (y = 18; y < PW_MID + PW_AMP; y += 4)
            cv_rect(dx, y, 1, 2, C_AMB);
        int_text((int32_t)(dms + 0.5f), t);
        text_cat(t, " MS");
        cv_text(dx + 3 < 200 ? dx + 3 : dx - 3 - text_w(&FONT_XS, t), PW_MID + 24, &FONT_XS, t, C_AMB);
    }
    t[0] = 0;                            /* SNARE 3, its tune */
    text_cat(t, PERC_VOICE_NAME[ui.pvoice % PERC_VOICES]);
    int_text((int32_t)*perc_slot(ui.pvoice) + 1, u);
    text_cat(t, " ");
    text_cat(t, u);
    cv_text(6, 2, &FONT_B, t, C_WHITE);
    t[0] = 0;
    if (perc_smp(ui.pvoice))             /* (0.9.45: a sample: its name) */
        text_cat(t, pp_name(ui.pvoice, 99u));
    else
        hz_text(perc_tune_hz(ui.pvoice, v->tune), t);
    cv_text(234 - text_w(&FONT_XS, t), 4, &FONT_XS, t, C_AMB);
    for (i = 0; i < NDRUMS; i++) {       /* the four drums, the one edited lit (stopped: key i + 1 plays it) */
        int32_t x = 4 + (int32_t)i * 59;
        int sel = i == ui.einst, hit = ui.aud_d == i && plat_ms() - ui.aud_t < 150u;
        cv_rect(x, PW_MID + PW_AMP + 7, 55, 12, hit ? C_HI : sel ? C_BLOCK_HI : C_BLOCK);
        cv_text(x + 3, PW_MID + PW_AMP + 8, &FONT_T, DRUM_NAME[i], hit ? C_BLACK : sel ? C_WHITE : C_GRAY);
        if (!st->playing) {
            char kn[2] = {(char)('1' + i), 0};
            cv_text(x + 52 - text_w(&FONT_T, kn), PW_MID + PW_AMP + 8, &FONT_T, kn, hit ? C_BLACK : C_DIM);
        }
    }
    cv_oy = 0;
}
static void perc_cards(void)             /* the part's knobs: its name, its value large, its bar (0.9.82: the foot) */
{
    uint32_t i;
    char t[16];
    cv_begin(240, KV_CARDS, C_BLACK);
    for (i = 0; i < 4u; i++) {
        int32_t x = 2 + (int32_t)i * 60;
        const char *n = perc_kname(ui.pvoice, perc_pg(), i);
        cv_rect(x, 0, 56, (int32_t)KV_CARDS - 2, C_BLOCK);
        if (!n[0])
            continue;
        cv_text(x + 4, 3, &FONT_XS, n, C_GRAY);
        perc_value((int)i, t);
        cv_text(x + 4, 16, text_w(&FONT_B, t) <= 50 ? &FONT_B : &FONT_XS, t, C_WHITE);
        cv_rect(x + 4, 38, 48, 3, C_BLACK);
        cv_rect(x + 4, 38, (int32_t)(48.0f * brk_clampf(perc_knob_f((int)i), 0.0f, 1.0f) + 0.5f), 3, C_HI);
    }
    cv_blit(0, 44u + KV_PH);
}
/* (0.9.83, FLEXOR: "optimiser tout ça à tout prix": the drums' picture a slice at a time, dsp/perc.c perc_pic_*, into
 * the kick's spare buffers (one of the two pages at a time), then over the one shown; one pass, the view's own: the
 * RGB view no longer worked out the wave too) */
static uint32_t pw_job_sig, pw_job_ms;
static uint8_t pw_job, pw_job_view;
static void pw_poll(void)
{
    uint32_t t0 = plat_ms(), i, pk = 0u;
    if (!pw_job)
        return;
    if (ui.page != PG_PERC || !ui.pbig) {   /* (not shown now: worked out again when it is) */
        pw_job = 0u;
        return;
    }
    while (!perc_pic_step(256u))
        if (plat_ms() - t0 >= KV_BUDGET_MS)
            return;
    pw_job = 0u;
    pw_sig = pw_job_sig;
    pw_ms = pw_job_ms;
    if (pw_job_view == 0u) {
        memcpy(kv_rgb, kv_rgb_n, sizeof kv_rgb);
        kv_sig = 0u;                     /* (the kick's picture worked out again when it is back) */
    } else {
        for (i = 0; i < PW_W; i++)
            pk = kv_px_n[i] > pk ? kv_px_n[i] : pk;
        for (i = 0; i < PW_W; i++) {     /* (as tall as it goes) */
            pw_px[i] = (uint8_t)(pk ? (uint32_t)kv_px_n[i] * (uint32_t)PW_AMP / pk : 0u);
            pw_wave[i] = (int8_t)(pk ? (int32_t)kv_wave_n[i] * PW_AMP / (int32_t)pk : 0);
        }
    }
    ui.redraw |= RG_BLOCKS;
}
static void draw_perc_big(const brk_status_t *st)
{
    const perc_voice_t *v = perc_voice(ui.pvoice);
    uint32_t sig = sig_of(v, sizeof *v) ^ (ui.pvoice * 2654435761u) ^ ez_idx() * 40503u ^ (ui.kview + 1u) * 97u ^
                   (uint32_t)perc_smp(ui.pvoice) * 7919u ^ kit_has * 131u, top;
    if (ui.kview == 0u && kv_sig)        /* (the kick's picture in kv_rgb since: this one again) */
        pw_sig = sig + 1u;
    if (sig != pw_sig && !pw_job) {      /* (its hit again, only when it changed; one at a time) */
        float d = perc_dms(ui.pvoice, v) * 1.4f;
        pw_job = 1u;
        pw_job_sig = sig;
        pw_job_view = ui.kview == 0u ? 0u : 1u;
        pw_job_ms = ez_idx() ? EZ_MS[ez_idx()] : (uint32_t)brk_clampf(d, 60.0f, 900.0f);   /* (EDIT ZOOM) */
        perc_pic_start(ui.pvoice, v, pw_job_view == 0u, kv_rgb_n, kv_px_n, kv_wave_n, PW_W, pw_job_ms, (uint32_t)PW_AMP);
        pw_poll();                       /* (its first slice now: a quick one shown at once) */
    }
    for (top = 0; top < KV_PH; top += 60u) {   /* (y 44..179, strips of 60 rows) */
        uint32_t h = KV_PH - top < 60u ? KV_PH - top : 60u;
        cv_begin(240, h, C_BLACK);
        perc_picture(st, (int32_t)top);
        cv_blit(0, 44u + top);
    }
}

/* the SNARE / HAT page (EDIT): the voice's six settings as bars (the part's lit); then the three drums (LOAF BREAKER:
 * the classic view; the big one: draw_perc_big) */
static void draw_perc(const brk_status_t *st)
{
    if (ui.pbig) {
        draw_perc_big(st);
        return;
    }
    const perc_voice_t *v = perc_voice(ui.pvoice);
    const float P[6] = {v->level, v->tune, v->decay, v->tone, v->snap, v->drive};
    uint32_t i;
    char t[24];
    cv_begin(240, 52, C_BLACK);
    t[0] = 0;
    text_cat(t, PERC_VOICE_NAME[ui.pvoice % PERC_VOICES]);
    {                                    /* (LOAF BREAKER: its memory, "CLAP 3") */
        char u[4];
        int_text((int32_t)*perc_slot(ui.pvoice) + 1, u);
        text_cat(t, " ");
        text_cat(t, u);
    }
    text_cat(t, "  ");
    text_cat(t, PPAGE_NAME[perc_pg()]);
    cv_text(6, 0, &FONT_XS, t, C_GRAY);
    for (i = 0; i < 6u; i++) {
        int32_t x = 6 + (int32_t)(i % 4u) * 58, y = 16 + (int32_t)(i / 4u) * 18;
        int lit = (i >= 4u) == (perc_pg() == 1u);
        cv_text(x, y, &FONT_XS, perc_kname(ui.pvoice, i / 4u, (int)(i % 4u)), lit ? C_GRAY : C_DIM);
        cv_rect(x, y + 13, 52, 3, C_BLOCK);
        cv_rect(x, y + 13, (int32_t)(52.0f * P[i] + 0.5f), 3, lit ? C_HI : C_DIM);
    }
    cv_blit(0, 88);
    draw_drums(st);
}
