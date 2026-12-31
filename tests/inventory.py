"""Compare ZX declarations to the Debian GTK and GDK 3.24.49 GIR inventories."""
import argparse
from collections import defaultdict
import hashlib
import json
from pathlib import Path
import re
import subprocess
import xml.etree.ElementTree as ET

ROOT = Path(__file__).resolve().parents[1]
DIGESTS = {
    'Gtk': '01d5c1c79d3e9fed064f64a995b034c9baa06622bc05b5198bf1b04a40eec5e2',
    'Gdk': '28b7ea4aa77153a83a50e8ccaba62560a8a0a319d7bdd1338d0792c3879da6fb',
}
C_ID = '{http://www.gtk.org/introspection/c/1.0}identifier'
CATEGORIES = ('signal', 'property', 'virtual-method', 'constant', 'function-macro')


def inventory(namespace):
    gir = Path('/usr/share/gir-1.0') / f'{namespace}-3.0.gir'
    with gir.open('rb') as stream:
        if hashlib.file_digest(stream, 'sha256').hexdigest() != DIGESTS[namespace]:
            raise SystemExit(f'{namespace} GIR differs from the pinned 3.24.49 reference')
    names = defaultdict(set)
    parents = []
    for event, node in ET.iterparse(gir, events=('start', 'end')):
        if event == 'start':
            parents.append(node.get('name', ''))
            continue
        kind = node.tag.rsplit('}', 1)[-1]
        identifier = node.get(C_ID, '')
        name = parents.pop()
        if kind in ('function', 'constructor', 'method') and identifier.startswith(namespace.lower() + '_'):
            names['function'].add(identifier)
        elif kind in CATEGORIES and name:
            # Signal names such as "changed" recur across unrelated widget types.
            owner = parents[-1]
            scope = namespace if owner == namespace else f'{namespace}.{owner}'
            names[kind].add(f'{scope}::{name}')
        node.clear()
    return names


def declarations():
    entries = json.loads((ROOT / 'zx-package.json').read_text())['entries']
    for entry in entries.values():
        bindings = subprocess.check_output(
            [ROOT.parents[1] / 'ziran', 'bindings', ROOT / entry['source']], text=True)
        yield from re.findall(r'\bfunction\s+((?:gtk|gdk|atk)_\w+)\s*\(', bindings)


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--list', action='store_true', help='Print symbol names and declaration status')
    parser.add_argument('--accessibility-imports', type=Path, metavar='ELF',
                        help='Check direct GTK accessibility and ATK imports of an executable')
    args = parser.parse_args()
    exports = set(declarations())
    if args.accessibility_imports:
        symbols = subprocess.check_output(
            ['nm', '-D', '--undefined-only', '--', args.accessibility_imports], text=True)
        imports = set(re.findall(r'\b(atk_\w+|gtk_\w*accessible\w*)\b', symbols))
        for name in sorted(imports):
            print('registered' if name in exports else 'missing', name)
        print(f'Accessibility imports: {len(imports & exports)}/{len(imports)} registered')
        if not imports or imports - exports:
            raise SystemExit('Check accessibility imports against ZX declarations')
    for namespace in DIGESTS:
        groups = inventory(namespace)
        names = groups['function']
        registered = {name for name in exports if name.startswith(namespace.lower() + '_')}
        if not registered or registered - names:
            raise SystemExit(f'Check ZX declarations against {namespace}: {sorted(registered - names)}')
        if args.list:
            for name in sorted(names):
                print('registered' if name in registered else 'missing', name)
            for kind in CATEGORIES:
                for name in sorted(groups[kind]):
                    print('unassessed', kind, name)
        print(f'{namespace.upper()} 3.24.49 GIR: {len(names)} functions, '
              f'{len(registered)} registered, {len(names - registered)} missing')
        print('Unassessed:', ', '.join(f'{kind}={len(groups[kind])}' for kind in CATEGORIES))
