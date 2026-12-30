#!/bin/sh
set -eu
cd "$(dirname "$0")/../../.."
work=$(mktemp -d)
client=$(mktemp modules/gtk3/tests/geometry-XXXXXXXX.ts)
trap 'rm -f "$client" "$work/native" "$work/geometry.zx" "$work"/geometry.zx.*; rmdir "$work"' EXIT
cc -std=c99 -Wall -Wextra modules/gtk3/tests/geometry.c $(pkg-config --cflags --libs gdk-3.0) -o "$work/native"
"$work/native" > "$client"
./ziran build "$client" --target zx -o "$work/geometry.zx"
build/ziran-run "$work/geometry.zx"
