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
