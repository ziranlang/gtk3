#!/bin/sh
set -eu
cd "$(dirname "$0")/../../.."
work=$(mktemp -d modules/gtk3/tests/chooser-XXXXXXXX)
trap 'rm -rf "$work"' EXIT
pkg-config --exact-version=3.24.49 gtk+-3.0
cc -std=c99 -Wall -Wextra modules/gtk3/tests/chooser.c $(pkg-config --cflags --libs gtk+-3.0) -o "$work/reference"
unset DISPLAY WAYLAND_DISPLAY XAUTHORITY DBUS_SESSION_BUS_ADDRESS
export HARMONY_DESKTOP_RECOVERY=0
home="$PWD/$work"
HOME="$home" XDG_CONFIG_HOME="$home" XDG_DATA_HOME="$home" XDG_CACHE_HOME="$home/cache" GSETTINGS_BACKEND=memory G_DEBUG=fatal-criticals LC_ALL=C.UTF-8 xvfb-run -a "$home/reference" > "$work/check.ts"
./ziran build "$work/check.ts" --target zx -o "$work/check.zx"
build/ziran-run "$work/check.zx"
