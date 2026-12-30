#!/bin/sh
set -eu
cd "$(dirname "$0")/../../.."
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
pkg-config --exact-version=3.24.49 gtk+-3.0
cc -std=c99 -Wall -Wextra -Werror -Wno-deprecated-declarations modules/gtk3/tests/im.c $(pkg-config --cflags --libs gtk+-3.0) -o "$work/native"
unset DISPLAY WAYLAND_DISPLAY XAUTHORITY DBUS_SESSION_BUS_ADDRESS
export HARMONY_DESKTOP_RECOVERY=0 LC_ALL=C.UTF-8 G_DEBUG=fatal-criticals
# Compare only GTK built-ins, independently of desktop IM daemons and plugins.
export GTK_IM_MODULE_FILE=/dev/null GTK_IM_MODULE=gtk-im-context-simple HOME="$work"
(cd "$work" && xvfb-run -a ./native) > "$work/expected"
if [ "${1-}" = native ]; then cat "$work/expected"; exit; fi
./ziran build modules/gtk3/tests/im.ts --target zx -o "$work/im.zx"
build/ziran-run "$work/im.zx" > "$work/actual"
diff -u "$work/expected" "$work/actual"
