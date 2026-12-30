#!/bin/sh
set -eu
cd "$(dirname "$0")/../../.."
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
unset DISPLAY WAYLAND_DISPLAY XAUTHORITY DBUS_SESSION_BUS_ADDRESS
export HARMONY_DESKTOP_RECOVERY=0 LC_ALL=C G_DEBUG=fatal-criticals GDK_BACKEND=x11
pkg-config --exact-version=3.24.49 gdk-3.0
cc -std=c99 -Wall -Wextra -Werror -Wno-deprecated-declarations modules/gtk3/tests/gdk-frame.c $(pkg-config --cflags --libs gdk-3.0 gio-2.0) -o "$work/native"
xvfb-run -a timeout 8 "$work/native" > "$work/expected"
./ziran build modules/gtk3/tests/gdk-frame.ts --target zx -o "$work/frame.zx"
build/ziran-run "$work/frame.zx" > "$work/actual"
diff -u "$work/expected" "$work/actual"
