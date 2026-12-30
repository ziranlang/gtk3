"""Gate GTK coverage on public functions resolved by a real portable consumer."""
from pathlib import Path
import subprocess
import tempfile
from inventory import ROOT, declarations, inventory

sdk = ROOT.parents[1]
reference = inventory('Gtk')['function']
names = sorted(set(declarations()) & reference)
if 10 * len(names) < 9 * len(reference):
    raise SystemExit('GTK function registration dropped below 90%')
with tempfile.TemporaryDirectory() as work, tempfile.NamedTemporaryFile(
        mode='w', dir=ROOT/'tests', suffix='.ts') as client:
    client.write("import * as m from 'ziran/gtk3/view';import {print} from 'ziran';\n")
    # Bound each function's instruction count while checking every name.
    checks = []
    for start in range(0, len(names), 100):
        check = f'check{start}()'
        checks.append(check)
        client.write(f'function {check}{{\n')
        for name in names[start:start+100]:
            client.write(f"if(typeof m.{name}!=='function')throw new Error('{name}');\n")
        client.write('}\n')
    client.write('export function main(){' + ';'.join(checks))
    client.write(f";print('GTK callable exports {len(names)}/{len(reference)}');}}\n")
    client.flush()
    image = Path(work)/'exports.zx'
    subprocess.run([sdk/'ziran','build',client.name,'--target','zx','-o',image],cwd=sdk,check=True)
    subprocess.run([sdk/'build/ziran-run', image],cwd=sdk,check=True)
