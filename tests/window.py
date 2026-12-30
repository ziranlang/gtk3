"""Launch the C99 GTK window and interact exclusively inside a private X server."""
import os
import subprocess
import sys
import time
from pathlib import Path

root = Path(__file__).resolve().parents[3]
os.chdir(root)
if len(sys.argv) == 1:
    for key in ('DISPLAY', 'WAYLAND_DISPLAY', 'XAUTHORITY', 'DBUS_SESSION_BUS_ADDRESS'):
        os.environ.pop(key, None)
    os.environ['HARMONY_DESKTOP_RECOVERY'] = '0'
    os.execv('tools/private-display', ['tools/private-display', sys.executable, __file__, 'private'])
assert os.environ['HARMONY_DESKTOP_RECOVERY'] == '0'
if not Path(os.environ['XAUTHORITY']).parent.name.startswith('xvfb-run.'):
    raise RuntimeError('Private X display required')
assert subprocess.check_output(['xdpyinfo'], text=True).find('XTEST') >= 0
app = subprocess.Popen(['./ziran', 'run', 'modules/gtk3/tests/window.c'], start_new_session=True)
try:
    for i in range(3000):
        if app.poll() is not None:
            raise RuntimeError(f'window exited with {app.returncode}')
        result = subprocess.run(['xdotool', 'search', '--onlyvisible', '--name', '^GTK3-ZX-Check$'], capture_output=True, text=True)
        if result.returncode == 0:
            break
        time.sleep(.1)
    else:
        raise RuntimeError('window missing')
    window = result.stdout.splitlines()[0]
    def frame():
        time.sleep(.35)
        return subprocess.check_output(['import', '-window', window, '-depth', '8', 'rgb:-'])
    before = frame()
    subprocess.run(['xdotool', 'mousemove', '--window', window, '110', '87', 'click', '1', 'mousemove', '350', '200'], check=True)
    after = frame()
    assert len(before) == len(after) == 240 * 116 * 3, (len(before), len(after))
    def changed(y1, y2):
        return sum(a != b for a,b in zip(before[y1*720:y2*720],after[y1*720:y2*720]))
    assert changed(0, 60) > 60, 'label did not redraw'
    assert changed(72, 100) > 500, 'button did not redraw'
    print('GTK3 C99 window click and redraw passed')
finally:
    if app.poll() is None:
        os.killpg(app.pid, 15)
    app.wait(timeout=5)
