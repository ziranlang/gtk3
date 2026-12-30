"""Launch the C99 GTK window and interact exclusively inside a private X server."""
import os
import subprocess
import sys
import time
import tempfile
from pathlib import Path

root = Path(__file__).resolve().parents[3]
os.chdir(root)
if len(sys.argv) == 1 or sys.argv[1] in ('--views', '--editor', '--inputs'):
    entry = sys.argv[1][2:] if len(sys.argv) > 1 else 'window'
    for key in ('DISPLAY', 'WAYLAND_DISPLAY', 'XAUTHORITY', 'DBUS_SESSION_BUS_ADDRESS'):
        os.environ.pop(key, None)
    os.environ['HARMONY_DESKTOP_RECOVERY'] = '0'
    with tempfile.TemporaryDirectory(prefix='gtk3-window-') as work:
        image = Path(work) / (entry + '.zx')
        subprocess.run(['./ziran', 'build', f'modules/gtk3/tests/{entry}.c',
                        '--target', 'zx', '-o', image], check=True)
        # The C99 window needs only the native UI host. The HTML provider is
        # an order-only build prerequisite and is never loaded by this image.
        subprocess.run(['make', '-s', '-j1', '-o', root / 'build/zx-html.so',
                        root / 'build/ziran-ui'], check=True)
        sys.exit(subprocess.call(['tools/private-display', sys.executable, __file__, image]))
if not Path(os.environ['XAUTHORITY']).parent.name.startswith('xvfb-run.'):
    raise RuntimeError('Private X display required')
app = subprocess.Popen(['build/ziran-ui', sys.argv[1]], start_new_session=True)
try:
    for i in range(150):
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
    if Path(sys.argv[1]).stem == 'inputs':
        def tap(x,y):
            subprocess.run(['xdotool','mousemove','--window',window,str(x),str(y),'click','1'],check=True)
            return frame()
        before=frame()
        assert len(before)==240*160*3, len(before)
        row=240*40*3
        assert len(set(before[3*row::3]))>2, 'GtkImage pixbuf'
        active=tap(120,20)
        assert active[:row]!=before[:row], 'switch did not activate'
        moved=tap(180,60)
        assert moved[row:2*row]!=active[row:2*row], 'slider did not move'
        assert moved[2*row:3*row]!=active[2*row:3*row], 'progress did not update'
        assert tap(120,20)[:row]==before[:row], 'switch did not reset'
        print('GTK3 switch, scale, progress and image passed')
        sys.exit(0)
    if Path(sys.argv[1]).stem == 'editor':
        def action(*args):
            subprocess.run(['xdotool', *args], check=True)
            return frame()
        def edit_at(x, y, text, key, other):
            initial = (action('windowfocus', window, 'mousemove', '--window', window,
                              str(x), str(y), 'click', '1') if key == 'Return' else frame())
            field = action('key', 'F2')
            assert field != initial, ('F2', y)
            action('key', 'ctrl+a')
            draft = action('type', '--delay', '30', text)
            assert draft[other] == initial[other], 'uncommitted model edit'
            result = action('key', key)
            assert (result[other] != initial[other]) == (key == 'Return'), (key, y)
            if key == 'Escape':
                assert result == initial, 'cancel left a draft or active editor'
        # Compare the allocated label, excluding the adjacent tree focus outline.
        icon = slice(12 * 240 * 3, 35 * 240 * 3)
        tree = slice(85 * 240 * 3, 110 * 240 * 3)
        for _ in range(25):
            if len(set(frame()[icon][::3])) > 2:
                break
        edit_at(50, 24, 'Renamed', 'Return', tree)
        edit_at(50, 24, 'Discard', 'Escape', tree)
        edit_at(50, 96, 'Bravo', 'Return', icon)
        edit_at(50, 96, 'Discard', 'Escape', icon)
        print('GTK3 icon and tree keyboard editing passed')
        sys.exit(0)
    if Path(sys.argv[1]).stem == 'views':
        def click(x, y):
            subprocess.run(['xdotool', 'mousemove', '--window', window, str(x), str(y),
                            'click', '1', 'mousemove', '350', '200'], check=True)
            return frame()

        before = frame()
        assert len(before) == 242 * 160 * 3
        def region(rgb, x, y, w, h):
            return b''.join(rgb[(j*242+x)*3:(j*242+x+w)*3] for j in range(y,y+h))
        for _ in range(25):
            if len(set(region(before, 50, 12, 24, 24)[::3])) > 1:
                break
            before = frame()
        else:
            raise AssertionError("pixbuf missing")
        blank = click(117, 50)
        assert before == blank, 'padding selected an item'
        icon = click(62, 23)
        assert region(icon, 12, 37, 90, 20) != region(before, 12, 37, 90, 20), 'icon selection'
        assert region(icon, 1, 100, 90, 25) != region(before, 1, 100, 90, 25), 'tree did not reflect model edit'
        tree = click(80, 138)
        assert region(tree, 130, 130, 80, 10) != region(icon, 130, 130, 80, 10), 'tree selection'
        assert region(tree, 0, 0, 242, 75) == region(icon, 0, 0, 242, 75), 'independent selection'
        label = click(177, 46)
        assert region(label, 130, 37, 90, 20) != region(tree, 130, 37, 90, 20), "label selection"
        def pointer(*args):
            subprocess.run(['xdotool', *args], check=True)
            return frame()
        def blue(rgb, x, y):
            pixel = region(rgb, x, y, 1, 1)
            return pixel[2] > pixel[0] + 70
        pointer('mousemove', '--window', window, '4', '4', 'mousedown', '1')
        moving = pointer('mousemove', '--window', window, '190', '48')
        drag = pointer('mouseup', '1')
        assert blue(drag, 30, 42) and blue(drag, 140, 42), 'rubberband selection'
        assert moving != drag, 'rubberband overlay'
        pointer('windowfocus', window, 'key', 'Home')
        right = pointer('key', 'Right')
        assert not blue(right, 30, 42) and blue(right, 140, 42), 'right arrow'
        both = pointer('key', 'shift+Left')
        assert blue(both, 30, 42) and blue(both, 140, 42), 'extend selection'
        scrolled = pointer('mousemove', '--window', window, '40', '40', 'click', '5')
        assert region(scrolled, 0, 0, 242, 75) != region(both, 0, 0, 242, 75), 'scroll down'
        top = pointer('click', '4')
        assert region(top, 0, 0, 242, 75) == region(both, 0, 0, 242, 75), 'scroll back'
        print('GTK3 model-backed view painting and interaction passed')
        sys.exit(0)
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
