#!/bin/sh
# SPDX-License-Identifier: MPL-2.0
# TAWA sets (app/site/sets.html) in Chromium against a fake FM-1 on Web MIDI, then offline: needs node and Playwright's
# Chromium. The site laid out as the Pages workflow does (.github/workflows/teuf.yml's cp), then the frames the page sent
# played to the firmware in the simulator (tests/site/replay.py). Not in CI.
#   sh tests/site/run.sh [SHOTS_DIR]
set -e
HERE="$(cd "$(dirname "$0")" && pwd)"; ROOT="$HERE/../.."
W="$(mktemp -d)"
cp "$ROOT"/app/site/sets.html "$ROOT"/app/site/sets-sw.js "$ROOT"/app/site/sets.webmanifest "$ROOT"/app/site/sets-*.png "$ROOT"/app/site/qrcode.js \
   "$ROOT"/app/site/tawa_splash.png "$ROOT"/app/site/tawa_bark.png "$ROOT"/tools/fonts/RubikWetPaint-Regular.ttf "$W/"
python3 -m http.server 8766 --bind 127.0.0.1 --directory "$W" >/dev/null 2>&1 & PID=$!
sleep 1
FRAMES="$W/voix.txt" node "$HERE/voix.test.js" 8766 "${1:-}" > "$W/voix.log" & VOIX=$!   # (the VOIX page's, beside)
R=0; FRAMES="$W/frames.txt" node "$HERE/sets.test.js" 8766 "${1:-}" || R=1
wait $VOIX || R=1
cat "$W/voix.log"; kill $PID; [ $R = 0 ] || exit 1
# the page's frames to the firmware itself, when the simulator is built (./build.sh --host)
if [ -x "$ROOT/app/build/host/tawa_host" ]; then
    for F in frames voix; do
        python3 "$HERE/replay.py" "$W/$F.txt" > "$W/replay.txt"
        "$ROOT/app/build/host/tawa_host" "$W/replay.txt" "$W" > "$W/replay.log" 2>&1 || R=1
        echo "replayed in the simulator: $(grep -c '^sysex ' "$W/replay.txt") frames, $(tail -1 "$W/replay.log")"
        ! grep FAIL "$W/replay.log" || R=1
    done
    exit $R
fi
