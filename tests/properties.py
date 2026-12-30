"""Compare defaults and changes against live GTK on a private X server."""
from pathlib import Path
import json
import os
import subprocess
import sys
import tempfile
import warnings

module = Path(__file__).resolve().parents[1]
root = module.parents[1]
if len(sys.argv) == 1:
    env = dict(os.environ, HARMONY_DESKTOP_RECOVERY='0', GSETTINGS_BACKEND='memory', LC_ALL='C.UTF-8')
    for key in ('DISPLAY', 'WAYLAND_DISPLAY', 'DBUS_SESSION_BUS_ADDRESS', 'XAUTHORITY'):
        env.pop(key, None)
    with tempfile.TemporaryDirectory() as work, tempfile.NamedTemporaryFile(dir=module/'tests', suffix='.ts') as fixture:
        subprocess.run(['xvfb-run', '-a', '/usr/bin/python3', __file__, 'native'], env=env, stdout=fixture, check=True)
        image = Path(work)/'properties.zx'
        subprocess.run([root/'ziran','build',fixture.name,'--target','zx','-o',image],cwd=root,check=True)
        subprocess.run([root/'build/ziran-run', image],cwd=root,check=True)
    sys.exit(0)

import gi
warnings.filterwarnings('ignore',category=DeprecationWarning)
gi.require_version('Gtk','3.0')
from gi.repository import Gtk

classes = {row.split()[0].split('_new')[0]:row.split()[2] for row in (module/'constructors.txt').read_text().splitlines()}
constructors = {row.split()[0][:-4]:'' for row in (module/'constructors.txt').read_text().splitlines() if len(row.split())==3 and row.split()[0].endswith('_new')}
constructors.update(label='""',window='0',entry='',button='',toggle_button='',box='0,0',tree_view='',icon_view='',cell_renderer_toggle='',frame='null',expander='null',entry_buffer='null,-1',scrolled_window='null,null',text_buffer='null',text_mark='"mark",false',text_tag='"tag"',adjustment='0,0,10,1,1,0',scale='0,null',spin_button='null,1,0',paned='0',viewport='null,null',layout='null,null',button_box='0',size_group='2',popover='null',shortcut_label='""',tool_button='null,null',tool_item_group='""',menu_tool_button='null,null',table='1,1,false',action_group='"test"',action='"test",null,null,null',link_button='"https://example.org"',file_chooser_widget='0')
interfaces = dict(widget='label',container='box',activatable='button',actionable='button',buildable='button',editable='entry',range='scale',file_chooser='file_chooser_widget',recent_chooser='recent_chooser_widget',scrollable='text_view',font_chooser='font_chooser_widget',color_chooser='color_chooser_widget',menu_shell='menu')
# These depend on the desktop, earlier actions or a separate model fixture.
skip = set('about_dialog.program_name file_chooser.current_name combo_box.active_id menu.active range.fill_level style_context.direction style_context.state radio_button.group radio_menu_item.group radio_tool_button.group'.split())
readonly = set('combo_box.active combo_box.entry_text_column label.use_markup window.has_resize_grip entry_completion.inline_selection tree_view.fixed_height_mode window.mnemonics_visible menu.tearoff_state widget.can_focus widget.receives_default widget.has_tooltip stack.hhomogeneous stack.vhomogeneous widget.child_visible file_chooser.select_multiple range.slider_size_fixed spin_button.numeric'.split())
count=changes=0
print("import * as m from 'ziran/gtk3/view';import {print} from 'ziran';export function main(){let failures=0;")
for line in (module/'properties.txt').read_text().splitlines():
    owner,*fields=line.split()
    name=interfaces.get(owner,owner)
    if name not in constructors or name in ('status_icon','im_multicontext','places_sidebar'):
        continue
    cls=getattr(Gtk,classes.get(name,''.join(word.title() for word in name.split('_'))))
    iface=getattr(Gtk,classes.get(owner,''.join(word.title() for word in owner.split('_'))))
    args=json.loads('['+constructors[name]+']')
    obj=cls.new(*args)
    print('{const w=m.gtk_'+name+'_new('+constructors[name]+');')
    for prop in fields:
        key,initial=prop.split('=')
        label=owner+'.'+key
        if label in skip or not hasattr(iface,'get_'+key):
            continue
        get=getattr(iface,'get_'+key)
        value=get(obj)
        if key=='invisible_char':
            value=ord(value)
        if value is not None and not isinstance(value,(int,float,bool,str)):
            continue
        if value is None and initial!='null':
            continue
        # These C-style gboolean bindings return and accept 0/1.
        numeric_bool = type(value) is bool and owner in ('print_settings','icon_source')
        def literal(v):
            return json.dumps(int(v) if numeric_bool else v, ensure_ascii=False)
        def check(expected):
            call='m.gtk_'+owner+'_get_'+key+'(w)'
            print('if('+call+'!=='+literal(expected)+') {failures++;print('+json.dumps(label+' expected '+str(expected)+' got ')+'+'+call+');}')
        check(value)
        count+=1
        if type(value) is bool and label not in readonly:
            getattr(iface,'set_'+key)(obj,not value)
            print('m.gtk_'+owner+'_set_'+key+'(w,'+literal(not value)+');')
            check(get(obj))
            getattr(iface,'set_'+key)(obj,value)
            print('m.gtk_'+owner+'_set_'+key+'(w,'+literal(value)+');')
            check(get(obj))
            changes+=1
    print('}')
print("if(failures)throw new Error('property failures '+failures);print('GTK defaults %d, boolean mutations %d passed');}"%(count,changes))
