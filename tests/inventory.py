"""Compare actual ZX bindings to the pinned Debian GTK 3.24.49 GIR inventory."""
import argparse
import hashlib
from pathlib import Path
import re
import subprocess
import xml.etree.ElementTree as ET

ROOT = Path(__file__).resolve().parents[1]
GIR = Path('/usr/share/gir-1.0/Gtk-3.0.gir')
SHA256 = '01d5c1c79d3e9fed064f64a995b034c9baa06622bc05b5198bf1b04a40eec5e2'
C_ID = '{http://www.gtk.org/introspection/c/1.0}identifier'


def inventory():
    with GIR.open('rb') as stream:
        if hashlib.file_digest(stream, 'sha256').hexdigest() != SHA256:
            raise SystemExit('GTK GIR differs from the pinned 3.24.49 reference')
    names = set()
    for _, node in ET.iterparse(GIR):
        kind = node.tag.rsplit('}', 1)[-1]
        name = node.get(C_ID, '')
        if kind in ('function', 'constructor', 'method') and name.startswith('gtk_'):
            names.add(name)
        node.clear()
    return names


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--list', action='store_true', help='Print each symbol and registration state')
    args = parser.parse_args()
    names = inventory()
    bindings = subprocess.check_output([ROOT.parents[1] / 'ziran', 'bindings', ROOT / 'view.c'], text=True)
    exports = set(re.findall(r'\bfunction\s+(gtk_\w+)\s*\(', bindings))
    if not exports or exports - names:
        raise SystemExit(f'Check ZX declarations against GTK: {sorted(exports - names)}')
    if args.list:
        for name in sorted(names):
            print('registered' if name in exports else 'missing', name)
    print(f'GTK 3.24.49 GIR: {len(names)} functions, {len(exports)} registered, {len(names - exports)} missing')
