#!/usr/bin/env python3
# SPDX-License-Identifier: MPL-2.0
"""ALL NIGHTER's voices in the host simulator: writes allnighter/tests/vox.txt, a scenario that sends a voice the way
the VOX page does (allnighter/site/vox.html: the same SysEx, allnighter/ui/vox.c), plays it, and checks it survives a
reboot, a refusal while playing, a delete and a CLEAR. Regenerate after a protocol change; the file is committed.

  python3 tools/make_vox_scenario.py
"""
import math
import zlib
from pathlib import Path

OUT = Path(__file__).resolve().parent.parent / "allnighter" / "tests" / "vox.txt"


def pack7(b):
    out = []
    for i in range(0, len(b), 7):
        g = b[i:i + 7]
        out.append(sum(((x >> 7) & 1) << j for j, x in enumerate(g)))
        out += [x & 0x7F for x in g]
    return out


def frame(cmd, seq, payload=b""):
    return "sysex " + " ".join(f"{x:02X}" for x in [0xF0, 0x7D, 0x41, 0x4E, cmd, seq, *pack7(payload), 0xF7])


def reply(cmd, seq, code):
    return "expect_sysex " + " ".join(f"{x:02X}" for x in [0xF0, 0x7D, 0x41, 0x4E, 0x40 | cmd, seq, code, 0xF7])


def ulaw(x):
    u = math.copysign(math.log1p(255 * min(1.0, abs(x))) / math.log(256), x)
    return max(0, min(255, round((u + 1) * 127.5)))


def main():
    n = 6000                             # 0.27 s at 22.05 kHz: a burst at 220 Hz, falling
    pcm = bytes(ulaw(0.8 * math.sin(2 * math.pi * 220 * i / 22050) * (1 - i / n)) for i in range(n))
    name = b"HEY".ljust(12, b"\0")
    lines = ["# ALL NIGHTER: a voice sent as the VOX page sends it (tools/make_vox_scenario.py writes this file)",
             "wait 600", "tap HOME", "wait 100", "sysex_out",
             frame(2, 1), "wait 50", reply(2, 1, 0), "expect vox 0",
             frame(3, 2, bytes([0]) + n.to_bytes(4, "little") + name), "wait 50", reply(3, 2, 0)]
    for k, off in enumerate(range(0, n, 256)):
        lines += [frame(4, (3 + k) & 0x7F, off.to_bytes(4, "little") + pcm[off:off + 256]), "wait 5"]
    seq = (3 + (n + 255) // 256) & 0x7F
    lines += ["sysex_out", frame(5, seq, (zlib.crc32(pcm) & 0xFFFFFFFF).to_bytes(4, "little")), "wait 50",
              reply(5, seq, 0), "expect vox 1",
              # heard: the VOX page's first key, Strudel's channel 3 note 60
              "tap ARP", "wait 100", "shot an_vox_loaded.png", "peakreset", "key w0 down", "wait 30", "key w0 up",
              "wait 200", "expect hits6 1", "expect peak_db_min -30", "midi USB 92 3C 7F", "wait 200",
              "expect hits6 2", "midi USB 92 3D 7F", "wait 30", "expect hits6 2", "wait 2500",
              # kept through a reboot (the directory, the bytes checked)
              "reboot", "wait 600", "expect vox 1",
              # refused while SOLO plays; deleted, then CLEAR
              "tap PLAY", "wait 100", "sysex_out", frame(6, 100, bytes([0])), "wait 50", reply(6, 100, 1),
              "expect vox 1", "tap PLAY", "wait 100", "sysex_out", frame(6, 101, bytes([0])), "wait 50",
              reply(6, 101, 0), "expect vox 0", frame(2, 102), "wait 50", "expect vox 0", "expect vox_free 225280",
              "reboot", "wait 600", "expect vox 0", ""]
    OUT.write_text("\n".join(lines))
    print(f"{OUT}: {len(lines)} lines")


main()
