#!/bin/sh
set -eu
cd "$(dirname "$0")/../../.."
work=$(mktemp -d)
client=$(mktemp modules/gtk3/tests/textview-XXXXXXXX.ts)
trap 'rm -f "$client"; rm -rf "$work"' EXIT
test "$(pkg-config --modversion gtk+-3.0)" = 3.24.49
cc -std=c99 -Wall -Wextra -Werror modules/gtk3/tests/textview.c $(pkg-config --cflags --libs gtk+-3.0) -o "$work/oracle"
unset DISPLAY WAYLAND_DISPLAY XAUTHORITY DBUS_SESSION_BUS_ADDRESS
export HARMONY_DESKTOP_RECOVERY=0 LC_ALL=C.UTF-8
G_DEBUG=fatal-warnings xvfb-run -a "$work/oracle" > "$client"
./ziran build "$client" --target zx -o "$work/textview.zx"
build/ziran-run "$work/textview.zx"
