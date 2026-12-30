#!/bin/sh
set -eu
cd "$(dirname "$0")/../../.."
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
test "$(pkg-config --modversion gtk+-3.0)" = 3.24.49
cc -std=c99 -Wall -Wextra -Wno-deprecated-declarations modules/gtk3/tests/builder.c $(pkg-config --cflags --libs gtk+-3.0) -o "$work/native"
unset DISPLAY WAYLAND_DISPLAY XAUTHORITY DBUS_SESSION_BUS_ADDRESS
export HARMONY_DESKTOP_RECOVERY=0
(cd "$work" && G_DEBUG=fatal-criticals LC_ALL=C.UTF-8 xvfb-run -a ./native) > "$work/expected"
if [ "${1-}" = native ]; then cat "$work/expected"; exit; fi
./ziran build modules/gtk3/tests/builder.ts --target zx -o "$work/builder.zx"
build/ziran-run "$work/builder.zx" > "$work/actual" || { tail -10 "$work/actual"; exit 1; }
diff -u "$work/expected" "$work/actual"
