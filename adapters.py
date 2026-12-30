"""Reviewed GTK adapters. v denotes a ZX value and n a numeric parameter."""

def register(expose):
    types = {'v':'Value', 'n':'double', '-':'void'}
    def add(name, signature, expression):
        body = expression if signature[0]=='-' else 'return ' + expression
        expose(name,types[signature[0]],[types[c] for c in signature[1:]],body+';')
    def pair(owner, name, field, default='zx_null()', target='p0'):
        args = '' if target=='environment()' else 'v'
        add(owner+'_get_'+name,'v'+args,f'control_get({target},zx("{field}"),{default})')
        add(owner+'_set_'+name,'-'+args+'v',f'control_set({target},zx("{field}"),p{len(args)})')
    for name,num in [('major_version',3),('minor_version',24),('micro_version',49),('binary_age',2449),('interface_age',32)]:
        add('get_'+name,'n',str(num))
    add('check_version','vnnn','p0>3?zx("GTK+ version too old (major mismatch)"):p0<3?zx("GTK+ version too new (major mismatch)"):100*p1+p2>2449?zx("GTK+ version too old (micro mismatch)"):zx_null()')
    for name in ['true','false']:
        add(name,'v','zx_bool('+str(int(name=='true'))+')')
    for key in ['builder','css_provider','file_chooser','print','recent_chooser','recent_manager']:
        add(key+'_error_quark','v',f'zx("gtk-{key.replace("_","-")}-error-quark")')
    add('get_debug_flags','n','metric(environment(),zx("debug"))')
    add('set_debug_flags','-n','zx_set(environment(),"debug",p0)')
    add('widget_get_default_direction','n','metric(environment(),zx("direction"))')
    add('widget_set_default_direction','-n','if(p0==1||p0==2)zx_set(environment(),"direction",p0)')
    for field in 'default_icon_list default_icon_name'.split():
        pair('window',field,field,target='environment()')
    add('window_set_default_icon','-v','zx_set(environment(),"default_icon_list",zx_list(p0))')
    for name,field in [('iconify','iconified'),('fullscreen','fullscreen'),('stick','sticky')]:
        for clear in (0,1):
            prefix=('de' if name=='iconify' else 'un') if clear else ''
            add('window_'+prefix+name,'-v',f'control_set(p0,zx("{field}"),zx_bool({1-clear}));redraw(p0)')
    add('window_fullscreen_on_monitor','-vn','zx_set(p0,"monitor",p1);api_window_fullscreen(p0)')
    add('window_present_with_time','-vn','zx_set(p0,"lastTime",p1);api_window_present(p0)')
    add('window_move','-vnn','zx_set(p0,"position",zx_props("x",p1,"y",p2));redraw(p0)')
    add('window_get_position','vv','control_get(p0,zx("position"),zx_props("x",0,"y",0))')
    add('window_set_wmclass','-vvv','zx_set(p0,"wmclass",zx_props("name",p1,"class",p2))')
    for field in 'keep_above keep_below position startup_id has_user_ref_count'.split():
        add('window_set_'+field,'-vv',f'control_set(p0,zx("gtk_{field}"),p1)')
    for field in ['is_active','has_toplevel_focus']:
        add('window_'+field,'vv','zx_bool(zxv_truth(zx_get(p0,"isActive"))&&!zxv_truth(zx_get(p0,"iconified"))&&zxv_truth(visible(p0)))')
    for action,field in [('focus','gtk_focus'),('default','defaultWidget')]:
        add('window_activate_'+action,'vv',f'zxv_truth(zx_get(p0,"{field}"))&&zxv_truth(is_sensitive(zx_get(p0,"{field}")))?activate(zx_get(p0,"{field}")):zx_bool(0)')
    add('window_has_group','vv','zx_bool(zxv_truth(zx_get(p0,"windowGroup")))')
    add('window_group_add_window','-vv','member_remove(api_window_get_group(p1),zx("windows"),p1);member_add(p0,zx("windows"),p1);zx_set(p1,"windowGroup",p0)')
    add('window_group_remove_window','-vv','member_remove(p0,zx("windows"),p1);if(zx_equal(zx_get(p1,"windowGroup"),p0))zx_set(p1,"windowGroup",zxv_undefined())')
    for op in ['add','remove']:
        add('window_'+op+'_accel_group','-vv',f'member_{op}(p0,zx("accelGroups"),p1)')
        add('window_'+op+'_mnemonic','-vnv',f'member_{op}(record_field(p0,zx("mnemonics")),zxv_to_string(zx(p1)),p2)')
        add('grab_'+op,'-v',f'member_{op}(environment(),zx("grabs"),p0)')
        add('widget_'+('register' if op=='add' else 'unregister')+'_window','-vv',f'member_{op}(p0,zx("registeredWindows"),p1);zx_set(p1,"widget",'+('p0' if op=='add' else 'zx_null()')+')')
    add('widget_has_grab','vv','zx_bool(zxv_index(member_list(environment(),zx("grabs")),p0,0)>=0)')
    add('widget_get_has_window','vv','control_get(p0,zx("has_window"),zx_bool(zxv_truth(zx_get(p0,"window"))))')
    add('widget_set_has_window','-vv','zx_set(p0,"has_window",zx_bool(zxv_truth(p1)))')
    for key in 'composite_name double_buffered mapped realized support_multidevice visual window'.split():
        default={'double_buffered':'zx_bool(1)','mapped':'zx_bool(0)','realized':'zx_bool(0)','support_multidevice':'zx_bool(0)'}.get(key,'zx_null()')
        pair('widget',key,'nativeWindow' if key=='window' else key,default)
    pair('widget','parent_window','parentWindow','zxv_truth(parent(p0))?control_get(parent(p0),zx("nativeWindow"),zx_null()):zx_null()')
    pair('window','screen','screen','zx_get(environment(),"screen")')
    add('widget_get_screen','vv','api_window_get_screen(top_level(p0))')
    add('widget_get_display','vv','control_get(api_widget_get_screen(p0),zx("display"),zx_get(environment(),"display"))')
    add('widget_get_root_window','vv','record_field(api_widget_get_screen(p0),zx("root"))')
    add('widget_get_scale_factor','nv','zx_number(control_get(api_widget_get_screen(p0),zx("scale"),zx(1)))')
    add('widget_has_screen','vv','zx_bool(zxv_truth(zx_get(top_level(p0),"window"))||zxv_truth(zx_get(p0,"screen")))')
    add('widget_is_composited','vv','zx_bool(zxv_truth(zx_get(api_widget_get_screen(p0),"composited")))')
    add('widget_in_destruction','vv','zx_bool(zxv_truth(zx_get(p0,"destroying")))')
    add('widget_is_drawable','vv','zx_bool(zxv_truth(visible(p0))&&zxv_truth(zx_get(p0,"mapped")))')
    add('widget_has_focus','vv','zx_bool(zxv_truth(api_widget_is_focus(p0))&&zxv_truth(api_window_is_active(top_level(p0))))')
    add('widget_has_visible_focus','vv','zx_bool(zxv_truth(api_widget_has_focus(p0))&&zxv_truth(control_get(top_level(p0),zx("gtk_focus_visible"),zx_bool(1))))')
    add('widget_mnemonic_activate','vvv','zxv_truth(is_sensitive(p0))?activate(p0):zx_bool(0)')
    add('widget_can_activate_accel','vvn','zx_bool(zxv_truth(is_sensitive(p0))&&zxv_truth(api_widget_is_drawable(p0)))')
    add('widget_show_now','-v','show(p0);api_widget_map(p0);redraw(p0)')
    add('widget_set_redraw_on_allocate','-vv','zx_set(p0,"redrawOnAllocate",p1)')
    for name in ['child_requisition','size_request']:
        add('widget_'+('get_' if name=='child_requisition' else '')+name,'vv','requisition(p0)')
    add('widget_get_preferred_height_for_width','vvn','pref_height(p0)')
    add('widget_get_preferred_width_for_height','vvn','pref_width(p0)')
    add('widget_get_preferred_height_and_baseline_for_width','vvn','zx_props("minimum",preferred(p0,1),"natural",preferred(p0,1),"minimumBaseline",-1,"naturalBaseline",-1)')
    add('widget_get_request_mode','nv','zxv_truth(zx_get(p0,"gtk_line_wrap"))?0:2')
    for name in ['queue_allocate','queue_resize','queue_compute_expand','queue_resize_no_redraw']:
        add('widget_'+name,'-v','zx_set(top_level(p0),"layoutDirty",1);redraw(p0)')
    add('widget_queue_draw_area','-vnnnn','if(p3>0&&p4>0){zxv_append(member_list(p0,zx("damage")),rect(p1,p2,p3,p4));redraw(p0);}')
    add('widget_queue_draw_region','-vv','zxv_append(member_list(p0,zx("damage")),p1);redraw(p0)')
    for field in ['shape','input_shape']:
        add('widget_'+field+'_combine_region','-vv',f'control_set(p0,zx("{field}"),p1)')
    for field in ['enabled','events']:
        default='zx_bool(0)' if field=='enabled' else 'zx(0)'
        add('widget_get_device_'+field,'vvv',f'control_get(record_field(p0,zx("devices_{field}")),p1,{default})')
        add('widget_set_device_'+field,'-vvv',f'zx_set(record_field(p0,zx("devices_{field}")),p1,p2)')
    add('widget_add_device_events','-vvn','api_widget_set_device_events(p0,p1,zx(((int)zx_number(api_widget_get_device_events(p0,p1)))|(int)p2))')
    add('application_window_get_id','nv','metric(p0,zx("id"))')
    add('application_add_window','-vv','api_window_set_application(p1,p0)')
    add('application_remove_window','-vv','if(zx_equal(p0,zx_get(p1,"gtk_application")))api_window_set_application(p1,zx_null())')
    add('application_get_windows','vv','member_copy(p0,zx("windows"))')
    add('application_list_action_descriptions','vv','member_copy(p0,zx("actions"))')
    add('application_get_accels_for_action','vvv','member_copy(record_field(p0,zx("accelerators")),p1)')
    for field in ['app_menu','menubar']:
        pair('application',field,field)
    add('application_get_menu_by_id','vvv','control_get(record_field(p0,zx("menus")),p1,zx_null())')
    add('settings_get_default','v','zx_get(environment(),"settings")')
    add('settings_get_for_screen','vv','zx_equal(p0,zx_get(environment(),"screen"))?api_settings_get_default():record_field(p0,zx("settings"))')
    add('widget_get_settings','vv','api_settings_get_for_screen(api_widget_get_screen(p0))')
    for kind in ['string','long','double']:
        add('settings_set_'+kind+'_property','-vvvv','zx_set(p0,p1,p2);zx_set(record_field(p0,zx("origins")),p1,p3)')
    add('settings_set_property_value','-vvv','api_settings_set_string_property(p0,p1,zx_get(p2,"value"),zx_get(p2,"origin"))')
    add('settings_reset_property','-vv','api_settings_set_string_property(p0,p1,zxv_undefined(),zxv_undefined())')
    for key,field,default in [('name','name','zx_null()'),('object_name','objectName','zx_null()'),('object_type','type','zx_null()'),('state','state','zx(0)'),('siblings','siblings','zx_null()'),('sibling_index','index','zx(0)')]:
        add('widget_path_iter_get_'+key,'vvn',f'control_get(path_node(p0,p1),zx("{field}"),{default})')
        if not key.startswith('sibling'):
            add('widget_path_iter_set_'+key,'-vnv',f'zx_set(path_node(p0,p1),"{field}",p2)')
    add('widget_path_get_object_type','vv','api_widget_path_iter_get_object_type(p0,-1)')
    add('widget_path_is_type','vvv','zx_bool(zx_equal(api_widget_path_get_object_type(p0),p1)||(api_widget_path_length(p0)>0&&zx_equal(p1,"GtkWidget")))')
    add('widget_path_iter_add_class','-vnv','member_add(path_node(p0,p1),zx("classes"),p2)')
    add('widget_path_iter_remove_class','-vnv','member_remove(path_node(p0,p1),zx("classes"),p2)')
    for kind in ['classes','regions']:
        add('widget_path_iter_list_'+kind,'vvn',f'member_copy(path_node(p0,p1),zx("{kind}"))')
        add('widget_path_iter_clear_'+kind,'-vn',f'zx_set(path_node(p0,p1),"{kind}",zx_array())')
    for q in ['', 'q']:
        for key,test in [('class','zxv_index(member_list(path_node(p0,p1),zx("classes")),p2,0)>=0'),('name','zx_equal(zx_get(path_node(p0,p1),"name"),p2)'),('region','zxv_index(member_list(path_node(p0,p1),zx("regions")),p2,0)>=0')]:
            add('widget_path_iter_has_'+q+key,'vvnv','zx_bool('+test+')')
    for owner,target,args,index in [('style_context','p0','v',1),('widget_path_iter','path_node(p0,p1)','vn',2)]:
        add(owner+'_add_region','-'+args+'vn',f'region_add({target},p{index},p{index+1})')
        add(owner+'_remove_region','-'+args+'v',f'region_remove({target},p{index})')
    add('style_context_has_region','vvv','zx_bool(zxv_index(member_list(p0,zx("regions")),p1,0)>=0)')
    add('style_context_list_regions','vv','member_copy(p0,zx("regions"))')
    add('widget_path','vv','widget_names(p0,0)')
    add('widget_class_path','vv','widget_names(p0,1)')
    add('container_get_path_for_child','vvv','api_widget_get_path(p1)')
    for key in ['widget_path','css_section','symbolic_color','gradient']:
        add(key+'_ref','vv','record_ref(p0)')
        add(key+'_unref','-v','record_release(p0)')
    for key in ['border','requisition','rc_style']:
        add(key+'_copy','vv','record_copy(p0)')
    for key in ['border','requisition','widget_path']:
        add(key+'_free','-v','record_release(p0)')
    for op,verb in [('mark','add'),('unmark','remove')]:
        add('calendar_'+op+'_day','-vn',f'if(p1>0&&p1<=31)member_{verb}(p0,zx("days"),zx(p1))')
    add('calendar_clear_marks','-v','control_set(p0,zx("days"),zx_array())')
    add('native_dialog_show','-v','show(p0)')
    add('native_dialog_hide','-v','hide(p0)')
    add('native_dialog_get_visible','vv','zx_bool(zxv_truth(visible(p0)))')
    add('native_dialog_destroy','-v','hide(p0);zx_set(p0,"destroyed",1);zx_set(p0,"handlers",zx_array())')
    add('app_chooser_get_content_type','vv','control_get(p0,zx("gtk_content_type"),zx_null())')
    add('app_chooser_get_app_info','vv','control_get(p0,zx("appInfo"),zx_null())')
    add('app_chooser_dialog_get_widget','vv','zx_get(p0,"chooserWidget")')
    pair('app_chooser_dialog','heading','heading')
    add('label_set_pattern','-vv','control_set(p0,zx("pattern"),p1)')
    add('label_get_current_uri','vv','control_get(p0,zx("currentUri"),zx_null())')
    for name in ['text','markup','custom','icon','tip_area']:
        add('tooltip_set_'+name,'-vv',f'control_set(p0,zx("{name}"),p1)')
    for kind in ['gicon','stock','icon_name']:
        add('tooltip_set_icon_from_'+kind,'-vvn',f'control_set(p0,zx("icon"),zx_props("{kind}",p1,"size",p2))')
    add('widget_trigger_tooltip_query','-v','dispatch(p0,zx("query-tooltip"),3,zx(-1),zx(-1),record_field(p0,zx("tooltip")))')
    add('tooltip_trigger_tooltip_query','-v','Value a=api_window_list_toplevels();for(int i=0;i<zxv_length(a);i++){Value w=zx_get(a,i);if(zx_equal(api_widget_get_display(w),p0))api_widget_trigger_tooltip_query(w);}')
    for event in ['pressed','released','enter','leave']:
        add('button_'+event,'-v',f'zx_set(p0,"'+('down' if event in ['pressed','released'] else 'inside')+'",'+str(int(event in ['pressed','enter']))+f');emit_signal(p0,zx("{event}"));invalidate_paint(p0)')
    add('button_get_event_window','vv','api_widget_get_window(p0)')
    for name in ['child_secondary','child_non_homogeneous']:
        add('button_box_set_'+name,'-vvv',f'if(zx_equal(parent(p1),p0))control_set(p1,zx("{name}"),p2)')
        add('button_box_get_'+name,'vvv',f'zx_bool(zx_equal(parent(p1),p0)&&zxv_truth(zx_get(p1,"{name}")))')
    for name,fields in [('alignment_set','xalign yalign xscale yscale'),('alignment_set_padding','top bottom left right'),('misc_set_alignment','xalign yalign'),('misc_set_padding','xpad ypad'),('layout_set_size','layoutWidth layoutHeight'),('scrolled_window_set_policy','horizontal vertical')]:
        keys=fields.split()
        add(name,'-v'+'n'*len(keys),''.join(f'control_set(p0,zx("gtk_{k}"),zx(p{i+1}));' for i,k in enumerate(keys)))
        if name!='alignment_set':
            add(name.replace('_set_','_get_'),'vv','zx_props('+','.join(f'"{k.removeprefix("layout").lower()}",zx_number(control_get(p0,zx("gtk_{k}"),zx({1 if k in ["horizontal","vertical"] else 0.5 if k.endswith("align") else 0})))' for k in keys)+')')
    add('scrolled_window_unset_placement','-v','zx_set(p0,"gtk_placement",zxv_undefined());redraw(p0)')
    add('layout_get_bin_window','vv','api_widget_get_window(p0)')
    add('tree_view_get_bin_window','vv','api_widget_get_window(p0)')
    for owner in ['layout','fixed']:
        for name in ['put','move']:
            add(owner+'_'+name,'-vvnn',('add_child(p0,p1);' if name=='put' else '')+'if(zx_equal(parent(p1),p0)){zx_set(p1,"fixedX",p2);zx_set(p1,"fixedY",p3);redraw(p0);}')
    add('overlay_add_overlay','-vv','add_child(p0,p1);zx_set(p1,"overlay",1)')
    add('overlay_reorder_overlay','-vvn','reorder_child(p0,p1,p2<0?-1:p2+1)')
    add('overlay_set_overlay_pass_through','-vvv','if(zx_equal(parent(p1),p0))control_set(p1,zx("passThrough"),p2)')
    add('overlay_get_overlay_pass_through','vvv','zx_bool(zx_equal(parent(p1),p0)&&zxv_truth(zx_get(p1,"passThrough")))')
    for name in ['row','col']:
        key='row' if name=='row' else 'column'
        add('table_get_default_'+name+'_spacing','nv',f'metric(p0,zx("gtk_{key}_spacing"))')
        add('table_get_'+name+'_spacing','nvn',f'zx_number(control_get(record_field(p0,zx("{key}Spacings")),zxv_to_string(zx(p1)),zx(api_table_get_default_{name}_spacing(p0))))')
        add('table_set_'+name+'_spacing','-vnn',f'zx_set(record_field(p0,zx("{key}Spacings")),zxv_to_string(zx(p1)),p2);redraw(p0)')
        add('table_set_'+name+'_spacings','-vn',f'zx_set(p0,"{key}Spacings",zx_object());control_set(p0,zx("gtk_{key}_spacing"),zx(p1));redraw(p0)')
    add('table_get_size','vv','zx_props("rows",metric(p0,zx("gtk_rows")),"columns",metric(p0,zx("gtk_columns")))')
    add('table_resize','-vnn','Value a=children(p0);for(int i=0;i<zxv_length(a);i++){Value r=zx_get(zx_get(a,i),"gridArea");if(zxv_truth(r)){p1=larger(p1,metric(r,zx("y"))+metric(r,zx("height")));p2=larger(p2,metric(r,zx("x"))+metric(r,zx("width")));}}zx_set(p0,"gtk_rows",larger(p1,1));zx_set(p0,"gtk_columns",larger(p2,1));redraw(p0)')
    add('table_attach','-vvnnnnnnnn','if(p3>p2&&p5>p4){add_child(p0,p1);zx_set(p1,"gridArea",rect(p2,p4,p3-p2,p5-p4));zx_set(p1,"attachOptions",zx_props("x",p6,"y",p7,"xpad",p8,"ypad",p9));api_table_resize(p0,metric(p0,zx("gtk_rows")),metric(p0,zx("gtk_columns")));}')
    add('table_attach_defaults','-vvnnnn','api_table_attach(p0,p1,p2,p3,p4,p5,5,5,0,0)')
