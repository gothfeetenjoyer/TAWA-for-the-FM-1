#!/bin/sh
# SPDX-License-Identifier: MPL-2.0
# Build TEUF with fm1-base (base/: run scripts/bootstrap.sh once first).
#   ./build.sh                    app/build/tawa.fwsc (the firmware package)
#   ./build.sh --release X.Y.Z    app/build/tawa-X.Y.Z.fwsc
#   ./build.sh --host             the host simulator: app/build/host/tawa_host
#   ./build.sh --web              the browser emulator: app/build/emu/
#   ./build.sh test               the engine's tests (plain cc, no toolchain needed)
#   ./build.sh info               what the connected FM-1 is running
#   ./build.sh flash [FILE]       install over USB-MIDI (default app/build/tawa.fwsc)
#   ./build.sh allnighter [...]   the same for ALL NIGHTER (allnighter/): allnighter/build/allnighter.fwsc, --host ...
# JIELI_TOOLCHAIN, AC79_SDK and PYTHON override the defaults (~/.jieli/toolchain, ~/fw-AC79_AIoT_SDK, python3).
set -e
cd "$(dirname "$0")"
APP=app
[ "$1" = allnighter ] && { APP=allnighter; shift; }
export JIELI_TOOLCHAIN="${JIELI_TOOLCHAIN:-$HOME/.jieli/toolchain}"
export AC79_SDK="${AC79_SDK:-$HOME/fw-AC79_AIoT_SDK}"
PY="${PYTHON:-python3}"

case "$1" in
    test)
        exec sh tests/engine/run.sh ;;
    info)
        exec "$PY" base/tools/fm1_install.py --info ;;
    flash)
        PKG="${2:-$APP/build/$( [ $APP = app ] && echo tawa || echo allnighter ).fwsc}"
        [ -f "$PKG" ] || { echo "build.sh: no $PKG (./build.sh first)"; exit 1; }
        echo "Installing $PKG. Keep the FM-1 plugged in and charged until it restarts."
        exec "$PY" base/tools/fm1_install.py "$PKG" ;;
esac
[ -f base/tools/build.py ] || { echo "build.sh: no fm1-base in base/ (scripts/bootstrap.sh)"; exit 1; }
[ ! -f app/bank_data.h ] || { echo "build.sh: app/bank_data.h is LOAF BREAKER's break bank: TEUF has none (delete it)"; exit 1; }
"$PY" -c 'import PIL' 2>/dev/null || { echo "build.sh: $PY has no Pillow (scripts/bootstrap.sh)"; exit 1; }
# (TEUF: the update loader's screen is felucca-bsp's own, as fm1-base builds it: LOAF BREAKER's picture on it is gone)
"$PY" base/tools/build.py "$APP" "$@"
