#!/usr/bin/env python3
# SPDX-License-Identifier: MPL-2.0
"""ALL NIGHTER's soak: MINUTES of random play (every key, button and knob, the kit's SysEx: names of any length,
meters, beats, texts, hellos, and garbage) as a host scenario on stdout; the simulator (under the sanitizers in CI)
must not crash, and at the end the FM-1 must still answer the kit and send what is touched.

  python3 tools/soak_allnighter.py --minutes 10 --seed 7 > /tmp/an-soak.txt
  allnighter/build/host/allnighter_host /tmp/an-soak.txt /tmp/an-soak
"""
import argparse
import random

BUTTONS = ["FX", "SEL", "ENV", "LFO", "EDIT", "GLO", "HOME", "SAVE", "ARP", "SEQ", "PLAY", "REC", "OCT-", "OCT+"]
ENCODERS = ["SELECT", "ALGO", "PRESET", "K1", "K2", "K3", "K4"]


def sx(cmd, data):
    return "sysex F0 7D 41 4E %02X %s F7" % (cmd, " ".join("%02X" % (b & 0x7F) for b in data))


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--minutes", type=float, default=5.0)
    ap.add_argument("--seed", type=int, default=7)
    a = ap.parse_args()
    rnd = random.Random(a.seed)
    out, ms, end = ["wait 600", "sysex_out", sx(0x10, [2, 0]), "wait 2000"], 2600, a.minutes * 60000
    bar = step = 0
    while ms < end:
        r = rnd.random()
        if r < 0.22:                     # a white key, tapped or held (a knob turned meanwhile)
            k = rnd.randrange(16)
            hold = rnd.choice([30, 30, 300, 1700])
            out += [f"key w{k} down", f"wait {hold // 2}"]
            if rnd.random() < 0.4:
                out.append(f"turn K{rnd.randrange(1, 5)} {rnd.randint(-6, 6)}")
            out += [f"wait {hold // 2}", f"key w{k} up"]
            ms += hold
        elif r < 0.32:                   # a black key held
            k, hold = rnd.randrange(11), rnd.randint(50, 2000)
            out += [f"key b{k} down", f"wait {hold}", f"key b{k} up"]
            ms += hold
        elif r < 0.44:
            b = rnd.choice(BUTTONS)
            if b == "SAVE" and rnd.random() < 0.8:
                continue                 # (saves are rare at a party)
            if b == "SEL":
                k = rnd.randrange(16)
                hold = rnd.choice([30, 1700])
                out += ["press SEL", f"key w{k} down", f"wait {hold}", f"key w{k} up", "release SEL"]
                ms += hold
            else:
                out.append(f"tap {b}")
        elif r < 0.56:
            out.append(f"turn {rnd.choice(ENCODERS)} {rnd.randint(-8, 8)}")
        elif r < 0.80:                   # the kit's beat and meters
            step = (step + rnd.choice([1, 4])) % 16
            bar += step == 0
            out.append(sx(0x13, [step, bar, bar >> 7, 1750, 1750 >> 7, rnd.randrange(16)] +
                          [rnd.randrange(8) for _ in range(8)]))
            out.append(sx(0x12, [rnd.randrange(128) for _ in range(10)]))
        elif r < 0.88:                   # names, any length, any bytes (7-bit)
            i = rnd.choice([rnd.randrange(9), 16 + rnd.randrange(16), 32 + rnd.randrange(32), rnd.randrange(128)])
            out.append(sx(0x11, [i, rnd.randrange(12)] + [rnd.randrange(32, 127) for _ in range(rnd.randrange(30))]))
        elif r < 0.92:
            out.append(sx(0x14, [rnd.randrange(128) for _ in range(rnd.randrange(40))]))
        elif r < 0.95:
            out.append(sx(rnd.choice([0x10, 0x13, 0x12, 0x11, 0x55]), [rnd.randrange(128) for _ in range(rnd.randrange(6))]))
        elif r < 0.97:
            out.append(sx(0x13, [0x7F] + [0] * 13))   # Strudel stopped
        else:
            out.append(f"midi USB {0x90 | rnd.randrange(16):02X} {rnd.randrange(128):02X} {rnd.randrange(128):02X}")
        w = rnd.choice([5, 20, 50, 100, 250, 600])
        out.append(f"wait {w}")
        ms += w
    for k in range(11):
        out.append(f"key b{k} up")
    out += ["release SEL", "tap HOME", "wait 100", sx(0x10, [2, 0]), "wait 300", "expect pc 1",
            "expect_sysex F0 7D 41 4E 50 02 00 F7", "out", "key b0 down", "wait 50", "expect_out USB BF 1E 7F",
            "key b0 up", "wait 50", "expect_out USB BF 1E 00", ""]
    print("\n".join(out))


main()
