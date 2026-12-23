/* SPDX-License-Identifier: MPL-2.0 */
/* TEUF (teuf.h): the rolling bass, the 303 acid line, and their generator. */
#define BRK_ENGINE 1                     /* (the maths inlined into the per-sample code, as perc.c and kick.c) */
#include "teuf.h"
#include "brk.h"
#include "brk_math.h"

#define SR ((float)BRK_SR)
#define CTL 8u                           /* the control rate: pitches and filter coefficients every 8 samples */
#define BASS_MIDI 33                     /* A1, 55 Hz: the bass's root before the key */
#define ACID_MIDI 45                     /* A2, 110 Hz: the acid's */

const char *const TFB_NAME[TFB_N] = {"AUTO", "ROLL", "OFFBEAT", "GALLOP", "BOUNCE"};

static volatile tf_sound_t p_s;
static tf_pat_t pats[TF_VOICES][2] BRK_POOL;   /* each voice's pattern playing (front) and the next (the main loop's);
                                          * (in the FM-1's pool, as the drums' lines: its 96 KB of RAM are nearly full) */
static volatile uint8_t front[TF_VOICES], pend[TF_VOICES], busy[TF_VOICES];   /* (busy: the main loop writing the
                                          * next one: no swap meanwhile) */

typedef struct {
    float ph;                            /* the oscillator's phase, 0..1 */
    float note, target;                  /* MIDI now (gliding) and where it goes */
    float blip;                          /* the bass's attack: semitones over the note, falling */
    float amp, ampt;                     /* the level now (eased, no click) and where it goes */
    float fenv, accv;                    /* the filter's envelope; the acid's accents piling up */
    float gate;                          /* samples of the note left (it slides on past them) */
    float s1, s2, s3, s4;                /* the filter: the bass's SVF in s1, s2; the acid's ladder s1..s4 */
    float dt, idt, g, a1, a2, a3, k, lvl;   /* control rate: the step a sample (and 1 / it), the filter's coefficients;
                                          * the level */
    uint8_t gated, slide, live, acc;
    int8_t held;                         /* (ALL NIGHTER: tf_note_on's MIDI note held, -1 none) */
} tf_voice_t;
static tf_voice_t vo[TF_VOICES] BRK_POOL;
const float tf_ulaw[256] = {   /* a mu-law byte as -1..1: 256^|u| - 1 over 255, u = byte / 127.5 - 1 (in flash) */
    -1.0f, -0.9572737f, -0.9163658f, -0.877199f, -0.839699f, -0.803795f, -0.7694191f, -0.7365062f,
    -0.704994f, -0.674823f, -0.6459361f, -0.6182785f, -0.5917981f, -0.5664446f, -0.5421702f, -0.5189288f,
    -0.4966766f, -0.4753715f, -0.4549731f, -0.4354428f, -0.4167437f, -0.3988404f, -0.3816991f, -0.3652873f,
    -0.349574f, -0.3345295f, -0.3201252f, -0.306334f, -0.2931297f, -0.2804874f, -0.2683831f, -0.256794f,
    -0.2456981f, -0.2350744f, -0.2249029f, -0.2151643f, -0.2058401f, -0.1969128f, -0.1883654f, -0.1801818f,
    -0.1723464f, -0.1648446f, -0.157662f, -0.1507851f, -0.1442009f, -0.1378969f, -0.1318612f, -0.1260823f,
    -0.1205495f, -0.115252f, -0.1101801f, -0.105324f, -0.1006746f, -0.09622302f, -0.09196093f, -0.08788023f,
    -0.0839732f, -0.08023245f, -0.07665091f, -0.07322179f, -0.06993862f, -0.06679517f, -0.06378551f, -0.06090394f,
    -0.058145f, -0.05550349f, -0.05297439f, -0.05055294f, -0.04823453f, -0.0460148f, -0.04388954f, -0.04185473f,
    -0.03990652f, -0.03804122f, -0.03625531f, -0.03454541f, -0.03290828f, -0.03134082f, -0.02984007f, -0.0284032f,
    -0.02702748f, -0.0257103f, -0.02444919f, -0.02324175f, -0.02208569f, -0.02097884f, -0.01991909f, -0.01890445f,
    -0.01793299f, -0.01700287f, -0.01611234f, -0.01525971f, -0.01444337f, -0.01366177f, -0.01291343f, -0.01219694f,
    -0.01151095f, -0.01085415f, -0.0102253f, -0.009623222f, -0.009046764f, -0.008494839f, -0.007966404f, -0.00746046f,
    -0.006976047f, -0.006512251f, -0.006068194f, -0.005643036f, -0.005235972f, -0.004846233f, -0.004473081f, -0.00411581f,
    -0.003773744f, -0.003446236f, -0.003132667f, -0.002832443f, -0.002544996f, -0.002269783f, -0.002006283f, -0.001753997f,
    -0.001512448f, -0.00128118f, -0.001059754f, -0.000847752f, -0.0006447727f, -0.000450432f, -0.0002643623f, -8.62116e-05f,
    8.62116e-05f, 0.0002643623f, 0.000450432f, 0.0006447727f, 0.000847752f, 0.001059754f, 0.00128118f, 0.001512448f,
    0.001753997f, 0.002006283f, 0.002269783f, 0.002544996f, 0.002832443f, 0.003132667f, 0.003446236f, 0.003773744f,
    0.00411581f, 0.004473081f, 0.004846233f, 0.005235972f, 0.005643036f, 0.006068194f, 0.006512251f, 0.006976047f,
    0.00746046f, 0.007966404f, 0.008494839f, 0.009046764f, 0.009623222f, 0.0102253f, 0.01085415f, 0.01151095f,
    0.01219694f, 0.01291343f, 0.01366177f, 0.01444337f, 0.01525971f, 0.01611234f, 0.01700287f, 0.01793299f,
    0.01890445f, 0.01991909f, 0.02097884f, 0.02208569f, 0.02324175f, 0.02444919f, 0.0257103f, 0.02702748f,
    0.0284032f, 0.02984007f, 0.03134082f, 0.03290828f, 0.03454541f, 0.03625531f, 0.03804122f, 0.03990652f,
    0.04185473f, 0.04388954f, 0.0460148f, 0.04823453f, 0.05055294f, 0.05297439f, 0.05550349f, 0.058145f,
    0.06090394f, 0.06378551f, 0.06679517f, 0.06993862f, 0.07322179f, 0.07665091f, 0.08023245f, 0.0839732f,
    0.08788023f, 0.09196093f, 0.09622302f, 0.1006746f, 0.105324f, 0.1101801f, 0.115252f, 0.1205495f,
    0.1260823f, 0.1318612f, 0.1378969f, 0.1442009f, 0.1507851f, 0.157662f, 0.1648446f, 0.1723464f,
    0.1801818f, 0.1883654f, 0.1969128f, 0.2058401f, 0.2151643f, 0.2249029f, 0.2350744f, 0.2456981f,
    0.256794f, 0.2683831f, 0.2804874f, 0.2931297f, 0.306334f, 0.3201252f, 0.3345295f, 0.349574f,
    0.3652873f, 0.3816991f, 0.3988404f, 0.4167437f, 0.4354428f, 0.4549731f, 0.4753715f, 0.4966766f,
    0.5189288f, 0.5421702f, 0.5664446f, 0.5917981f, 0.6182785f, 0.6459361f, 0.674823f, 0.704994f,
    0.7365062f, 0.7694191f, 0.803795f, 0.839699f, 0.877199f, 0.9163658f, 0.9572737f, 1.0f,
};
static int was_playing;
static struct {                          /* the SYNTH page's LFO, on the clock: the steps counted since the start */
    uint32_t cnt, rnd;
    float ph, sh;                        /* its phase 0..1 in its period; the RANDOM shape's value held */
} lfo;
static const uint16_t LFO_STEPS[TF_LFO_RATES] = {1u, 2u, 4u, 8u, 16u, 32u, 64u, 128u, 256u, 512u};

BRK_COLD void tf_init(void)
{
    uint32_t v, s;
    tf_voice_t z = {0};
    for (v = 0; v < TF_VOICES; v++) {
        vo[v] = z;
        vo[v].dt = 0.001f;               /* (sane before the first note's control pass) */
        vo[v].idt = 1000.0f;
        vo[v].a1 = 1.0f;
        vo[v].held = -1;
        front[v] = pend[v] = busy[v] = 0u;
        for (s = 0; s < 2u; s++) {
            uint32_t i;
            for (i = 0; i < TF_STEPS; i++) {
                pats[v][s].note[i] = 0;
                pats[v][s].fl[i] = 0u;
            }
            pats[v][s].len = 16u;
        }
    }
    was_playing = 0;
    lfo.cnt = 0u;
    lfo.ph = lfo.sh = 0.0f;
    lfo.rnd = 0x1234567u;
}

static tf_sound_t n_s;                   /* (tf_set_next's, for the next bar line) */
static volatile uint8_t n_on;
BRK_COLD void tf_set(const tf_sound_t *s)
{
    n_on = 0u;
    *(tf_sound_t *)&p_s = *s;
}
BRK_COLD void tf_set_next(const tf_sound_t *s)
{
    n_on = 0u;                           /* (the render, an interrupt, won't take it half written) */
    __asm__ volatile("" ::: "memory");
    n_s = *s;
    __asm__ volatile("" ::: "memory");
    n_on = 1u;
}
static float speed = 1.0f;
static uint32_t rests;                  /* (KICK VAR: the bass's 16ths left to the kick) */
void tf_rests(uint32_t steps) { rests = steps; }
void tf_speed(float sp) { speed = sp > 0.05f && sp < 1.0f ? sp : sp >= 1.0f ? 1.0f : 0.05f; }

BRK_COLD void tf_pattern(uint32_t v, const tf_pat_t *p)
{
    v %= TF_VOICES;
    busy[v] = 1u;                        /* (the render, an interrupt, won't swap while this is half written) */
    pats[v][(front[v] & 1u) ^ 1u] = *p;  /* (the back one: the render reads the front) */
    __asm__ volatile("" ::: "memory");   /* (the copy done before it is said ready: no reordering past the flags) */
    pend[v] = 1u;
    busy[v] = 0u;
}
const tf_pat_t *tf_playing(uint32_t v) { return &pats[v % TF_VOICES][front[v % TF_VOICES] & 1u]; }
static void swap_due(void)               /* (the render: the patterns waiting come in) */
{
    uint32_t v;
    for (v = 0; v < TF_VOICES; v++)
        if (pend[v] && !busy[v]) {
            front[v] ^= 1u;
            pend[v] = 0u;
        }
    if (n_on) {                          /* (and their sound) */
        n_on = 0u;
        *(tf_sound_t *)&p_s = n_s;
    }
}

static inline float mtof(float m) { return 440.0f * brk_exp2f((m - 69.0f) * (1.0f / 12.0f)); }
static inline float blep(float t, float dt, float idt)   /* the band-limited step's correction */
{
    if (t < dt) {
        t *= idt;
        return t + t - t * t - 1.0f;
    }
    if (t > 1.0f - dt) {
        t = (t - 1.0f) * idt;
        return t * t + t + t + 1.0f;
    }
    return 0.0f;
}
static inline float saw(tf_voice_t *o)
{
    float dt = o->dt, y = 2.0f * o->ph - 1.0f - blep(o->ph, dt, o->idt);
    o->ph += dt;
    if (o->ph >= 1.0f)
        o->ph -= 1.0f;
    return y;
}
/* time constant (seconds) -> the factor a sample, e^(-1 / (t sr)) */
static float tau_k(float t) { return brk_exp2f(-1.442695f / (t * SR)); }

/* a step comes: voice v plays its pattern's step (or lets go) */
static void voice_step(uint32_t v, uint32_t q, const tf_sound_t *s, float step_len)
{
    tf_voice_t *o = &vo[v];
    const tf_pat_t *p = &pats[v][front[v] & 1u];
    uint32_t len = p->len >= 1u && p->len <= TF_STEPS ? p->len : 16u, st = q % len, fl = p->fl[st];
    int32_t nt = p->note[st];
    float m;
    if (v == TF_ACID && s->hold & TF_HOLD_SLIDE && fl & TF_ON)
        fl |= TF_SLIDE;
    if (v == TF_ACID && s->hold & TF_HOLD_SQUELCH && fl & TF_ON)
        fl |= TF_ACC;                    /* (SQUELCH: every note accented, its envelope opening the filter wide) */
    o->held = -1;                        /* (the sequencer's: a note held from MIDI let go) */
    if (v == TF_BASS && rests >> (q & 15u) & 1u)
        fl = o->slide = 0u;
    if (!(fl & TF_ON)) {
        if (o->gated && !o->slide)
            o->gate = 0.0f;              /* (a rest: what still sounds ends, unless it was slid into it) */
        o->slide = 0u;
        return;
    }
    nt = nt < -24 ? -24 : nt > 24 ? 24 : nt;
    m = (float)((v == TF_BASS ? BASS_MIDI + (s->prog[(q >> 4) & 3u] < -12 ? -12 : s->prog[(q >> 4) & 3u] > 12 ? 12 : s->prog[(q >> 4) & 3u]) : ACID_MIDI) + (s->root % 12) + nt +
                (v == TF_ACID && s->hold & TF_HOLD_OCT ? 12 : 0));
    if (o->gated && o->slide) {          /* slid into: the note glides there, no new envelope; its level held (a
                                          * 303's gate stays open: a run of slides no longer fades away) */
        o->target = m;
        if (v == TF_ACID) {
            float hold = o->acc ? 1.3f : 0.95f;
            o->ampt = o->ampt > hold ? o->ampt : hold;
            if (s->hold & (TF_HOLD_SLIDE | TF_HOLD_SQUELCH)) {   /* (held SLIDE or SQUELCH: the filter kept moving) */
                o->fenv = o->fenv > 0.6f ? o->fenv : 0.6f;
                if (fl & TF_ACC)
                    o->accv += (1.0f - o->accv) * 0.4f;
            }
        }
    } else {
        o->note = o->target = m;
        o->acc = (uint8_t)(fl & TF_ACC ? 1u : 0u);
        o->fenv = 1.0f;
        if (v == TF_BASS) {
            o->blip = (4.0f + 5.0f * s->energy) * (1.0f + 0.016f * (float)s->syn[TFX_BPUNCH]);   /* (PUNCH) */
            o->ph = 0.0f;                /* (every note's attack the same: the roll stays tight) */
            o->ampt = o->acc ? 1.15f : 0.9f;
        } else {
            o->accv += o->acc ? (1.0f - o->accv) * 0.6f : 0.0f;   /* (accents in a row pile up, as a 303's) */
            o->ampt = o->acc ? 1.3f : 0.95f;
        }
    }
    o->gated = 1u;
    o->live = 1u;
    o->slide = (uint8_t)(fl & TF_SLIDE ? 1u : 0u);
    o->gate = step_len * (o->slide ? 1.25f : v == TF_BASS ? 0.62f : 0.55f);   /* (slid: on past the next step) */
}

/* the LFO's value, -1..1, at phase ph (0..1) */
static float lfo_at(float ph, uint32_t shape, float sh)
{
    switch (shape % TFL_N) {
    case TFL_TRI: return 1.0f - 4.0f * brk_absf(ph - 0.5f);
    case TFL_SAW: return 2.0f * ph - 1.0f;
    case TFL_RAMP: return 1.0f - 2.0f * ph;
    case TFL_SQUARE: return ph < 0.5f ? 1.0f : -1.0f;
    case TFL_RANDOM: return sh;
    default: return brk_sin_turns(ph);
    }
}

/* the control rate: pitches, the filters' coefficients */
static float syn(const tf_sound_t *s, uint32_t i) { return (float)(s->syn[i] < -50 ? -50 : s->syn[i] > 50 ? 50 : s->syn[i]) * 0.02f; }
static void bass_ctl(tf_voice_t *o, const tf_sound_t *s, float lm)
{
    float b = brk_clampf(s->bass, 0.0f, 1.0f), fc, g, k, pu = 1.0f + 0.6f * syn(s, TFX_BPUNCH);
    o->dt = brk_clampf(mtof(o->note + o->blip + s->bend) * speed / SR, 1e-4f, 0.45f);
    o->idt = 1.0f / o->dt;
    fc = 110.0f * brk_exp2f(b * 3.6f + 1.4f * syn(s, TFX_BCUT) + (s->ldest == TFD_BCUT ? 1.6f * lm : 0.0f) +
                            o->fenv * pu * (1.6f + 1.8f * b + 0.8f * s->energy));
    g = brk_tan_pi(brk_clampf(fc, 20.0f, 12000.0f) / SR);
    k = 2.0f - 1.3f * (0.25f + 0.45f * b);   /* (damping: a bite, never whistling) */
    o->k = k;
    o->a1 = 1.0f / (1.0f + g * (g + k));
    o->a2 = g * o->a1;
    o->a3 = g * o->a2;
}
static void acid_ctl(tf_voice_t *o, const tf_sound_t *s, float kglide, float lm)
{
    float a = brk_clampf(s->acid, 0.0f, 1.0f), cut = 0.12f + 0.62f * a, res = 0.58f + 0.34f * a, em = 0.35f + 0.55f * a;
    float fc;
    cut += 0.3f * syn(s, TFX_ACUT) + (s->ldest == TFD_ACUT ? 0.35f * lm : 0.0f);
    res += 0.3f * syn(s, TFX_ARES) + (s->ldest == TFD_ARES ? 0.3f * lm : 0.0f);
    em += 0.45f * syn(s, TFX_AENV) + (s->ldest == TFD_AENV ? 0.5f * lm : 0.0f);
    if (s->hold & TF_HOLD_SQUELCH) {     /* (the filter low and the envelope deep: each note a scream sweeping down, not
                                          * a whistle wide open; every note accented, voice_step) */
        cut = brk_clampf(cut, 0.1f, 0.45f) - 0.05f;
        res = 0.985f;
        em = 1.15f;
    }
    cut = brk_clampf(cut, 0.0f, 1.0f);
    em = brk_clampf(em, 0.0f, 1.2f);
    o->note += (o->target - o->note) * kglide;
    o->dt = brk_clampf(mtof(o->note + s->bend) * speed * (0.5f / SR), 1e-4f, 0.2f);   /* (the ladder runs at twice
                                          * the rate) */
    o->idt = 1.0f / o->dt;
    fc = 90.0f * brk_exp2f(cut * 6.0f + em * 4.2f * (s->hold & TF_HOLD_SQUELCH ? 1.2f * o->fenv + 0.2f * o->accv
                                                                                 : o->fenv + 0.7f * o->accv));
    fc = brk_clampf(fc, 40.0f, 9500.0f);
    o->g = brk_clampf(1.0f - brk_exp2f(-9.0647f * fc * (0.5f / SR)), 0.0005f, 0.62f);
    o->k = 3.75f * brk_clampf(res, 0.0f, 0.99f);
    if (s->hold & TF_HOLD_SQUELCH)
        o->k = 4.3f;                     /* (past the self-oscillation's edge: the ladder's input soft-clipped holds it) */
}

static inline float bass_tick(tf_voice_t *o, float kdec, float kfd, float drv, float dnorm, uint32_t model)
{
    float x, v1, v2, v3, y;
    o->amp += (o->ampt - o->amp) * (o->ampt > o->amp ? 0.05f : 0.0028f);
    o->ampt *= kdec;
    o->fenv *= kfd;
    o->blip *= 0.994f;
    if (model == TFM_FM) {               /* (a sine its own modulator, the index on the filter's envelope) */
        float t = o->ph;
        (void)saw(o);
        x = brk_sin_turns(t + (0.08f + 0.35f * o->fenv) * brk_sin_turns(t));
    } else if (model == TFM_REESE) {     /* (a second saw 1.2 % up: the beating; s3 its phase, free in the bass) */
        x = 0.5f * (saw(o) + 2.0f * o->s3 - 1.0f);
        o->s3 += o->dt * 1.012f;
        if (o->s3 >= 1.0f)
            o->s3 -= 1.0f;
    } else
        x = saw(o);
    v3 = x - o->s2;                      /* (the SVF, Zavalishin's: stable at any cutoff) */
    v1 = o->a1 * o->s1 + o->a2 * v3;
    v2 = o->s2 + o->a2 * o->s1 + o->a3 * v3;
    o->s1 = 2.0f * v1 - o->s1;
    o->s2 = 2.0f * v2 - o->s2;
    y = v2 * o->amp;
    return brk_soft(y * drv) * dnorm;
}
static inline float acid_osc(tf_voice_t *o, uint32_t model)   /* (the acid's oscillator, before its ladder) */
{
    float t = o->ph, x = saw(o);
    if (model == TFA_FOLD) {             /* (a triangle folded: deeper on the envelope and the accents) */
        float tri = 1.0f - 4.0f * brk_absf(t - 0.5f);
        return brk_sin_turns(0.25f * (1.0f + 2.5f * o->fenv + 1.5f * o->accv) * tri);
    }
    if (model == TFA_FM)                 /* (a sine, its modulator an octave up) */
        return brk_sin_turns(t + (0.1f + 0.3f * o->fenv) * brk_sin_turns(2.0f * t));
    if (model == TFA_SUPER) {            /* (a second saw 0.8 % up; a3 its phase, the SVF's coefficient, free in the
                                          * acid) */
        if (!(o->a3 >= 0.0f && o->a3 < 1.0f))
            o->a3 = 0.0f;
        x = 0.5f * (x + 2.0f * o->a3 - 1.0f);
        o->a3 += o->dt * 1.008f;
        if (o->a3 >= 1.0f)
            o->a3 -= 1.0f;
    }
    return x;
}
static inline float acid_tick(tf_voice_t *o, float kdec, float kfd, float kad, float drv, float dnorm, uint32_t model)
{
    float acc = 0.0f, comp = 1.0f + 0.3f * o->k;
    uint32_t sub;
    o->amp += (o->ampt - o->amp) * (o->ampt > o->amp ? 0.08f : 0.0057f);
    o->ampt *= kdec;
    o->fenv *= kfd;
    o->accv *= kad;
    for (sub = 0; sub < 2u; sub++) {     /* (twice a sample: the ladder in tune and stable up high) */
        float x = acid_osc(o, model), u = brk_soft(1.4f * (x - o->k * o->s4));   /* (u inside -1..1: the stages, which only
                                          * average it, stay inside too, whatever the resonance) */
        o->s1 += o->g * (u - o->s1);
        o->s2 += o->g * (o->s1 - o->s2);
        o->s3 += o->g * (o->s2 - o->s3);
        o->s4 += o->g * (o->s3 - o->s4);
        acc += o->s4;
    }
    return brk_soft(acc * 0.5f * comp * o->amp * drv) * dnorm;
}

/* ALL NIGHTER: a sound module's notes (teuf.h) */
void tf_note_on(uint32_t v, int32_t m, uint32_t vel)
{
    tf_voice_t *o = &vo[v % TF_VOICES];
    float mm = (float)(m < 12 ? 12 : m > 96 ? 96 : m), e = brk_clampf(((const tf_sound_t *)&p_s)->energy, 0.0f, 1.0f),
          g = 0.45f + 0.55f * (float)(vel > 127u ? 127u : vel) * (1.0f / 127.0f);
    if (o->gated && o->held >= 0) {      /* legato: there without a new envelope (the acid glides, the bass jumps) */
        o->target = mm;
        if (v % TF_VOICES == TF_BASS)
            o->note = mm;
    } else {
        o->note = o->target = mm;
        o->acc = (uint8_t)(vel > 100u);
        o->fenv = 1.0f;
        if (v % TF_VOICES == TF_BASS) {
            o->blip = 4.0f + 5.0f * e;
            o->ph = 0.0f;
            o->ampt = (o->acc ? 1.15f : 0.9f) * g;
        } else {
            o->accv += o->acc ? (1.0f - o->accv) * 0.6f : 0.0f;
            o->ampt = (o->acc ? 1.3f : 0.95f) * g;
        }
    }
    o->held = (int8_t)(m < 0 ? 0 : m > 127 ? 127 : m);
    o->gated = 1u;
    o->live = 1u;
    o->slide = 0u;
    o->gate = 1e9f;                      /* (held until tf_note_off) */
}
void tf_note_off(uint32_t v, int32_t m)
{
    tf_voice_t *o = &vo[v % TF_VOICES];
    if (o->held >= 0 && (m < 0 || o->held == m)) {
        o->held = -1;
        o->gate = 0.0f;
    }
}

static int quiet(const tf_voice_t *o) { return !o->gated && o->amp < 1e-5f && o->ampt < 1e-5f; }
static void calm(tf_voice_t *o)          /* (silent: the states to zero, no denormals, no tail of a NaN) */
{
    o->amp = o->ampt = o->fenv = o->accv = o->blip = 0.0f;
    o->s1 = o->s2 = o->s3 = o->s4 = 0.0f;
    o->live = 0u;
}

void tf_render(float *out, uint32_t n, const uint16_t *off, const uint8_t *idx, uint32_t ne, float step_len,
               int playing)
{
    tf_sound_t s = *(const tf_sound_t *)&p_s;
    tf_voice_t *b = &vo[TF_BASS], *a = &vo[TF_ACID];
    uint32_t i, j = 0u, v;
    float e = brk_clampf(s.energy, 0.0f, 1.0f), want[TF_VOICES];
    float bdrv = (1.6f + 3.2f * e) * brk_exp2f(1.3f * syn(&s, TFX_BDRV)), bnorm = 0.55f / brk_soft(bdrv);
    float adrv = 1.3f + 2.4f * e, anorm = 0.6f / brk_soft(adrv), ad = brk_exp2f(1.6f * syn(&s, TFX_ADEC));
    float bkdec = tau_k((0.16f + 0.12f * s.bass) * brk_exp2f(1.4f * syn(&s, TFX_BDEC)));
    float bkfd = tau_k((0.045f + 0.05f * s.bass) * (1.0f + 0.5f * syn(&s, TFX_BPUNCH)));
    float akdec = tau_k(0.6f * ad), akad = tau_k(0.3f);
    float akfd = tau_k(s.hold & TF_HOLD_SQUELCH ? 0.13f : (0.16f + 0.42f * brk_clampf(s.acid, 0.0f, 1.0f)) * ad);
    float kglide = 1.0f - brk_exp2f(-1.442695f * (float)CTL / (0.045f * SR));
    float ldepth = (float)(s.ldepth > 100u ? 100u : s.ldepth) * 0.01f, lm = 0.0f, lper;
    uint32_t lst = LFO_STEPS[s.lrate % TF_LFO_RATES];
    step_len = brk_clampf(step_len, 100.0f, 44100.0f);
    lper = (float)CTL / ((float)lst * step_len);
    if (!playing) {                      /* stopped: the next patterns in at once, the notes let go */
        swap_due();
        for (v = 0; v < TF_VOICES; v++)
            if (was_playing)
                vo[v].gate = 0.0f;
        ne = 0u;
    }
    was_playing = playing;
    for (v = 0; v < TF_VOICES; v++)
        want[v] = s.mute >> v & 1u ? 0.0f : brk_clampf(s.level[v], 0.0f, 1.0f);
    if (!ne && !b->live && !a->live) {   /* quiet, nothing coming: no work */
        b->lvl = want[TF_BASS];
        a->lvl = want[TF_ACID];
        return;
    }
    for (i = 0; i < n; i++) {
        float y = 0.0f;
        while (j < ne && off[j] <= i) {
            uint32_t q = idx[j] & 63u;
            if (!(q & 15u))              /* a bar line: the patterns waiting come in */
            {
                swap_due();
                s = *(const tf_sound_t *)&p_s;   /* (its notes on their own key at once; the drive, the decays, from the
                                          * next block) */
                for (v = 0; v < TF_VOICES; v++)
                    want[v] = s.mute >> v & 1u ? 0.0f : brk_clampf(s.level[v], 0.0f, 1.0f);
            }
            lfo.cnt++;                   /* (the LFO on the clock: where the steps say it is in four bars) */
            if ((lfo.cnt & 63u) != q)
                lfo.cnt = (lfo.cnt & ~63u) | q;
            lfo.ph = (float)(lfo.cnt % lst) / (float)lst;
            if (!(lfo.cnt % lst))        /* (RANDOM: a new value each period) */
                lfo.sh = brk_randf(&lfo.rnd) * 2.0f - 1.0f;
            lm = ldepth * lfo_at(lfo.ph, s.lshape, lfo.sh);
            for (v = 0; v < TF_VOICES; v++)
                voice_step(v, q, &s, step_len);
            bass_ctl(b, &s, lm);         /* (a note's first samples on its own pitch and filter) */
            acid_ctl(a, &s, kglide, lm);
            j++;
        }
        if (!(i & (CTL - 1u))) {
            if (ldepth > 0.0f) {
                lfo.ph += lper;
                lfo.ph = lfo.ph < 1.0f ? lfo.ph : 0.9999f;   /* (held at its end till the clock's step says round) */
                lm = ldepth * lfo_at(lfo.ph, s.lshape, lfo.sh);
            }
            if (b->live)
                bass_ctl(b, &s, lm);
            if (a->live)
                acid_ctl(a, &s, kglide, lm);
        }
        for (v = 0; v < TF_VOICES; v++) {
            tf_voice_t *o = &vo[v];
            o->lvl += (want[v] - o->lvl) * 0.002f;   /* (a voice switched off or on: faded, ~10 ms) */
            if (o->gated) {
                o->gate -= 1.0f;
                if (o->gate <= 0.0f) {
                    o->gated = 0u;
                    o->slide = 0u;
                    o->ampt = 0.0f;
                }
            }
        }
        if (b->live)
            y += bass_tick(b, bkdec, bkfd, bdrv, bnorm, s.bmodel % TFM_N) * b->lvl;
        if (a->live)
            y += acid_tick(a, akdec, akfd, akad, adrv, anorm, s.amodel % TFA_N) * a->lvl;
        out[i] += y;
    }
    for (v = 0; v < TF_VOICES; v++) {
        tf_voice_t *o = &vo[v];
        if (!(o->s1 > -50.0f && o->s1 < 50.0f) || !(o->s2 > -50.0f && o->s2 < 50.0f) ||
            !(o->s4 > -50.0f && o->s4 < 50.0f) || !(o->amp < 10.0f))
            calm(o);                     /* (never: a guard, a NaN or a runaway can't stay) */
        else if (quiet(o))
            calm(o);
    }
}

/* ------------------------------------------------------------------------------------------- the generator --- */
static const int8_t SCALE[7] = {0, 1, 3, 5, 7, 8, 10};   /* phrygian: the dark one of the free parties */
static uint32_t mix(uint32_t seed, uint32_t salt)          /* a voice's own dice from the seed: one knob turned leaves
                                                            * the others' music as it was */
{
    uint32_t x = seed * 2654435761u ^ salt * 0x85EBCA6Bu;
    x ^= x >> 15;
    x *= 0x2C1B3C6Du;
    x ^= x >> 12;
    return x ? x : 0x9E3779B9u;
}
static int8_t acid_note(uint32_t *r)
{
    float d = brk_randf(r);
    if (d < 0.36f)
        return 0;
    if (d < 0.50f)
        return 12;
    if (d < 0.58f)
        return -12;
    return SCALE[1u + brk_rand(r) % 6u];
}

BRK_COLD void tf_gen_acid(tf_pat_t *p, uint32_t seed, float e)
{
    static const uint8_t LENS[8] = {16u, 16u, 16u, 16u, 32u, 12u, 14u, 15u};
    uint32_t r = mix(seed, 0xAC1Du), i, ml;
    float dens = 0.5f + 0.38f * brk_clampf(e, 0.0f, 1.0f), pacc = 0.18f + 0.2f * e, psl = 0.14f + 0.1f * e;
    p->len = LENS[brk_rand(&r) & 7u];
    ml = p->len % 8u == 0u && brk_randf(&r) < 0.6f ? 8u : 4u;   /* the motif, then its answers */
    for (i = 0; i < TF_STEPS; i++) {
        if (i < ml) {
            p->fl[i] = (uint8_t)((i == 0u || brk_randf(&r) < dens ? TF_ON : 0u) |
                                 (brk_randf(&r) < pacc ? TF_ACC : 0u) | (brk_randf(&r) < psl ? TF_SLIDE : 0u));
            p->note[i] = i == 0u ? 0 : acid_note(&r);
        } else {
            p->fl[i] = p->fl[i % ml];
            p->note[i] = p->note[i % ml];
            if (brk_randf(&r) < 0.22f)   /* (the answer: a note changed here and there) */
                p->note[i] = acid_note(&r);
            if (brk_randf(&r) < 0.1f && i % 4u)
                p->fl[i] ^= TF_ON;
        }
    }
}

BRK_COLD void tf_gen_bass(tf_pat_t *p, uint32_t seed, float e, uint32_t style)
{
    static const uint8_t SHAPE[TFB_N] = {0u, 0xEu, 0x4u, 0xCu, 0xAu};   /* a beat's 16ths, bit 0 the kick's (never) */
    static const int8_t TURN[6] = {12, 7, 10, 3, 5, -2};
    uint32_t r = mix(seed, 0xBA55u), i, sh, var;
    int8_t turn;
    e = brk_clampf(e, 0.0f, 1.0f);
    if (style == TFB_AUTO || style >= TFB_N)   /* (by the energy: offbeat, then galloping, then rolling) */
        style = e < 0.3f ? TFB_OFF : e < 0.6f ? (brk_rand(&r) & 1u ? TFB_GALLOP : TFB_BOUNCE)
              : e < 0.75f && brk_randf(&r) < 0.3f ? TFB_GALLOP : TFB_ROLL;
    sh = SHAPE[style];
    var = brk_rand(&r) % 4u;             /* the second bar's last beat: an octave, a turn, a gap or the same */
    turn = TURN[brk_rand(&r) % 6u];
    p->len = 32u;
    for (i = 0; i < 32u; i++) {
        uint32_t pos = i & 3u, on = sh >> pos & 1u;
        int8_t nt = 0;
        if (i >= 28u) {                  /* (the phrase's turn, every second bar) */
            if (var == 0u)
                nt = 12;
            else if (var == 1u)
                nt = turn;
            else if (var == 2u && pos >= 2u)
                on = 0u;
        } else if (i == 10u && var == 3u && on)
            nt = 12;                     /* (a bounce up in the middle) */
        p->note[i] = nt;
        p->fl[i] = (uint8_t)((on ? TF_ON : 0u) | (on && !(sh & ((1u << pos) - 1u)) ? TF_ACC : 0u));
    }
}

BRK_COLD void tf_mutate(tf_pat_t *p, uint32_t v, uint32_t *rnd, float amount)
{
    uint32_t n = 1u + (uint32_t)(brk_clampf(amount, 0.0f, 1.0f) * 3.0f + 0.5f), len, k;
    len = p->len >= 1u && p->len <= TF_STEPS ? p->len : 16u;
    for (k = 0; k < n; k++) {
        uint32_t i = brk_rand(rnd) % len;
        float d = brk_randf(rnd);
        if (v == TF_ACID) {
            if (d < 0.4f)
                p->note[i] = acid_note(rnd);
            else if (d < 0.6f)
                p->fl[i] ^= TF_ACC;
            else if (d < 0.8f)
                p->fl[i] ^= TF_SLIDE;
            else if (i)
                p->fl[i] ^= TF_ON;
        } else if (i & 3u) {             /* (the bass: never on the kick) */
            if (d < 0.5f && p->fl[i] & TF_ON)
                p->note[i] = (int8_t)(p->note[i] ? 0 : 12);
            else if (d < 0.8f)
                p->fl[i] ^= TF_ON;
            else
                p->fl[i] ^= TF_ACC;
        }
    }
}

BRK_COLD void tf_gen_drums(tf_drums_t *d, uint32_t seed, float e, uint32_t kind)
{
    static const uint16_t SN[4] = {0u, 0x4848u, 0x8080u, 0x4848u};   /* (TFD_SN: none, tribal 3-3-2, the pickups) */
    static const uint16_t CL[4] = {0u, 0u, 0x1010u, 0x1000u};          /* (TFD_CL: 1 none, 2 on 2 and 4, 3 on 4) */
    uint32_t r = mix(seed, 0xD7u), b, hk = kind & 3u, sk = kind >> 2 & 3u, ck = kind >> 4 & 3u;
    e = brk_clampf(e, 0.0f, 1.0f);
    d->oh = hk == 2u || (e < 0.12f && hk != 1u && hk != 3u) ? 0u : 0x4444u;   /* the open hat on every offbeat */
    for (b = 0; b < 4u; b++) {
        uint16_t h = 0u;
        if (hk == 2u)                    /* (the closed hat on the offbeat and after it: tss-ts) */
            h = 0xCCCCu;
        else if (hk == 3u)               /* (rolling: every 16th but the kick's and the open hat's) */
            h = 0xBBBBu;
        else if (!hk && e >= 0.4f) {     /* the closed hat around it, a few left out */
            uint32_t s;
            h = 0xBBBBu;
            for (s = 0; s < 16u; s++)
                if (brk_randf(&r) > 0.45f + 0.5f * e && s % 4u)
                    h &= (uint16_t)~(1u << s);
        }
        d->hat[b] = h;
        d->clap[b] = ck ? CL[ck] : (uint16_t)(e >= 0.5f ? 0x1010u : e >= 0.3f ? 0x1000u : 0u);
        d->snare[b] = SN[sk];
    }
    if (e >= 0.7f || sk == 3u) {         /* the fourth bar's last beat: a snare fill */
        static const uint16_t FILL[4] = {0xE000u, 0xA000u, 0xF000u, 0xD000u};
        d->snare[3] = (uint16_t)((d->snare[3] & 0x0FFFu) | FILL[brk_rand(&r) & 3u]);
    }
}

BRK_COLD void tf_mutate_drums(tf_drums_t *d, uint32_t *rnd, float amount)
{
    uint32_t n = 1u + (uint32_t)(brk_clampf(amount, 0.0f, 1.0f) * 2.0f + 0.5f), k;
    for (k = 0; k < n; k++) {
        uint32_t b = brk_rand(rnd) & 3u, s = brk_rand(rnd) & 15u;
        if (s % 4u && s % 4u != 2u)      /* (a closed hat in or out: never on the kick, never on the open hat) */
            d->hat[b] ^= (uint16_t)(1u << s);
    }
}

#define K(s, l, p, d) {(uint8_t)((s) * TF_KSTEP), l, p, d}
#define T(t, l, p, d) {t, l, p, d}       /* (off the 16ths: in thirds) */
enum { KB_GALLOP, KB_PUSH, KB_DOUBLE, KB_332, KB_TRIBE, KB_ROLL, KB_TRIPLET, KB_PICK, KB_8TH, KB_8THS, KB_16THS, KB_RUN, KB_SPLIT,
       KB_WEAVE, KB_N };
static const tf_kvar_t KBAR[KB_N] = {
    [KB_GALLOP] = {6u, 0xC000u, {K(0, 100, 0, 0), K(4, 100, 0, 0), K(8, 100, 0, 0), K(12, 100, 0, 10), K(14, 85, 0, 15),
                   K(15, 95, 0, 30)}},
    [KB_PUSH] = {5u, 0x4800u, {K(0, 100, 0, 0), K(4, 100, 0, 0), K(8, 100, 0, 10), K(11, 95, 0, 20), K(14, 100, 0, 35)}},
    [KB_DOUBLE] = {5u, 0x4000u, {K(0, 100, 0, 0), K(4, 100, 0, 0), K(8, 100, 0, 0), K(12, 100, 0, 15), K(14, 100, 3, 35)}},
    [KB_332] = {6u, 0x4848u, {K(0, 100, 0, 0), K(3, 95, 0, 15), K(6, 95, 0, 25), K(8, 100, 0, 20), K(11, 100, 3, 40),
                K(14, 100, 5, 60)}},
    [KB_TRIBE] = {6u, 0x4448u, {K(0, 100, 0, 0), K(3, 95, 0, 15), K(6, 95, 3, 25), K(10, 100, 1, 35), K(12, 100, 0, 35),
                  K(14, 100, 5, 55)}},
    [KB_ROLL] = {9u, 0xFF40u, {K(0, 100, 0, 10), K(4, 100, 0, 15), K(6, 95, 0, 20), K(8, 100, 0, 25), K(10, 100, 1, 30),
                 K(12, 100, 3, 40), K(13, 100, 3, 45), K(14, 100, 5, 55), K(15, 100, 7, 70)}},
    [KB_TRIPLET] = {8u, 0xFF00u, {K(0, 100, 0, 10), K(4, 100, 0, 20), K(8, 100, 0, 25), T(28, 95, 0, 30), T(32, 95, 1, 35),
                    K(12, 100, 3, 40), T(40, 100, 5, 50), T(44, 100, 7, 65)}},
    /* four to the floor as it was, others added on the phrase's last beat (or two): one, in 8ths, in 16ths */
    [KB_PICK] = {5u, 0x8000u, {K(0, 100, 0, 0), K(4, 100, 0, 0), K(8, 100, 0, 0), K(12, 100, 0, 0), K(15, 85, 0, 15)}},
    [KB_8TH] = {5u, 0x4000u, {K(0, 100, 0, 0), K(4, 100, 0, 0), K(8, 100, 0, 0), K(12, 100, 0, 0), K(14, 96, 0, 5)}},
    [KB_8THS] = {6u, 0x4400u, {K(0, 100, 0, 0), K(4, 100, 0, 0), K(8, 100, 0, 0), K(10, 94, 0, 0), K(12, 100, 0, 0),
                 K(14, 96, 0, 10)}},
    [KB_16THS] = {7u, 0xE000u, {K(0, 100, 0, 0), K(4, 100, 0, 0), K(8, 100, 0, 0), K(12, 100, 0, 0), K(13, 88, 0, 5),
                  K(14, 94, 0, 10), K(15, 100, 0, 20)}},
    [KB_RUN] = {8u, 0xE400u, {K(0, 100, 0, 0), K(4, 100, 0, 0), K(8, 100, 0, 0), K(10, 94, 0, 0), K(12, 100, 0, 0),
                K(13, 88, 0, 10), K(14, 94, 0, 15), K(15, 100, 0, 25)}},
    /* the same, off a tribal snare (steps 3, 6, 11, 14) */
    [KB_SPLIT] = {6u, 0xA000u, {K(0, 100, 0, 0), K(4, 100, 0, 0), K(8, 100, 0, 0), K(12, 100, 0, 0), K(13, 86, 0, 5),
                  K(15, 95, 0, 15)}},
    [KB_WEAVE] = {6u, 0x8400u, {K(0, 100, 0, 0), K(4, 100, 0, 0), K(8, 100, 0, 0), K(10, 92, 0, 5), K(12, 100, 0, 0),
                  K(15, 95, 0, 15)}},
};
#undef K
#undef T
const tf_kvar_t *tf_kick_bar(uint32_t kind, uint32_t v)
{
    static const uint8_t KIND[TFK_N][TF_KVARS] = {
        [TFK_BOUNCE] = {KB_GALLOP, KB_PUSH, KB_PICK, KB_DOUBLE, KB_332, KB_TRIBE, KB_ROLL, KB_TRIPLET},
        [TFK_ROLL] = {KB_8TH, KB_GALLOP, KB_8TH, KB_GALLOP, KB_8THS, KB_GALLOP, KB_16THS, KB_RUN},
        [TFK_OFF] = {KB_8TH, KB_PICK, KB_8TH, KB_GALLOP, KB_8THS, KB_GALLOP, KB_16THS, KB_RUN},
        [TFK_TRIBAL] = {KB_PICK, KB_SPLIT, KB_PICK, KB_SPLIT, KB_WEAVE, KB_SPLIT, KB_16THS, KB_RUN},
    };
    return &KBAR[KIND[kind % TFK_N][v % TF_KVARS]];
}
uint32_t tf_kick_kind(const tf_pat_t *b, uint32_t snare)
{
    uint32_t n[4] = {0u, 0u, 0u, 0u}, i, on = 0u;
    if ((snare & 0x4848u) == 0x4848u)
        return TFK_TRIBAL;
    for (i = 0; i < 32u; i++)            /* (two bars; a place in the beat the bass plays more often than not) */
        n[i & 3u] += b->fl[i % (b->len ? b->len : 1u) % TF_STEPS] & TF_ON;
    for (i = 1u; i < 4u; i++)
        on |= (uint32_t)(n[i] > 4u) << i;
    return on == 0xEu ? TFK_ROLL : on == 0x4u || on == 0xCu ? TFK_OFF : TFK_BOUNCE;
}
uint32_t tf_kick_var(uint32_t seed, uint32_t bar, uint32_t every)
{
    uint32_t b = bar & 15u, r = mix(seed, 0x4Bu + (bar >> 4)), h = brk_rand(&r) >> 8;
    if (!every || (b + 1u) % every)
        return 0u;
    return 1u + (b == 15u ? 6u + (h & 1u) : b == 7u ? 4u + (h >> 1 & 1u) : ((h >> 2) + b / 2u + b / 8u) & 3u);
}
uint32_t tf_kick_held(uint32_t n)
{
    static const uint8_t ORD[4] = {5u, 7u, 6u, 8u};
    return ORD[n & 3u];
}
