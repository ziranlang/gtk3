#!/bin/sh
set -eu
cd "$(dirname "$0")/../../.."
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
pkg-config --exact-version=3.24.49 gtk+-3.0
cc -std=c99 -Wall -Wextra -Werror modules/gtk3/tests/accelerators.c $(pkg-config --cflags --libs gtk+-3.0) -o "$work/native"
unset DISPLAY WAYLAND_DISPLAY XAUTHORITY DBUS_SESSION_BUS_ADDRESS
export HARMONY_DESKTOP_RECOVERY=0 LC_ALL=C.UTF-8 G_DEBUG=fatal-criticals
xvfb-run -a "$work/native" "$work/native.map" > "$work/expected"
if [ "${1-}" = native ]; then cat "$work/expected"; exit; fi
./ziran build modules/gtk3/tests/accelerators.ts --target zx -o "$work/test.zx"
runner="$PWD/build/ziran-run"
(cd "$work" && "$runner" test.zx) > "$work/actual"
diff -u "$work/expected" "$work/actual"
