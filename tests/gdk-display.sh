#!/bin/sh
set -eu
cd "$(dirname "$0")/../../.."
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
unset DISPLAY WAYLAND_DISPLAY XAUTHORITY DBUS_SESSION_BUS_ADDRESS
export HARMONY_DESKTOP_RECOVERY=0 LC_ALL=C G_DEBUG=fatal-criticals GDK_BACKEND=x11 GDK_SCALE=1 GDK_DPI_SCALE=1
pkg-config --exact-version=3.24.49 gdk-3.0
cc -std=c99 -Wall -Wextra -Werror -Wno-deprecated-declarations modules/gtk3/tests/gdk-display.c $(pkg-config --cflags --libs gdk-3.0) -o "$work/native"
xvfb-run -a -s '-screen 0 1280x720x24 -dpi 96' "$work/native" > "$work/expected"
./ziran build modules/gtk3/tests/gdk-display.ts --target zx -o "$work/display.zx"
build/ziran-run "$work/display.zx" > "$work/actual"
diff -u "$work/expected" "$work/actual"
./ziran build modules/gtk3/tests/gdk-display-host.ts --target zx -o "$work/host.zx"
xvfb-run -a -s '-screen 0 1152x864x24' timeout 30 ./ziran run "$work/host.zx" > "$work/host"
printf '1152 864 1\n' | diff -u - "$work/host"
