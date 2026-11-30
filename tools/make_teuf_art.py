#!/usr/bin/env python3
# SPDX-License-Identifier: MPL-2.0
"""TEUF's pictures, drawn from nothing (no photo, no one's artwork): the lettering TAWA in blocky pixels filled with raw
meat (deep reds, the fat's pink-white marbling), on organic cells (an acrylic pour's: flesh pinks, plum, rims of acid
green) and a crumpled foil's edge. Written in make_egg.py's format, a 16-colour palette of their own:

  app/splash_data.h   SPLASH, 240 x 228: the cells, the lettering, FREE PARTY under it
  app/title_data.h    TITLE, the lettering alone (the start screen)
  app/face_data.h     FACE, 64 x 64 greys in a disc (the VINYL BREAK record's label)

    python3 tools/make_teuf_art.py [--preview DIR]

The same picture every run (fixed seeds). Needs numpy and Pillow.
"""
import argparse
from pathlib import Path

import numpy as np
from PIL import Image

ROOT = Path(__file__).resolve().parent.parent

# the letters, six cells wide and ten tall (#: meat)
GLYPHS = {
    "T": ["######", "######", "..##..", "..##..", "..##..", "..##..", "..##..", "..##..", "..##..", "..##.."],
    "E": ["######", "######", "##....", "##....", "#####.", "#####.", "##....", "##....", "######", "######"],
    "U": ["##..##", "##..##", "##..##", "##..##", "##..##", "##..##", "##..##", "##..##", "######", ".####."],
    "A": [".####.", "######", "##..##", "##..##", "######", "######", "##..##", "##..##", "##..##", "##..##"],
    "W": ["##..##", "##..##", "##..##", "##..##", "##..##", "######", "######", "######", "######", "##..##"],
    "F": ["######", "######", "##....", "##....", "#####.", "#####.", "##....", "##....", "##....", "##...."],
}


def noise(h, w, cells, rng):
    """value noise: a random grid of cells x cells, smoothly scaled up"""
    g = rng.random((cells + 3, cells + 3))
    y = np.linspace(0, cells, h, endpoint=False)
    x = np.linspace(0, cells, w, endpoint=False)
    yi, xi = y.astype(int), x.astype(int)
    fy, fx = y - yi, x - xi
    fy, fx = fy * fy * (3 - 2 * fy), fx * fx * (3 - 2 * fx)
    a = g[yi][:, xi]
    b = g[yi][:, xi + 1]
    c = g[yi + 1][:, xi]
    d = g[yi + 1][:, xi + 1]
    top = a + (b - a) * fx[None, :]
    bot = c + (d - c) * fx[None, :]
    return top + (bot - top) * fy[:, None]


def fbm(h, w, base, octaves, rng):
    out, amp, tot = np.zeros((h, w)), 1.0, 0.0
    for o in range(octaves):
        out += amp * noise(h, w, base * 2 ** o, rng)
        tot += amp
        amp *= 0.5
    return out / tot


def meat(h, w, seed):
    """raw meat: deep to bright reds, the fat's veins pink-white, dark pores, a wet glint here and there"""
    rng = np.random.default_rng(seed)
    n = fbm(h, w, 3, 5, rng)
    warp = fbm(h, w, 2, 3, rng)
    v = fbm(h, w, 4, 4, rng)
    v = np.roll(v, int(warp.mean() * 7), axis=1) * 0.6 + warp * 0.4
    ridge = 1.0 - np.abs(2.0 * v - 1.0)
    fat = np.clip((ridge - 0.86) / 0.12, 0, 1)
    pore = fbm(h, w, 24, 2, rng)
    dark, bright = np.array([92, 10, 22.0]), np.array([212, 44, 64.0])
    t = np.clip((n - 0.3) / 0.45, 0, 1)[..., None]
    img = dark + (bright - dark) * t
    img = img + (np.array([246, 206, 212.0]) - img) * fat[..., None]
    img = img * (1.0 - 0.45 * np.clip((pore - 0.62) / 0.1, 0, 1))[..., None]
    glint = rng.random((h, w)) > 0.992
    img[glint] = [255, 226, 230]
    return np.clip(img, 0, 255)


def pnoise(n, cells, rng):
    """value noise on an n x n tile that wraps (its grid read modulo cells)"""
    g = rng.random((cells, cells))
    t = np.arange(n) * cells / n
    i, f = t.astype(int), t - t.astype(int)
    f = f * f * (3 - 2 * f)
    j = (i + 1) % cells
    a, b, c, d = g[i][:, i], g[i][:, j], g[j][:, i], g[j][:, j]
    top = a + (b - a) * f[None, :]
    bot = c + (d - c) * f[None, :]
    return top + (bot - top) * f[:, None]


def meat_tile(n, seed):
    """MEAT's letters: raw meat that tiles, a raw red marbled with fat, lightened toward the paper (the words over it)"""
    rng = np.random.default_rng(seed)
    fb = lambda base, octs: sum(0.5 ** o * pnoise(n, base * 2 ** o, rng) for o in range(octs)) / sum(0.5 ** o for o in range(octs))
    body, vein = fb(2, 4), fb(6, 3)
    ridge = 1.0 - np.abs(2.0 * vein - 1.0)
    fat = np.clip((ridge - 0.8) / 0.16, 0, 1)
    t = np.clip((body - 0.3) / 0.45, 0, 1)[..., None]
    img = np.array([150, 28, 40.0]) + (np.array([214, 70, 82.0]) - np.array([150, 28, 40.0])) * t
    img = img + (np.array([246, 212, 214.0]) - img) * fat[..., None]
    return np.clip(img + (np.array([244, 241, 238.0]) - img) * 0.12, 0, 255)


SWAG = [".#.#. .#### #...# .###. .####", ".#.#. #.... #...# #...# #....", "##### #.... #...# #...# #....",
        ".#.#. .###. #.#.# ##### #.###", "##### ....# #.#.# #...# #...#", ".#.#. ....# ##.## #...# #...#",
        ".#.#. ####. #...# #...# .###."]


def swag_mask(seed):
    """MEAT's background: #SWAG, tall pixel letters with ragged pixel edges, 240 x 240, 1 bit"""
    rng = np.random.default_rng(seed)
    m = np.zeros((240, 240), bool)
    cw, ch, x0, y0 = 8, 22, 4, 43
    for r, row in enumerate(SWAG):
        for c, v in enumerate(row):
            if v == "#":
                m[y0 + r * ch:y0 + (r + 1) * ch, x0 + c * cw:x0 + (c + 1) * cw] = True
    edge = m ^ np.roll(m, 4, 0) | m ^ np.roll(m, 4, 1)
    for y, x in zip(*np.nonzero(edge)):
        if rng.random() < 0.006:
            m[y & ~3:(y & ~3) + 4, x & ~3:(x & ~3) + 4] = rng.random() < 0.5
    return m


def foil_tile(n, seed):
    """the blocks' ground: crumpled foil, dark (the words over it stay readable), cold, a pink glint"""
    rng = np.random.default_rng(seed)
    h = sum(0.6 ** o * pnoise(n, 4 * 2 ** o, rng) for o in range(4))
    gy, gx = np.gradient(np.tile(h, (3, 3)))
    gy, gx = gy[n:2 * n, n:2 * n], gx[n:2 * n, n:2 * n]
    lit = np.clip(0.5 + 9.0 * (gx * 0.7 - gy * 0.7), 0, 1) ** 1.6
    img = np.array([18, 16, 20.0]) + np.array([30, 30, 36.0]) * lit[..., None]
    glint = np.clip((lit - 0.88) / 0.12, 0, 1)[..., None]
    return np.clip(img + glint * np.array([22, 20, 24.0]), 0, 255)


def cell_tile(n, seed, inside, wall, count=11):
    """the acrylic pour's cells, tiling: each cell's middle bright, its wall darker, a gloss on it"""
    rng = np.random.default_rng(seed)
    pts = rng.random((count, 2)) * n
    y, x = np.mgrid[0:n, 0:n].astype(float)
    d = []
    for py, px in pts:
        dy = np.abs(y - py); dy = np.minimum(dy, n - dy)
        dx = np.abs(x - px); dx = np.minimum(dx, n - dx)
        d.append(np.hypot(dy, dx))
    d = np.sort(np.stack(d), axis=0)
    edge = np.clip((d[1] - d[0]) / 5.0, 0, 1)[..., None]
    gloss = np.clip(1.0 - d[0] / (0.35 * n / np.sqrt(count)), 0, 1)[..., None] ** 3
    img = np.array(wall, float) + (np.array(inside, float) - np.array(wall, float)) * edge
    return np.clip(img + gloss * 60.0, 0, 255)


def tile_c(name, m, what):
    px = [(int(r) >> 3) << 11 | (int(g) >> 2) << 5 | int(b) >> 3 for r, g, b in m.reshape(-1, 3)]
    out = f"/* {what} */\nstatic const uint16_t {name}[{len(px)}] = {{\n"
    for i in range(0, len(px), 16):
        out += "    " + ", ".join(f"0x{v:04X}" for v in px[i:i + 16]) + ",\n"
    return out + "};\n"


def cells(h, w, seed, count=95):
    """an acrylic pour's cells: round, packed, flesh pinks and plum, each with a dark eye and a rim of acid green; between
    them a dark web, veined acid"""
    rng = np.random.default_rng(seed)
    pts = rng.random((count, 2)) * [h, w]
    yy, xx = np.mgrid[0:h, 0:w]
    d = np.sqrt((yy[..., None] - pts[:, 0]) ** 2 + (xx[..., None] - pts[:, 1]) ** 2)
    idx = np.argsort(d, axis=2)
    d1 = np.take_along_axis(d, idx[..., :1], 2)[..., 0]
    d2 = np.take_along_axis(d, idx[..., 1:2], 2)[..., 0]
    own = idx[..., 0]
    pd = np.sqrt(((pts[:, None, :] - pts[None, :, :]) ** 2).sum(-1)) + np.eye(count) * 1e9
    rad = pd.min(axis=1) * 0.5 * (0.86 + 0.14 * rng.random(count))
    r = rad[own]
    cols = np.array([[238, 120, 150], [225, 60, 84], [110, 26, 80], [250, 190, 205], [190, 34, 54], [140, 20, 36]], float)
    cc = cols[rng.integers(0, len(cols), count)][own]
    img = np.zeros((h, w, 3)) + [40, 6, 14]
    web = np.clip(1.0 - np.abs((d2 - d1) - 1.0) / 1.2, 0, 1) * (rng.random((h, w)) < 0.7)
    img = img + (np.array([96, 150, 30.0]) - img) * web[..., None]
    inside = d1 < r
    eye = np.clip(1.0 - d1 / (0.42 * r), 0, 1)
    body = cc * (1.0 - 0.75 * eye)[..., None] + np.array([40, 6, 14.0]) * (0.75 * eye)[..., None]
    rim = (d1 > r - 2.6) & inside
    img[inside] = body[inside]
    img[rim] = [176, 255, 64]
    img[(d1 > r - 1.0) & inside] = [96, 150, 30]
    glint = inside & (np.abs(yy - (pts[own, 0] - 0.5 * r)) < 1.2) & (np.abs(xx - (pts[own, 1] - 0.4 * r)) < 1.6)
    img[glint] = [255, 238, 240]
    return np.clip(img, 0, 255)


def foil(h, w, seed):
    """crumpled foil: creases lit from the top left, silver with a cold cast"""
    rng = np.random.default_rng(seed)
    f = np.zeros((h, w))
    for base in (3, 6, 12, 24):
        f += np.abs(fbm(h, w, base, 2, rng) - 0.5) * (8.0 / base)
    gy, gx = np.gradient(f)
    shade = np.clip(0.55 - 9.0 * (gx + gy) + 0.25 * f, 0, 1)
    return np.clip(np.stack([shade * 230 + 20, shade * 232 + 22, shade * 240 + 28], -1), 0, 255)


def lettering(word, cw, ch, gap, seed):
    """the word's mask: its cells, their edges bitten here and there, as pixel art run through a meat grinder"""
    rng = np.random.default_rng(seed)
    cols = len(word) * 6 + (len(word) - 1) * gap
    m = np.zeros((10 * ch, cols * cw), bool)
    x0 = 0
    for c in word:
        for r, row in enumerate(GLYPHS[c]):
            for k, v in enumerate(row):
                if v == "#":
                    m[r * ch:(r + 1) * ch, (x0 + k) * cw:(x0 + k + 1) * cw] = True
        x0 += 6 + gap
    edge = m & ~(np.roll(m, 1, 0) & np.roll(m, -1, 0) & np.roll(m, 1, 1) & np.roll(m, -1, 1))
    q = max(2, cw // 3)
    for y, x in zip(*np.nonzero(edge)):
        if rng.random() < 0.035:
            m[max(0, y - q):y + q, max(0, x - q):x + q] = rng.random() < 0.5
    return m


PALETTE = [(0, 0, 0), (40, 6, 14), (92, 12, 24), (140, 20, 36), (190, 34, 54), (225, 60, 84), (238, 120, 150),
           (250, 190, 205), (255, 238, 240), (110, 26, 80), (176, 255, 64), (96, 150, 30), (70, 72, 80),
           (150, 154, 166), (215, 220, 232), (255, 170, 60)]   # black (not drawn), the meat's reds, the fat, plum, acid
                                                              # green, the foil's greys, an ember


def quantize16(img, dither=True):
    """to TEUF's 16 colours (index 0 black: not drawn, the screen's black)"""
    pal = Image.new("P", (1, 1))
    pal.putpalette([v for c in PALETTE for v in c] + [0, 0, 0] * (256 - len(PALETTE)))
    q = Image.fromarray(img.astype(np.uint8), "RGB").quantize(
        palette=pal, dither=Image.Dither.FLOYDSTEINBERG if dither else Image.Dither.NONE)
    px = np.array(q)
    px[img.max(axis=2) < 14] = 0
    return px, PALETTE


def rle_header(px, pal, name, src, path):
    h, w = px.shape
    data = bytearray()
    for y in range(h):
        x = 0
        while x < w:
            c, r = px[y, x], 1
            while x + r < w and px[y, x + r] == c and r < 16:
                r += 1
            data.append((r - 1) << 4 | int(c))
            x += r
    pal565 = ", ".join(f"0x{((r >> 3) << 11) | ((g >> 2) << 5) | (b >> 3):04X}u" for r, g, b in pal)
    body = ",".join(("\n    " if i % 24 == 0 else " ") + f"0x{b:02X}" for i, b in enumerate(data))
    path.write_text(
        "/* SPDX-License-Identifier: MPL-2.0 */\n"
        f"/* TEUF: {name}, made by tools/make_teuf_art.py ({src}): {w} x {h}, 16 colours, {len(data)} bytes. "
        "Regenerate it, don't edit it. */\n"
        "#pragma once\n#include <stdint.h>\n"
        f"#define {name}_W {w}\n#define {name}_H {h}\n"
        f"static const uint16_t {name}_PAL[16] = {{{pal565}}};\n"
        f"static const uint8_t {name}_RLE[{len(data)}] = {{{body}\n}};\n")
    print(f"{path.relative_to(ROOT)}: {name} {w} x {h}, {len(data)} bytes")


def preview(px, pal, path):
    Image.fromarray(np.array(pal, np.uint8)[px], "RGB").resize((px.shape[1] * 2, px.shape[0] * 2), Image.NEAREST).save(path)


def main():
    ap = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    ap.add_argument("--preview", type=Path, help="a directory for PNGs of the three")
    a = ap.parse_args()

    # the title: the lettering alone, 7 x 6 cells -> 189 x 60
    m = lettering("TAWA", 7, 6, 1, 7)
    t = meat(*m.shape, 11)
    t[~m] = 0
    tpx, tpal = quantize16(t)
    rle_header(tpx, tpal, "TITLE", "the lettering", ROOT / "app/title_data.h")

    # the splash: the cells, darker, the lettering big with a foil edge, a band of foil under it
    H, W = 228, 240
    img = cells(H, W, 5) * 0.7
    m = lettering("TAWA", 8, 8, 1, 3)               # 216 x 80
    y0, x0 = 54, (W - m.shape[1]) // 2
    big = np.zeros((H, W), bool)
    big[y0:y0 + m.shape[0], x0:x0 + m.shape[1]] = m
    halo = big.copy()
    for dy, dx in ((-3, 0), (3, 0), (0, -3), (0, 3), (-2, -2), (2, 2), (-2, 2), (2, -2)):
        halo |= np.roll(np.roll(big, dy, 0), dx, 1)
    fl = foil(H, W, 9)
    img[halo & ~big] = fl[halo & ~big]
    img[halo & ~big] *= 0.9
    shadow = np.roll(np.roll(halo, 4, 0), 3, 1) & ~halo
    img[shadow] *= 0.25
    mt = meat(H, W, 13)
    img[big] = mt[big]
    band = np.zeros((H, W), bool)
    band[170:174, 20:220] = True
    img[band] = fl[band]
    spx, spal = quantize16(img)
    rle_header(spx, spal, "SPLASH", "cells, lettering, foil", ROOT / "app/splash_data.h")

    # the record's label: the cells, grey, in a disc
    n = 64
    c = cells(n, n, 21, count=9).mean(axis=2)
    c = (c - c.min()) / (c.max() - c.min() + 1e-9)
    yy, xx = np.mgrid[0:n, 0:n]
    disc = (yy - 31.5) ** 2 + (xx - 31.5) ** 2 <= 31.5 ** 2
    g = np.where(disc, np.maximum(1, (c * 15).astype(int)), 0)
    data = [int(g[y, x]) << 4 | int(g[y, x + 1]) for y in range(n) for x in range(0, n, 2)]
    with open(ROOT / "app/face_data.h", "w") as f:
        f.write("/* SPDX-License-Identifier: MPL-2.0 */\n")
        f.write(f"/* TEUF: FACE, made by tools/make_teuf_art.py: {n} x {n}, 16 greys, two pixels a byte (0 outside the "
                "circle): the record's label, the cells. Regenerate it, don't edit it. */\n")
        f.write(f"#pragma once\n#include <stdint.h>\n#define FACE_N {n}\n")
        f.write(f"static const uint8_t FACE_PX[{len(data)}] = {{\n")
        for i in range(0, len(data), 16):
            f.write("    " + ", ".join(f"0x{b:02X}" for b in data[i:i + 16]) + ",\n")
        f.write("};\n")
    print(f"app/face_data.h: FACE {n} x {n}")

    # CHAIR's textures (ui/common.c meat_under): the meat under the black, the foil on the blocks, the pour's cells on
    # what sounds (acid green), glossy flesh on the red
    m = cell_tile(128, 23, (92, 12, 32), (14, 1, 6), 17)   # (the background: dark glossy flesh, Caserman's cells)
    tiles = {"foil": foil_tile(64, 5), "cell": cell_tile(64, 9, (150, 235, 40), (40, 96, 14)),
             "flesh": cell_tile(64, 17, (235, 60, 92), (120, 18, 40), 7)}
    with open(ROOT / "app/meat_data.h", "w") as f:
        f.write("/* SPDX-License-Identifier: MPL-2.0 */\n")
        f.write("/* TEUF: CHAIR's textures, made by tools/make_teuf_art.py, RGB565, tiling (ui/common.c). Regenerate them, "
                "don't edit them. */\n")
        f.write("#pragma once\n#include <stdint.h>\n#define MEAT_N 128u\n#define TEX_N 64u\n")
        f.write(tile_c("MEAT_PX", m, "the background's flesh, 128 x 128"))
        f.write(tile_c("FOIL_PX", tiles["foil"], "the foil, 64 x 64"))
        f.write(tile_c("CELL_PX", tiles["cell"], "the acid pour's cells, 64 x 64"))
        f.write(tile_c("FLESH_PX", tiles["flesh"], "glossy flesh, 64 x 64"))
        f.write(tile_c("RAW_PX", meat_tile(128, 31), "MEAT's raw meat, 128 x 128"))
        bits = np.packbits(swag_mask(7), axis=1, bitorder="little").reshape(-1)
        f.write(f"/* MEAT's #SWAG, 240 x 240, a bit a pixel (30 bytes a row) */\nstatic const uint8_t SWAG_BITS[{len(bits)}] = {{\n")
        for i in range(0, len(bits), 24):
            f.write("    " + ", ".join(f"0x{v:02X}" for v in bits[i:i + 24]) + ",\n")
        f.write("};\n")
    if a.preview:
        from PIL import Image
        Image.fromarray(np.tile(m, (2, 2, 1)).astype(np.uint8)).save(a.preview / "meat.png")
        sw = swag_mask(7)[..., None]
        raw = np.tile(meat_tile(128, 31), (2, 2, 1))[:240, :240]
        Image.fromarray(np.where(sw, raw, np.array([244, 241, 238.0])).astype(np.uint8)).save(a.preview / "swag.png")
        Image.fromarray(np.concatenate([np.tile(t, (2, 2, 1)) for t in tiles.values()], 1).astype(np.uint8)).save(
            a.preview / "tiles.png")
    print("app/meat_data.h: MEAT 128 x 128")

    if a.preview:
        a.preview.mkdir(parents=True, exist_ok=True)
        preview(tpx, tpal, a.preview / "title.png")
        preview(spx, spal, a.preview / "splash.png")
        Image.fromarray((g * 17).astype(np.uint8), "L").resize((256, 256), Image.NEAREST).save(a.preview / "face.png")


if __name__ == "__main__":
    main()
