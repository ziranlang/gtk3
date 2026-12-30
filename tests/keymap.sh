#!/bin/sh
set -eu
cd "$(dirname "$0")/../../.."
work=$(mktemp -d)
client=$(mktemp modules/gtk3/tests/keymap-XXXXXXXX.ts)
trap 'rm -f "$client" "$work/native" "$work/keymap.zx" "$work"/keymap.zx.*; rmdir "$work"' EXIT
cc -std=c99 -Wall -Wextra modules/gtk3/tests/keymap.c $(pkg-config --cflags --libs gdk-3.0) -o "$work/native"
"$work/native" > "$client"
./ziran build "$client" --target zx -o "$work/keymap.zx"
build/ziran-run "$work/keymap.zx"
