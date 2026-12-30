#!/bin/sh
set -eu
cd "$(dirname "$0")/../../.."
export LC_ALL=C
work=$(mktemp -d modules/gtk3/tests/printing-XXXXXXXX)
trap 'rm -rf "$work"' EXIT
pkg-config --exact-version=3.24.49 gtk+-3.0
cc -std=c99 -Wall -Wextra modules/gtk3/tests/printing.c $(pkg-config --cflags --libs gtk+-3.0) -o "$work/reference"
"$work/reference" > "$work/check.ts"
./ziran build "$work/check.ts" --target zx -o "$work/check.zx"
build/ziran-run "$work/check.zx"
