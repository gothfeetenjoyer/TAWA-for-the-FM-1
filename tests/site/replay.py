#!/usr/bin/env python3
# SPDX-License-Identifier: MPL-2.0
# The frames the page sent to the fake FM-1 (tests/site/sets.test.js, voix.test.js write them) as a scenario for the
# simulator: each one played to the real firmware, playing (stopped while a voices' bank is written), PLAY / KEEP / FREE /
# QUEUE / SCENE / HOLD and the voices' (zone 1) answered "done" (code 0).
#   python3 tests/site/replay.py FRAMES > SCENARIO
import sys
print("# (written by tests/site/replay.py)\nwait 4200\ntap PLAY\nwait 2000")
bank = False
for f in open(sys.argv[1]).read().split():
    z, cmd = int(f[8:10], 16) >> 4, int(f[8:10], 16) & 15
    if z == 1 and cmd in (2, 3, 4):
        if not bank:
            if cmd != 2:
                continue
            print("tap PLAY\nwait 400")
            bank = True
    print("sysex_out\nsysex " + f + "\nwait " + ("12" if z == 1 and cmd == 3 else "60"))
    if (z == 3 and cmd in (3, 5, 6, 7, 8, 10)) or (z == 1 and cmd not in (1, 8)):  # (11 SCREEN: its rows, not checked)
        print("expect_sysex F07D4348%02X00F7" % (0x40 | z << 4 | cmd))
    if z == 1 and cmd == 4:
        print("tap PLAY\nwait 400")
        bank = False
