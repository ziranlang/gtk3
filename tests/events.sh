#!/bin/sh
set -eu
cd "$(dirname "$0")/../../.."
work=$(mktemp -d)
client=$(mktemp modules/gtk3/tests/events-XXXXXXXX.ts)
trap 'rm -f "$client" "$work/native" "$work/events.zx" "$work"/events.zx.*; rmdir "$work"' EXIT
cc -std=c99 -Wall -Wextra modules/gtk3/tests/events.c $(pkg-config --cflags --libs gdk-3.0) -o "$work/native"
"$work/native" > "$client"
./ziran build "$client" --target zx -o "$work/events.zx"
build/ziran-run "$work/events.zx"
