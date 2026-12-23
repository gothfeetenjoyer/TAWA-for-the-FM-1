/* SPDX-License-Identifier: MPL-2.0 */
/* TEUF: the generator's glue (part of app.c's unity, after track.c): its settings (set2.tf), the patterns written from
 * the seed and handed to the engine (dsp/teuf.c), their variations on the loop's phrases, the autopilot's drops, the
 * one-button tweaks on the white keys, HOME's knobs (PERFORM: ENERGY, ACID; GENERATOR: MUTATION, BASS, KEY, KICK VAR). */

#define TFS_TAG 0x7Eu
#define TFF_ACID_OFF 1u                  /* set2.tf[TS_FLAGS]: the acid switched off, */
#define TFF_BASS_OFF 2u                  /* the bass, */
#define TFF_LOCK 4u                      /* the music held as it is: no variation, no new track at PARTY's drops */
/* AUTO DROP: off, every 32, 64, 128 bars; PARTY: every 64, every other drop a new track, a new track at power on */
#define TF_PARTY 4u
#define TF_FAV 0xA5u
#define TF_KITD 233u                    /* (TAWA: the drums as the PC keeps them, tf_kit_get) */
static const uint8_t TF_AUTO_BARS[5] = {0u, 32u, 64u, 128u, 64u};
static const char *const TF_AUTO_NAME[5] = {"OFF", "32 BARS", "64 BARS", "128 BARS", "PARTY"};
static const char *const KVAR_NAME[4] = {"OFF", "8 BARS", "4 BARS", "2 BARS"};
static const char *const TF_KEY_NAME[12] = {"A", "A#", "B", "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#"};
/* the white keys, left to right: four new takes, four switches, three held, the fill held, the kick's variations held,
 * LOCK, the breakdown held, the drop (the key: GENERATOR's K3) */
enum { TW_NEW, TW_NACID, TW_NBASS, TW_NDRUMS, TW_ACID, TW_BASS, TW_HATS, TW_CLAP, TW_OCT, TW_SQUELCH, TW_SLIDE,
       TW_FILL, TW_KVAR, TW_LOCK, TW_BREAK, TW_DROP, TW_N };
static const char *const TW_NAME[TW_N] = {"NEW TRACK", "NEW ACID", "NEW BASS", "NEW DRUMS", "ACID", "BASS", "HATS",
                                          "CLAP", "ACID +12", "SQUELCH", "SLIDE", "FILL", "KICK VAR", "LOCK",
                                          "BREAKDOWN", "DROP"};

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
    uint8_t kh_was;                      /* (BREAKDOWN pressed: the kicks already quiet (KIL): left so at its release) */
    uint8_t drop_seen, pat_seen, gen_due, drums_due, ok, autos;
    uint8_t late;                        /* (a drop: its pattern not in yet) */
    uint8_t edge;                        /* (the bar line at hand: 1 looked at, 2 the sound for it sent, tf_set_next) */
    uint8_t nh, fav_k, fav_dirty;        /* (the tracks before, hist[0] the last; GENERATOR's key down + 1; a track
                                          * saved, to the store once stopped) */
    uint8_t fav_done, fav_skip, tap_k;   /* (its 2 s hold done; a double click's second release to pass; a click
                                          * waiting to be no double click, key + 1) */
    uint32_t fav_t, tap_t;
    uint32_t drop_t;                     /* DROP's key pressed: when */
    uint8_t hist[4][16];
    int8_t shist[4][SY_N];               /* (their SYNTH pages) */
    vo_seq_t vhist[4];                   /* (TAWA: their voices' steps) */
    vo_seq_t vh;                         /* (the PC's, waiting for its next PLAY, QUEUE or KEEP: main.c voice_sysex) */
    uint32_t ks_seen;                    /* (the sampled kick sent: its number, the key) */
    uint8_t ckick;                       /* (a composition's kick in the pattern) */
    uint8_t fill;                        /* FILL held: the pattern's snare and hats as they were (fsn, fhat, fpat + 1) */
    uint8_t fpat;
    uint32_t fsn[4], fhat[4], fhash;
    struct {                             /* the next track (tf_pick): 0 none, 1 drawn, 2 its patterns sent (tf_take), in
                                          * on the drop (tf_land) */
        uint8_t on, e, a, b, m, groove, root, acid_off, kind;
        uint8_t bar;                     /* (NEW TRACK: in on the next bar line, no drop to wait for) */
        uint16_t seed;
        int8_t syn[SY_N];                /* (TAWA: its SYNTH page, drawn too) */
    } nx;
    struct {                             /* (a saved track, BACK's, for the next bar line: tf_recall) */
        uint8_t on, keep, k[16];
        int8_t ks[SY_N];
        vo_seq_t vs;
    } sv;
    struct {                             /* (TAWA: a track from the PC's set page, main.c set_sysex: 1 waiting for the
                                          * DROP it asked for, 2 for its bar line (at), 3 for the bar its build starts in so
                                          * that the drop lands on at; its tempo (0: kept); its name, shown while its seed
                                          * plays; its drop's style and build (DS_* + 1, DROP_BARS's index + 1; 0: DROP's) */
        uint8_t on, k[16];
        int8_t ks[SY_N];
        uint16_t bpm, seed, at;
        uint8_t ds, db;
        uint8_t own;                     /* (its own ACID and BASS switches; 0: the player's stay as they are) */
        char name[17];
        vo_seq_t vs;                     /* (its voices' steps) */
    } pc;
    uint16_t barn;                       /* (TAWA: the bar lines crossed since PLAY: the PC's clock) */
    struct {                             /* (TAWA: the PC's track in through a glide: its last bars (bars) the macros and
                                          * the SYNTH page drifting from where they were (f*) to its own, the energy a step
                                          * a bar; 1 armed, 2 gliding) */
        uint8_t on, bars, fe, fa, fb, fm;
        int8_t fs[TFX_N + 1];            /* (the fine settings, then the LFO's depth) */
    } gl;
    struct {                             /* (TAWA, protocol 4: the player's drums and kick, KIT in main.c: held for the
                                          * next PLAY / QUEUE (arm), the PC's track's (pc), in with its drums (due); bit 0
                                          * the drums, 1 the kick) */
        uint8_t arm, pc, due;
        uint8_t d[TF_KITD];
        kick_t k;
        int8_t ks[KS_N];
    } kit;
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
    t[TS_AUTO] = 0u;                     /* (no drop but the player's) */
    set2.kvar = 0u;                      /* (the kick as written) */
    t[TS_TA] = t[TS_TB] = t[TS_TD] = 0u;
    t[TS_KIND] = 0u;
    memset(set2.syn, 0, sizeof set2.syn);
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
/* the compositions: a player's track written note by note (TS_KIND's bits 6-7: composition + 1), its bass, acid and
 * drums (a NEW BASS, ACID or DRUMS: that part generated instead, TS_TB / TA / TD), its kick over four bars, its bass's
 * chords bar by bar, its tempo (on its recall) */
typedef struct {
    const char *name;
    uint16_t bpm10;
    uint8_t root, e, a, b, smp;          /* its key (over A), ENERGY, ACID, BASS, its sampled kick and bass (TS_SMP) */
    int8_t prog[4];
    uint16_t kick[4];
    tf_pat_t bass, acid;
    tf_drums_t drums;
} tf_comp_t;
#define TF_O TF_ON
static const tf_comp_t TF_COMP[2] = {
    /* WAITING FOR YOU (strudel.cc, its author's, 150 BPM): the saw bass in octaves on the eighths, C Bb F Eb bar by
     * bar; the kick and the clap together, four to the floor then pushed (beats 3's last 16th, 4's "and"); the acid a
     * sawtooth's 16ths, its filter shut and screaming. Left out: its vocal sample (alexg:2), its arrangement (the
     * player's: BREAKDOWN, BASS, CLAP, ACID) */
    {"WAITING FOR YOU", 1500u, 3u, 70u, 75u, 60u, 0u, {0, -2, 5, 3}, {0x1111u, 0x4911u, 0x4911u, 0x1111u},
     {{0, 0, 12, 0, 0, 0, 12, 0, 0, 0, 12, 0, 0, 0, 12, 0},
      {TF_O, 0, TF_O, 0, TF_O, 0, TF_O, 0, TF_O, 0, TF_O, 0, TF_O, 0, TF_O, 0}, 16u},
     {{0}, {TF_O, TF_O, TF_O, TF_O, TF_O, TF_O, TF_O, TF_O, TF_O, TF_O, TF_O, TF_O, TF_O, TF_O, TF_O, TF_O}, 16u},
     {{0u, 0u, 0u, 0u}, {0x1111u, 0x4911u, 0x4911u, 0x1111u}, {0u, 0u, 0u, 0u}, 0u}},
    /* AKUSTISCHE INTOXIKATION (strudel.cc, Massette pointerolle, CC BY-NC 4.0, 155 BPM, F#): the hardbounce kick
     * (BOUNCE F#) its first pattern, a beat's last 16th pushed every other bar; the rim with it (TAWA's snare); the
     * bass on the kick's hits, F# then G or E; the lead (the acid) F# G F# E F# taken on its own pushed pattern. Left
     * out: its vocals (hardbounce_kit:1, :2) and its wavetable sounds (TAWA's bass and acid play them), its
     * arrangement (the player's) */
    {"AKUSTISCHE INTOXIKATION", 1550u, 9u, 75u, 50u, 55u, 4u, {0, 0, 0, 0}, {0x4111u, 0x1111u, 0x4111u, 0x1111u},
     {{0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, -2, 0, 0, 0},
      {TF_O, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, TF_O, 0, TF_O, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, TF_O, 0, 0, 0}, 32u},
     {{0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, -2, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, -2, 0, 0, 0, 0, 0},
      {TF_O, 0, 0, 0, TF_O, 0, 0, 0, TF_O, 0, 0, TF_O, TF_O, 0, 0, 0, 0, 0, 0, 0, TF_O, 0, 0, 0, 0, TF_O, TF_O, 0, TF_O, 0,
       0, 0}, 32u},
     {{0u, 0u, 0u, 0u}, {0u, 0u, 0u, 0u}, {0x1311u, 0x1311u, 0x1311u, 0x1311u}, 0u}},
};
#define TF_NCOMP (sizeof TF_COMP / sizeof TF_COMP[0])
static const tf_comp_t *tf_comp_of(const uint8_t *t)
{
    uint32_t c = t[TS_KIND] >> 6;
    return c && c <= TF_NCOMP ? &TF_COMP[c - 1u] : 0;
}
static void tf_comp_fav(uint8_t *f, uint32_t c)   /* (composition c as a saved track: its knobs, its key) */
{
    memset(f, 0, 16u);
    f[TS_TAG] = TF_FAV;
    f[TS_SEED0] = (uint8_t)(c + 1u);
    f[TS_ENERGY] = TF_COMP[c % TF_NCOMP].e;
    f[TS_ACID] = TF_COMP[c % TF_NCOMP].a;
    f[TS_BASS] = TF_COMP[c % TF_NCOMP].b;
    f[TS_MUT] = 15u;
    f[TS_ROOT] = TF_COMP[c % TF_NCOMP].root;
    f[TS_SMP] = TF_COMP[c % TF_NCOMP].smp;
    f[TS_AUTO] = 2u;
    f[TS_KIND] = (uint8_t)((c + 1u) << 6);
}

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
    {
        const tf_comp_t *c = tf_comp_of(set2.tf);
        if (c && !set2.tf[TS_TD]) {      /* (a composition's kick, its four bars; let go: four to the floor again) */
            PAT_LEN(p) = (uint8_t)(PAT_LEN(p) & ~(PAT_KICK16 | PAT_KICK32));
            for (b = 0; b < 4u; b++)
                kick_bar_set(p, b, c->kick[b]);
            tg.ckick = 1u;
        } else if (!kick || tg.ckick) {
            PAT_LEN(p) = (uint8_t)((PAT_LEN(p) & ~PAT_KICK16) | PAT_KICK32);
            for (b = 0; b < 4u; b++)
                kick_bar_set(p, b, 0x1111u);
            tg.ckick = 0u;
        }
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
    if (tg.fill) {                       /* (FILL held: after it) */
        tg.drums_due |= 1u;
        return;
    }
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
    const tf_comp_t *c = tf_comp_of(set2.tf);
    if (c && !set2.tf[TS_TB])
        tg.base[TF_BASS] = c->bass;
    else
        tf_gen_bass(&tg.base[TF_BASS], s ^ (uint32_t)set2.tf[TS_TB] * 0x9E37u, e, set2.tf[TS_STYLE] % TFB_N);
    if (c && !set2.tf[TS_TA])
        tg.base[TF_ACID] = c->acid;
    else
        tf_gen_acid(&tg.base[TF_ACID], s ^ (uint32_t)set2.tf[TS_TA] * 0x7F4Bu, e);
    if (c && !set2.tf[TS_TD])
        tg.dbase = c->drums;
    else
        tf_gen_drums(&tg.dbase, s ^ (uint32_t)set2.tf[TS_TD] * 0x3C6Fu, e, set2.tf[TS_KIND] & 63u);
    tf_pattern(TF_BASS, &tg.base[TF_BASS]);
    tf_pattern(TF_ACID, &tg.base[TF_ACID]);
    tg.drums_due = force ? 2u : 1u;
}
/* TAWA (protocol 4): the drums of the pattern playing as the PC keeps them (TF_KITD bytes): its lengths, each drum's
 * four bars, its steps' HITS / COND / NUDGE (stepb), the open hats, the kick's notes two a byte, each drum's HITS */
static void tf_kit_get(uint8_t *o)
{
    uint32_t pi = set.pattern % NPAT, d, b, i, k = 0u;
    const pat_t *p = &pats.p[pi];
    o[k++] = PAT_LEN(p);
    for (d = 0; d < NDRUMS; d++)
        for (b = 0; b < 4u; b++) {
            uint32_t m = drum_bar(p, d, b);
            o[k++] = (uint8_t)m;
            o[k++] = (uint8_t)(m >> 8);
        }
    for (d = 0; d < NDRUMS; d++)
        for (i = 0; i < (d == DR_KICK ? 64u : 32u); i++)
            o[k++] = *stepb(pi, d, i);
    for (i = 0; i < 4u; i++)
        o[k + i] = 0u;
    for (i = 0; i < 32u; i++)
        o[k + i / 8u] = (uint8_t)(o[k + i / 8u] | (hat_open(pi, i) ? 1u : 0u) << (i & 7u));
    k += 4u;
    for (i = 0; i < 64u; i += 2u)
        o[k++] = (uint8_t)(((uint32_t)kick_note(p, i) & 15u) | ((uint32_t)kick_note(p, i + 1u) & 15u) << 4);
    for (d = 0; d < NDRUMS; d++)
        o[k++] = pats.hits[pi][d];
}
static void tf_kit_put(const uint8_t *o)   /* (into the pattern playing: the player's from now, the generator's left out) */
{
    uint32_t pi = set.pattern % NPAT, d, b, i, k = 0u;
    pat_t *p = &pats.p[pi];
    PAT_LEN(p) = o[k++];
    for (d = 0; d < NDRUMS; d++)
        for (b = 0; b < 4u; b++, k += 2u)
            drum_bar_set(p, d, b, (uint32_t)o[k] | (uint32_t)o[k + 1u] << 8);
    for (d = 0; d < NDRUMS; d++)
        for (i = 0; i < (d == DR_KICK ? 64u : 32u); i++)
            *stepb(pi, d, i) = o[k++];
    for (i = 0; i < 32u; i++)
        hat_open_set(pi, i, o[k + i / 8u] >> (i & 7u) & 1u);
    k += 4u;
    for (i = 0; i < 64u; i += 2u, k++) {
        kick_note_set(p, i, (int32_t)(o[k] & 15u) - (o[k] & 8u ? 16 : 0));
        kick_note_set(p, i + 1u, (int32_t)(o[k] >> 4) - (o[k] & 0x80u ? 16 : 0));
    }
    for (d = 0; d < NDRUMS; d++)
        pats.hits[pi][d] = o[k + d] > 4u ? 4u : o[k + d];
    pat_lanes_out();
    tg.pat_seen = set.pattern;
    tg.ckick = 0u;
    tg.dpat = 0u;                        /* (the player's: the generator's variations keep off them) */
}
static float tf_01(float x) { return x >= 0.0f ? (x > 1.0f ? 1.0f : x) : 0.0f; }   /* (NaN: 0) */
static void tf_kick_sane(kick_t *k, int8_t *ks)   /* (a kick from the PC: each of its settings in its range) */
{
    uint32_t i, j;
    for (i = 0; i < KICK_LAYERS; i++) {
        kick_layer_t *l = &k->l[i];
        l->level = tf_01(l->level);
        l->pitch = tf_01(l->pitch);
        l->decay = tf_01(l->decay);
        l->tone = tf_01(l->tone);
        l->fa = tf_01(l->fa);
        l->fb = tf_01(l->fb);
        l->wet = tf_01(l->wet);
        l->fx = (uint8_t)(l->fx % KICK_FX);
        for (j = 0; j < 3u; j++)         /* (TERROR, TERROR 2, SCREECH 0 .. 100; TERROR's TYPE; the rest -50 .. +50) */
            l->rsv[j] = (uint8_t)(!j && i != KL_GRIT ? (l->rsv[j] > 100u ? 100u : l->rsv[j])
                                  : j == 2u && i == KL_GRIT ? l->rsv[j] % KICK_T_TYPES
                                  : (uint8_t)clamp((int8_t)l->rsv[j], -50, 50));
    }
    k->intensity = tf_01(k->intensity);
    for (i = 0; i < KS_N; i++)
        ks[i] = (int8_t)(i == KS_TUNE ? clamp(ks[i], -12, 12) : clamp(ks[i], -50, 50));
}
static void tf_drums_due(void)
{
    if (tg.drums_due == 2u) {
        if (tg.kit.due & 1u)             /* (TAWA: the PC's track's own drums, with it) */
            tf_kit_put(tg.kit.d);
        else
            tf_drums_out(&tg.dbase);
        if (tg.kit.due & 2u) {           /* (and its kick, the volume kept) */
            float v = set.kick.volume;
            set.kick = tg.kit.k;
            set.kick.volume = v;
            memcpy(set.ksyn, tg.kit.ks, sizeof set.ksyn);
            changed_kick();
        }
        tg.kit.due = 0u;
    } else
        tf_drums_auto(&tg.dbase);
    tg.drums_due = 0u;
}

/* the next track: a new seed, and the teuf drawn around it: the acid in or out, the bass's groove, the hats, the snare
 * and the clap (tf_gen_drums' kind), ENERGY, ACID, BASS, MUTATION, the key */
static uint32_t tf_in(uint32_t lo, uint32_t hi) { return lo + brk_rand(&tg.rnd) % (hi - lo + 1u); }
static void tf_pick(void)
{
    static const uint8_t ROOTS[6] = {0u, 3u, 5u, 7u, 8u, 10u};   /* (A C D E F G) */
    static const uint8_t SN[10] = {0u, 0u, 0u, 0u, 1u, 1u, 1u, 2u, 2u, 3u}, CL[10] = {0u, 0u, 0u, 0u, 1u, 2u, 2u, 2u, 3u, 3u};
    uint32_t s = (tf_seed() * 1103515245u + 12345u + plat_ms()) & 0xFFFFu, sn;
    tg.nx.seed = (uint16_t)(s ? s : 1u);
    tg.nx.acid_off = brk_randf(&tg.rnd) < 0.4f;
    tg.nx.groove = (uint8_t)tf_in(TFB_ROLL, TFB_BOUNCE);
    tg.nx.e = (uint8_t)tf_in(50u, 85u);
    tg.nx.a = (uint8_t)tf_in(30u, 80u);
    tg.nx.b = (uint8_t)tf_in(45u, 70u);
    tg.nx.m = (uint8_t)tf_in(30u, 60u);
    tg.nx.root = ROOTS[brk_rand(&tg.rnd) % 6u];
    sn = SN[brk_rand(&tg.rnd) % 10u];
    if (tg.nx.acid_off && !sn && brk_randf(&tg.rnd) < 0.5f)   /* (no acid: the drums say more) */
        sn = 1u;
    tg.nx.kind = (uint8_t)(brk_rand(&tg.rnd) % 4u | sn << 2 | (uint32_t)CL[brk_rand(&tg.rnd) % 10u] << 4);
    {                                    /* (TAWA: the SYNTH page drawn: the fine settings near the macros', the LFO on
                                          * half the tracks, slow) */
        uint32_t i;
        for (i = 0; i < TFX_N; i++)
            tg.nx.syn[i] = (int8_t)((int32_t)tf_in(0u, 50u) - 25);
        tg.nx.syn[SY_LDEPTH] = (int8_t)(brk_randf(&tg.rnd) < 0.5f ? 0u : tf_in(20u, 70u));
        tg.nx.syn[SY_LRATE] = (int8_t)((tf_in(2u, 8u) + 6u) % TF_LFO_RATES);
        tg.nx.syn[SY_LDEST] = (int8_t)tf_in(0u, TFD_N - 1u);
        tg.nx.syn[SY_LSHAPE] = (int8_t)tf_in(0u, TFL_N - 1u);
    }
    tg.nx.on = 1u;
    tg.nx.bar = 0u;
    tg.sv.on = 0u;
    tg.pc.on = 0u;                       /* (TAWA: NEW TRACK instead of the PC's waiting) */
}
/* the voices' steps (app.c vo_steps plays them): made safe, put in what plays */
static void vo_seq_sane(vo_seq_t *q)
{
    uint32_t i, k;
    q->n = q->n > VO_STEPS ? VO_STEPS : q->n;
    for (i = 0; i < q->n; i++) {
        vo_step_t *e = &q->s[i];
        int8_t v[TV_SET] = {0};
        e->pos &= 127u;
        e->vc &= 31u;
        memcpy(v, e->lk, sizeof e->lk);
        vo_set_sane(v);
        for (k = 0; k < TV_LOCKS; k++)
            if (e->lk[k] != TV_FREE)
                e->lk[k] = v[k];
    }
}
static void vo_seq_put(const vo_seq_t *q)   /* (0: none) */
{
    static const vo_seq_t NONE;
    if (!q)
        q = &NONE;
    set2.vs.n = 0u;                      /* (the render sees none, then all of them) */
    __asm__ volatile("" ::: "memory");
    memcpy(set2.vs.s, q->s, sizeof q->s);
    __asm__ volatile("" ::: "memory");
    set2.vs.n = q->n;
    vo_rev++;
}
static void tf_hist_push(void)          /* (the track playing, kept for BACK) */
{
    uint32_t h;
    for (h = 3u; h; h--)
        tg.vhist[h] = tg.vhist[h - 1u];
    tg.vhist[0] = set2.vs;
    for (h = 3u; h; h--)                 /* (no memmove on the device) */
        memcpy(tg.hist[h], tg.hist[h - 1u], sizeof tg.hist[0]);
    memcpy(tg.hist[0], set2.tf, sizeof tg.hist[0]);
    for (h = 3u; h; h--)
        memcpy(tg.shist[h], tg.shist[h - 1u], sizeof tg.shist[0]);
    memcpy(tg.shist[0], set2.syn, sizeof tg.shist[0]);
    if (tg.nh < 4u)
        tg.nh++;
}
static void tf_take(void)                /* its patterns, in from the next bar line (its drums forced) */
{
    uint8_t *t = set2.tf;
    tf_hist_push();
    t[TS_SEED0] = (uint8_t)tg.nx.seed;
    t[TS_SEED1] = (uint8_t)(tg.nx.seed >> 8);
    t[TS_TA] = t[TS_TB] = t[TS_TD] = 0u;
    t[TS_ENERGY] = tg.nx.e;
    t[TS_ACID] = tg.nx.a;
    t[TS_BASS] = tg.nx.b;
    t[TS_MUT] = tg.nx.m;
    t[TS_STYLE] = tg.nx.groove;
    t[TS_KIND] = tg.nx.kind;
    t[TS_FLAGS] = (uint8_t)((t[TS_FLAGS] & ~TFF_ACID_OFF) | (tg.nx.acid_off ? TFF_ACID_OFF : 0u));
    memcpy(set2.syn, tg.nx.syn, sizeof set2.syn);
    vo_seq_put(0);                       /* (a new track: no voice on its steps) */
    tf_gen(1);
    tg.nx.on = 2u;
    set_dirty = 1u;
}
static void tf_land(void)                /* on the drop (or stopped): its key */
{
    set2.tf[TS_ROOT] = tg.nx.root;
    tg.nx.on = 0u;
}
static void tf_put(const uint8_t *k, const int8_t *ks, const vo_seq_t *vs, int keep)   /* a track back (BACK, a saved one): all of it but AUTO DROP and LOCK,
                                          * in from the next bar line (keep: the one playing kept for BACK) */
{
    uint8_t *t = set2.tf, au = t[TS_AUTO], lock = t[TS_FLAGS] & TFF_LOCK;
    uint32_t i;
    if (keep)
        tf_hist_push();
    for (i = 1u; i < TS_N; i++)
        if (i != TS_ROOT)
            t[i] = k[i];
    t[TS_AUTO] = au;
    t[TS_FLAGS] = (uint8_t)((t[TS_FLAGS] & ~TFF_LOCK) | lock);
    memcpy(set2.syn, ks, sizeof set2.syn);
    vo_seq_put(vs);
    vo_sync = 1u;                        /* (its voices' first bar: the one it comes in on) */
    tg.nx.root = k[TS_ROOT];
    if (tf_comp_of(t) && !ext_active()) {   /* (a composition: its tempo) */
        set.tempo_x10 = tf_comp_of(t)->bpm10;
        changed();
    }
    tf_gen(1);
    tg.nx.on = 2u;                       /* (its key on the bar line, or at once stopped: tf_poll) */
    set_dirty = 1u;
}
static void tf_recall(const uint8_t *k, const int8_t *ks, const vo_seq_t *vs, int keep)   /* (a saved track, BACK: in on the next bar line,
                                          * all of it together; stopped, at once) */
{
    if (!playing_now()) {
        tf_put(k, ks, vs, keep);
        return;
    }
    memcpy(tg.sv.k, k, sizeof tg.sv.k);
    memcpy(tg.sv.ks, ks, sizeof tg.sv.ks);
    tg.sv.vs = *vs;
    tg.sv.keep = (uint8_t)keep;
    tg.sv.on = 1u;
    tg.nx.on = 0u;
}
/* TAWA: a track from the PC (main.c set_sysex), made safe whatever the file it came from held */
static void tf_sane(uint8_t *k, int8_t *ks)
{
    uint32_t i;
    k[TS_ROOT] %= 12u;
    k[TS_STYLE] %= TFB_N;
    if ((k[TS_SMP] & 15u) > TF_KICKS)
        k[TS_SMP] &= 0xF0u;
    if ((k[TS_SMP] >> 4 & 3u) >= TFM_N)
        k[TS_SMP] &= 0xCFu;
    for (i = 0; i < TFX_N; i++)
        ks[i] = (int8_t)clamp(ks[i], -50, 50);
    ks[SY_LDEPTH] = (int8_t)clamp(ks[SY_LDEPTH], 0, 100);
    ks[SY_LRATE] = (int8_t)((uint8_t)ks[SY_LRATE] % TF_LFO_RATES);
    ks[SY_LDEST] = (int8_t)((uint8_t)ks[SY_LDEST] % TFD_N);
    ks[SY_LSHAPE] = (int8_t)((uint8_t)ks[SY_LSHAPE] % TFL_N);
}
static void tf_pc_go(void)               /* (the PC's track in: as a saved one, with its tempo; what the player switched
                                          * off, ACID or BASS, stays off, what plays stays on; HATS and CLAP are no
                                          * track's: they stay by themselves) */
{
    uint8_t mine = set2.tf[TS_FLAGS] & (TFF_ACID_OFF | TFF_BASS_OFF);
    tg.pc.on = 0u;
    tg.kit.due = tg.kit.pc;              /* (its drums and kick: in with its drums, tf_drums_due) */
    tg.kit.pc = 0u;
    tf_put(tg.pc.k, tg.pc.ks, &tg.pc.vs, 1);
    if (!tg.pc.own)
        set2.tf[TS_FLAGS] = (uint8_t)((set2.tf[TS_FLAGS] & ~(TFF_ACID_OFF | TFF_BASS_OFF)) | mine);
    if (tg.pc.bpm && !ext_active()) {
        set.tempo_x10 = tg.pc.bpm;
        changed();
    }
}
static uint32_t tf_pc_bb(void)          /* (the PC's track's build, bars) */
{
    return DROP_BARS[(tg.pc.db ? tg.pc.db - 1u : set.drop_bars) % 5u];
}
static void tf_pc_build(int exact)       /* (its build, in its own style and length: DROP's own kept; exact: from the next
                                          * bar line, its bars whole; else as a drop by hand) */
{
    uint8_t s = set.drop_style, b = set.drop_bars;
    if (tg.pc.ds)
        set.drop_style = (uint8_t)(tg.pc.ds - 1u);
    if (tg.pc.db)
        set.drop_bars = (uint8_t)(tg.pc.db - 1u);
    build_click(exact ? 0 : tg.pc.db ? 2 : 1);
    set.drop_style = s;
    set.drop_bars = b;
}
static int32_t tf_pc_left(void)          /* (the bar lines before it's in: its own, or its build's drop) */
{
    if (tg.pc.on == 1u)
        return build_p >= 0.0f ? (int32_t)((1.0f - build_p) * (float)build_len / 16.0f + 0.999f)
               : build_wait ? (build_grid ? build_left() : (int32_t)build_bars + 1) : 0;
    return tg.pc.on ? (int16_t)(uint16_t)(tg.pc.at - tg.barn) : 0;
}
static void tf_pc_due(void)              /* (a bar line: the bar its build must start in?) */
{
    int32_t l = tf_pc_left();
    if (tg.pc.on == 3u && l <= (int32_t)tf_pc_bb() + 1) {
        tg.pc.on = 1u;                   /* (a build already on: the PC's on its drop) */
        if (build_p < 0.0f && !build_wait)
            tf_pc_build(1);
    }
}
static void tf_glide(const brk_status_t *st, int bar)   /* (every pass while one is armed; bar: a bar line crossed) */
{
    float pos, s0, p;
    uint32_t i;
    if (tg.pc.on != 2u || !st->playing || st->pat_pos == 0xFFFFu) {   /* (cancelled, landed or stopped) */
        tg.gl.on = 0u;
        return;
    }
    pos = (float)tg.barn + (float)(st->pat_pos % 16u) * (1.0f / 16.0f);
    s0 = (float)tg.barn + (float)(int16_t)(uint16_t)(tg.pc.at - tg.gl.bars - tg.barn);   /* (its start) */
    if (pos < s0)
        return;
    if (tg.gl.on == 1u) {                /* (it starts: from here) */
        tg.gl.on = 2u;
        tg.gl.fe = set2.tf[TS_ENERGY], tg.gl.fa = set2.tf[TS_ACID], tg.gl.fb = set2.tf[TS_BASS], tg.gl.fm = set2.tf[TS_MUT];
        for (i = 0; i < TFX_N; i++)
            tg.gl.fs[i] = set2.syn[i];
        tg.gl.fs[TFX_N] = set2.syn[SY_LDEPTH];
        set_dirty = 1u;
    }
    p = brk_clampf((pos - s0) / (float)(tg.gl.bars > 1u ? tg.gl.bars - 1u : 1u), 0.0f, 1.0f);   /* (its own at the last
                                          * bar's start: then it is in, tf_pc_due) */
#define TF_LERP(a, b) ((float)(a) + ((float)(b) - (float)(a)) * p + 0.5f)
    set2.tf[TS_ACID] = (uint8_t)TF_LERP(tg.gl.fa, tg.pc.k[TS_ACID]);
    set2.tf[TS_BASS] = (uint8_t)TF_LERP(tg.gl.fb, tg.pc.k[TS_BASS]);
    set2.tf[TS_MUT] = (uint8_t)TF_LERP(tg.gl.fm, tg.pc.k[TS_MUT]);
    for (i = 0; i < TFX_N; i++)
        set2.syn[i] = (int8_t)((int32_t)TF_LERP(tg.gl.fs[i] + 50, tg.pc.ks[i] + 50) - 50);
    set2.syn[SY_LDEPTH] = (int8_t)TF_LERP(tg.gl.fs[TFX_N], tg.pc.ks[SY_LDEPTH]);
    if (bar) {                           /* (the energy changes the patterns: a step a bar line) */
        uint8_t e = (uint8_t)TF_LERP(tg.gl.fe, tg.pc.k[TS_ENERGY]);
        if (e != set2.tf[TS_ENERGY]) {
            set2.tf[TS_ENERGY] = e;
            tg.gen_due = 1u;
            tg.gen_t = plat_ms() - 1000u;
        }
    }
#undef TF_LERP
}
static int tf_pc_shows(void)             /* (its name in HOME's info line: while its seed plays) */
{
    return tg.pc.name[0] && !tg.pc.on && set2.tf[TS_SEED0] == (uint8_t)tg.pc.seed &&
           set2.tf[TS_SEED1] == (uint8_t)(tg.pc.seed >> 8);
}

static void tf_fav_click(uint32_t i)      /* (a click, no double: a kept track played, else the one playing kept) */
{
    uint8_t *f = set2.fav[i % 15u];
    if (f[TS_TAG] == TF_FAV) {
        tf_recall(f, set2.sfav[i % 15u], &set2.svs[i % 15u], 1);
        app_say("SAVED TRACK", tf_comp_of(f) ? tf_comp_of(f)->name : TF_KEY_NAME[f[TS_ROOT] % 12u]);
        return;
    }
    memcpy(f, set2.tf, 16u);
    memcpy(set2.sfav[i % 15u], set2.syn, sizeof set2.syn);
    set2.svs[i % 15u] = set2.vs;
    f[TS_TAG] = TF_FAV;
    tg.fav_dirty = 1u;
    set_dirty = 1u;
    app_say("TRACK SAVED", "ON THIS KEY");
}
static void tf_fav_key(uint32_t i, int down)   /* GENERATOR: white keys 1-15 the saved tracks (a click: play it, or
                                          * keep the one playing on an empty key; held 2 s: the one playing over it;
                                          * a double click: deleted), 16 BACK */
{
    uint32_t now = plat_ms();
    if (i >= 15u) {
        if (down && tg.nh) {
            uint8_t k[16];
            int8_t ks[SY_N];
            vo_seq_t vs = tg.vhist[0];
            uint32_t h;
            memcpy(k, tg.hist[0], sizeof k);
            memcpy(ks, tg.shist[0], sizeof ks);
            for (h = 0; h < 3u; h++) {
                tg.vhist[h] = tg.vhist[h + 1u];
                memcpy(tg.hist[h], tg.hist[h + 1u], sizeof tg.hist[0]);
                memcpy(tg.shist[h], tg.shist[h + 1u], sizeof tg.shist[0]);
            }
            tg.nh--;
            tf_recall(k, ks, &vs, 0);
            app_say("BACK", "THE TRACK BEFORE");
        } else if (down)
            app_say("BACK", "NOTHING BEFORE");
        return;
    }
    if (down) {
        if (tg.tap_k == i + 1u && now - tg.tap_t < 350u) {   /* (the second click: deleted) */
            tg.tap_k = 0u;
            tg.fav_skip = (uint8_t)(i + 1u);
            if (set2.fav[i][TS_TAG] == TF_FAV) {
                set2.fav[i][TS_TAG] = 0u;
                tg.fav_dirty = 1u;
                set_dirty = 1u;
            }
            app_say("TRACK DELETED", "KEY FREE");
            return;
        }
        if (tg.tap_k) {                  /* (another key's click waiting: now) */
            tf_fav_click(tg.tap_k - 1u);
            tg.tap_k = 0u;
        }
        tg.fav_k = (uint8_t)(i + 1u);
        tg.fav_t = now;
        tg.fav_done = 0u;
        return;
    }
    if (tg.fav_skip == i + 1u) {
        tg.fav_skip = 0u;
        return;
    }
    if (tg.fav_k != i + 1u)
        return;
    tg.fav_k = 0u;
    if (!tg.fav_done) {                  /* (a click: once it's sure no second one comes, tf_poll) */
        tg.tap_k = (uint8_t)(i + 1u);
        tg.tap_t = now;
    }
}
static void tf_fav_poll(uint32_t now)    /* (the 2 s hold, the click let wait) */
{
    if (tg.fav_k && !tg.fav_done && now - tg.fav_t >= 2000u) {
        uint8_t *f = set2.fav[(tg.fav_k - 1u) % 15u];
        memcpy(f, set2.tf, 16u);
        memcpy(set2.sfav[(tg.fav_k - 1u) % 15u], set2.syn, sizeof set2.syn);
        set2.svs[(tg.fav_k - 1u) % 15u] = set2.vs;
        f[TS_TAG] = TF_FAV;
        tg.fav_done = 1u;
        tg.fav_dirty = 1u;
        set_dirty = 1u;
        app_say("TRACK REPLACED", "THE ONE PLAYING");
    }
    if (tg.tap_k && now - tg.tap_t >= 350u) {
        tf_fav_click(tg.tap_k - 1u);
        tg.tap_k = 0u;
    }
}

/* a build begins (drop_start_k): AUTO's style from what plays, the roll's density and the silence before the drop from
 * its energy, the riser's note its key (the next track's, when it waits for this drop) */
static void tf_build(void)
{
    uint32_t e = set2.tf[TS_ENERGY], root = (tg.pc.on == 1u || tg.pc.on == 3u ? tg.pc.k[TS_ROOT] : set2.tf[TS_ROOT]) % 12u;
    int acid = !(set2.tf[TS_FLAGS] & TFF_ACID_OFF);
    b_dens = e < 40u ? 0u : e < 70u ? 1u : 2u;
    if (b_style == DS_AUTO)
        b_style = acid ? DS_ACID : b_dens == 2u ? DS_ROLL : DS_FILTER;
    else if (b_style == DS_ACID && !acid)   /* (switched off: it stays off) */
        b_style = DS_ROLL;
    if (!b_gap)                          /* (GAP on AUTO) */
        b_gap = b_style == DS_SILENCE ? (uint8_t)(12u - 4u * b_dens) : b_style == DS_TAPE ? 0u : (uint8_t)(4u >> b_dens);
    b_tone = 1760.0f * brk_exp2f((float)root * (1.0f / 12.0f)) / (float)BRK_SR;
}
/* the sound to the engine, every pass: the knobs, the switches, the tweaks held; the acid's filter drifting slowly
 * over 32 bars by the mutation (the small things that move), the bass out while a build rises */
static void tf_push(const brk_status_t *st, int line)   /* line: for the bar line at hand, past the build */
{
    int bu = build_p >= 0.0f && !(line && drop_soon);
    tf_sound_t s = {0};
    uint32_t f = set2.tf[TS_FLAGS];
    float ph = st->playing && st->pat_pos != 0xFFFFu ? (float)(st->pat_pos % 512u) * (1.0f / 512.0f) : 0.0f;
    s.energy = tf_pct(TS_ENERGY);
    s.acid = brk_clampf(tf_pct(TS_ACID) + 0.22f * tf_pct(TS_MUT) * brk_sin_turns(ph), 0.0f, 1.0f);
    s.bass = tf_pct(TS_BASS);
    s.level[TF_BASS] = 1.0f;
    s.level[TF_ACID] = 1.0f;
    s.root = (int8_t)(set2.tf[TS_ROOT] % 12u);
    s.mute = (uint8_t)((f & TFF_ACID_OFF ? 1u << TF_ACID : 0u) |
                       (f & TFF_BASS_OFF || tg.held >> TW_BREAK & 1u || (bu && (b_style == DS_ROLL || b_style == DS_ACID)) ? 1u << TF_BASS : 0u));
    s.hold = (uint8_t)((tg.held >> TW_OCT & 1u ? TF_HOLD_OCT : 0u) | (tg.held >> TW_SQUELCH & 1u ? TF_HOLD_SQUELCH : 0u) |
                       (tg.held >> TW_SLIDE & 1u ? TF_HOLD_SLIDE : 0u));
    s.rsv = 0u;
    {                                    /* (TAWA: the SYNTH page) */
        uint32_t i;
        for (i = 0; i < TFX_N; i++)
            s.syn[i] = set2.syn[i];
        s.lrate = (uint8_t)(((uint32_t)(uint8_t)set2.syn[SY_LRATE] + 4u) % TF_LFO_RATES);
        s.ldepth = (uint8_t)(set2.syn[SY_LDEPTH] < 0 ? 0 : set2.syn[SY_LDEPTH]);
        s.ldest = (uint8_t)((uint8_t)set2.syn[SY_LDEST] % TFD_N);
        s.lshape = (uint8_t)((uint8_t)set2.syn[SY_LSHAPE] % TFL_N);
    }
    s.bend = 0.0f;
    if (bu && build_len && b_style != DS_SILENCE && b_style != DS_TAPE) {   /* (a build: the acid playing opens on its
                                          * own riff; ACID: wide, then bent up, an octave at the drop) */
        float p = build_p;
        s.acid += (1.0f - s.acid) * p * (b_style == DS_ACID ? 1.0f : 0.5f);
        if (b_style == DS_ACID && p > 0.5f)
            s.bend = 48.0f * (p - 0.5f) * (p - 0.5f);
    }
    {
        const tf_comp_t *c = tf_comp_of(set2.tf);
        uint32_t i;
        for (i = 0; i < 4u; i++)
            s.prog[i] = (int8_t)(c && !set2.tf[TS_TB] ? c->prog[i] : 0);
    }
    {                                    /* the sounds (TS_SMP: the sampled kick + 1 in bits 0-3, 0 the synth's; the
                                          * bass's oscillator in 4-5, the acid's in 6-7); a kick with a key repitched to
                                          * the track's, -6..+5 */
        uint32_t k = set2.tf[TS_SMP] & 15u, ks = k | (uint32_t)s.root << 4;
        const tf_sample_t *y;
        s.bmodel = (uint8_t)((set2.tf[TS_SMP] >> 4 & 3u) % TFM_N);
        s.amodel = (uint8_t)(set2.tf[TS_SMP] >> 6);
        if (ks != tg.ks_seen) {
            tg.ks_seen = ks;
            y = k && k <= TF_KICKS ? &TF_SMP[k - 1u] : 0;
            if (y)
                kick_set_sample(y->pcm, y->len, y->key < 0 ? 1.0f : brk_exp2f(
                    (float)(((int32_t)s.root - y->key + 18) % 12 - 6) * (1.0f / 12.0f)));
            else
                kick_set_sample(0, 0u, 1.0f);
        }
    }
    kvar_every = set2.tf[TS_FLAGS] & TFF_LOCK ? 0u : KVAR_BARS[set2.kvar & 3u];   /* (TAWA: KICK VAR; LOCK: none by itself) */
    kvar_seed = (uint16_t)tf_seed();
    kvar_drv = brk_clampf(tf_pct(TS_ENERGY) * 1.25f, 0.0f, 1.0f);   /* (a quieter track's, softer) */
    if (line)
        tf_set_next(&s);
    else
        tf_set(&s);
}

/* the kicks (SEL + PRESETS, SEQ's K2 on the kick lane): OUT's PRESET round (ui/kick.c: the four sampled ones, 909,
 * 909 DRIVE) */
static void tf_kick_turn(int32_t d)
{
    uint32_t s;
    kick_pre_go(kpre_at(kpre_pos(ui.kpreset) + (d > 0 ? 1u : KPRE_N - 1u)));
    s = set2.tf[TS_SMP] & 15u;
    app_say("KICK", s && s <= TF_KICKS ? TF_SMP[s - 1u].name : KICK_PRESET_NAME[ui.kpreset % KICK_PRESETS]);
    ui.redraw |= RG_BLOCKS | RG_FOOT;
}
/* the bass's sound (GENERATOR's ALGORITHM) and the acid's (SEL + ALGORITHM on HOME): their oscillators */
static const char *const TF_BSND_NAME[TFM_N] = {"SYNTH", "REESE", "FM BASS"};
static const char *const TF_ASND_NAME[TFA_N] = {"303", "RAVE FOLD", "FM LEAD", "SUPERSAW"};
static void tf_bsnd_turn(int32_t d)
{
    const char *const *N = TF_BSND_NAME;
    uint32_t b = (set2.tf[TS_SMP] >> 4 & 3u) % TFM_N;
    b = (b + (d > 0 ? 1u : TFM_N - 1u)) % TFM_N;
    set2.tf[TS_SMP] = (uint8_t)((set2.tf[TS_SMP] & 0xCFu) | b << 4);
    app_say("BASS SOUND", N[b]);
    set_dirty = 1u;
}
static void tf_asnd_turn(int32_t d)
{
    const char *const *N = TF_ASND_NAME;
    uint32_t a = set2.tf[TS_SMP] >> 6;
    a = (a + (d > 0 ? 1u : TFA_N - 1u)) % TFA_N;
    set2.tf[TS_SMP] = (uint8_t)((set2.tf[TS_SMP] & 0x3Fu) | a << 6);
    app_say("ACID SOUND", N[a]);
    set_dirty = 1u;
}

/* boot (app_init, after the settings): untagged (a new FM-1, an older save) the defaults; the music of the seed */
static void tf_boot(void)
{
    uint32_t c, i;
    if (set2.tf[TS_TAG] != TFS_TAG)
        tf_defaults();
    for (c = 0; c < TF_NCOMP; c++)      /* (a composition not given yet: on the last free key of GENERATOR's, once) */
        if (!(set2.gift >> c & 1u))
            for (i = 15u; i--;)
                if (set2.fav[i][TS_TAG] != TF_FAV) {
                    tf_comp_fav(set2.fav[i], c);
                    memset(set2.sfav[i], 0, sizeof set2.sfav[i]);
                    set2.svs[i].n = 0u;
                    set2.gift |= (uint8_t)(1u << c);
                    tg.fav_dirty = 1u;
                    break;
                }
    tg.rnd = tf_seed() * 2654435761u + 1u;
    tg.bar = ~0u;
    tg.drop_seen = drop_n;
    tf_gen(0);
    tg.drums_due = 0u;
    tg.pat_seen = set.pattern;
    if (set2.tf[TS_AUTO] % 5u == TF_PARTY)
        tf_pick();                       /* (PARTY: a new track at power on, in at once: stopped) */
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
    if (!(set2.gift & 0x80u)) {          /* (once: AUTO DROP on 64 BARS, the old start's: off) */
        if (set2.tf[TS_AUTO] == 2u)
            set2.tf[TS_AUTO] = 0u;
        set2.gift |= 0x80u;
        tg.fav_dirty = 1u;
    }
    tg.ok = 1u;
}

/* the bar line (or, drop, the drop) is a 16th away: what waits for it, whole, the engine turning the sound and the
 * patterns on the line itself (tf_set_next); 1: something came in */
static int tf_line(int drop)
{
    int in = 0;
    if (tg.pc.on && (tg.pc.on == 1u ? drop : tg.pc.on == 2u && tf_pc_left() <= 1)) {
        tf_pc_go();
        in = 1;
    } else if (tg.sv.on) {
        tg.sv.on = 0u;
        tf_put(tg.sv.k, tg.sv.ks, &tg.sv.vs, tg.sv.keep);
        in = 1;
    } else if (tg.nx.on == 1u && (drop || tg.nx.bar)) {
        tf_take();
        in = 1;
    }
    if (tg.nx.on == 2u)
        tf_land();
    if (tg.drums_due && !tg.fill && !(drop && drop_to != set.pattern % NPAT))
        tf_drums_due();
    return in;
}
/* the main loop's pass (app_frame): the music's life on the bars: a variation every 8 bars, prepared in the 8th so the
 * engine takes it on the bar line; what waits for a bar line or the drop, in with it; the autopilot's drop every AUTO
 * bars. The drop itself changes nothing: the same music comes back */
static void tf_poll(void)
{
    brk_status_t st;
    uint32_t now = plat_ms(), bar;
    uint8_t dn = drop_n, soon = drop_soon;   /* (before the clock: a drop seen is in it) */
    if (!tg.ok)
        return;
    brk_status(&st);
    if (tg.held >> TW_DROP & 1u && now - tg.drop_t > 350u && (build_wait || build_p >= 0.0f))
        build_hold = 1u;                 /* (DROP's key held, no tap: no drop till it is let go) */
    if (!st.playing || dn != tg.drop_seen || (!soon && st.pat_pos / 16u != tg.bar))
        tg.edge = 0u;                    /* (the line crossed) */
    if (tg.edge != 2u)
        tf_push(&st, 0);
    tf_fav_poll(now);
    if (tg.gen_due && now - tg.gen_t > 350u) {   /* (a knob turned: the music again once it rests) */
        tg.gen_due = 0u;
        tf_gen(0);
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
        if (tg.pc.on)                    /* (stopped: no DROP to wait for) */
            tf_pc_go();
        tg.barn = 0u;
        tg.gl.on = 0u;
        build_hold = 0u;
        if (tg.fav_dirty) {              /* (a saved track to the store: stopped, no audio to stall) */
            tg.fav_dirty = 0u;
            klab_save();
        }
        if (tg.sv.on) {
            tg.sv.on = 0u;
            tf_put(tg.sv.k, tg.sv.ks, &tg.sv.vs, tg.sv.keep);
        }
        if (tg.nx.on) {                  /* (stopped: the next track at once) */
            if (tg.nx.on == 1u)
                tf_take();
            tf_land();
        }
        if (tg.drums_due && !tg.fill)
            tf_drums_due();
        tg.bar = ~0u;
        tg.drop_seen = dn;
        return;
    }
    if (dn != tg.drop_seen) {            /* the drop: the pattern from its first step, a bar line even from its first bar */
        tg.drop_seen = dn;
        if (tg.edge != 2u)               /* (not in with it, the main loop late: from the next bar line) */
            tf_line(1);
        tg.late = 1u;
        if (tg.bar == st.pat_pos / 16u)
            tg.bar = ~1u;
    } else if (!tg.edge && (soon || (st.pat_pos % 16u == 15u && st.phase >= 0.25f && st.pat_pos != 0xFFFFu))) {
        tg.edge = tf_line(soon) || soon ? 2u : 1u;
        if (tg.edge == 2u)
            tf_push(&st, 1);
        if (soon)                        /* (its drums from the drop's first step) */
            drums_next_out();
    } else if (tg.edge == 2u)            /* (a tweak held or let go meanwhile) */
        tf_push(&st, 1);
    if (tg.late && ui.drop_seen == drop_n) {   /* (dropped into another pattern: the drums into that one) */
        tg.late = 0u;
        if (tg.drums_due && !tg.fill)
            tf_drums_due();
    }
    if (st.pat_pos == 0xFFFFu)
        return;
    bar = st.pat_pos / 16u;
    if (tg.gl.on && bar == tg.bar)
        tf_glide(&st, 0);
    if (bar == tg.bar)
        return;
    if (tg.bar != ~0u)
        tg.barn++;
    tg.bar = bar;
    if (tg.gl.on)
        tf_glide(&st, 1);
    if (tg.drums_due && !tg.fill && ui.drop_seen == drop_n)   /* (not in with the line, the main loop late) */
        tf_drums_due();
    if (tg.pc.on == 3u)
        tf_pc_due();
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
        uint32_t n = TF_AUTO_BARS[set2.tf[TS_AUTO] % 5u], bb = DROP_BARS[set.drop_bars % 5u];
        if (n && bb < n && bar % n == n - bb - 1u && build_p < 0.0f && !build_wait && !tg.pc.on) {   /* (TAWA: the PC's
                                          * set leads) */
            if (set2.tf[TS_AUTO] % 5u == TF_PARTY && !(set2.tf[TS_FLAGS] & TFF_LOCK) && !tg.nx.on && !(++tg.autos & 1u))
                tf_pick();               /* (PARTY: every other drop a new track) */
            build_click(0);
        }
    }
}

/* ------------------------------------------------------------------------------------- the voices --- */
static uint8_t vo_sel, vo_keys;          /* (the one K1-K4 set: the last played; the white keys holding one) */
static void vo_name(uint32_t v, char *t, uint32_t room)   /* (its name, room bytes at most with its 0) */
{
    const vo_ent_t *e = vo_ent(v);
    uint32_t k = 0u;
    for (; e && k < sizeof e->name && k + 1u < room && e->name[k] >= ' ' && e->name[k] <= 'z'; k++)
        t[k] = e->name[k];
    t[k] = 0;
}
/* REC, playing: voice v's key writes its step where it plays (NOW: the nearest one; else the beat's or the bar's it waits
 * for), instead of another there */
static void vo_rec(uint32_t v)
{
    brk_status_t st;
    uint32_t w = (uint32_t)set2.vo[v][TV_MODE] >> 2 & 3u, pos = vo_pos, i;
    char t[20] = "BAR ", n[8];
    vo_step_t e = {0, (uint8_t)v, {TV_FREE, TV_FREE, TV_FREE, TV_FREE}};
    brk_status(&st);
    pos = w == TV_BAR ? (pos & ~15u) + 16u : w == TV_BEAT ? (pos & ~3u) + 4u : pos + (st.phase >= 0.5f);
    e.pos = (uint8_t)(pos &= 127u);
    for (i = 0; i < set2.vs.n && set2.vs.s[i].pos != pos; i++)
        ;
    if (i >= VO_STEPS) {
        app_say("REC", "24 STEPS: ALL USED");
        return;
    }
    if (w == TV_NOW && pos != vo_pos)
        vo_skip = (uint8_t)(pos + 1u);
    set2.vs.s[i] = e;
    __asm__ volatile("" ::: "memory");
    if (i == set2.vs.n)
        set2.vs.n = (uint8_t)(i + 1u);
    vo_rev++;
    set_dirty = 1u;
    int_text((int32_t)(pos / 16u) + 1, n);
    text_cat(t, n);
    text_cat(t, " STEP ");
    int_text((int32_t)(pos & 15u) + 1, n);
    text_cat(t, n);
    app_say("REC", t);
}
static void vo_value(int i, char *t)     /* (the knob's value as the foot shows it) */
{
    int32_t v = set2.vo[vo_sel][i & 3];
    t[0] = 0;
    if ((i & 3) == TV_FLT) {
        if (!v)
            text_cat(t, "OFF");
        else {
            text_cat(t, v > 0 ? "HP " : "LP ");
            v = (int32_t)tv_flt_hz(v);
            int_text(v < 1000 ? v / 10 * 10 : v / 100 * 100, t + 3);
        }
    } else {
        if (i == TV_TUNE && v > 0)
            text_cat(t, "+");
        int_text(v, t + (i == TV_TUNE && v > 0));
        text_cat(t, i == TV_TUNE ? " ST" : "%");
    }
}
static float vo_norm(int i)
{
    float v = (float)set2.vo[vo_sel][i & 3];
    return i == TV_TUNE ? 0.5f + v * (1.0f / 24.0f) : i == TV_FLT ? 0.5f + v * 0.01f : v * 0.01f;
}
static void vo_turn(int i, int32_t d)    /* VOICE's K1-K4: the chosen voice's TUNE, FILTER, ECHO, LEVEL */
{
    static const char *const N[4] = {"TUNE", "FILTER", "ECHO", "LEVEL"};
    int8_t *s = set2.vo[vo_sel];
    char t[16];
    s[i & 3] = (int8_t)clamp((int32_t)s[i & 3] + d * (i >= TV_ECHO ? 2 : 1), -100, 100);
    vo_set_sane(s);
    vo_value(i, t);
    app_say(N[i & 3], t);
    vo_rev++;
    set_dirty = 1u;
    foot_dirty = 1u;
}
static void vo_wipe(void)                /* (VOICE, SEL + REC: the chosen one's steps gone) */
{
    vo_seq_t q = {0};
    uint32_t i;
    for (i = 0; i < set2.vs.n && i < VO_STEPS; i++)
        if ((set2.vs.s[i].vc & 7u) != vo_sel)
            q.s[q.n++] = set2.vs.s[i];
    vo_seq_put(&q);
    set_dirty = 1u;
    app_say("CLEAR", "THIS VOICE'S STEPS");
}
static void vo_key(uint32_t v, int down)
{
    char t[20];
    v %= TV_N;
    if (!down) {
        if (vo_down == v + 1u)
            vo_down = 0u;
        return;
    }
    vo_sel = v;
    ui.redraw |= RG_BLOCKS | RG_FOOT;
    vo_name(v, t, sizeof t);
    if (!(vo_has >> v & 1u)) {
        app_say("VOICE", "EMPTY: TAWA SETS, VOIX");
        return;
    }
    app_say("VOICE", t);
    vo_down = (uint8_t)(v + 1u);
    vo_ask = (uint8_t)(v + 1u);
    if (ui.rec && playing_now())
        vo_rec(v);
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
    uint32_t now = plat_ms();
    i %= TW_N;
    if (ui.page == PG_GEN && (down || !(tg.held >> i & 1u))) {   /* (a tweak held from PERFORM: let go as one) */
        tf_fav_key(i, down);
        return;
    }
    if (!down) {                         /* (the held ones let go) */
        if (i == TW_KVAR)
            kvar_hold = 0u;
        if (i == TW_FILL && tg.fill) {   /* (the snare and hats back as they were) */
            pat_t *p = &pats.p[(tg.fpat - 1u) % NPAT];
            uint32_t b;
            for (b = 0; b < 4u; b++) {
                drum_bar_set(p, DR_SNARE, b, tg.fsn[b]);
                drum_bar_set(p, DR_HAT, b, tg.fhat[b]);
            }
            pat_lanes_out();
            tg.dhash = tg.fhash;
            tg.fill = 0u;
        }
        if (i == TW_BREAK && kick_hold && !tg.kh_was) {
            kick_hold = 0u;
            kil_back_flt();              /* (the kicks back, as KIL's: KICK SWITCH's filter) */
        }
        if (i == TW_DROP && build_hold) {   /* (held on: the drop at the next bar line) */
            build_hold = 0u;
            if (build_p >= 0.0f)
                build_click(1);
        }
        tg.held &= (uint16_t)~(1u << i);
        return;
    }
    switch (i) {
    case TW_NEW:                         /* a new track: in from the next bar line (no drop: DROP is yours); stopped, at
                                          * once */
        tf_pick();
        tg.nx.bar = build_p < 0.0f && !build_wait;   /* (a build on: on its drop) */
        app_say("NEW TRACK", tg.nx.acid_off ? "NO ACID" : "ACID");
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
    case TW_FILL:                        /* held: a snare roll on every off-16th, the hats rolling (open ones stay) */
        if (!tg.fill) {
            pat_t *p = &pats.p[set.pattern % NPAT];
            uint32_t b;
            tg.fpat = (uint8_t)(set.pattern % NPAT + 1u);
            tg.fhash = tg.dhash;
            for (b = 0; b < 4u; b++) {
                tg.fsn[b] = drum_bar(p, DR_SNARE, b);
                tg.fhat[b] = drum_bar(p, DR_HAT, b);
                drum_bar_set(p, DR_SNARE, b, b == 3u ? 0xFAAAu : 0xAAAAu);
                drum_bar_set(p, DR_HAT, b, tg.fhat[b] | 0xBBBBu);
            }
            pat_lanes_out();
            tg.fill = 1u;
        }
        app_say("FILL", "HOLD");
        break;
    case TW_KVAR:                        /* tapped: this bar's kick varied; held: every other bar's (kvar_at), K4 or not */
        kvar_hold = 1u;
        kvar_tap = playing_now() != 0;   /* (stopped: nothing left waiting for the next PLAY) */
        app_say("KICK VAR", "THIS BAR");
        break;
    case TW_BREAK:
        tg.kh_was = kick_hold;
        kick_hold = 1u;
        app_say("BREAKDOWN", "HOLD: THE KICK AND BASS OUT");
        break;
    case TW_DROP:
        if (build_p < 0.0f && !build_wait) {   /* (held: the build goes on, tf_poll) */
            tg.drop_t = now | 1u;
            tg.held |= 1u << TW_DROP;
        }
        build_click(1);
        break;
    default:
        app_say(TW_NAME[i], "HOLD");
        break;
    }
    if (i == TW_OCT || i == TW_SQUELCH || i == TW_SLIDE || i == TW_FILL || i == TW_KVAR || i == TW_BREAK)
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
    if (ui.page == PG_GEN) {             /* (GENERATOR: the saved tracks, BACK when there's one before) */
        uint32_t i, m = tg.nh ? 1u << 15 : 0u;
        for (i = 0; i < 15u; i++)
            if (set2.fav[i][TS_TAG] == TF_FAV)
                m |= 1u << i;
        return m;
    }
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
/* HOME › VOICE: the eight (a box: its number, its name, the bars of the eight its steps are in), the chosen one's
 * waveform, played as far as it is lit */
static void draw_voice(void)
{
    uint32_t i, k, on = tv_playing();
    const vo_ent_t *e = vo_ent(vo_sel);
    char t[40], n[8];
    cv_begin(240, 52, C_BLACK);
    for (i = 0; i < TV_N; i++) {
        int32_t x = 3 + 59 * (int32_t)(i & 3u), y = 2 + 25 * (int32_t)(i >> 2);
        int sel = i == vo_sel;
        uint16_t ink = sel ? ART_PAL[A_BLOOD1] : C_WHITE;
        cv_rect(x, y, 57, 23, sel ? C_HI : C_BLOCK);
        cv_frame(x, y, 57, 23, (on & 255u) == i + 1u ? C_WHITE : sel ? C_HI : C_LINE);
        n[0] = (char)('1' + i);
        n[1] = 0;
        cv_text(x + 3, y, &FONT_XS, n, sel ? ink : C_HI);
        vo_name(i, t, 25u);
        for (k = 0; t[k]; k++)
            ;
        while (k && text_w(&FONT_T, t) > 52) {   /* (as many of its name's words as fit, or of its letters) */
            uint32_t j = k - 1u;
            while (j && t[j] != ' ')
                j--;
            t[k = j ? j : k - 1u] = 0;
        }
        cv_text(x + 3, y + 11, &FONT_T, t[0] ? t : "-", t[0] ? ink : C_GRAY);
        for (k = 0; k < set2.vs.n && k < VO_STEPS; k++)
            if ((set2.vs.s[k].vc & 7u) == i)
                cv_rect(x + 21 + 4 * (set2.vs.s[k].pos >> 4), y + 4, 3, 4, sel ? ink : C_HI);
    }
    cv_blit(0, 88u);
    cv_begin(240, 52, C_BLACK);
    if (!e) {
        cv_text(4, 1, &FONT_T, vo_has ? "NO VOICE ON THIS KEY" : "NO VOICE YET", C_HI);
        cv_text(4, 18, &FONT_T, "TAWA SETS ON THE COMPUTER, PAGE VOIX", C_GRAY);
        cv_blit(0, 140u);
        return;
    }
    n[0] = (char)('1' + vo_sel);
    n[1] = 0;
    t[0] = 0;
    text_cat(t, n);
    text_cat(t, " ");
    vo_name(vo_sel, t + 2, 25u);
    cv_text(4, 1, &FONT_T, t, C_HI);
    t[0] = 0;
    tenths_text(e->len / (e->rate / 10u), t);
    text_cat(t, " S");
    cv_text(237 - text_w(&FONT_T, t), 1, &FONT_T, t, C_WHITE);
    k = (on & 255u) == vo_sel + 1u ? (on >> 8) * VO_COLS / 255u : 0u;
    for (i = 0; i < VO_COLS; i++) {
        int32_t h = e->pk[i / 2u] >> 4u * (i & 1u) & 15u;
        cv_rect(4 + (int32_t)i, 33 - h, 1, 1 + 2 * h, i < k ? C_HI : C_AMB);
    }
    if (k)
        cv_rect(4 + (int32_t)k, 15, 1, 36, C_WHITE);
    cv_blit(0, 140u);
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
        set2.kvar = (uint8_t)clamp((int32_t)(set2.kvar & 3u) + (d > 0 ? 1 : -1), 0, 3);
        app_say("KICK VAR", KVAR_NAME[set2.kvar & 3u]);
    }
    set_dirty = 1u;
    foot_dirty = 1u;
}
static void tf_auto_turn(int32_t d)      /* SONG › DROP's K3: AUTO DROP */
{
    set2.tf[TS_AUTO] = (uint8_t)clamp((int32_t)(set2.tf[TS_AUTO] % 5u) + (d > 0 ? 1 : -1), 0, 4);
    set_dirty = 1u;
}
static const char *tf_auto_text(void) { return TF_AUTO_NAME[set2.tf[TS_AUTO] % 5u]; }
static void tf_style_turn(int32_t d)     /* HOME's ALGORITHM: the bass's groove, AUTO (by the energy) or one of four */
{
    set2.tf[TS_STYLE] = (uint8_t)((set2.tf[TS_STYLE] % TFB_N + TFB_N + (uint32_t)(d > 0 ? 1 : TFB_N - 1)) % TFB_N);
    app_say("BASS GROOVE", TFB_NAME[set2.tf[TS_STYLE] % TFB_N]);
    tg.gen_due = 1u;
    tg.gen_t = plat_ms();
    set_dirty = 1u;
}
static void tf_value(int pg_gen, int i, char *t)   /* the knob's value as the foot shows it */
{
    t[0] = 0;
    if (pg_gen && i == 2)
        text_cat(t, TF_KEY_NAME[set2.tf[TS_ROOT] % 12u]);
    else if (pg_gen && i == 3)
        text_cat(t, KVAR_NAME[set2.kvar & 3u]);
    else
        pct_text(tf_pct(pg_gen ? (i == 0 ? TS_MUT : TS_BASS) : (i == 0 ? TS_ENERGY : TS_ACID)), t);
}
/* TAWA: HOME › SYNTH, the bass and the acid sculpted under the macros: ACID (CUTOFF, RESO, ENV MOD, DECAY), BASS
 * (CUTOFF, PUNCH, DECAY, DRIVE), MOD (an LFO on the clock: RATE, DEPTH, DEST, SHAPE); ALGORITHM the part. NEW TRACK
 * draws them, a saved track keeps them */
static const char *const SYN_TAB[3] = {"ACID", "BASS", "MOD"};
static const char *const SYN_KN[3][4] = {{"CUTOFF", "RESO", "ENV MOD", "DECAY"}, {"CUTOFF", "PUNCH", "DECAY", "DRIVE"},
                                         {"RATE", "DEPTH", "DEST", "SHAPE"}};
static const char *const LFO_RATE_NAME[TF_LFO_RATES] = {"1/16", "1/8", "1/4", "1/2", "1 BAR", "2 BARS", "4 BARS",
                                                        "8 BARS", "16 BARS", "32 BARS"};
static const char *const LFO_DEST_NAME[TFD_N] = {"ACID CUT", "ACID RESO", "ACID ENV", "BASS CUT"};
static const char *const LFO_SHAPE_NAME[TFL_N] = {"SINE", "TRIANGLE", "SAW UP", "SAW DOWN", "SQUARE", "RANDOM"};
static uint32_t syn_idx(int i) { return (ui.stab % 3u == 2u ? (uint32_t)SY_LRATE : ui.stab % 3u * 4u) + (uint32_t)(i & 3); }
static uint32_t syn_rate(void) { return ((uint32_t)(uint8_t)set2.syn[SY_LRATE] + 4u) % TF_LFO_RATES; }
static void syn_value(int i, char *t)
{
    uint32_t k = syn_idx(i);
    int32_t v = set2.syn[k];
    t[0] = 0;
    if (k == SY_LRATE)
        text_cat(t, LFO_RATE_NAME[syn_rate()]);
    else if (k == SY_LDEST)
        text_cat(t, LFO_DEST_NAME[(uint8_t)v % TFD_N]);
    else if (k == SY_LSHAPE)
        text_cat(t, LFO_SHAPE_NAME[(uint8_t)v % TFL_N]);
    else if (k == SY_LDEPTH) {
        if (v <= 0)
            text_cat(t, "OFF");
        else {
            int_text(v, t);
            text_cat(t, "%");
        }
    } else {
        if (v > 0)
            text_cat(t, "+");
        int_text(v, t + (v > 0));
    }
}
static float syn_norm(int i)             /* (the offsets from the middle; DEPTH from 0; the rest none) */
{
    uint32_t k = syn_idx(i);
    if (k < TFX_N)
        return 0.5f + (float)set2.syn[k] * 0.01f;
    return k == SY_LDEPTH ? (float)(set2.syn[k] < 0 ? 0 : set2.syn[k]) * 0.01f : -1.0f;
}
static void syn_turn(int i, int32_t d)
{
    uint32_t k = syn_idx(i);
    int8_t *v = &set2.syn[k];
    char t[16];
    if (k == SY_LRATE)
        *v = (int8_t)(((uint32_t)clamp((int32_t)syn_rate() + (d > 0 ? 1 : -1), 0, TF_LFO_RATES - 1) + 6u) %
                      TF_LFO_RATES);
    else if (k == SY_LDEST)
        *v = (int8_t)(((uint8_t)*v % TFD_N + (d > 0 ? 1u : TFD_N - 1u)) % TFD_N);
    else if (k == SY_LSHAPE)
        *v = (int8_t)(((uint8_t)*v % TFL_N + (d > 0 ? 1u : TFL_N - 1u)) % TFL_N);
    else
        *v = (int8_t)clamp((int32_t)*v + d * (k == SY_LDEPTH ? 2 : 1), k == SY_LDEPTH ? 0 : -50, k == SY_LDEPTH ? 100 : 50);
    syn_value(i, t);
    app_say(SYN_KN[ui.stab % 3u][i & 3], t);
    set_dirty = 1u;
    foot_dirty = 1u;
}
static void syn_tab_turn(int32_t d)      /* (SYNTH's ALGORITHM: ACID, BASS, MOD) */
{
    ui.stab = (uint8_t)((ui.stab % 3u + (d > 0 ? 1u : 2u)) % 3u);
    ui.redraw |= RG_HEAD | RG_BLOCKS | RG_FOOT;
}

static float tf_norm(int pg_gen, int i)  /* its gauge, 0..1 (-1: none) */
{
    if (pg_gen)
        return i == 0 ? tf_pct(TS_MUT) : i == 1 ? tf_pct(TS_BASS) : -1.0f;
    return i == 0 ? tf_pct(TS_ENERGY) : tf_pct(TS_ACID);
}
