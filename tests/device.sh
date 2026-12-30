#!/bin/sh
set -eu
cd "$(dirname "$0")/../../.."
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
pkg-config --exact-version=3.24.49 gdk-3.0
cc -std=c99 -Wall -Wextra -Werror -Wno-deprecated-declarations modules/gtk3/tests/device.c $(pkg-config --cflags --libs gdk-3.0) -o "$work/native"
unset DISPLAY WAYLAND_DISPLAY XAUTHORITY DBUS_SESSION_BUS_ADDRESS
export HARMONY_DESKTOP_RECOVERY=0 GDK_BACKEND=x11 G_DEBUG=fatal-criticals GDK_SCALE=1
xvfb-run -a "$work/native" > "$work/expected"
if [ "${1-}" = native ]; then cat "$work/expected"; exit; fi
./ziran build modules/gtk3/tests/device.ts --target zx -o "$work/device.zx"
build/ziran-run "$work/device.zx" > "$work/actual" || { tail -10 "$work/actual"; exit 1; }
diff -u "$work/expected" "$work/actual"
