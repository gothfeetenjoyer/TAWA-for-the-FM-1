#!/bin/sh
# SPDX-License-Identifier: MPL-2.0
# The kit (allnighter/strudel/fm1ctl.js) in Chromium with Strudel 1.4's engine: needs node, npm and Playwright's Chromium.
# Prints the latencies (direct path vs Strudel's scheduler) and the functional checks (variations at the bar, mutes at
# the bar, roll, tape stop, sections, REC, a re-evaluation). Not in CI (it fetches @strudel/web from npm).
set -e
HERE="$(cd "$(dirname "$0")" && pwd)"
W="$(mktemp -d)"
( cd "$W" && npm init -y >/dev/null && npm install --silent @strudel/web@1.4.0 >/dev/null )
cp "$W/node_modules/@strudel/web/dist/index.js" "$W/strudel.js"
cp "$HERE/latency.html" "$HERE/func.html" "$HERE/../../strudel/fm1ctl.js" "$W/"
( cd "$W" && python3 -m http.server 8765 >/dev/null 2>&1 & echo $! > "$W/pid" )
sleep 1
node "$HERE/run.js" latency.html || true
node "$HERE/run.js" func.html || true
kill "$(cat "$W/pid")"
