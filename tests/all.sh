#!/bin/sh
# Run the GTK suites sequentially from the SDK checkout. GDK has its own inventory.
set -eu
cd "$(dirname "$0")/../../.."
unset DISPLAY WAYLAND_DISPLAY XAUTHORITY DBUS_SESSION_BUS_ADDRESS
export HARMONY_DESKTOP_RECOVERY=0 PYTHONDONTWRITEBYTECODE=1
tests=modules/gtk3/tests
python3 "$tests/exports.py"
python3 "$tests/properties.py"
for suite in check accelerators accessiblemore actions area builder chooser colors fonts gestures icons im modelmore printing printing_ops styles textmore textview tools transfer; do
    echo "GTK suite $suite"
    sh "$tests/$suite.sh"
done
python3 "$tests/window.py"
python3 "$tests/window.py" --views
python3 "$tests/window.py" --editor
python3 "$tests/window.py" --inputs
