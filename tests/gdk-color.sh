#!/bin/sh
set -eu
cd "$(dirname "$0")/../../.."
unset DISPLAY WAYLAND_DISPLAY XAUTHORITY DBUS_SESSION_BUS_ADDRESS
export HARMONY_DESKTOP_RECOVERY=0 LC_ALL=C
work=$(mktemp -d)
client=$(mktemp modules/gtk3/tests/gdk-color-XXXXXXXX.ts)
trap 'rm -f "$client"; rm -rf "$work"' EXIT
pkg-config --exact-version=3.24.49 gdk-3.0
cc -std=c99 -Wall -Wextra -Werror -Wno-deprecated-declarations modules/gtk3/tests/gdk-color.c $(pkg-config --cflags --libs gdk-3.0) -o "$work/native"
sed -n 's/.*{"\([a-z0-9]*\)", 0x.*/\1/p' modules/color/names.h | "$work/native" > "$work/cases"
sed "/GDK_CASES/r $work/cases" modules/gtk3/tests/gdk-color.ts > "$client"
./ziran build "$client" --target zx -o "$work/colors.zx"
build/ziran-run "$work/colors.zx"
