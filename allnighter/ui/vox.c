/* SPDX-License-Identifier: MPL-2.0 */
/* ALL NIGHTER's voices (app.c's unity): 16 slots of mono mu-law at 22.05 kHz in the flash's data windows, sent by the
 * VOX page (allnighter/site/vox.html) over USB-MIDI SysEx, played by the two VOX tracks.
 *
 *   0x93000           the directory: "ANV1", each zone's high water, 16 entries {at, len, crc, name}
 *   0x94000..0xB3FFF  zone A (XDATA0's last three sectors, then the data area up to ALL NIGHTER's settings)
 *   0xE5000..0xFBFFF  zone B (XDATA1)
 * A slot is written after everything written before it in its zone (the high water: never over old bytes not erased),
 * each sector erased as the writing enters it; CLEAR starts both zones again. In the XDATA windows an update record's
 * mark ("AT" at a sector's 0xF06) is never written: such a 'T' becomes 'U' (plat.h).
 *
 * SysEx (manufacturer 7D, then 'A' 'N', a command and a sequence byte; data 7 bits a byte, in groups of 7 behind their
 * high bits): 01 QUERY, 02 CLEAR, 03 BEGIN {slot, len, name[12]}, 04 DATA {offset, bytes <= 256}, 05 COMMIT {crc32 of
 * the bytes sent}, 06 DELETE {slot}. Each answered F0 7D 41 4E (40 | command) seq code [data] F7; code 0 done, 1 stop
 * the music first, 2 no room, 3 the flash refused, 4 the bytes don't check, 5 out of order. QUERY's data: each slot's
 * length and name, then the bytes free (u32). Writes only while nothing plays: an erase stops the sound. */
#define VX_N 16u
#define VX_RATE 22050u
#define VX_MAX (VX_RATE * 3u)            /* 3 s a slot */
#define VX_DIR 0x93000u
static const uint32_t VX_LO[2] = {0x94000u, 0xE5000u}, VX_HI[2] = {0xB4000u, 0xFC000u};
#define VX_MAGIC 0x31564E41u             /* "ANV1" */
typedef struct {
    uint32_t at, len, crc;
    char name[12];
} vx_ent_t;
typedef struct {
    uint32_t magic;
    uint32_t hw[2];                      /* each zone's high water */
    vx_ent_t e[VX_N];
} vx_dir_t;
static vx_dir_t vx_dir;
static const uint8_t *volatile vx_p[VX_N];   /* the render's: each slot's bytes (0: none) and length */
static volatile uint32_t vx_len[VX_N];

static uint32_t crc32_up(uint32_t c, const uint8_t *p, uint32_t n)   /* zlib's, running (start and end ~) */
{
    uint32_t k;
    while (n--) {
        c ^= *p++;
        for (k = 0; k < 8u; k++)
            c = c >> 1 ^ (0xEDB88320u & (0u - (c & 1u)));
    }
    return c;
}

static int vx_zone(uint32_t at, uint32_t len)   /* the zone [at, at+len) lies in, -1 none */
{
    uint32_t z;
    for (z = 0; z < 2u; z++)
        if (at >= VX_LO[z] && at <= VX_HI[z] && len <= VX_HI[z] - at)
            return (int)z;
    return -1;
}

static void vx_resolve(void)             /* main loop: the slots the render may play */
{
    uint32_t i;
    for (i = 0; i < VX_N; i++) {
        const vx_ent_t *e = &vx_dir.e[i];
        vx_p[i] = 0;
        vx_len[i] = e->len;
        vx_p[i] = e->len ? plat_data(e->at) : 0;
    }
}

static void vox_init(void)
{
    const uint8_t *d = plat_data(VX_DIR);
    uint32_t i;
    if (d)
        memcpy(&vx_dir, d, sizeof vx_dir);
    if (!d || vx_dir.magic != VX_MAGIC || vx_zone(VX_LO[0], vx_dir.hw[0] - VX_LO[0]) != 0 ||
        vx_zone(VX_LO[1], vx_dir.hw[1] - VX_LO[1]) != 1) {
        memset(&vx_dir, 0, sizeof vx_dir);
        vx_dir.hw[0] = VX_LO[0];
        vx_dir.hw[1] = VX_LO[1];
    }
    for (i = 0; i < VX_N; i++) {         /* each slot checked whole: a torn one is dropped */
        vx_ent_t *e = &vx_dir.e[i];
        const uint8_t *p;
        e->name[11] = 0;
        if (!e->len)
            continue;
        if (e->len > VX_MAX || vx_zone(e->at, e->len) < 0 || !(p = plat_data(e->at)) ||
            ~crc32_up(~0u, p, e->len) != e->crc)
            memset(e, 0, sizeof *e);
    }
    vx_resolve();
}

static uint32_t vox_used(void)           /* slots with a voice (bit i) */
{
    uint32_t i, m = 0;
    for (i = 0; i < VX_N; i++)
        if (vx_dir.e[i].len)
            m |= 1u << i;
    return m;
}
static uint32_t vox_free(void)
{
    return (VX_HI[0] - vx_dir.hw[0]) + (VX_HI[1] - vx_dir.hw[1]);
}

/* ---------------------------------------------------------------- players --- */
typedef struct {
    const uint8_t *p;
    uint32_t len, wait;                  /* its length (LENGTH applied), the samples before it starts */
    float pos, step, g;
    uint8_t on;
} vx_play_t;
static vx_play_t vp[2];

static uint32_t vox_pick(uint32_t r)     /* render: one of the slots with a voice, VX_N none */
{
    uint32_t i, n = 0, k;
    for (i = 0; i < VX_N; i++)
        n += vx_p[i] != 0;
    if (!n)
        return VX_N;
    k = r % n;
    for (i = 0; i < VX_N; i++)
        if (vx_p[i] && !k--)
            return i;
    return VX_N;
}

static void vox_start(uint32_t t, uint32_t slot, uint32_t at)   /* render: track VOX 1 + t plays slot */
{
    const uint8_t *p;
    vx_play_t *v = &vp[t & 1u];
    uint32_t tr = TR_VOX1 + (t & 1u), len;
    if (slot >= VX_N || !(p = vx_p[slot]) || ((set.cur.mutes | kill) >> tr & 1u))
        return;
    len = vx_len[slot];
    len = (uint32_t)((float)len * (0.08f + 0.92f * (float)set.cur.tp[tr][2] * (1.0f / 127.0f)));
    v->on = 0u;
    v->p = p;
    v->len = len < 2u ? 2u : len;
    v->pos = 0.0f;
    v->step = 0.5f * brk_exp2f(((float)set.cur.tp[tr][1] - 64.0f) * (1.0f / 64.0f));   /* (PITCH: +-1 octave) */
    v->wait = at;
    v->g = 1.0f;
    v->on = 1u;
    hits[tr]++;
}

static void vox_render(float *o1, float *o2, uint32_t n)
{
    uint32_t t, i;
    for (t = 0; t < 2u; t++) {
        vx_play_t *v = &vp[t];
        float *o = t ? o2 : o1, fade = (float)(v->len < 2000u ? v->len / 4u : 500u);
        for (i = 0; i < n; i++) {
            uint32_t q;
            float a, y;
            if (!v->on || v->wait) {
                if (v->wait)
                    v->wait--;
                o[i] = 0.0f;
                continue;
            }
            q = (uint32_t)v->pos;
            if (q + 1u >= v->len) {
                v->on = 0u;
                o[i] = 0.0f;
                continue;
            }
            a = tf_ulaw[v->p[q]];
            y = a + (v->pos - (float)q) * (tf_ulaw[v->p[q + 1u]] - a);
            if ((float)(v->len - q) < fade)   /* (its end faded: LENGTH's cut never clicks) */
                y *= (float)(v->len - q) / fade;
            o[i] = y;
            v->pos += v->step;
        }
    }
}

static void vox_panic(void)
{
    vp[0].on = vp[1].on = 0u;
}

/* ------------------------------------------------------------------ SysEx --- */
static struct {
    uint8_t on, slot, zone;
    uint32_t at, len, got, crc;
    char name[12];
} vx_up;

static uint32_t unpack7(const uint8_t *s, uint32_t n, uint8_t *d, uint32_t max)   /* bytes out */
{
    uint32_t k = 0, i, j;
    for (i = 0; i < n; i += 8u)
        for (j = 1; j < 8u && i + j < n && k < max; j++)
            d[k++] = (uint8_t)(s[i + j] | ((s[i] >> (j - 1u)) & 1u) << 7);
    return k;
}
static uint32_t pack7(const uint8_t *s, uint32_t n, uint8_t *d)   /* bytes out */
{
    uint32_t k = 0, i, j;
    for (i = 0; i < n; i += 7u) {
        uint32_t h = k++;
        d[h] = 0u;
        for (j = 0; j < 7u && i + j < n; j++) {
            d[h] |= (uint8_t)((s[i + j] >> 7) << j);
            d[k++] = s[i + j] & 0x7Fu;
        }
    }
    return k;
}
static uint32_t rd32(const uint8_t *p) { return p[0] | (uint32_t)p[1] << 8 | (uint32_t)p[2] << 16 | (uint32_t)p[3] << 24; }
static void wr32(uint8_t *p, uint32_t v)
{
    p[0] = (uint8_t)v;
    p[1] = (uint8_t)(v >> 8);
    p[2] = (uint8_t)(v >> 16);
    p[3] = (uint8_t)(v >> 24);
}

static void vx_reply(uint32_t cmd, uint32_t seq, uint32_t code, const uint8_t *d, uint32_t n)
{
    static uint8_t f[340];
    uint32_t k = 7u;
    f[0] = 0xF0u;
    f[1] = 0x7Du;
    f[2] = 0x41u;
    f[3] = 0x4Eu;
    f[4] = (uint8_t)(0x40u | cmd);
    f[5] = (uint8_t)(seq & 0x7Fu);
    f[6] = (uint8_t)code;
    if (d && n <= 280u)
        k += pack7(d, n, f + k);
    f[k++] = 0xF7u;
    (void)plat_sysex_send(f, k);
}

static int vx_write_dir(void)
{
    vx_dir.magic = VX_MAGIC;
    return plat_data_erase(VX_DIR) || plat_data_write(VX_DIR, &vx_dir, sizeof vx_dir);
}

static int vx_write(uint32_t at, uint8_t *b, uint32_t n)   /* into the zone, sectors erased as they are entered */
{
    uint32_t i, k;
    for (i = 0; i < n; i++)              /* (never an update record's mark: "AT" at a sector's 0xF06) */
        if (((at + i) & 0xFFFu) == 0xF07u && b[i] == 'T' && (i ? b[i - 1u] : *plat_data(at - 1u)) == 'A')
            b[i] = 'U';
    for (i = 0; i < n; i += k) {
        uint32_t a = at + i;
        k = 4096u - (a & 0xFFFu);
        k = k < n - i ? k : n - i;
        if (!(a & 0xFFFu) && plat_data_erase(a))
            return 1;
        if (plat_data_write(a, b + i, k))
            return 1;
    }
    return 0;
}

static int vox_busy(void)                /* something plays: no flash writes (they stall the sound) */
{
    return solo || (last_note_blk && blocks - last_note_blk < 400u) || vp[0].on || vp[1].on;
}

static void vox_said(const char *a, const char *b);   /* (screen.c: a message, and the VOX page redrawn) */

int app_sysex(const uint8_t *p, uint32_t n)
{
    static uint8_t u[300];
    uint32_t cmd, seq, len, code = 0u, i;
    if (n < 5u || p[0] != 0x7Du || p[1] != 0x41u || p[2] != 0x4Eu)
        return 0;
    cmd = p[3];
    seq = p[4];
    len = unpack7(p + 5, n - 5u, u, sizeof u);
    if (cmd == 1u) {                     /* QUERY */
        uint8_t d[VX_N * 16u + 4u];
        for (i = 0; i < VX_N; i++) {
            wr32(d + i * 16u, vx_dir.e[i].len);
            memcpy(d + i * 16u + 4u, vx_dir.e[i].name, 12u);
        }
        wr32(d + VX_N * 16u, vox_free());
        vx_reply(cmd, seq, 0u, d, sizeof d);
        return 1;
    }
    if (cmd < 2u || cmd > 6u)
        return 0;
    if (vox_busy()) {
        vx_reply(cmd, seq, 1u, 0, 0u);
        vox_said("VOX", "STOP FIRST");
        return 1;
    }
    if (cmd == 2u) {                     /* CLEAR */
        memset(&vx_dir, 0, sizeof vx_dir);
        vx_dir.hw[0] = VX_LO[0];
        vx_dir.hw[1] = VX_LO[1];
        vx_up.on = 0u;
        vx_resolve();
        code = vx_write_dir() ? 3u : 0u;
        vox_said("VOX", "CLEARED");
    } else if (cmd == 3u) {              /* BEGIN */
        uint32_t s = len >= 17u ? u[0] : VX_N, l = len >= 17u ? rd32(u + 1) : 0u, z;
        vx_up.on = 0u;
        if (s >= VX_N || !l || l > VX_MAX)
            code = 2u;
        for (z = 0; !code && z < 2u; z++)
            if (l <= VX_HI[z] - vx_dir.hw[z])
                break;
        if (!code && z >= 2u)
            code = 2u;
        if (!code) {
            vx_up.on = 1u;
            vx_up.slot = (uint8_t)s;
            vx_up.zone = (uint8_t)z;
            vx_up.at = vx_dir.hw[z];
            vx_up.len = l;
            vx_up.got = 0u;
            vx_up.crc = ~0u;
            memcpy(vx_up.name, u + 5, 11u);
            vx_up.name[11] = 0;
            vx_dir.hw[z] += l;           /* (the high water written now: a transfer cut off, the FM-1 off, its
                                          * bytes are never written over without an erase) */
            vx_p[s] = 0;                 /* (the old voice of this slot stops being played) */
            if (vx_write_dir()) {
                code = 3u;
                vx_up.on = 0u;
            } else
                vox_said("VOX", "RECEIVING");
        }
    } else if (cmd == 4u) {              /* DATA */
        uint32_t off = len >= 4u ? rd32(u) : ~0u, k = len - 4u;
        if (!vx_up.on || len < 5u || off != vx_up.got || k > 256u || k > vx_up.len - vx_up.got)
            code = 5u;
        else {
            vx_up.crc = crc32_up(vx_up.crc, u + 4, k);
            if (vx_write(vx_up.at + off, u + 4, k)) {
                code = 3u;
                vx_up.on = 0u;
            } else
                vx_up.got += k;
        }
    } else if (cmd == 5u) {              /* COMMIT: the bytes checked, then in the directory */
        if (!vx_up.on || len < 4u || vx_up.got != vx_up.len)
            code = 5u;
        else if (~vx_up.crc != rd32(u))
            code = 4u;
        else {
            vx_ent_t *e = &vx_dir.e[vx_up.slot];
            const uint8_t *q = plat_data(vx_up.at);
            e->at = vx_up.at;
            e->len = vx_up.len;
            e->crc = q ? ~crc32_up(~0u, q, vx_up.len) : 0u;
            memcpy(e->name, vx_up.name, 12u);
            code = vx_write_dir() ? 3u : 0u;
            vx_resolve();
            vox_said(e->name, "LOADED");
        }
        vx_up.on = 0u;
    } else if (cmd == 6u) {              /* DELETE */
        if (len < 1u || u[0] >= VX_N)
            code = 5u;
        else {
            memset(&vx_dir.e[u[0]], 0, sizeof(vx_ent_t));
            vx_resolve();
            code = vx_write_dir() ? 3u : 0u;
        }
    }
    if (code > 1u)
        vox_said("VOX", code == 2u ? "NO ROOM" : code == 4u ? "DOESN'T CHECK" : code == 3u ? "FLASH" : "ORDER");
    vx_reply(cmd, seq, code, 0, 0u);
    return 1;
}
