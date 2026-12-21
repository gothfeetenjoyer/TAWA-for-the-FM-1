#!/bin/sh
# SPDX-License-Identifier: MPL-2.0
# TAWA sets (app/site/sets.html) in Chromium against a fake FM-1 on Web MIDI, then offline: needs node and Playwright's
# Chromium. The site laid out as the Pages workflow does (.github/workflows/teuf.yml's cp). Not in CI.
#   sh tests/site/run.sh [SHOTS_DIR]
set -e
HERE="$(cd "$(dirname "$0")" && pwd)"; ROOT="$HERE/../.."
W="$(mktemp -d)"
cp "$ROOT"/app/site/sets.html "$ROOT"/app/site/sets-sw.js "$ROOT"/app/site/sets.webmanifest "$ROOT"/app/site/sets-*.png "$ROOT"/app/site/qrcode.js \
   "$ROOT"/app/site/tawa_splash.png "$ROOT"/app/site/tawa_bark.png "$ROOT"/tools/fonts/RubikWetPaint-Regular.ttf "$W/"
python3 -m http.server 8766 --bind 127.0.0.1 --directory "$W" >/dev/null 2>&1 & PID=$!
sleep 1
node "$HERE/sets.test.js" 8766 "${1:-}" || { kill $PID; exit 1; }
kill $PID
