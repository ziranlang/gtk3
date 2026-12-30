#!/bin/sh
set -eu
cd "$(dirname "$0")/../../.."
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
pkg-config --exact-version=3.24.49 gdk-3.0
cc -std=c99 -Wall -Wextra -Werror modules/gtk3/tests/gdk-drag.c $(pkg-config --cflags --libs gdk-3.0) -o "$work/native"
unset DISPLAY WAYLAND_DISPLAY XAUTHORITY DBUS_SESSION_BUS_ADDRESS
export HARMONY_DESKTOP_RECOVERY=0 GDK_BACKEND=x11 GDK_SCALE=1 G_DEBUG=fatal-criticals
xvfb-run -a -s '-screen 0 1280x720x24' "$work/native" > "$work/expected"
./ziran build modules/gtk3/tests/gdk-drag.ts --target zx -o "$work/drag.zx"
build/ziran-run "$work/drag.zx" > "$work/actual"
diff -u "$work/expected" "$work/actual"
