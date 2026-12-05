#!/usr/bin/env python3
# SPDX-License-Identifier: MPL-2.0
"""ALL NIGHTER's pictures ("Nuit d'extase"): the photos in allnighter/art, 240 x 240, 4 greys (Floyd-Steinberg, a
little grain), 2 bits a pixel (4 to a byte, the first in the low bits): 14,400 B each. The boot screen has the title
drawn in, the VOX page its word. The same photos, as they are (no words), into allnighter/site/nuit1..4.png for the
web pages (Anton, allnighter/art/fonts, SIL OFL). AN_NOISE: 256 offsets 0..3, smoothed, for the torn edges of the
boxes drawn over them (allnighter/app.c rough_*). Writes allnighter/art_data.h (committed: regenerate, don't edit).

  python3 tools/make_allnighter_art.py [--preview DIR]
"""
import random
import sys
from pathlib import Path

from PIL import Image, ImageDraw, ImageFont, ImageOps

ROOT = Path(__file__).resolve().parent.parent
ART = ROOT / "allnighter" / "art"
OUT = ROOT / "allnighter" / "art_data.h"
PAL = [0, 85, 170, 255]


def photo(name, seed):
    rnd = random.Random(seed)
    im = Image.open(ART / name).convert("L")
    w, h = im.size
    s = min(w, h)
    im = im.crop(((w - s) // 2, (h - s) // 2, (w - s) // 2 + s, (h - s) // 2 + s)).resize((240, 240), Image.LANCZOS)
    im = ImageOps.autocontrast(im, cutoff=2)
    px = im.load()
    for y in range(240):
        for x in range(240):
            px[x, y] = max(0, min(255, px[x, y] + rnd.randint(-18, 18)))
    pal = Image.new("P", (1, 1))
    pal.putpalette([v for g in PAL for v in (g, g, g)] + [0] * 756)
    return im.convert("RGB").quantize(palette=pal, dither=Image.Dither.FLOYDSTEINBERG).convert("L")


def boot():
    im = photo("nuit1-bouche.jpg", 1)
    d = ImageDraw.Draw(im)
    f = ImageFont.truetype(str(ART / "fonts" / "Anton-Regular.ttf"), 78)
    bottom = 208                                    # as the mock-up: two lines, tight, over the bottom bar
    for word in ("NIGHTER", "ALL"):
        t, b = d.textbbox((0, 0), word, font=f)[1::2]
        d.text((-3, bottom - b), word, font=f, fill=255)
        bottom -= b - t + 4
    return im


def vox():
    im = photo("nuit3-dents.jpg", 3)
    d = ImageDraw.Draw(im)
    f = ImageFont.truetype(str(ART / "fonts" / "Anton-Regular.ttf"), 96)
    t = d.textbbox((0, 0), "VOX", font=f)[1]
    d.text((7, 4 - t), "VOX", font=f, fill=0)      # as the mock-up: black, top left, on the white
    return im


def pack(im):
    px = im.load()
    out = bytearray(240 * 240 // 4)
    for y in range(240):
        for x in range(240):
            v = min(range(4), key=lambda k: abs(PAL[k] - px[x, y]))
            out[(y * 240 + x) >> 2] |= v << ((x & 3) * 2)
    return bytes(out)


def noise():
    rnd = random.Random(9)
    raw = [rnd.random() for _ in range(256)]
    sm = [(raw[i - 1] + 2 * raw[i] + raw[(i + 1) % 256]) / 4 for i in range(256)]
    return bytes(min(3, int(v * 4.6)) for v in sm)


def c_array(name, data):
    rows = [", ".join(f"0x{b:02X}" for b in data[i:i + 24]) for i in range(0, len(data), 24)]
    return f"static const uint8_t {name}[{len(data)}] = {{\n    " + ",\n    ".join(rows) + "\n};\n"


def main():
    pics = {"AN_BOOT": boot(), "AN_LIVE": photo("nuit4-langue.jpg", 4), "AN_VOX": vox(),
            "AN_PAGE": photo("nuit2-profils.jpg", 2)}
    site = ROOT / "allnighter" / "site"              # the site's pictures (the installer, the front page, VOX)
    for i, name in enumerate(("nuit1-bouche", "nuit2-profils", "nuit3-dents", "nuit4-langue")):
        photo(name + ".jpg", i + 1).save(site / f"nuit{i + 1}.png", optimize=True)
    if "--preview" in sys.argv:
        d = Path(sys.argv[sys.argv.index("--preview") + 1])
        d.mkdir(parents=True, exist_ok=True)
        for k, im in pics.items():
            im.resize((480, 480), Image.NEAREST).save(d / f"{k.lower()}.png")
    text = ("/* SPDX-License-Identifier: MPL-2.0 */\n/* ALL NIGHTER's pictures, made by tools/make_allnighter_art.py "
            "from allnighter/art (regenerate, don't edit): 240 x 240, 2 bits a pixel (AN_GREY), 4 to a byte, the "
            "first in the low bits. AN_NOISE: the torn edges' offsets, 0..3 */\n#pragma once\n#include <stdint.h>\n\n")
    text += "".join(c_array(k, pack(im)) for k, im in pics.items())
    text += c_array("AN_NOISE", noise())
    OUT.write_text(text)
    print(f"{OUT.relative_to(ROOT)}: {', '.join(pics)}, AN_NOISE")


main()
