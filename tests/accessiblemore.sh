#!/bin/sh
set -eu
cd "$(dirname "$0")/../../.."
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
test "$(pkg-config --modversion gtk+-3.0)" = 3.24.49
cc -std=c99 -Wall -Wextra -Werror -Wno-deprecated-declarations modules/gtk3/tests/accessiblemore.c $(pkg-config --cflags --libs gtk+-3.0) -o "$work/native"
unset DISPLAY WAYLAND_DISPLAY XAUTHORITY DBUS_SESSION_BUS_ADDRESS
export HARMONY_DESKTOP_RECOVERY=0
G_DEBUG=fatal-warnings xvfb-run -a "$work/native" > "$work/expected"
./ziran build modules/gtk3/tests/accessiblemore.ts --target zx -o "$work/accessiblemore.zx"
build/ziran-run "$work/accessiblemore.zx" > "$work/actual"
diff -u "$work/expected" "$work/actual"
