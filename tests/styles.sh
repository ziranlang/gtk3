#!/bin/sh
set -eu
cd "$(dirname "$0")/../../.."
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
test "$(pkg-config --modversion gtk+-3.0)" = 3.24.49
cc -std=c99 -Wall -Wextra -Wno-deprecated-declarations modules/gtk3/tests/styles.c $(pkg-config --cflags --libs gtk+-3.0) -o "$work/native"
unset DISPLAY WAYLAND_DISPLAY XAUTHORITY DBUS_SESSION_BUS_ADDRESS GTK_THEME
export GTK_CSS_DEBUG=1 HARMONY_DESKTOP_RECOVERY=0 LC_ALL=C.UTF-8
(cd "$work" && G_DEBUG=fatal-criticals xvfb-run -a ./native) > "$work/expected"
if [ "${1-}" = native ]; then cat "$work/expected"; exit; fi
./ziran build modules/gtk3/tests/styles.ts --target zx -o "$work/styles.zx"
build/ziran-run "$work/styles.zx" > "$work/actual"
diff -u "$work/expected" "$work/actual"
