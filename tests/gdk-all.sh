#!/bin/sh
set -eu
cd "$(dirname "$0")/../../.."
unset DISPLAY WAYLAND_DISPLAY XAUTHORITY DBUS_SESSION_BUS_ADDRESS
export HARMONY_DESKTOP_RECOVERY=0 PYTHONDONTWRITEBYTECODE=1
tests=modules/gtk3/tests
python3 "$tests/inventory.py"
for suite in geometry events event-life keymap gdk-keymap gdk-color gdk-display device gdk-window gdk-drag gdk-selection gdk-launch gdk-frame; do
    echo "GDK suite $suite"
    sh "$tests/$suite.sh"
done
