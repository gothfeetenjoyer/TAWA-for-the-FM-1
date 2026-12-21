#!/usr/bin/env python3
# SPDX-License-Identifier: MPL-2.0
"""TAWA's look, "La chair qui danse": the pictures in flash (app/art_data.h), from the player's photos.

Sixteen colours, dried blood to bone (ART_PAL); every picture is 4 bits a pixel into them, or 1 bit (a relic, a word):
  GROUND   the blood wall behind every page (240 x 240)
  WOOD     the rotten wood under the header (240 x 28)
  BARK     the red bark of the boxes, a 64 x 64 tile
  RELIC    each page's stamp, dark, behind what it draws (lips, Buddha, hands, OM, a starburst, a rose, waves)
  WORD     the header's word for each part (LIVE, SONG ...), Rubik Wet Paint (tools/fonts, OFL)
  SPLASH   the start (the starburst, the hands, the mouth, the rose, the name dripping)
  DRIP     how far the header drips, column by column
and for the web (the installer, the site's front page): app/site/tawa_splash.png (SPLASH x3), tawa_bark.png (BARK x4), sets-192.png and sets-512.png (the sets page's icons)

The photos are not in the repository (the player's own): python3 tools/make_tawa_art.py PHOTOS_DIR [--preview DIR]
"""
import random
import sys
from pathlib import Path

from PIL import Image, ImageDraw, ImageFilter, ImageFont, ImageOps

ROOT = Path(__file__).resolve().parent.parent
WET = ROOT / "tools/fonts/RubikWetPaint-Regular.ttf"
BAR_S = ROOT / "base/assets/fonts/BarlowSemiCondensed-SemiBold.ttf"

PAL = [("BLOOD0", (18, 6, 6)), ("BLOOD1", (40, 11, 12)), ("BLOOD2", (58, 15, 16)), ("BORD", (80, 20, 24)),
       ("BORD2", (112, 28, 32)), ("RUST", (142, 58, 36)), ("FLESH", (190, 106, 88)), ("BONE", (232, 216, 186)),
       ("WOOD", (170, 140, 100)), ("BILE", (206, 198, 88)), ("BILE2", (128, 124, 50)), ("BRUISE", (86, 44, 74)),
       ("ROSE", (146, 76, 104)), ("MOSS", (106, 114, 84)), ("PUS", (226, 186, 110)), ("SCAB", (30, 12, 11))]
IDX = {n: i for i, (n, _) in enumerate(PAL)}


def c(n):
    return PAL[IDX[n]][1]


def palimg(names=None):
    p = Image.new("P", (1, 1))
    flat = []
    for n, rgb in PAL:
        flat += list(rgb) if (names is None or n in names) else list(c(names[0]))
    p.putpalette(flat)
    return p


def quant(im, names=None, dither=True):
    """to the palette's indices (names: only those colours)"""
    return im.convert("RGB").quantize(palette=palimg(names),
                                      dither=Image.Dither.FLOYDSTEINBERG if dither else Image.Dither.NONE)


def ramp(gray, stops):
    lut = [[], [], []]
    for v in range(256):
        col = stops[-1][1]
        for i in range(len(stops) - 1):
            a, ca = stops[i]
            b, cb = stops[i + 1]
            if a <= v <= b:
                t = (v - a) / max(1, b - a)
                col = tuple(round(ca[k] + (cb[k] - ca[k]) * t) for k in range(3))
                break
        for k in range(3):
            lut[k].append(col[k])
    g = gray.convert("L")
    return Image.merge("RGB", [g.point(lut[k]) for k in range(3)])


def square(im):
    w, h = im.size
    s = min(w, h)
    return im.crop(((w - s) // 2, (h - s) // 2, (w - s) // 2 + s, (h - s) // 2 + s))


class Art:
    def __init__(self, photos):
        self.p = Path(photos)

    def photo(self, name, size=240, crop=None):
        im = Image.open(self.p / f"{name}.jpg").convert("RGB")
        if crop:
            im = im.crop(crop)
        return square(im).resize((size, size), Image.LANCZOS)

    def mask(self, name, size, thresh=128, crop=None):
        """a relic: the dark of a picture, 1 bit, cropped to what it holds"""
        im = Image.open(self.p / f"{name}.jpg").convert("L")
        if crop:
            im = im.crop(crop)
        bb = ImageOps.invert(im).point(lambda v: 255 if v > 255 - thresh else 0).getbbox()
        if bb:
            im = im.crop(bb)
        im.thumbnail((size, size), Image.LANCZOS)
        return im.point(lambda v: 255 if v < thresh else 0).convert("1")

    def ground(self):
        g = ImageOps.autocontrast(self.photo("51bd2d21").convert("L"), cutoff=1)
        return ramp(g, [(0, c("BLOOD0")), (110, c("BLOOD1")), (185, c("BLOOD2")), (235, c("BORD")), (255, c("BORD2"))])

    def bark(self):
        g = ImageOps.autocontrast(self.photo("706c99db", 128).convert("L"), cutoff=1).crop((0, 0, 64, 64))
        return ramp(g, [(0, c("BLOOD0")), (110, c("SCAB")), (190, c("BLOOD1")), (235, c("BLOOD2")), (255, c("BORD2"))])

    def wood(self):
        g = ImageOps.autocontrast(self.photo("abb6b46b").convert("L"), cutoff=1)
        w = ramp(g, [(0, c("BLOOD0")), (60, c("BLOOD1")), (130, c("BORD")), (200, c("RUST")), (240, c("WOOD")),
                     (255, c("BONE"))]).crop((0, 60, 240, 88))
        return Image.blend(w, Image.new("RGB", w.size, c("BLOOD0")), 0.6)

    def hands(self, size):
        im = Image.open(self.p / "6e66e625.jpg").convert("L")
        im.thumbnail((size, size), Image.LANCZOS)
        return im.point(lambda v: 255 if v < 170 else 0).convert("1")

    def rose(self, size):
        im = Image.open(self.p / "ae98c51d.jpg").convert("RGB")
        m = im.convert("L").point(lambda v: 255 if v < 235 else 0).filter(ImageFilter.MinFilter(3))
        im.thumbnail((size, size), Image.LANCZOS)
        return im, m.resize(im.size).point(lambda v: 255 if v > 128 else 0)

    def splash(self):
        im = self.ground()
        m = self.mask("bbdf3fea", 250, crop=(100, 200, 640, 720))
        im.paste(Image.new("RGB", m.size, c("BORD2")), (-5, -20), m)
        h = Image.open(self.p / "6e66e625.jpg").convert("RGB")
        h.thumbnail((210, 210), Image.LANCZOS)
        hm = h.convert("L").point(lambda v: 255 if v < 200 else 0)
        hg = ramp(ImageOps.autocontrast(h.split()[1]), [(0, c("BLOOD0")), (110, c("BORD")), (200, c("FLESH")),
                                                        (255, c("PUS"))])
        im.paste(hg, (40, 60), hm)
        lm = self.mask("4353a786", 150)
        im.paste(Image.new("RGB", lm.size, c("BONE")), (8, 118), lm)
        r, rm = self.rose(92)
        im.paste(r, (150, 4), rm)
        d = ImageDraw.Draw(im)
        f = ImageFont.truetype(str(WET), 78)
        d.text((10, 170), "TAWA", font=f, fill=c("BLOOD0"))
        d.text((7, 165), "TAWA", font=f, fill=c("BILE"))
        fx = ImageFont.truetype(str(BAR_S), 12)
        d.text((154, 104), "FREE PARTY", font=fx, fill=c("BONE"))
        d.text((154, 118), "MACHINE", font=fx, fill=c("BONE"))
        return im


# each page's relic: picture, size, where, its colour (app: RL_*)
RELICS = [("LIPS", "4353a786", 210, (15, 105), "BLOOD0", {}),
          ("BUDDHA", "78983b6a", 200, (52, 40), "BLOOD0", {"thresh": 110}),
          ("HANDS", None, 230, (10, 40), "BLOOD0", {}),
          ("OM", "013c8084", 220, (10, 34), "BLOOD0", {}),
          ("STAR", "bbdf3fea", 230, (10, 30), "BORD", {"crop": (100, 200, 640, 720)}),
          ("ROSE", None, 150, (90, 40), "BLOOD0", {}),
          ("WAVES", "e7ebd78d", 240, (0, 0), "BLOOD1", {})]
WORDS = ["LIVE", "SONG", "SOUNDS", "MIX", "EFFECTS", "SYSTEM", "PATTERN", "ARP", "KICK", "DRUMS"]


def pack4(im):
    """4 bits a pixel, the left one in the high bits"""
    px = list(im.get_flattened_data()) if hasattr(im, "get_flattened_data") else list(im.getdata())
    return bytes((px[i] << 4) | px[i + 1] for i in range(0, len(px), 2))


def pack1(m):
    """1 bit a pixel, rows padded to bytes, the left one in bit 7"""
    w, h = m.size
    out = bytearray()
    for y in range(h):
        for x0 in range(0, w, 8):
            b = 0
            for k in range(8):
                if x0 + k < w and m.getpixel((x0 + k, y)):
                    b |= 0x80 >> k
            out.append(b)
    return bytes(out)


def word(s):
    f = ImageFont.truetype(str(WET), 19 if len(s) <= 6 else 15)
    bb = f.getbbox(s)
    im = Image.new("L", (bb[2] - bb[0] + 1, bb[3] - bb[1] + 1), 0)
    ImageDraw.Draw(im).text((-bb[0], -bb[1]), s, font=f, fill=255)
    return im.point(lambda v: 255 if v > 110 else 0).convert("1")


def carr(name, data, typ="uint8_t", per=24):
    rows = [", ".join(f"0x{b:02X}u" for b in data[i:i + per]) for i in range(0, len(data), per)]
    return f"static const {typ} {name}[{len(data)}] = {{\n    " + ",\n    ".join(rows) + "\n};\n"


def rgb565(rgb):
    r, g, b = rgb
    return (r >> 3) << 11 | (g >> 2) << 5 | b >> 3


def main():
    a = Art(sys.argv[1])
    prev = Path(sys.argv[sys.argv.index("--preview") + 1]) if "--preview" in sys.argv else None
    ground = quant(a.ground(), ["BLOOD0", "BLOOD1", "BLOOD2", "BORD", "BORD2"])
    wood = quant(a.wood())
    bark = quant(a.bark(), ["BLOOD0", "SCAB", "BLOOD1", "BLOOD2", "BORD2"])
    splash = quant(a.splash())
    out = ["/* SPDX-License-Identifier: MPL-2.0 */",
           "/* TAWA's look, \"La chair qui danse\" (tools/make_tawa_art.py, from the player's photos: do not edit) */",
           "#pragma once", "#include <stdint.h>", ""]
    out.append("static const uint16_t ART_PAL[16] = {" + ", ".join(f"0x{rgb565(v):04X}u" for _, v in PAL) + "};")
    out.append("enum { " + ", ".join(f"A_{n}" for n, _ in PAL) + " };")
    out.append(carr("GROUND_4B", pack4(ground)))
    out.append(carr("WOOD_4B", pack4(wood)))
    out.append(carr("BARK_4B", pack4(bark)))
    out.append(carr("SPLASH_4B", pack4(splash)))
    bits, rl = bytearray(), []
    for name, pic, size, (x, y), col, kw in RELICS:
        m = a.hands(size) if name == "HANDS" else a.rose(size)[1].convert("1") if name == "ROSE" else \
            a.mask(pic, size, **kw)
        m = m.crop((0, 0, min(m.size[0], 240 - x), min(m.size[1], 240 - y)))
        rl.append((name, x, y, m.size[0], m.size[1], col, len(bits)))
        bits += pack1(m)
    out.append(carr("RELIC_BITS", bytes(bits)))
    out.append("enum { " + ", ".join(f"RL_{r[0]}" for r in rl) + ", RL_N };")
    out.append("static const struct { uint8_t x, y, w, h, col; uint32_t at; } RELIC[RL_N] = {\n    " +
               ",\n    ".join(f"{{{x}u, {y}u, {w}u, {h}u, A_{col}, {at}u}}" for _, x, y, w, h, col, at in rl) + "\n};")
    bits, wl = bytearray(), []
    for s in WORDS:
        m = word(s)
        wl.append((s, m.size[0], m.size[1], len(bits)))
        bits += pack1(m)
    f = ImageFont.truetype(str(WET), 64)
    bb = f.getbbox("TAWA")
    big = Image.new("L", (bb[2] - bb[0] + 1, bb[3] - bb[1] + 1), 0)
    ImageDraw.Draw(big).text((-bb[0], -bb[1]), "TAWA", font=f, fill=255)
    big = big.point(lambda v: 255 if v > 110 else 0).convert("1")
    wl.append(("TAWA", big.size[0], big.size[1], len(bits)))
    bits += pack1(big)
    out.append(carr("WORD_BITS", bytes(bits)))
    out.append("enum { " + ", ".join(f"WD_{s}" for s, *_ in wl) + ", WD_N };")
    out.append("static const struct { uint8_t w, h; uint16_t at; } WORD[WD_N] = {\n    " +
               ",\n    ".join(f"{{{w}u, {h}u, {at}u}}" for _, w, h, at in wl) + "\n};")
    rnd = random.Random(29)
    drip = [0] * 240
    for _ in range(22):                  # the header's drips: a few, of every length
        x, L, w = rnd.randint(2, 234), rnd.choice([2, 3, 4, 6, 9, 13, 18]), rnd.choice([2, 3, 3, 4])
        for k in range(w):
            drip[x + k] = max(drip[x + k], L - (1 if k in (0, w - 1) else 0))
    out.append(carr("DRIP", bytes(drip)))
    (ROOT / "app/art_data.h").write_text("\n".join(out) + "\n")
    print("art_data.h written:", (ROOT / "app/art_data.h").stat().st_size, "B of source")
    site = ROOT / "app/site"             # the installer's and the site's pictures (theme.css, tools/site_index.html)
    site.mkdir(exist_ok=True)
    splash.convert("RGB").resize((splash.width * 3, splash.height * 3), Image.NEAREST).save(site / "tawa_splash.png")
    bark.convert("RGB").resize((bark.width * 4, bark.height * 4), Image.NEAREST).save(site / "tawa_bark.png")
    for n in (192, 512):                 # the sets page's icons, installed (app/site/sets.webmanifest)
        splash.convert("RGB").resize((n, n), Image.LANCZOS).save(site / f"sets-{n}.png")
    if prev:
        prev.mkdir(parents=True, exist_ok=True)
        for n, im in (("ground", ground), ("wood", wood), ("bark", bark), ("splash", splash)):
            im.convert("RGB").resize((im.width * 2, im.height * 2), Image.NEAREST).save(prev / f"{n}.png")


if __name__ == "__main__":
    main()
