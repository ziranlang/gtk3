// Generated from the ZX01 image descriptor table.
export declare const GDK_SCROLL_SMOOTH: number;
export declare const GDK_SCROLL_RIGHT: number;
export declare const GDK_SCROLL_LEFT: number;
export declare const GDK_SCROLL_DOWN: number;
export declare const GDK_SCROLL_UP: number;
export declare const GDK_PAD_GROUP_MODE: number;
export declare const GDK_PAD_STRIP: number;
export declare const GDK_PAD_RING: number;
export declare const GDK_PAD_BUTTON_RELEASE: number;
export declare const GDK_PAD_BUTTON_PRESS: number;
export declare const GDK_TOUCHPAD_PINCH: number;
export declare const GDK_TOUCHPAD_SWIPE: number;
export declare const GDK_TOUCH_CANCEL: number;
export declare const GDK_TOUCH_END: number;
export declare const GDK_TOUCH_UPDATE: number;
export declare const GDK_TOUCH_BEGIN: number;
export declare const GDK_DAMAGE: number;
export declare const GDK_GRAB_BROKEN: number;
export declare const GDK_OWNER_CHANGE: number;
export declare const GDK_SETTING: number;
export declare const GDK_WINDOW_STATE: number;
export declare const GDK_SCROLL: number;
export declare const GDK_VISIBILITY_NOTIFY: number;
export declare const GDK_CLIENT_EVENT: number;
export declare const GDK_DROP_FINISHED: number;
export declare const GDK_DROP_START: number;
export declare const GDK_DRAG_STATUS: number;
export declare const GDK_DRAG_MOTION: number;
export declare const GDK_DRAG_LEAVE: number;
export declare const GDK_DRAG_ENTER: number;
export declare const GDK_PROXIMITY_OUT: number;
export declare const GDK_PROXIMITY_IN: number;
export declare const GDK_SELECTION_NOTIFY: number;
export declare const GDK_SELECTION_REQUEST: number;
export declare const GDK_SELECTION_CLEAR: number;
export declare const GDK_PROPERTY_NOTIFY: number;
export declare const GDK_UNMAP: number;
export declare const GDK_MAP: number;
export declare const GDK_CONFIGURE: number;
export declare const GDK_FOCUS_CHANGE: number;
export declare const GDK_LEAVE_NOTIFY: number;
export declare const GDK_ENTER_NOTIFY: number;
export declare const GDK_KEY_RELEASE: number;
export declare const GDK_KEY_PRESS: number;
export declare const GDK_BUTTON_RELEASE: number;
export declare const GDK_TRIPLE_BUTTON_PRESS: number;
export declare const GDK_3BUTTON_PRESS: number;
export declare const GDK_DOUBLE_BUTTON_PRESS: number;
export declare const GDK_2BUTTON_PRESS: number;
export declare const GDK_BUTTON_PRESS: number;
export declare const GDK_MOTION_NOTIFY: number;
export declare const GDK_EXPOSE: number;
export declare const GDK_DESTROY: number;
export declare const GDK_DELETE: number;
export declare const GDK_NOTHING: number;

export declare function gdk_events_get_angle(arg0: any, arg1: any): any;

export declare function gdk_events_get_distance(arg0: any, arg1: any): any;

export declare function gdk_events_get_center(arg0: any, arg1: any): any;

export declare function gdk_event_is_scroll_stop_event(arg0: any): any;

export declare function gdk_event_get_button(arg0: any): any;

export declare function gdk_event_get_state(arg0: any): any;

export declare function gdk_event_get_time(arg0: any): any;

export declare function gdk_event_get_window(arg0: any): any;

export declare function gdk_event_get_scroll_deltas(arg0: any): any;

export declare function gdk_event_get_scroll_direction(arg0: any): any;

export declare function gdk_event_get_keycode(arg0: any): any;

export declare function gdk_event_get_keyval(arg0: any): any;

export declare function gdk_event_get_click_count(arg0: any): any;

export declare function gdk_event_get_root_coords(arg0: any): any;

export declare function gdk_event_get_coords(arg0: any): any;

export declare function gdk_event_get_event_sequence(arg0: any): any;

export declare function gdk_event_get_event_type(arg0: any): any;

export declare const GDK_HINT_USER_SIZE: number;
export declare const GDK_HINT_USER_POS: number;
export declare const GDK_HINT_WIN_GRAVITY: number;
export declare const GDK_HINT_RESIZE_INC: number;
export declare const GDK_HINT_ASPECT: number;
export declare const GDK_HINT_BASE_SIZE: number;
export declare const GDK_HINT_MAX_SIZE: number;
export declare const GDK_HINT_MIN_SIZE: number;
export declare const GDK_HINT_POS: number;

export declare function gdk_window_constrain_size(
  arg0: any,
  arg1: number,
  arg2: number,
  arg3: number
): any;

export declare function gdk_keyval_is_lower(arg0: number): any;

export declare function gdk_keyval_is_upper(arg0: number): any;

export declare function gdk_keyval_convert_case(arg0: number): any;

export declare function gdk_keyval_to_lower(arg0: number): number;

export declare function gdk_keyval_to_upper(arg0: number): number;

export declare function gdk_unicode_to_keyval(arg0: number): number;

export declare function gdk_keyval_to_unicode(arg0: number): number;

export declare function gdk_keyval_from_name(arg0: any): number;

export declare function gdk_keyval_name(arg0: number): any;

export declare function gdk_event_get_seat(arg0: any): any;

export declare function gdk_event_get_screen(arg0: any): any;

export declare function gdk_event_set_screen(arg0: any, arg1: any): void;

export declare function gdk_event_get_device_tool(arg0: any): any;

export declare function gdk_event_set_device_tool(arg0: any, arg1: any): void;

export declare function gdk_event_get_source_device(arg0: any): any;

export declare function gdk_event_set_source_device(arg0: any, arg1: any): void;

export declare function gdk_event_get_device(arg0: any): any;

export declare function gdk_event_set_device(arg0: any, arg1: any): void;

export declare function gdk_event_get_scancode(arg0: any): number;

export declare function gdk_event_get_pointer_emulated(arg0: any): any;

export declare function gdk_event_triggers_context_menu(arg0: any): any;

export declare function gdk_event_get_axis(arg0: any, arg1: number): any;

export declare function gdk_event_get(): any;

export declare function gdk_event_peek(): any;

export declare function gdk_event_put(arg0: any): void;

export declare function gdk_events_pending(): any;

export declare function gdk_event_free(arg0: any): void;

export declare function gdk_event_copy(arg0: any): any;

export declare function gdk_event_new(arg0: number): any;

export declare function gdk_display_get_event(arg0: any): any;

export declare function gdk_display_peek_event(arg0: any): any;

export declare function gdk_display_put_event(arg0: any, arg1: any): void;

export declare function gdk_display_has_pending(arg0: any): any;

export declare function gtk3_dispatch_event(): any;

export declare function gdk_event_handler_set(arg0: any, arg1: any, arg2: any): void;

export declare const GDK_DRAG_CANCEL_ERROR: number;
export declare const GDK_DRAG_CANCEL_USER_CANCELLED: number;
export declare const GDK_DRAG_CANCEL_NO_TARGET: number;
export declare const GDK_DRAG_PROTO_WAYLAND: number;
export declare const GDK_DRAG_PROTO_LOCAL: number;
export declare const GDK_DRAG_PROTO_OLE2: number;
export declare const GDK_DRAG_PROTO_WIN32_DROPFILES: number;
export declare const GDK_DRAG_PROTO_ROOTWIN: number;
export declare const GDK_DRAG_PROTO_XDND: number;
export declare const GDK_DRAG_PROTO_MOTIF: number;
export declare const GDK_DRAG_PROTO_NONE: number;
export declare const GDK_ACTION_ASK: number;
export declare const GDK_ACTION_PRIVATE: number;
export declare const GDK_ACTION_LINK: number;
export declare const GDK_ACTION_MOVE: number;
export declare const GDK_ACTION_COPY: number;
export declare const GDK_ACTION_DEFAULT: number;

export declare function gdk_drag_abort(...args: any[]): unknown;

export declare function gdk_drop_reply(...args: any[]): unknown;

export declare function gdk_drop_finish(...args: any[]): unknown;

export declare function gdk_drag_drop_succeeded(...args: any[]): any;

export declare function gdk_drag_drop_done(...args: any[]): unknown;

export declare function gdk_drag_drop(...args: any[]): unknown;

export declare function gdk_drag_status(...args: any[]): unknown;

export declare function gdk_drag_motion(...args: any[]): any;

export declare function gdk_drag_context_manage_dnd(...args: any[]): any;

export declare function gdk_drag_find_window_for_screen(...args: any[]): any;

export declare function gdk_drag_context_set_hotspot(...args: any[]): unknown;

export declare function gdk_drag_begin(...args: any[]): any;

export declare function gdk_drag_begin_for_device(...args: any[]): any;

export declare function gdk_drag_begin_from_point(...args: any[]): any;

export declare function gdk_drag_context_set_device(...args: any[]): unknown;

export declare function gdk_drag_get_selection(...args: any[]): number;

export declare function gdk_drag_context_get_selected_action(...args: any[]): number;

export declare function gdk_drag_context_get_suggested_action(...args: any[]): number;

export declare function gdk_drag_context_get_actions(...args: any[]): number;

export declare function gdk_drag_context_get_protocol(...args: any[]): number;

export declare function gdk_drag_context_list_targets(...args: any[]): any;

export declare function gdk_drag_context_get_drag_window(...args: any[]): any;

export declare function gdk_drag_context_get_dest_window(...args: any[]): any;

export declare function gdk_drag_context_get_source_window(...args: any[]): any;

export declare function gdk_drag_context_get_device(...args: any[]): any;

export declare function gdk_text_property_to_utf8_list_for_display(...args: any[]): any;

export declare function gdk_utf8_to_string_target(...args: any[]): any;

export declare function gdk_selection_send_notify_for_display(...args: any[]): unknown;

export declare function gdk_selection_send_notify(...args: any[]): unknown;

export declare function gdk_selection_property_get(...args: any[]): any;

export declare function gdk_selection_convert(...args: any[]): unknown;

export declare function gdk_selection_owner_set_for_display(...args: any[]): any;

export declare function gdk_selection_owner_set(...args: any[]): any;

export declare function gdk_selection_owner_get_for_display(...args: any[]): any;

export declare function gdk_selection_owner_get(...args: any[]): any;

export declare function gdk_property_delete(...args: any[]): unknown;

export declare function gdk_property_get(...args: any[]): any;

export declare function gdk_property_change(...args: any[]): unknown;

export declare function gdk_atom_name(...args: any[]): any;

export declare function gdk_atom_intern_static_string(...args: any[]): number;

export declare function gdk_atom_intern(...args: any[]): number;

export declare const GDK_SELECTION_TYPE_STRING: number;
export declare const GDK_SELECTION_TYPE_WINDOW: number;
export declare const GDK_SELECTION_TYPE_PIXMAP: number;
export declare const GDK_SELECTION_TYPE_INTEGER: number;
export declare const GDK_SELECTION_TYPE_DRAWABLE: number;
export declare const GDK_SELECTION_TYPE_COLORMAP: number;
export declare const GDK_SELECTION_TYPE_BITMAP: number;
export declare const GDK_SELECTION_TYPE_ATOM: number;
export declare const GDK_TARGET_STRING: number;
export declare const GDK_TARGET_PIXMAP: number;
export declare const GDK_TARGET_DRAWABLE: number;
export declare const GDK_TARGET_COLORMAP: number;
export declare const GDK_TARGET_BITMAP: number;
export declare const GDK_SELECTION_CLIPBOARD: number;
export declare const GDK_SELECTION_SECONDARY: number;
export declare const GDK_SELECTION_PRIMARY: number;
export declare const GDK_PROP_MODE_APPEND: number;
export declare const GDK_PROP_MODE_PREPEND: number;
export declare const GDK_PROP_MODE_REPLACE: number;
export declare const GDK_NONE: number;

export declare function gdk_keymap_map_virtual_modifiers(...args: any[]): any;

export declare function gdk_keymap_add_virtual_modifiers(...args: any[]): any;

export declare function gdk_keymap_get_modifier_mask(...args: any[]): any;

export declare function gdk_keymap_get_modifier_state(...args: any[]): any;

export declare function gdk_keymap_get_scroll_lock_state(...args: any[]): any;

export declare function gdk_keymap_get_num_lock_state(...args: any[]): any;

export declare function gdk_keymap_get_caps_lock_state(...args: any[]): any;

export declare function gdk_keymap_have_bidi_layouts(...args: any[]): any;

export declare function gdk_keymap_get_direction(...args: any[]): any;

export declare function gdk_keymap_translate_keyboard_state(...args: any[]): any;

export declare function gdk_keymap_lookup_key(...args: any[]): number;

export declare function gdk_keymap_get_entries_for_keycode(...args: any[]): any;

export declare function gdk_keymap_get_entries_for_keyval(...args: any[]): any;

export declare function gdk_keymap_get_default(...args: any[]): any;

export declare function gdk_keymap_get_for_display(...args: any[]): any;

export declare const GDK_FULLSCREEN_ON_ALL_MONITORS: number;
export declare const GDK_FULLSCREEN_ON_CURRENT_MONITOR: number;
export declare const GDK_WINDOW_EDGE_SOUTH_EAST: number;
export declare const GDK_WINDOW_EDGE_SOUTH: number;
export declare const GDK_WINDOW_EDGE_SOUTH_WEST: number;
export declare const GDK_WINDOW_EDGE_EAST: number;
export declare const GDK_WINDOW_EDGE_WEST: number;
export declare const GDK_WINDOW_EDGE_NORTH_EAST: number;
export declare const GDK_WINDOW_EDGE_NORTH: number;
export declare const GDK_WINDOW_EDGE_NORTH_WEST: number;
export declare const GDK_WINDOW_TYPE_HINT_DND: number;
export declare const GDK_WINDOW_TYPE_HINT_COMBO: number;
export declare const GDK_WINDOW_TYPE_HINT_NOTIFICATION: number;
export declare const GDK_WINDOW_TYPE_HINT_TOOLTIP: number;
export declare const GDK_WINDOW_TYPE_HINT_POPUP_MENU: number;
export declare const GDK_WINDOW_TYPE_HINT_DROPDOWN_MENU: number;
export declare const GDK_WINDOW_TYPE_HINT_DESKTOP: number;
export declare const GDK_WINDOW_TYPE_HINT_DOCK: number;
export declare const GDK_WINDOW_TYPE_HINT_UTILITY: number;
export declare const GDK_WINDOW_TYPE_HINT_SPLASHSCREEN: number;
export declare const GDK_WINDOW_TYPE_HINT_TOOLBAR: number;
export declare const GDK_WINDOW_TYPE_HINT_MENU: number;
export declare const GDK_WINDOW_TYPE_HINT_DIALOG: number;
export declare const GDK_WINDOW_TYPE_HINT_NORMAL: number;
export declare const GDK_WINDOW_STATE_LEFT_RESIZABLE: number;
export declare const GDK_WINDOW_STATE_LEFT_TILED: number;
export declare const GDK_WINDOW_STATE_BOTTOM_RESIZABLE: number;
export declare const GDK_WINDOW_STATE_BOTTOM_TILED: number;
export declare const GDK_WINDOW_STATE_RIGHT_RESIZABLE: number;
export declare const GDK_WINDOW_STATE_RIGHT_TILED: number;
export declare const GDK_WINDOW_STATE_TOP_RESIZABLE: number;
export declare const GDK_WINDOW_STATE_TOP_TILED: number;
export declare const GDK_WINDOW_STATE_TILED: number;
export declare const GDK_WINDOW_STATE_FOCUSED: number;
export declare const GDK_WINDOW_STATE_BELOW: number;
export declare const GDK_WINDOW_STATE_ABOVE: number;
export declare const GDK_WINDOW_STATE_FULLSCREEN: number;
export declare const GDK_WINDOW_STATE_STICKY: number;
export declare const GDK_WINDOW_STATE_MAXIMIZED: number;
export declare const GDK_WINDOW_STATE_ICONIFIED: number;
export declare const GDK_WINDOW_STATE_WITHDRAWN: number;
export declare const GDK_WA_TYPE_HINT: number;
export declare const GDK_WA_NOREDIR: number;
export declare const GDK_WA_WMCLASS: number;
export declare const GDK_WA_VISUAL: number;
export declare const GDK_WA_CURSOR: number;
export declare const GDK_WA_Y: number;
export declare const GDK_WA_X: number;
export declare const GDK_WA_TITLE: number;
export declare const GDK_INPUT_ONLY: number;
export declare const GDK_INPUT_OUTPUT: number;
export declare const GDK_WINDOW_SUBSURFACE: number;
export declare const GDK_WINDOW_OFFSCREEN: number;
export declare const GDK_WINDOW_FOREIGN: number;
export declare const GDK_WINDOW_TEMP: number;
export declare const GDK_WINDOW_CHILD: number;
export declare const GDK_WINDOW_TOPLEVEL: number;
export declare const GDK_WINDOW_ROOT: number;

export declare function gdk_window_move_to_rect(...args: any[]): unknown;

export declare function gdk_window_move_region(...args: any[]): unknown;

export declare function gdk_window_end_paint(...args: any[]): unknown;

export declare function gdk_window_begin_paint_rect(...args: any[]): unknown;

export declare function gdk_window_begin_paint_region(...args: any[]): unknown;

export declare function gdk_window_end_draw_frame(...args: any[]): unknown;

export declare function gdk_window_begin_draw_frame(...args: any[]): any;

export declare function gdk_window_set_background(...args: any[]): unknown;

export declare function gdk_window_set_background_rgba(...args: any[]): unknown;

export declare function gdk_offscreen_window_get_surface(...args: any[]): any;

export declare function gdk_window_create_similar_surface(...args: any[]): any;

export declare function gdk_window_create_similar_image_surface(...args: any[]): any;

export declare function gdk_window_scroll(...args: any[]): unknown;

export declare function gdk_window_process_all_updates(...args: any[]): unknown;

export declare function gdk_window_process_updates(...args: any[]): unknown;

export declare function gdk_window_thaw_toplevel_updates_libgtk_only(
  ...args: any[]
): unknown;

export declare function gdk_window_freeze_toplevel_updates_libgtk_only(
  ...args: any[]
): unknown;

export declare function gdk_window_thaw_updates(...args: any[]): unknown;

export declare function gdk_window_freeze_updates(...args: any[]): unknown;

export declare function gdk_window_get_update_area(...args: any[]): any;

export declare function gdk_window_invalidate_rect(...args: any[]): unknown;

export declare function gdk_window_invalidate_region(...args: any[]): unknown;

export declare function gdk_window_invalidate_maybe_recurse(...args: any[]): unknown;

export declare function gdk_window_get_clip_region(...args: any[]): any;

export declare function gdk_window_get_visible_region(...args: any[]): any;

export declare function gdk_window_merge_child_input_shapes(...args: any[]): unknown;

export declare function gdk_window_set_child_input_shapes(...args: any[]): unknown;

export declare function gdk_window_input_shape_combine_region(...args: any[]): unknown;

export declare function gdk_window_merge_child_shapes(...args: any[]): unknown;

export declare function gdk_window_set_child_shapes(...args: any[]): unknown;

export declare function gdk_window_shape_combine_region(...args: any[]): unknown;

export declare function gdk_window_is_shaped(...args: any[]): any;

export declare function gdk_window_at_pointer(...args: any[]): any;

export declare function gdk_window_get_pointer(...args: any[]): any;

export declare function gdk_window_get_device_position(...args: any[]): any;

export declare function gdk_window_get_device_position_double(...args: any[]): any;

export declare function gdk_window_get_source_events(...args: any[]): number;

export declare function gdk_window_set_source_events(...args: any[]): unknown;

export declare function gdk_window_get_device_events(...args: any[]): number;

export declare function gdk_window_set_device_events(...args: any[]): unknown;

export declare function gdk_window_get_device_cursor(...args: any[]): any;

export declare function gdk_window_set_device_cursor(...args: any[]): unknown;

export declare function gdk_window_ensure_native(...args: any[]): any;

export declare function gdk_window_get_root_origin(...args: any[]): any;

export declare function gdk_window_get_frame_extents(...args: any[]): any;

export declare function gdk_window_get_origin(...args: any[]): any;

export declare function gdk_window_get_root_coords(...args: any[]): any;

export declare function gdk_window_coords_from_parent(...args: any[]): any;

export declare function gdk_window_coords_to_parent(...args: any[]): any;

export declare function gdk_offscreen_window_set_embedder(...args: any[]): unknown;

export declare function gdk_offscreen_window_get_embedder(...args: any[]): any;

export declare function gdk_window_reparent(...args: any[]): unknown;

export declare function gdk_window_move_resize(...args: any[]): unknown;

export declare function gdk_window_resize(...args: any[]): unknown;

export declare function gdk_window_move(...args: any[]): unknown;

export declare function gdk_window_get_geometry(...args: any[]): any;

export declare function gdk_window_get_position(...args: any[]): any;

export declare function gdk_window_destroy_notify(...args: any[]): unknown;

export declare function gdk_window_destroy(...args: any[]): unknown;

export declare function gdk_window_focus(...args: any[]): unknown;

export declare function gdk_window_fullscreen_on_monitor(...args: any[]): unknown;

export declare function gdk_window_set_keep_below(...args: any[]): unknown;

export declare function gdk_window_set_keep_above(...args: any[]): unknown;

export declare function gdk_window_unfullscreen(...args: any[]): unknown;

export declare function gdk_window_fullscreen(...args: any[]): unknown;

export declare function gdk_window_unstick(...args: any[]): unknown;

export declare function gdk_window_stick(...args: any[]): unknown;

export declare function gdk_window_unmaximize(...args: any[]): unknown;

export declare function gdk_window_maximize(...args: any[]): unknown;

export declare function gdk_window_deiconify(...args: any[]): unknown;

export declare function gdk_window_iconify(...args: any[]): unknown;

export declare function gdk_window_withdraw(...args: any[]): unknown;

export declare function gdk_window_hide(...args: any[]): unknown;

export declare function gdk_window_show(...args: any[]): unknown;

export declare function gdk_window_show_unraised(...args: any[]): unknown;

export declare function gdk_window_lower(...args: any[]): unknown;

export declare function gdk_window_raise(...args: any[]): unknown;

export declare function gdk_window_restack(...args: any[]): unknown;

export declare function gdk_window_get_children_with_user_data(...args: any[]): any;

export declare function gdk_window_get_children(...args: any[]): any;

export declare function gdk_window_peek_children(...args: any[]): any;

export declare function gdk_window_is_viewable(...args: any[]): any;

export declare function gdk_window_is_visible(...args: any[]): any;

export declare function gdk_window_get_frame_clock(...args: any[]): any;

export declare function gdk_window_get_effective_toplevel(...args: any[]): any;

export declare function gdk_window_get_toplevel(...args: any[]): any;

export declare function gdk_window_get_effective_parent(...args: any[]): any;

export declare function gdk_window_set_shadow_width(...args: any[]): unknown;

export declare function gdk_window_set_geometry_hints(...args: any[]): unknown;

export declare function gdk_window_set_opacity(...args: any[]): unknown;

export declare function gdk_window_set_invalidate_handler(...args: any[]): unknown;

export declare function gdk_window_set_opaque_region(...args: any[]): unknown;

export declare function gdk_window_set_transient_for(...args: any[]): unknown;

export declare function gdk_window_set_startup_id(...args: any[]): unknown;

export declare function gdk_window_set_icon_list(...args: any[]): unknown;

export declare function gdk_window_set_icon_name(...args: any[]): unknown;

export declare function gdk_window_set_role(...args: any[]): unknown;

export declare function gdk_window_set_title(...args: any[]): unknown;

export declare function gdk_window_set_group(...args: any[]): unknown;

export declare function gdk_window_set_background_pattern(...args: any[]): unknown;

export declare function gdk_window_set_cursor(...args: any[]): unknown;

export declare function gdk_window_set_user_data(...args: any[]): unknown;

export declare function gdk_window_set_urgency_hint(...args: any[]): unknown;

export declare function gdk_window_set_skip_taskbar_hint(...args: any[]): unknown;

export declare function gdk_window_set_skip_pager_hint(...args: any[]): unknown;

export declare function gdk_window_set_override_redirect(...args: any[]): unknown;

export declare function gdk_window_set_modal_hint(...args: any[]): unknown;

export declare function gdk_window_set_composited(...args: any[]): unknown;

export declare function gdk_window_set_pass_through(...args: any[]): unknown;

export declare function gdk_window_set_support_multidevice(...args: any[]): unknown;

export declare function gdk_window_set_event_compression(...args: any[]): unknown;

export declare function gdk_window_set_focus_on_map(...args: any[]): unknown;

export declare function gdk_window_set_accept_focus(...args: any[]): unknown;

export declare function gdk_window_set_functions(...args: any[]): unknown;

export declare function gdk_window_set_decorations(...args: any[]): unknown;

export declare function gdk_window_set_fullscreen_mode(...args: any[]): unknown;

export declare function gdk_window_set_type_hint(...args: any[]): unknown;

export declare function gdk_window_set_events(...args: any[]): unknown;

export declare function gdk_window_get_modal_hint(...args: any[]): any;

export declare function gdk_window_get_composited(...args: any[]): any;

export declare function gdk_window_get_pass_through(...args: any[]): any;

export declare function gdk_window_get_support_multidevice(...args: any[]): any;

export declare function gdk_window_get_event_compression(...args: any[]): any;

export declare function gdk_window_get_focus_on_map(...args: any[]): any;

export declare function gdk_window_get_accept_focus(...args: any[]): any;

export declare function gdk_window_has_native(...args: any[]): any;

export declare function gdk_window_is_input_only(...args: any[]): any;

export declare function gdk_window_is_destroyed(...args: any[]): any;

export declare function gdk_window_get_decorations(...args: any[]): any;

export declare function gdk_window_get_group(...args: any[]): any;

export declare function gdk_window_get_background_pattern(...args: any[]): any;

export declare function gdk_window_get_cursor(...args: any[]): any;

export declare function gdk_window_get_user_data(...args: any[]): any;

export declare function gdk_window_get_visual(...args: any[]): any;

export declare function gdk_window_get_screen(...args: any[]): any;

export declare function gdk_window_get_display(...args: any[]): any;

export declare function gdk_window_get_parent(...args: any[]): any;

export declare function gdk_window_get_fullscreen_mode(...args: any[]): number;

export declare function gdk_window_get_type_hint(...args: any[]): number;

export declare function gdk_window_get_events(...args: any[]): number;

export declare function gdk_window_get_state(...args: any[]): number;

export declare function gdk_synthesize_window_state(...args: any[]): unknown;

export declare function gdk_window_get_scale_factor(...args: any[]): number;

export declare function gdk_window_get_height(...args: any[]): number;

export declare function gdk_window_get_width(...args: any[]): number;

export declare function gdk_window_get_window_type(...args: any[]): number;

export declare function gdk_window_new(...args: any[]): any;

export declare function gdk_window_mark_paint_from_clip(...args: any[]): unknown;

export declare function gdk_window_geometry_changed(...args: any[]): unknown;

export declare function gdk_window_get_drag_protocol(...args: any[]): any;

export declare function gdk_window_register_dnd(...args: any[]): unknown;

export declare function gdk_window_begin_resize_drag(...args: any[]): unknown;

export declare function gdk_window_begin_resize_drag_for_device(
  ...args: any[]
): unknown;

export declare function gdk_window_begin_move_drag(...args: any[]): unknown;

export declare function gdk_window_begin_move_drag_for_device(...args: any[]): unknown;

export declare function gtk3_frame_feedback(...args: any[]): unknown;

export declare function gtk3_frame_tick(...args: any[]): any;

export declare function gdk_frame_timings_get_complete(...args: any[]): any;

export declare function gdk_frame_timings_get_predicted_presentation_time(
  ...args: any[]
): number;

export declare function gdk_frame_timings_get_presentation_time(...args: any[]): number;

export declare function gdk_frame_timings_get_refresh_interval(...args: any[]): number;

export declare function gdk_frame_timings_get_frame_time(...args: any[]): number;

export declare function gdk_frame_timings_get_frame_counter(...args: any[]): number;

export declare function gdk_frame_clock_end_updating(...args: any[]): unknown;

export declare function gdk_frame_clock_begin_updating(...args: any[]): unknown;

export declare function gdk_frame_clock_request_phase(...args: any[]): unknown;

export declare function gdk_frame_clock_get_refresh_info(...args: any[]): any;

export declare function gdk_frame_clock_get_frame_time(...args: any[]): number;

export declare function gdk_frame_clock_get_current_timings(...args: any[]): any;

export declare function gdk_frame_clock_get_timings(...args: any[]): any;

export declare function gdk_frame_clock_get_history_start(...args: any[]): number;

export declare function gdk_frame_clock_get_frame_counter(...args: any[]): number;

export declare function gdk_frame_timings_unref(...args: any[]): unknown;

export declare function gdk_frame_timings_ref(...args: any[]): any;

export declare const GDK_FRAME_CLOCK_PHASE_AFTER_PAINT: number;
export declare const GDK_FRAME_CLOCK_PHASE_RESUME_EVENTS: number;
export declare const GDK_FRAME_CLOCK_PHASE_PAINT: number;
export declare const GDK_FRAME_CLOCK_PHASE_LAYOUT: number;
export declare const GDK_FRAME_CLOCK_PHASE_UPDATE: number;
export declare const GDK_FRAME_CLOCK_PHASE_BEFORE_PAINT: number;
export declare const GDK_FRAME_CLOCK_PHASE_FLUSH_EVENTS: number;
export declare const GDK_FRAME_CLOCK_PHASE_NONE: number;
export declare const GDK_SEAT_CAPABILITY_ALL: number;
export declare const GDK_SEAT_CAPABILITY_ALL_POINTING: number;
export declare const GDK_SEAT_CAPABILITY_KEYBOARD: number;
export declare const GDK_SEAT_CAPABILITY_TABLET_STYLUS: number;
export declare const GDK_SEAT_CAPABILITY_TOUCH: number;
export declare const GDK_SEAT_CAPABILITY_POINTER: number;
export declare const GDK_SEAT_CAPABILITY_NONE: number;
export declare const GDK_AXIS_LAST: number;
export declare const GDK_AXIS_FLAG_SLIDER: number;
export declare const GDK_AXIS_SLIDER: number;
export declare const GDK_AXIS_FLAG_ROTATION: number;
export declare const GDK_AXIS_ROTATION: number;
export declare const GDK_AXIS_FLAG_DISTANCE: number;
export declare const GDK_AXIS_DISTANCE: number;
export declare const GDK_AXIS_FLAG_WHEEL: number;
export declare const GDK_AXIS_WHEEL: number;
export declare const GDK_AXIS_FLAG_YTILT: number;
export declare const GDK_AXIS_YTILT: number;
export declare const GDK_AXIS_FLAG_XTILT: number;
export declare const GDK_AXIS_XTILT: number;
export declare const GDK_AXIS_FLAG_PRESSURE: number;
export declare const GDK_AXIS_PRESSURE: number;
export declare const GDK_AXIS_FLAG_Y: number;
export declare const GDK_AXIS_Y: number;
export declare const GDK_AXIS_FLAG_X: number;
export declare const GDK_AXIS_X: number;
export declare const GDK_AXIS_IGNORE: number;
export declare const GDK_OWNERSHIP_APPLICATION: number;
export declare const GDK_OWNERSHIP_WINDOW: number;
export declare const GDK_OWNERSHIP_NONE: number;
export declare const GDK_GRAB_FAILED: number;
export declare const GDK_GRAB_FROZEN: number;
export declare const GDK_GRAB_NOT_VIEWABLE: number;
export declare const GDK_GRAB_INVALID_TIME: number;
export declare const GDK_GRAB_ALREADY_GRABBED: number;
export declare const GDK_GRAB_SUCCESS: number;
export declare const GDK_DEVICE_TOOL_TYPE_LENS: number;
export declare const GDK_DEVICE_TOOL_TYPE_MOUSE: number;
export declare const GDK_DEVICE_TOOL_TYPE_AIRBRUSH: number;
export declare const GDK_DEVICE_TOOL_TYPE_PENCIL: number;
export declare const GDK_DEVICE_TOOL_TYPE_BRUSH: number;
export declare const GDK_DEVICE_TOOL_TYPE_ERASER: number;
export declare const GDK_DEVICE_TOOL_TYPE_PEN: number;
export declare const GDK_DEVICE_TOOL_TYPE_UNKNOWN: number;
export declare const GDK_DEVICE_PAD_FEATURE_STRIP: number;
export declare const GDK_DEVICE_PAD_FEATURE_RING: number;
export declare const GDK_DEVICE_PAD_FEATURE_BUTTON: number;
export declare const GDK_DEVICE_TYPE_FLOATING: number;
export declare const GDK_DEVICE_TYPE_SLAVE: number;
export declare const GDK_DEVICE_TYPE_MASTER: number;
export declare const GDK_MODE_WINDOW: number;
export declare const GDK_MODE_SCREEN: number;
export declare const GDK_MODE_DISABLED: number;
export declare const GDK_SOURCE_TABLET_PAD: number;
export declare const GDK_SOURCE_TRACKPOINT: number;
export declare const GDK_SOURCE_TOUCHPAD: number;
export declare const GDK_SOURCE_TOUCHSCREEN: number;
export declare const GDK_SOURCE_KEYBOARD: number;
export declare const GDK_SOURCE_CURSOR: number;
export declare const GDK_SOURCE_ERASER: number;
export declare const GDK_SOURCE_PEN: number;
export declare const GDK_SOURCE_MOUSE: number;

export declare function gdk_device_tool_get_serial(...args: any[]): number;

export declare function gdk_device_tool_get_hardware_id(...args: any[]): number;

export declare function gdk_device_tool_get_tool_type(...args: any[]): number;

export declare function gdk_seat_get_keyboard(...args: any[]): any;

export declare function gdk_seat_get_pointer(...args: any[]): any;

export declare function gdk_seat_get_display(...args: any[]): any;

export declare function gdk_device_manager_get_display(...args: any[]): any;

export declare function gdk_device_get_last_event_window(...args: any[]): any;

export declare function gdk_device_get_product_id(...args: any[]): any;

export declare function gdk_device_get_vendor_id(...args: any[]): any;

export declare function gdk_device_get_axes(...args: any[]): number;

export declare function gdk_device_get_n_keys(...args: any[]): number;

export declare function gdk_device_get_associated_device(...args: any[]): any;

export declare function gdk_device_get_device_type(...args: any[]): number;

export declare function gdk_device_get_has_cursor(...args: any[]): any;

export declare function gdk_device_get_mode(...args: any[]): number;

export declare function gdk_device_get_source(...args: any[]): number;

export declare function gdk_device_get_display(...args: any[]): any;

export declare function gdk_device_get_seat(...args: any[]): any;

export declare function gdk_device_get_name(...args: any[]): any;

export declare function gdk_pointer_grab(...args: any[]): number;

export declare function gdk_keyboard_grab(...args: any[]): number;

export declare function gdk_keyboard_ungrab(...args: any[]): unknown;

export declare function gdk_pointer_ungrab(...args: any[]): unknown;

export declare function gdk_pointer_is_grabbed(...args: any[]): any;

export declare function gdk_display_keyboard_ungrab(...args: any[]): unknown;

export declare function gdk_display_pointer_ungrab(...args: any[]): unknown;

export declare function gdk_display_pointer_is_grabbed(...args: any[]): any;

export declare function gdk_seat_ungrab(...args: any[]): unknown;

export declare function gdk_seat_grab(...args: any[]): number;

export declare function gdk_device_grab_info_libgtk_only(...args: any[]): any;

export declare function gdk_display_device_is_grabbed(...args: any[]): any;

export declare function gdk_device_ungrab(...args: any[]): unknown;

export declare function gdk_device_grab(...args: any[]): number;

export declare function gdk_display_warp_pointer(...args: any[]): unknown;

export declare function gdk_display_get_window_at_pointer(...args: any[]): any;

export declare function gdk_display_get_pointer(...args: any[]): any;

export declare function gdk_device_warp(...args: any[]): unknown;

export declare function gdk_device_free_history(...args: any[]): unknown;

export declare function gdk_device_get_history(...args: any[]): any;

export declare function gdk_device_get_state(...args: any[]): any;

export declare function gdk_device_get_window_at_position(...args: any[]): any;

export declare function gdk_device_get_window_at_position_double(...args: any[]): any;

export declare function gdk_device_get_position(...args: any[]): any;

export declare function gdk_device_get_position_double(...args: any[]): any;

export declare function gdk_device_pad_get_feature_group(...args: any[]): number;

export declare function gdk_device_pad_get_n_features(...args: any[]): number;

export declare function gdk_device_pad_get_group_n_modes(...args: any[]): number;

export declare function gdk_device_pad_get_n_groups(...args: any[]): number;

export declare function gdk_device_get_axis_value(...args: any[]): any;

export declare function gdk_device_get_axis(...args: any[]): any;

export declare function gdk_device_set_axis_use(...args: any[]): unknown;

export declare function gdk_device_get_axis_use(...args: any[]): number;

export declare function gdk_device_list_axes(...args: any[]): any;

export declare function gdk_device_get_n_axes(...args: any[]): number;

export declare function gdk_device_set_key(...args: any[]): unknown;

export declare function gdk_device_get_key(...args: any[]): any;

export declare function gdk_device_set_mode(...args: any[]): any;

export declare function gdk_device_list_slave_devices(...args: any[]): any;

export declare function gdk_seat_get_slaves(...args: any[]): any;

export declare function gdk_seat_get_capabilities(...args: any[]): number;

export declare function gdk_display_list_devices(...args: any[]): any;

export declare function gdk_device_manager_list_devices(...args: any[]): any;

export declare function gdk_device_manager_get_client_pointer(...args: any[]): any;

export declare function gdk_display_get_device_manager(...args: any[]): any;

export declare function gdk_display_list_seats(...args: any[]): any;

export declare function gdk_display_get_default_seat(...args: any[]): any;

export declare function gdk_app_launch_context_set_icon_name(...args: any[]): unknown;

export declare function gdk_app_launch_context_set_icon(...args: any[]): unknown;

export declare function gdk_app_launch_context_set_timestamp(...args: any[]): unknown;

export declare function gdk_app_launch_context_set_desktop(...args: any[]): unknown;

export declare function gdk_app_launch_context_set_screen(...args: any[]): unknown;

export declare function gdk_app_launch_context_set_display(...args: any[]): unknown;

export declare function gdk_app_launch_context_new(...args: any[]): any;

export declare function gdk_set_double_click_time(...args: any[]): unknown;

export declare function gdk_set_show_events(...args: any[]): unknown;

export declare function gdk_get_show_events(...args: any[]): any;

export declare function gdk_set_program_class(...args: any[]): unknown;

export declare function gdk_get_program_class(...args: any[]): any;

export declare function gdk_get_display(...args: any[]): any;

export declare const GDK_SUBPIXEL_LAYOUT_VERTICAL_BGR: number;
export declare const GDK_SUBPIXEL_LAYOUT_VERTICAL_RGB: number;
export declare const GDK_SUBPIXEL_LAYOUT_HORIZONTAL_BGR: number;
export declare const GDK_SUBPIXEL_LAYOUT_HORIZONTAL_RGB: number;
export declare const GDK_SUBPIXEL_LAYOUT_NONE: number;
export declare const GDK_SUBPIXEL_LAYOUT_UNKNOWN: number;
export declare const GDK_MSB_FIRST: number;
export declare const GDK_LSB_FIRST: number;
export declare const GDK_VISUAL_DIRECT_COLOR: number;
export declare const GDK_VISUAL_TRUE_COLOR: number;
export declare const GDK_VISUAL_PSEUDO_COLOR: number;
export declare const GDK_VISUAL_STATIC_COLOR: number;
export declare const GDK_VISUAL_GRAYSCALE: number;
export declare const GDK_VISUAL_STATIC_GRAY: number;

export declare function gdk_visual_get_blue_pixel_details(...args: any[]): any;

export declare function gdk_visual_get_green_pixel_details(...args: any[]): any;

export declare function gdk_visual_get_red_pixel_details(...args: any[]): any;

export declare function gdk_visual_get_best_with_both(...args: any[]): any;

export declare function gdk_visual_get_best_with_type(...args: any[]): any;

export declare function gdk_visual_get_best_with_depth(...args: any[]): any;

export declare function gdk_visual_get_best_type(...args: any[]): number;

export declare function gdk_query_visual_types(...args: any[]): any;

export declare function gdk_visual_get_best_depth(...args: any[]): number;

export declare function gdk_query_depths(...args: any[]): any;

export declare function gdk_visual_get_best(...args: any[]): any;

export declare function gdk_visual_get_system(...args: any[]): any;

export declare function gdk_list_visuals(...args: any[]): any;

export declare function gdk_screen_list_visuals(...args: any[]): any;

export declare function gdk_screen_get_window_stack(...args: any[]): any;

export declare function gdk_screen_get_toplevel_windows(...args: any[]): any;

export declare function gdk_screen_make_display_name(...args: any[]): any;

export declare function gdk_screen_get_setting(...args: any[]): any;

export declare function gdk_screen_set_font_options(...args: any[]): unknown;

export declare function gdk_screen_set_resolution(...args: any[]): unknown;

export declare function gdk_screen_get_root_window(...args: any[]): any;

export declare function gdk_screen_height_mm(...args: any[]): number;

export declare function gdk_screen_width_mm(...args: any[]): number;

export declare function gdk_screen_height(...args: any[]): number;

export declare function gdk_screen_width(...args: any[]): number;

export declare function gdk_screen_get_monitor_plug_name(...args: any[]): any;

export declare function gdk_screen_get_monitor_scale_factor(...args: any[]): number;

export declare function gdk_screen_get_monitor_height_mm(...args: any[]): number;

export declare function gdk_screen_get_monitor_width_mm(...args: any[]): number;

export declare function gdk_screen_get_monitor_workarea(...args: any[]): any;

export declare function gdk_monitor_get_workarea(...args: any[]): any;

export declare function gdk_screen_get_monitor_geometry(...args: any[]): any;

export declare function gdk_monitor_get_geometry(...args: any[]): any;

export declare function gdk_screen_get_primary_monitor(...args: any[]): number;

export declare function gdk_monitor_is_primary(...args: any[]): any;

export declare function gdk_screen_get_monitor_at_window(...args: any[]): number;

export declare function gdk_screen_get_monitor_at_point(...args: any[]): number;

export declare function gdk_screen_get_n_monitors(...args: any[]): number;

export declare function gdk_display_get_monitor_at_window(...args: any[]): any;

export declare function gdk_display_get_monitor_at_point(...args: any[]): any;

export declare function gdk_display_get_n_monitors(...args: any[]): number;

export declare function gdk_visual_get_colormap_size(...args: any[]): number;

export declare function gdk_visual_get_bits_per_rgb(...args: any[]): number;

export declare function gdk_visual_get_byte_order(...args: any[]): number;

export declare function gdk_visual_get_depth(...args: any[]): number;

export declare function gdk_visual_get_visual_type(...args: any[]): number;

export declare function gdk_visual_get_screen(...args: any[]): any;

export declare function gdk_monitor_get_subpixel_layout(...args: any[]): number;

export declare function gdk_monitor_get_refresh_rate(...args: any[]): number;

export declare function gdk_monitor_get_scale_factor(...args: any[]): number;

export declare function gdk_monitor_get_height_mm(...args: any[]): number;

export declare function gdk_monitor_get_width_mm(...args: any[]): number;

export declare function gdk_monitor_get_manufacturer(...args: any[]): any;

export declare function gdk_monitor_get_model(...args: any[]): any;

export declare function gdk_monitor_get_display(...args: any[]): any;

export declare function gdk_screen_get_resolution(...args: any[]): number;

export declare function gdk_screen_get_height_mm(...args: any[]): number;

export declare function gdk_screen_get_width_mm(...args: any[]): number;

export declare function gdk_screen_get_height(...args: any[]): number;

export declare function gdk_screen_get_width(...args: any[]): number;

export declare function gdk_screen_get_number(...args: any[]): number;

export declare function gdk_screen_get_active_window(...args: any[]): any;

export declare function gdk_screen_get_font_options(...args: any[]): any;

export declare function gdk_screen_get_rgba_visual(...args: any[]): any;

export declare function gdk_screen_get_system_visual(...args: any[]): any;

export declare function gdk_screen_get_display(...args: any[]): any;

export declare function gdk_display_get_name(...args: any[]): any;

export declare function gdk_display_set_double_click_distance(...args: any[]): unknown;

export declare function gdk_display_set_double_click_time(...args: any[]): unknown;

export declare function gdk_display_get_app_launch_context(...args: any[]): any;

export declare function gdk_display_get_primary_monitor(...args: any[]): any;

export declare function gdk_display_get_default_screen(...args: any[]): any;

export declare function gdk_display_get_screen(...args: any[]): any;

export declare function gdk_display_get_n_screens(...args: any[]): number;

export declare function gdk_display_is_closed(...args: any[]): any;

export declare function gdk_display_open_default_libgtk_only(...args: any[]): any;

export declare function gdk_display_open(...args: any[]): any;

export declare function gdk_display_manager_list_displays(...args: any[]): any;

export declare function gdk_display_manager_set_default_display(
  ...args: any[]
): unknown;

export declare function gdk_display_manager_get_default_display(...args: any[]): any;

export declare function gdk_display_get_monitor(...args: any[]): any;

export declare function gdk_display_manager_open_display(...args: any[]): any;

export declare function gdk_display_close(...args: any[]): unknown;

export declare function gdk_get_default_root_window(...args: any[]): any;

export declare function gdk_screen_get_default(...args: any[]): any;

export declare function gdk_display_get_default(...args: any[]): any;

export declare function gdk_display_manager_get(...args: any[]): any;

export declare function gdk_display_supports_clipboard_persistence(...args: any[]): any;

export declare function gdk_display_supports_selection_notification(
  ...args: any[]
): any;

export declare function gdk_display_supports_cursor_color(...args: any[]): any;

export declare function gdk_display_supports_cursor_alpha(...args: any[]): any;

export declare function gdk_display_supports_composite(...args: any[]): any;

export declare function gdk_display_supports_input_shapes(...args: any[]): any;

export declare function gdk_display_supports_shapes(...args: any[]): any;

export declare function gdk_display_get_maximal_cursor_size(...args: any[]): any;

export declare function gdk_display_get_default_cursor_size(...args: any[]): number;

export declare function gdk_screen_is_composited(...args: any[]): any;

export declare function gdk_display_get_default_group(...args: any[]): any;

export declare function gdk_rgba_hash(...args: any[]): number;

export declare function gdk_color_hash(...args: any[]): number;

export declare function gdk_rgba_equal(...args: any[]): any;

export declare function gdk_color_equal(...args: any[]): any;

export declare function gdk_rgba_free(...args: any[]): unknown;

export declare function gdk_color_free(...args: any[]): unknown;

export declare function gdk_rgba_copy(...args: any[]): any;

export declare function gdk_color_copy(...args: any[]): any;

export declare function gdk_rgba_to_string(...args: any[]): any;

export declare function gdk_color_to_string(...args: any[]): any;

export declare function gdk_rgba_parse(...args: any[]): any;

export declare function gdk_color_parse(...args: any[]): any;
