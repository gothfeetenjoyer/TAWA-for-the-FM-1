/* SPDX-License-Identifier: MPL-2.0 */
/* TEUF: the generator's glue (part of app.c's unity, after track.c): its settings (set2.tf), the patterns written from
 * the seed and handed to the engine (dsp/teuf.c), their variations on the loop's phrases, the autopilot's drops, the
 * one-button tweaks on the white keys, HOME's knobs (PERFORM: ENERGY, ACID; GENERATOR: MUTATION, BASS, KEY, AUTO). */

#define TFS_TAG 0x7Eu
#define TFF_ACID_OFF 1u                  /* set2.tf[TS_FLAGS]: the acid switched off, */
#define TFF_BASS_OFF 2u                  /* the bass, */
#define TFF_LOCK 4u                      /* the music held as it is: no variation, no new section at a drop */
static const uint8_t TF_AUTO_BARS[4] = {0u, 32u, 64u, 128u};
static const char *const TF_AUTO_NAME[4] = {"OFF", "32 BARS", "64 BARS", "128 BARS"};
static const char *const TF_KEY_NAME[12] = {"A", "A#", "B", "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#"};
/* the white keys, left to right: four new takes, four switches, three held, the key, the echo, LOCK, the breakdown
 * held, the drop */
enum { TW_NEW, TW_NACID, TW_NBASS, TW_NDRUMS, TW_ACID, TW_BASS, TW_HATS, TW_CLAP, TW_OCT, TW_SQUELCH, TW_SLIDE,
       TW_KEY, TW_ECHO, TW_LOCK, TW_BREAK, TW_DROP, TW_N };
static const char *const TW_NAME[TW_N] = {"NEW TRACK", "NEW ACID", "NEW BASS", "NEW DRUMS", "ACID", "BASS", "HATS",
                                          "CLAP", "ACID +12", "SQUELCH", "SLIDE", "KEY UP", "ECHO", "LOCK",
                                          "BREAKDOWN", "DROP"};

/* the styles (HOME's ALGORITHM): every new track in one is drawn within its ranges (tempo, kick memory, the knobs, the
 * bass's groove, the key); TAWA, the free party: the style too, another at every new track; LIBRE: the knobs as they
 * are, only a new seed */
enum { TFM_LIBRE, TFM_TAWA = 6, TFM_N };
#define TFS_N 5u                         /* (TFM 1..5: TF_STY 0..4) */
typedef struct {
    const char *name;
    uint8_t bpm[2], kick[2];             /* BPM low, high; two kick memories (settings_defaults: 0 909, 1 909 DRIVE,
                                          * 2 TECHNO, 3 ROTTERDAM, 5 INDUSTRIAL, 8 GABBER) */
    uint8_t e[2], a[2], b[2], mut;       /* ENERGY, ACID, BASS low, high; MUTATION */
    uint8_t grooves, bass_off;           /* bit g: TFB_* drawn; the bass switched off (the kick is the bass) */
} tf_style_t;
#define TFG(g) (1u << (g))
static const tf_style_t TF_STY[TFS_N] = {
    {"HARDTEK", {175, 185}, {1, 5}, {60, 85}, {30, 55}, {50, 70}, 40, TFG(TFB_ROLL) | TFG(TFB_GALLOP) | TFG(TFB_OFF), 0},
    {"TRIBE", {160, 170}, {2, 0}, {45, 65}, {15, 40}, {45, 65}, 50, TFG(TFB_BOUNCE) | TFG(TFB_OFF) | TFG(TFB_ROLL), 0},
    {"ACID TECHNO", {135, 145}, {0, 2}, {50, 70}, {60, 90}, {35, 55}, 55, TFG(TFB_OFF) | TFG(TFB_BOUNCE), 0},
    {"ACID HARD", {148, 155}, {5, 1}, {70, 90}, {65, 95}, {45, 65}, 45, TFG(TFB_OFF) | TFG(TFB_ROLL) | TFG(TFB_GALLOP), 0},
    {"GABBER", {180, 200}, {8, 3}, {80, 100}, {20, 45}, {0, 0}, 30, TFG(TFB_OFF), 1},
};
static const char *const TFM_NAME[TFM_N] = {"LIBRE", "HARDTEK", "TRIBE", "ACID TECHNO", "ACID HARD", "GABBER", "TAWA"};
static const uint8_t TF_ROOTS[6] = {0u, 3u, 5u, 7u, 8u, 10u};   /* (A C D E F G) */

static struct {
    tf_pat_t base[TF_VOICES];            /* the patterns of the seed and the takes (the variations start from these) */
    tf_drums_t dbase;                    /* the drums' */
    uint32_t rnd;                        /* the variations' dice */
    uint32_t bar;                        /* the bar last seen (pat_pos / 16), ~0 none */
    uint32_t gen_t;                      /* a knob that changes the music turned: when (regenerated once it rests) */
    uint16_t held;                       /* the white keys held (bit TW_*) */
    uint32_t dhash;                      /* the drums the generator last wrote (tf_dhash), and where (pattern + 1, 0
                                          * none): it changes only those, never drums you programmed */
    uint8_t dpat;
    uint8_t kh_was, dub_was;             /* (BREAKDOWN, ECHO pressed: the kicks already quiet (KIL), the DUB already on:
                                          * left so at their release) */
    uint8_t drop_seen, pat_seen, gen_due, drums_due, sect_sent, ok;
    uint8_t mode_due, autos;             /* (ALGORITHM turned: a new track once it rests; the autopilot's drops) */
    struct {                             /* the next track (tf_pick), 0 none, 1 drawn, 2 its patterns sent (tf_take):
                                          * in on the drop (tf_land), the tempo gliding to it over the build */
        uint8_t on, styled, style, e, a, b, m, groove, root, flags, kick;
        uint16_t seed, bpm;
    } nx;
} tg PLAT_POOL;                          /* (the FM-1's pool: zeroed at the start, its RAM nearly full) */

static void tf_defaults(void)
{
    uint8_t *t = set2.tf;
    t[TS_TAG] = TFS_TAG;
    t[TS_ENERGY] = 65u;
    t[TS_ACID] = 45u;
    t[TS_BASS] = 55u;
    t[TS_MUT] = 40u;
    t[TS_ROOT] = 5u;                     /* (D: the bass at 73 Hz, over the kick) */
    t[TS_STYLE] = TFB_AUTO;
    t[TS_FLAGS] = 0u;
    t[TS_SEED0] = 0xEAu;                 /* (seed 2026: every new TEUF starts on the same track) */
    t[TS_SEED1] = 0x07u;
    t[TS_AUTO] = 2u;
    t[TS_TA] = t[TS_TB] = t[TS_TD] = 0u;
    t[TS_MODE] = TFM_LIBRE;
    t[TS_CUR] = 0u;                      /* (the style the track was drawn in, + 1; 0 none) */
    tg.nx.on = 0u;
}
static uint32_t tf_seed(void) { return (uint32_t)set2.tf[TS_SEED0] | (uint32_t)set2.tf[TS_SEED1] << 8; }
static float tf_pct(uint32_t i) { return (float)(set2.tf[i] > 100u ? 100u : set2.tf[i]) * 0.01f; }

/* the pattern playing's hat, clap and snare, its open hats: a fingerprint */
static uint32_t tf_dhash(void)
{
    const pat_t *p = &pats.p[set.pattern % NPAT];
    uint32_t h = 2166136261u, b, s;
    for (b = 0; b < 4u; b++)
        h = ((h ^ drum_bar(p, DR_HAT, b)) * 16777619u ^ drum_bar(p, DR_CLAP, b) << 16 ^ drum_bar(p, DR_SNARE, b)) *
            16777619u;
    for (s = 0; s < 32u; s++)
        h = (h ^ (uint32_t)hat_open(set.pattern % NPAT, s)) * 16777619u;
    return h;
}
/* the drums playing are the generator's, as it left them (not programmed, not changed in SEQ since) */
static int tf_drums_mine(void) { return tg.dpat == set.pattern % NPAT + 1u && tg.dhash == tf_dhash(); }

/* the drums d into the pattern playing: the hat (open on its offbeats), the clap and the snare over four bars; the kick
 * four to the floor only where it has none (yours kept) */
static void tf_drums_out(const tf_drums_t *d)
{
    pat_t *p = &pats.p[set.pattern % NPAT];
    uint32_t b, s, kick = 0u;
    for (b = 0; b < 4u; b++)
        kick |= kick_bar(p, b);
    PAT_LEN(p) = (uint8_t)(PAT_LEN(p) | LEN64[DR_SNARE] | LEN64[DR_HAT] | LEN64[DR_CLAP]);
    if (!kick) {
        PAT_LEN(p) = (uint8_t)((PAT_LEN(p) & ~PAT_KICK16) | PAT_KICK32);
        for (b = 0; b < 4u; b++)
            kick_bar_set(p, b, 0x1111u);
    }
    for (b = 0; b < 4u; b++) {
        drum_bar_set(p, DR_HAT, b, (uint32_t)d->hat[b] | d->oh);
        drum_bar_set(p, DR_CLAP, b, d->clap[b]);
        drum_bar_set(p, DR_SNARE, b, d->snare[b]);
    }
    for (s = 0; s < 32u; s++)
        hat_open_set(set.pattern % NPAT, s, d->oh >> (s & 15u) & 1u);
    pat_lanes_out();
    tg.pat_seen = set.pattern;
    tg.dpat = (uint8_t)(set.pattern % NPAT + 1u);
    tg.dhash = tf_dhash();
}
static void tf_drums_auto(const tf_drums_t *d)   /* (the generator's own changes: only into its own drums) */
{
    if (tf_drums_mine())
        tf_drums_out(d);
}

/* the patterns of the seed and the takes, the engine's from the next bar line; the drums into the pattern playing by
 * tf_poll (at once stopped, else at the next bar line): forced (NEW TRACK, NEW DRUMS, RESET ALL), or only into the
 * generator's own drums */
static void tf_gen(int force)
{
    uint32_t s = tf_seed();
    float e = tf_pct(TS_ENERGY);
    tf_gen_bass(&tg.base[TF_BASS], s ^ (uint32_t)set2.tf[TS_TB] * 0x9E37u, e, set2.tf[TS_STYLE] % TFB_N);
    tf_gen_acid(&tg.base[TF_ACID], s ^ (uint32_t)set2.tf[TS_TA] * 0x7F4Bu, e);
    tf_gen_drums(&tg.dbase, s ^ (uint32_t)set2.tf[TS_TD] * 0x3C6Fu, e);
    tf_pattern(TF_BASS, &tg.base[TF_BASS]);
    tf_pattern(TF_ACID, &tg.base[TF_ACID]);
    tg.drums_due = force ? 2u : 1u;
}
static void tf_drums_due(void)
{
    if (tg.drums_due == 2u)
        tf_drums_out(&tg.dbase);
    else
        tf_drums_auto(&tg.dbase);
    tg.drums_due = 0u;
}

/* the next track: a new seed; in a style its tempo, kick, knobs, groove and key drawn (TAWA: another style) */
static uint32_t tf_in(const uint8_t r[2]) { return r[0] + brk_rand(&tg.rnd) % (uint32_t)(r[1] - r[0] + 1); }
static void tf_pick(void)
{
    uint32_t m = set2.tf[TS_MODE] % TFM_N, c = set2.tf[TS_CUR], s = (tf_seed() * 1103515245u + 12345u + plat_ms()) & 0xFFFFu;
    tg.nx.seed = (uint16_t)(s ? s : 1u);
    tg.nx.styled = m != TFM_LIBRE;
    if (tg.nx.styled) {
        uint32_t i = m != TFM_TAWA ? m - 1u : c ? (c - 1u + 1u + brk_rand(&tg.rnd) % (TFS_N - 1u)) % TFS_N
                                                : brk_rand(&tg.rnd) % TFS_N;
        const tf_style_t *y = &TF_STY[i % TFS_N];
        uint32_t g, n = 0u, k;
        for (g = 0; g < TFB_N; g++)
            n += y->grooves >> g & 1u;
        k = brk_rand(&tg.rnd) % (n ? n : 1u);
        for (g = 0; g < TFB_N - 1u; g++)
            if (y->grooves >> g & 1u && !k--)
                break;
        tg.nx.style = (uint8_t)i;
        tg.nx.groove = (uint8_t)g;
        tg.nx.e = (uint8_t)tf_in(y->e);
        tg.nx.a = (uint8_t)tf_in(y->a);
        tg.nx.b = (uint8_t)tf_in(y->b);
        tg.nx.m = y->mut;
        tg.nx.root = TF_ROOTS[brk_rand(&tg.rnd) % 6u];
        tg.nx.flags = (uint8_t)(y->bass_off ? TFF_BASS_OFF : 0u);
        tg.nx.bpm = (uint16_t)tf_in(y->bpm);
        tg.nx.kick = (uint8_t)(y->kick[brk_rand(&tg.rnd) & 1u] + 1u);
    }
    tg.nx.on = 1u;
}
static void tf_take(void)                /* its patterns, in from the next bar line (the drums forced) */
{
    uint8_t *t = set2.tf;
    t[TS_SEED0] = (uint8_t)tg.nx.seed;
    t[TS_SEED1] = (uint8_t)(tg.nx.seed >> 8);
    t[TS_TA] = t[TS_TB] = t[TS_TD] = 0u;
    if (tg.nx.styled) {
        t[TS_ENERGY] = tg.nx.e;
        t[TS_ACID] = tg.nx.a;
        t[TS_BASS] = tg.nx.b;
        t[TS_MUT] = tg.nx.m;
        t[TS_STYLE] = tg.nx.groove;
        t[TS_FLAGS] = (uint8_t)((t[TS_FLAGS] & TFF_LOCK) | tg.nx.flags);
        t[TS_CUR] = (uint8_t)(tg.nx.style + 1u);
    } else
        t[TS_CUR] = 0u;
    tf_gen(1);
    tg.nx.on = 2u;
    set_dirty = 1u;
}
static void tf_land(void)                /* on the drop (or stopped): its key, its kick, its tempo */
{
    if (tg.nx.styled) {
        set2.tf[TS_ROOT] = tg.nx.root;
        kick_mem_go(tg.nx.kick - 1u);
        if (!ext_active()) {
            set.tempo_x10 = (uint16_t)(tg.nx.bpm * 10u);
            changed();
        }
        app_say(TF_STY[tg.nx.style % TFS_N].name, TF_KEY_NAME[tg.nx.root % 12u]);
    }
    tg.nx.on = 0u;
}

/* the sound to the engine, every pass: the knobs, the switches, the tweaks held; the acid's filter drifting slowly
 * over 32 bars by the mutation (the small things that move), the bass out while a build rises */
static void tf_push(const brk_status_t *st)
{
    tf_sound_t s;
    uint32_t f = set2.tf[TS_FLAGS];
    float ph = st->playing && st->pat_pos != 0xFFFFu ? (float)(st->pat_pos % 512u) * (1.0f / 512.0f) : 0.0f;
    s.energy = tf_pct(TS_ENERGY);
    s.acid = brk_clampf(tf_pct(TS_ACID) + 0.22f * tf_pct(TS_MUT) * brk_sin_turns(ph), 0.0f, 1.0f);
    s.bass = tf_pct(TS_BASS);
    s.level[TF_BASS] = 1.0f;
    s.level[TF_ACID] = 1.0f;
    s.root = (int8_t)(set2.tf[TS_ROOT] % 12u);
    s.mute = (uint8_t)((f & TFF_ACID_OFF ? 1u << TF_ACID : 0u) |
                       (f & TFF_BASS_OFF || tg.held >> TW_BREAK & 1u || build_p >= 0.0f ? 1u << TF_BASS : 0u));
    s.hold = (uint8_t)((tg.held >> TW_OCT & 1u ? TF_HOLD_OCT : 0u) | (tg.held >> TW_SQUELCH & 1u ? TF_HOLD_SQUELCH : 0u) |
                       (tg.held >> TW_SLIDE & 1u ? TF_HOLD_SLIDE : 0u));
    s.rsv = 0u;
    tf_set(&s);
}

/* boot (app_init, after the settings): untagged (a new FM-1, an older save) the defaults; the music of the seed */
static void tf_boot(void)
{
    if (set2.tf[TS_TAG] != TFS_TAG)
        tf_defaults();
    tg.rnd = tf_seed() * 2654435761u + 1u;
    tg.bar = ~0u;
    tg.drop_seen = drop_n;
    tf_gen(0);
    tg.drums_due = 0u;
    tg.pat_seen = set.pattern;
    {                                    /* (a pattern with no drums at all: the seed's written in) */
        const pat_t *p = &pats.p[set.pattern % NPAT];
        uint32_t d, b, any = 0u;
        for (d = 0; d < NDRUMS; d++)
            for (b = 0; b < 4u; b++)
                any |= drum_bar(p, d, b);
        if (!any)
            tf_drums_out(&tg.dbase);
        else {                           /* (the drums saved: the generator's to go on with, as a TEUF left them;
                                          * LOCK keeps them as they are) */
            tg.dpat = (uint8_t)(set.pattern % NPAT + 1u);
            tg.dhash = tf_dhash();
        }
    }
    tg.ok = 1u;
}

/* the main loop's pass (app_frame): the music's life on the bars: a variation every 8 bars, prepared in the 8th so the
 * engine takes it on the bar line; a new section in the build's last bar (in at the drop); the autopilot's drop every
 * AUTO bars */
static void tf_poll(void)
{
    brk_status_t st;
    uint32_t now = plat_ms(), bar;
    if (!tg.ok)
        return;
    brk_status(&st);
    tf_push(&st);
    if (tg.gen_due && now - tg.gen_t > 350u) {   /* (a knob turned: the music again once it rests) */
        tg.gen_due = 0u;
        tf_gen(0);
    }
    if (tg.mode_due && now - tg.gen_t > 350u) {   /* (the style turned: the next track in it, on the next drop) */
        tg.mode_due = 0u;
        if (set2.tf[TS_MODE] % TFM_N != TFM_LIBRE)
            tf_pick();
        else if (tg.nx.on == 1u && tg.nx.styled)
            tg.nx.on = 0u;
    }
    if (set.pattern != tg.pat_seen) {    /* another pattern: drums of its own, or the seed's when it has none */
        const pat_t *p = &pats.p[set.pattern % NPAT];
        uint32_t d, b, any = 0u;
        for (d = DR_SNARE; d < NDRUMS; d++)
            for (b = 0; b < 4u; b++)
                any |= drum_bar(p, d, b);
        tg.pat_seen = set.pattern;
        if (!any)
            tf_drums_out(&tg.dbase);
    }
    if (!st.playing) {
        if (tg.nx.on) {                  /* (stopped: the next track at once) */
            if (tg.nx.on == 1u)
                tf_take();
            tf_land();
        }
        if (tg.drums_due)
            tf_drums_due();
        tg.bar = ~0u;
        tg.sect_sent = 0u;
        tg.drop_seen = drop_n;
        return;
    }
    if (drop_n != tg.drop_seen) {        /* the drop: the new section's drums in */
        tg.drop_seen = drop_n;
        if (tg.nx.on == 1u)              /* (a drop with no build's last bar seen: from the next bar line) */
            tf_take();
        if (tg.nx.on)
            tf_land();
        else if (tg.sect_sent)
            tf_drums_auto(&tg.dbase);
        tg.sect_sent = 0u;
    }
    if (build_p >= 0.0f && !tg.sect_sent && tg.nx.on == 1u &&
        build_p * (float)build_len + 16.5f >= (float)build_len) {   /* the build's last bar: the next track's patterns,
                                          * in on the drop's bar line */
        tg.sect_sent = 1u;
        tf_take();
    }
    if (build_p >= 0.0f && !tg.sect_sent && !(set2.tf[TS_FLAGS] & TFF_LOCK) &&
        build_p * (float)build_len + 16.5f >= (float)build_len) {   /* the build's last bar: a new acid (and bass every
                                          * other time), in on the drop's bar line */
        tg.sect_sent = 1u;
        set2.tf[TS_TA]++;
        if (set2.tf[TS_TA] & 1u)
            set2.tf[TS_TB]++;
        tf_gen(0);
        tg.drums_due = 0u;
    }
    if (st.pat_pos == 0xFFFFu)
        return;
    bar = st.pat_pos / 16u;
    if (bar == tg.bar)
        return;
    tg.bar = bar;
    if (tg.drums_due)                    /* (just past a bar line) */
        tf_drums_due();
    if (tg.nx.on && tg.nx.styled && build_p >= 0.0f && !ext_active()) {   /* the tempo gliding to the next track's,
                                          * a step a bar over the build */
        int32_t to = (int32_t)tg.nx.bpm * 10, cur = set.tempo_x10;
        uint32_t left = (uint32_t)(brk_clampf(1.0f - build_p, 0.0f, 1.0f) * (float)build_len) / 16u + 1u;
        if (to != cur) {
            set.tempo_x10 = (uint16_t)(cur + (to - cur) / (int32_t)left);
            changed();
        }
    }
    if (!(set2.tf[TS_FLAGS] & TFF_LOCK) && set2.tf[TS_MUT] && build_p < 0.0f) {
        float m = tf_pct(TS_MUT);
        if ((bar & 7u) == 7u) {          /* the variations, in at the next bar line: the seed's patterns, a few steps
                                          * changed (never piling up: always from the seed's) */
            tf_pat_t p = tg.base[TF_ACID];
            tf_mutate(&p, TF_ACID, &tg.rnd, m);
            tf_pattern(TF_ACID, &p);
            if (brk_randf(&tg.rnd) < 0.6f * m) {
                p = tg.base[TF_BASS];
                tf_mutate(&p, TF_BASS, &tg.rnd, m * 0.5f);
                tf_pattern(TF_BASS, &p);
            } else
                tf_pattern(TF_BASS, &tg.base[TF_BASS]);
        } else if (!(bar & 7u) && bar && brk_randf(&tg.rnd) < 0.8f * m) {
            tf_drums_t d = tg.dbase;
            tf_mutate_drums(&d, &tg.rnd, m);
            tf_drums_auto(&d);
        }
    }
    {                                    /* the autopilot: a build in the bars before every AUTO bars, the drop on it */
        uint32_t n = TF_AUTO_BARS[set2.tf[TS_AUTO] & 3u], bb = DROP_BARS[set.drop_bars % 5u];
        if (n && bb < n && bar % n == n - bb - 1u && build_p < 0.0f && !build_wait) {
            if (set2.tf[TS_MODE] % TFM_N != TFM_LIBRE && !(set2.tf[TS_FLAGS] & TFF_LOCK) && !tg.nx.on &&
                !(++tg.autos & 1u))      /* (in a style: every other drop a new track) */
                tf_pick();
            build_click();
        }
    }
}

/* ------------------------------------------------------------------------------------- the white keys --- */
static void tf_regen(const char *what, int force)   /* a new take: in from the next bar line */
{
    tf_gen(force);
    app_say(what, playing_now() ? "NEXT BAR" : "READY");
    set_dirty = 1u;
}
static void tf_key(uint32_t i, int down)
{
    uint8_t *f = &set2.tf[TS_FLAGS];
    i %= TW_N;
    if (!down) {                         /* (the held ones let go) */
        if (i == TW_ECHO && !tg.dub_was)
            brk_pad(PAD_DUB, 0);
        if (i == TW_BREAK && kick_hold && !tg.kh_was) {
            kick_hold = 0u;
            kil_back_flt();              /* (the kicks back, as KIL's: KICK SWITCH's filter) */
        }
        tg.held &= (uint16_t)~(1u << i);
        return;
    }
    switch (i) {
    case TW_NEW:                         /* a new track: playing, a build into it (in on the drop); stopped, at once */
        tf_pick();
        if (!playing_now()) {
            tf_take();
            app_say("NEW TRACK", "READY");
            tf_land();
        } else {
            if (tg.sect_sent)            /* (the build's last bar already) */
                tf_take();
            else if (build_p < 0.0f && !build_wait)
                build_click();
            app_say("NEW TRACK", "AT THE DROP");
        }
        break;
    case TW_NACID:
        set2.tf[TS_TA]++;
        tf_regen("NEW ACID", 0);
        break;
    case TW_NBASS:
        set2.tf[TS_TB]++;
        tf_regen("NEW BASS", 0);
        break;
    case TW_NDRUMS:
        set2.tf[TS_TD]++;
        tf_regen("NEW DRUMS", 1);
        break;
    case TW_ACID:
    case TW_BASS:
    case TW_LOCK: {
        uint8_t m = i == TW_ACID ? TFF_ACID_OFF : i == TW_BASS ? TFF_BASS_OFF : TFF_LOCK;
        *f ^= m;
        app_say(TW_NAME[i], (i == TW_LOCK) == !(*f & m) ? "OFF" : "ON");
        set_dirty = 1u;
        break;
    }
    case TW_HATS:
    case TW_CLAP: {                      /* (the drums' switches, the KHH and KCP keys' own) */
        uint8_t m = (uint8_t)(i == TW_HATS ? 1u << PV_HAT : 1u << PV_CLAP | 1u << PV_SNARE);
        drum_mute ^= m;
        app_say(TW_NAME[i], drum_mute & m ? "OFF" : "ON");
        break;
    }
    case TW_KEY:
        set2.tf[TS_ROOT] = (uint8_t)((set2.tf[TS_ROOT] + 5u) % 12u);   /* (a fourth up: round the twelve keys) */
        app_say("KEY", TF_KEY_NAME[set2.tf[TS_ROOT] % 12u]);
        set_dirty = 1u;
        break;
    case TW_ECHO: {
        brk_status_t st;
        brk_status(&st);
        tg.dub_was = (uint8_t)(st.pads >> PAD_DUB & 1u);
        brk_pad(PAD_DUB, 1);
        app_say("ECHO", "HOLD");
        break;
    }
    case TW_BREAK:
        tg.kh_was = kick_hold;
        kick_hold = 1u;
        app_say("BREAKDOWN", "HOLD: THE KICK AND BASS OUT");
        break;
    case TW_DROP:
        build_click();
        break;
    default:
        app_say(TW_NAME[i], "HOLD");
        break;
    }
    if (i == TW_OCT || i == TW_SQUELCH || i == TW_SLIDE || i == TW_ECHO || i == TW_BREAK)
        tg.held |= (uint16_t)(1u << i);
}
static void tf_keys_let_go(void)         /* (leaving the keys' pages with some held) */
{
    uint32_t i;
    for (i = 0; i < TW_N; i++)
        if (tg.held >> i & 1u)
            tf_key(i, 0);
}
static uint32_t tf_keys_lit(void)        /* the white keys lit (bit i: key i): the switches on, the keys held */
{
    uint32_t f = set2.tf[TS_FLAGS], m = tg.held;
    if (!(f & TFF_ACID_OFF))
        m |= 1u << TW_ACID;
    if (!(f & TFF_BASS_OFF))
        m |= 1u << TW_BASS;
    if (!(drum_mute & 1u << PV_HAT))
        m |= 1u << TW_HATS;
    if (!(drum_mute & 1u << PV_CLAP))
        m |= 1u << TW_CLAP;
    if (f & TFF_LOCK)
        m |= 1u << TW_LOCK;
    return m;
}

/* ------------------------------------------------------------------------------------------- the knobs --- */
static void tf_turn_pct(uint32_t i, int32_t d, const char *name, int regen)
{
    set2.tf[i] = (uint8_t)clamp((int32_t)(set2.tf[i] > 100u ? 100u : set2.tf[i]) + d * 2, 0, 100);
    say_int(name, set2.tf[i], "%");
    if (regen) {                         /* (the music follows once the knob rests) */
        tg.gen_due = 1u;
        tg.gen_t = plat_ms();
    }
    set_dirty = 1u;
    foot_dirty = 1u;
}
static void tf_home_turn(int k, int32_t d)   /* PERFORM's K1, K2 */
{
    if (k == 0)
        tf_turn_pct(TS_ENERGY, d, "ENERGY", 1);
    else
        tf_turn_pct(TS_ACID, d, "ACID", 0);
}
static void tf_gen_turn(int k, int32_t d)    /* GENERATOR's K1-K4 */
{
    if (k == 0)
        tf_turn_pct(TS_MUT, d, "MUTATION", 0);
    else if (k == 1)
        tf_turn_pct(TS_BASS, d, "BASS", 0);
    else if (k == 2) {
        set2.tf[TS_ROOT] = (uint8_t)((set2.tf[TS_ROOT] % 12u + 12u + (uint32_t)(d > 0 ? 1 : 11)) % 12u);
        app_say("KEY", TF_KEY_NAME[set2.tf[TS_ROOT] % 12u]);
    } else {
        set2.tf[TS_AUTO] = (uint8_t)clamp((int32_t)(set2.tf[TS_AUTO] & 3u) + (d > 0 ? 1 : -1), 0, 3);
        app_say("AUTO DROP", TF_AUTO_NAME[set2.tf[TS_AUTO] & 3u]);
    }
    set_dirty = 1u;
    foot_dirty = 1u;
}
static void tf_style_turn(int32_t d)     /* HOME's ALGORITHM: the bass's groove, AUTO (by the energy) or one of four */
{
    set2.tf[TS_STYLE] = (uint8_t)((set2.tf[TS_STYLE] % TFB_N + TFB_N + (uint32_t)(d > 0 ? 1 : TFB_N - 1)) % TFB_N);
    app_say("BASS GROOVE", TFB_NAME[set2.tf[TS_STYLE] % TFB_N]);
    tg.gen_due = 1u;
    tg.gen_t = plat_ms();
    set_dirty = 1u;
}
static void tf_mode_turn(int32_t d)      /* HOME's ALGORITHM: the style (the next track in it, on the next drop) */
{
    set2.tf[TS_MODE] = (uint8_t)((set2.tf[TS_MODE] % TFM_N + (d > 0 ? 1u : TFM_N - 1u)) % TFM_N);
    app_say("STYLE", TFM_NAME[set2.tf[TS_MODE] % TFM_N]);
    tg.mode_due = 1u;
    tg.gen_t = plat_ms();
    set_dirty = 1u;
}
static void tf_value(int pg_gen, int i, char *t)   /* the knob's value as the foot shows it */
{
    t[0] = 0;
    if (pg_gen && i == 2)
        text_cat(t, TF_KEY_NAME[set2.tf[TS_ROOT] % 12u]);
    else if (pg_gen && i == 3)
        text_cat(t, TF_AUTO_NAME[set2.tf[TS_AUTO] & 3u]);
    else
        pct_text(tf_pct(pg_gen ? (i == 0 ? TS_MUT : TS_BASS) : (i == 0 ? TS_ENERGY : TS_ACID)), t);
}
static float tf_norm(int pg_gen, int i)  /* its gauge, 0..1 (-1: none) */
{
    if (pg_gen)
        return i == 0 ? tf_pct(TS_MUT) : i == 1 ? tf_pct(TS_BASS) : -1.0f;
    return i == 0 ? tf_pct(TS_ENERGY) : tf_pct(TS_ACID);
}
