#!/bin/sh
set -eu
cd "$(dirname "$0")/../../.."
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
test "$(pkg-config --modversion gtk+-3.0)" = 3.24.49
cc -std=c99 -Wall -Wextra -Werror modules/gtk3/tests/modelmore.c $(pkg-config --cflags --libs gtk+-3.0) -o "$work/native"
G_DEBUG=fatal-warnings "$work/native" > "$work/expected"
./ziran build modules/gtk3/tests/modelmore.ts --target zx -o "$work/modelmore.zx"
build/ziran-run "$work/modelmore.zx" > "$work/actual"
diff -u "$work/expected" "$work/actual"
