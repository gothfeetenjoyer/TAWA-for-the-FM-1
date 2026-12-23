/* SPDX-License-Identifier: MPL-2.0 */
/* TAWA: the player's voices (voice.h) */
#include "voice.h"
#include "adpcm.h"
#include "brk_math.h"

#define TV_GAIN 1.06f                    /* (LEVEL's 100 %; the page sends them peaking at 0.85) */

static const int8_t (*volatile p_set)[TV_SET];
static const uint8_t *volatile p_p[TV_N];
static volatile uint32_t p_n[TV_N], p_r[TV_N];
static struct {
    const uint8_t *p;                    /* the one sounding (0 none), its samples, the next one to decode */
    uint32_t n, i;
    adpcm_state_t st;
    uint32_t rate, ph;                   /* its rate; how far between the two read (a, b), 16 bits */
    float a, b;
    float lo, bd;                        /* its filter */
    float g, last, tail;                 /* let go: its fade; the last sample out, dying away under the next voice */
    int8_t lk[TV_LOCKS];
    uint8_t v, key;
    uint8_t nx, nkey;                    /* the next one + 1, from sample nat */
    int8_t nlk[TV_LOCKS];
    uint32_t nat;
} t;
static volatile uint32_t p_now;

BRK_COLD void tv_sets(const int8_t (*s)[TV_SET]) { p_set = s; }
BRK_COLD void tv_sample(uint32_t v, const uint8_t *adpcm, uint32_t n, uint32_t rate)
{
    v %= TV_N;
    p_p[v] = 0;                          /* (the render sees none, or all of the new one: the pointer last) */
    p_n[v] = n;
    p_r[v] = rate;
    p_p[v] = n && rate ? adpcm : 0;
}
float tv_flt_hz(int32_t flt)
{
    return flt > 0 ? 62.0f * brk_exp2f(0.12f * (float)flt) : 6000.0f * brk_exp2f(0.11f * (float)flt);
}
static float set_of(uint32_t i) { return p_set ? (float)(i < TV_LOCKS && t.lk[i] != TV_FREE ? t.lk[i] : p_set[t.v][i]) : 0.0f; }
float tv_echo(void) { return t.p ? brk_clampf(set_of(TV_ECHO) * 0.01f, 0.0f, 1.0f) : 0.0f; }
float tv_dip(void) { return t.p ? brk_clampf(set_of(TV_DIP) * 0.01f, 0.0f, 1.0f) : 0.0f; }
uint32_t tv_playing(void) { return p_now; }

void tv_start(uint32_t v, const int8_t *lock, int key, uint32_t at)
{
    uint32_t i;
    v %= TV_N;
    if (!p_p[v])
        return;
    for (i = 0; i < TV_LOCKS; i++)
        t.nlk[i] = lock ? lock[i] : TV_FREE;
    t.nkey = key != 0;
    t.nat = at;
    t.nx = (uint8_t)(v + 1u);
}
/* n samples (TV_BLOCK at most) of the one sounding: what they need decoded first, then read between, filtered, its level */
static void run(float *out, const float *duck, uint32_t n, float speed, int held)
{
    static int16_t pcm[2u * TV_BLOCK] BRK_POOL;
    uint32_t i = 0u, k, mode = p_set ? (uint32_t)p_set[t.v][TV_MODE] & 3u : 0u;
    float x = 0.0f, tail = t.tail;
    if (t.p) {
        int32_t flt = (int32_t)set_of(TV_FLT);
        const int16_t *q = pcm;
        uint32_t ph = t.ph, inc = (uint32_t)(65536.0f * brk_clampf((float)t.rate * (1.0f / 44100.0f) *
                                             brk_exp2f(set_of(TV_TUNE) * (1.0f / 12.0f)) * speed, 0.0f, 1.99f));
        float a = t.a, b = t.b, lo = t.lo, bd = t.bd, g = t.g, fade = t.key && !held && mode == TV_GATE ? 0.985f : 1.0f;
        float lvl = TV_GAIN * brk_clampf(set_of(TV_LVL) * 0.01f, 0.0f, 1.0f);
        float fc = flt ? 2.0f * brk_sin_turns(tv_flt_hz(flt) * (0.5f / 44100.0f)) : 0.0f;
        for (k = (ph + inc * n) >> 16; i < k; i++) {
            if (t.i >= t.n && t.key && held && mode == TV_LOOP) {   /* (round again) */
                t.i = 0u;
                t.st.pred = 0;
                t.st.index = 0u;
            }
            pcm[i] = t.i < t.n ? adpcm_at(&t.st, t.p, t.i) : 0;
            t.i++;
        }
        for (i = 0; i < n; i++) {
            float y;
            for (ph += inc; ph >= 65536u; ph -= 65536u) {
                a = b;
                b = (float)*q++ * (1.0f / 32768.0f);
            }
            y = a + (b - a) * (float)(int32_t)ph * (1.0f / 65536.0f);
            if (flt) {
                float h;
                lo += fc * bd;
                h = y - lo - 0.9f * bd;
                bd += fc * h;
                y = brk_clampf(flt > 0 ? h : lo, -0.9f, 0.9f);   /* (a flat-topped voice high-passed peaks half as
                                          * high again: cut back, or its echoes push the kick down) */
            }
            g *= fade;
            out[i] = x = y * lvl * g * (1.0f - duck[i]);
        }
        t.ph = ph;
        t.a = a;
        t.b = b;
        t.lo = lo;
        t.bd = bd;
        t.g = g;
        if (t.i > t.n + 1u || g < 0.002f)   /* (its last sample out, or let go and gone) */
            t.p = 0;
    } else
        for (; i < n; i++)
            out[i] = 0.0f;
    t.last = t.p ? x : 0.0f;
    if (tail != 0.0f) {                  /* (the one it cut, dying away: no click) */
        for (i = 0; i < n; i++) {
            out[i] += tail;
            tail *= 0.99f;
        }
        t.tail = brk_absf(tail) < 1e-4f ? 0.0f : tail;
    }
}
int tv_render(float *out, const float *duck, uint32_t n, float speed, int held)
{
    uint32_t at = 0u, i;
    if (t.p && p_p[t.v] != t.p) {        /* (taken away: the flash about to be written) */
        t.p = 0;
        t.tail += t.last;
        t.last = 0.0f;
    }
    if (!t.p && !t.nx && t.tail == 0.0f) {
        p_now = 0u;
        return 0;
    }
    if (t.nx) {
        at = t.nat < n ? t.nat : n;
        run(out, duck, at, speed, held);
        t.tail += t.last;
        t.v = (uint8_t)(t.nx - 1u);
        t.p = p_p[t.v];
        t.n = p_n[t.v];
        t.key = t.nkey;
        for (i = 0; i < TV_LOCKS; i++)
            t.lk[i] = t.nlk[i];
        t.g = 1.0f;
        t.a = t.b = t.lo = t.bd = t.last = 0.0f;
        t.rate = p_r[t.v];
        t.i = t.ph = 0u;
        t.st.pred = 0;
        t.st.index = 0u;
        t.nx = 0u;
    }
    run(out + at, duck + at, n - at, speed, held);
    p_now = t.p ? ((uint32_t)t.v + 1u) | (t.i < t.n ? t.i * 255u / t.n : 255u) << 8 : 0u;
    return 1;
}
