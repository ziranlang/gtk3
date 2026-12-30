#!/bin/sh
set -eu
cd "$(dirname "$0")/../../.."
work=$(mktemp -d)
client=$(mktemp modules/gtk3/tests/event-life-XXXXXXXX.ts)
trap 'rm -f "$client" "$work/native" "$work/event-life.zx" "$work"/event-life.zx.*; rmdir "$work"' EXIT
cc -std=c99 -Wall -Wextra modules/gtk3/tests/event-life.c $(pkg-config --cflags --libs gdk-3.0) -o "$work/native"
unset DISPLAY WAYLAND_DISPLAY XAUTHORITY DBUS_SESSION_BUS_ADDRESS
export HARMONY_DESKTOP_RECOVERY=0
G_DEBUG=fatal-criticals xvfb-run -a "$work/native" > "$client"
./ziran build "$client" --target zx -o "$work/event-life.zx"
build/ziran-run "$work/event-life.zx"
