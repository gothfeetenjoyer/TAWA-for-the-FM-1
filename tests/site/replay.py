#!/usr/bin/env python3
# SPDX-License-Identifier: MPL-2.0
# The frames the page sent to the fake FM-1 (tests/site/sets.test.js writes them) as a scenario for the simulator: each
# one played to the real firmware, playing, PLAY / KEEP / FREE / QUEUE / SCENE / HOLD answered "done" (code 0).
#   python3 tests/site/replay.py FRAMES > SCENARIO
import sys
print("# (written by tests/site/replay.py)\nwait 4200\ntap PLAY\nwait 2000")
for f in open(sys.argv[1]).read().split():
    cmd = int(f[8:10], 16) & 15
    print("sysex_out\nsysex " + f + "\nwait 60")
    if cmd in (3, 5, 6, 7, 8, 10):  # (11 SCREEN: its rows, not checked)
        print("expect_sysex F07D4348%02X00F7" % (0x70 | cmd))
