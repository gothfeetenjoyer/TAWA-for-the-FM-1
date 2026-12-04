#!/usr/bin/env python3
# SPDX-License-Identifier: MPL-2.0
"""ALL NIGHTER's soak: MINUTES of random play (every key, button and knob, Strudel's notes and CC, the VOX page's
queries) as a host scenario on stdout; the simulator (under the sanitizers in CI) must not crash, and the sound must
still come at the end.

  python3 tools/soak_allnighter.py --minutes 10 --seed 7 > /tmp/an-soak.txt
  allnighter/build/host/allnighter_host /tmp/an-soak.txt /tmp/an-soak
"""
import argparse
import random

BUTTONS = ["FX", "SEL", "ENV", "LFO", "EDIT", "GLO", "HOME", "SAVE", "ARP", "SEQ", "PLAY", "REC", "OCT-", "OCT+"]
ENCODERS = ["SELECT", "ALGO", "PRESET", "K1", "K2", "K3", "K4"]


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--minutes", type=float, default=5.0)
    ap.add_argument("--seed", type=int, default=7)
    a = ap.parse_args()
    rnd = random.Random(a.seed)
    out, ms, end = ["wait 600", "tap PLAY", "wait 2000"], 2600, a.minutes * 60000
    while ms < end:
        r = rnd.random()
        if r < 0.25:                     # a white key, tapped or held (a knob turned meanwhile)
            k = rnd.randrange(16)
            hold = rnd.choice([30, 30, 300, 1700])
            out += [f"key w{k} down", f"wait {hold // 2}"]
            if rnd.random() < 0.4:
                out.append(f"turn K{rnd.randrange(1, 5)} {rnd.randint(-6, 6)}")
            out += [f"wait {hold // 2}", f"key w{k} up"]
            ms += hold
        elif r < 0.35:                   # a black key held
            k, hold = rnd.randrange(11), rnd.randint(50, 2000)
            out += [f"key b{k} down", f"wait {hold}", f"key b{k} up"]
            ms += hold
        elif r < 0.50:
            b = rnd.choice(BUTTONS)
            if b == "SAVE" and rnd.random() < 0.8:
                continue                 # (saves are rare at a party)
            out.append(f"tap {b}")
        elif r < 0.65:
            out.append(f"turn {rnd.choice(ENCODERS)} {rnd.randint(-8, 8)}")
        elif r < 0.85:                   # Strudel: drums, bass, acid, voices
            ch = rnd.choice([9, 9, 9, 0, 1, 2, 3])
            note = rnd.choice([35, 36, 38, 39, 40, 42, 44, 46]) if ch == 9 else rnd.randint(60, 75) if ch > 1 \
                else rnd.randint(0, 127)
            out.append(f"midi USB {0x90 | ch:02X} {note:02X} {rnd.randint(0, 127):02X}")
            if ch < 2 and rnd.random() < 0.7:
                out += [f"wait {rnd.randint(5, 200)}", f"midi USB {0x80 | ch:02X} {note:02X} 00"]
        elif r < 0.95:
            out.append(f"midi USB {0xB0 | rnd.randrange(16):02X} {rnd.randrange(128):02X} {rnd.randrange(128):02X}")
        else:
            out.append(f"sysex F0 7D 41 4E 01 {rnd.randrange(128):02X} F7")
        w = rnd.choice([5, 20, 50, 100, 250, 600])
        out.append(f"wait {w}")
        ms += w
    out += ["key b10 up", "tap HOME", "wait 100", "midi USB 99 24 7F", "midi USB B0 34 00", "midi USB B0 4A 40", "midi USB B0 14 6E",
            "wait 100", "peakreset", "midi USB 99 24 7F", "wait 200", "expect peak_db_min -40", ""]
    print("\n".join(out))


main()
