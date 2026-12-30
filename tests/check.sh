#!/bin/sh
set -eu
cd "$(dirname "$0")/../../.."
work=$(mktemp -d)
client=$(mktemp modules/gtk3/tests/reference-XXXXXXXX.ts)
trap 'rm -f "$client" "$work/reference" "$work/reference.zx" "$work"/reference.zx.*; rmdir "$work"' EXIT
cc -std=c99 -Wall -Wextra modules/gtk3/tests/reference.c $(pkg-config --cflags --libs gtk+-3.0) -o "$work/reference"
unset DISPLAY WAYLAND_DISPLAY XAUTHORITY DBUS_SESSION_BUS_ADDRESS
export HARMONY_DESKTOP_RECOVERY=0
G_DEBUG=fatal-criticals LC_ALL=C.UTF-8 xvfb-run -a "$work/reference" > "$client"
./ziran build "$client" --target zx -o "$work/reference.zx"
build/ziran-run "$work/reference.zx"
