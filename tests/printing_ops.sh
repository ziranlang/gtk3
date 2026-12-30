#!/bin/sh
set -eu
cd "$(dirname "$0")/../../.."
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
pkg-config --exact-version=3.24.49 gtk+-3.0
cc -std=c99 -Wall -Wextra -Werror modules/gtk3/tests/printing_ops.c $(pkg-config --cflags --libs gtk+-3.0) -o "$work/native"
unset DISPLAY WAYLAND_DISPLAY XAUTHORITY DBUS_SESSION_BUS_ADDRESS
export HARMONY_DESKTOP_RECOVERY=0 LC_ALL=C G_DEBUG=fatal-criticals
xvfb-run -a "$work/native" "$work/test.pdf" > "$work/expected"
if [ "${1-}" = native ]; then cat "$work/expected"; exit; fi
./ziran build modules/gtk3/tests/printing_ops.ts --target zx -o "$work/check.zx"
build/ziran-run "$work/check.zx" > "$work/output"
sed -n '/^%PDF-/,$p' "$work/output" > "$work/export.pdf"
sed '/^%PDF-/,$d' "$work/output" > "$work/actual"
diff -u "$work/expected" "$work/actual"
pdfinfo "$work/export.pdf" > "$work/info"
grep -Eq '^Pages: +4$' "$work/info"
grep -q '0 0 20 20 re f' "$work/export.pdf"
