#!/bin/sh
# SPDX-License-Identifier: MPL-2.0
# TEUF: every scenario on the host simulator. TEUF's and the inherited ones that still hold must pass; those in
# tests/scenarios/LOAF_ONLY (LOAF BREAKER's expectations) may fail their checks but, as every other, must not crash
# (the simulator's exit: 0 passed, 1 a check failed, anything else a crash or a sanitizer's stop).
#   sh tests/scenarios.sh app/build/host/teuf_host OUTDIR
HOST="${1:-app/build/host/teuf_host}"
OUT="${2:-app/build/scenarios}"
cd "$(dirname "$0")/.."
mkdir -p "$OUT"
failed=""
crashed=""
for f in tests/scenarios/*.txt; do
    n="$(basename "$f" .txt)"
    "$HOST" "$f" "$OUT" > "$OUT/$n.log" 2>&1
    rc=$?
    if [ $rc -gt 1 ] || grep -q "ERROR: AddressSanitizer\|runtime error:" "$OUT/$n.log"; then
        crashed="$crashed $n"
    elif [ $rc -eq 1 ] && ! grep -qx "$n" tests/scenarios/LOAF_ONLY; then
        failed="$failed $n"
    fi
done
[ -z "$crashed" ] || echo "CRASHED:$crashed"
[ -z "$failed" ] || echo "FAILED:$failed"
[ -z "$crashed$failed" ] && echo "scenarios: all well"
[ -z "$crashed$failed" ]
