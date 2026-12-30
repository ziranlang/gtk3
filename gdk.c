#include <math.h>
#include <ziran_value.h>
#include <zx.h>

// Independent implementation of GTK 3.24.49 GdkGeometry size negotiation.
// GDK credits FVWM's sizing rules to Robert Nation, copyright 1993.
static double snap(double requested, double lower, double upper, double base,
                   double step) {
  double bounded = requested < lower ? lower : requested > upper ? upper : requested;
  double units = (bounded - base) / step;
  return base + (units < 0 ? -floor(-units) : floor(units)) * step;
}

static Value constrain(Value hints, double flags, double width, double height) {
  int mask = (int)flags;
  double bx = mask & 8 ? zx_number(zx_get(hints, "base_width")) : 0;
  double by = mask & 8 ? zx_number(zx_get(hints, "base_height")) : 0;
  double left = mask & 2 ? zx_number(zx_get(hints, "min_width")) : bx;
  double top = mask & 2 ? zx_number(zx_get(hints, "min_height")) : by;
  double right = mask & 4 ? zx_number(zx_get(hints, "max_width")) : 2147483647;
  double bottom = mask & 4 ? zx_number(zx_get(hints, "max_height")) : 2147483647;
  double dx = mask & 32 ? zx_number(zx_get(hints, "width_inc")) : 1;
  double dy = mask & 32 ? zx_number(zx_get(hints, "height_inc")) : 1;
  if (dx < 1) {
    dx = 1;
  }
  if (dy < 1) {
    dy = 1;
  }
  double w = snap(width, left, right, mask & 8 ? bx : left, dx);
  double h = snap(height, top, bottom, mask & 8 ? by : top, dy);
  double low = mask & 16 ? zx_number(zx_get(hints, "min_aspect")) : 0;
  double high = mask & 16 ? zx_number(zx_get(hints, "max_aspect")) : 0;
  if (low > 0 && high > 0) {
    // Preserve the resize grid. Prefer shrinking over growing the opposite axis.
    if (w < h * low) {
      double shorter = h - dy * floor((h - w / low) / dy);
      double wider = w + dx * floor((h * low - w) / dx);
      if (shorter >= top) {
        h = shorter;
      } else if (wider <= right) {
        w = wider;
      }
    }
    if (w > h * high) {
      double narrower = w - dx * floor((w - h * high) / dx);
      double taller = h + dy * floor((w / high - h) / dy);
      if (narrower >= left) {
        w = narrower;
      } else if (taller <= bottom) {
        h = taller;
      }
    }
  }
  return zx_props("width", w, "height", h);
}

// GdkEvent union members are exposed as records with the native field names.
enum EventCode {
  NOTHING_EVENT = -1,
  DELETE_EVENT = 0,
  DESTROY_EVENT = 1,
  EXPOSE_EVENT = 2,
  MOTION_NOTIFY_EVENT = 3,
  BUTTON_PRESS_EVENT = 4,
  DOUBLE_BUTTON_PRESS_EVENT = 5,
  TRIPLE_BUTTON_PRESS_EVENT = 6,
  BUTTON_RELEASE_EVENT = 7,
  KEY_PRESS_EVENT = 8,
  KEY_RELEASE_EVENT = 9,
  ENTER_NOTIFY_EVENT = 10,
  LEAVE_NOTIFY_EVENT = 11,
  FOCUS_CHANGE_EVENT = 12,
  CONFIGURE_EVENT = 13,
  MAP_EVENT = 14,
  UNMAP_EVENT = 15,
  PROPERTY_NOTIFY_EVENT = 16,
  SELECTION_CLEAR_EVENT = 17,
  SELECTION_REQUEST_EVENT = 18,
  SELECTION_NOTIFY_EVENT = 19,
  PROXIMITY_IN_EVENT = 20,
  PROXIMITY_OUT_EVENT = 21,
  DRAG_ENTER_EVENT = 22,
  DRAG_LEAVE_EVENT = 23,
  DRAG_MOTION_EVENT = 24,
  DRAG_STATUS_EVENT = 25,
  DROP_START_EVENT = 26,
  DROP_FINISHED_EVENT = 27,
  CLIENT_EVENT_EVENT = 28,
  VISIBILITY_NOTIFY_EVENT = 29,
  SCROLL_EVENT = 31,
  WINDOW_STATE_EVENT = 32,
  SETTING_EVENT = 33,
  OWNER_CHANGE_EVENT = 34,
  GRAB_BROKEN_EVENT = 35,
  DAMAGE_EVENT = 36,
  TOUCH_BEGIN_EVENT = 37,
  TOUCH_UPDATE_EVENT = 38,
  TOUCH_END_EVENT = 39,
  TOUCH_CANCEL_EVENT = 40,
  TOUCHPAD_SWIPE_EVENT = 41,
  TOUCHPAD_PINCH_EVENT = 42,
  PAD_BUTTON_PRESS_EVENT = 43,
  PAD_BUTTON_RELEASE_EVENT = 44,
  PAD_RING_EVENT = 45,
  PAD_STRIP_EVENT = 46,
  PAD_GROUP_MODE_EVENT = 47,
};

static int kind(Value e) {
  return (int)zx_number(zx_get(e, "type"));
}

static int pointer_event(int t) {
  return (t >= MOTION_NOTIFY_EVENT && t <= BUTTON_RELEASE_EVENT) ||
         t == ENTER_NOTIFY_EVENT || t == LEAVE_NOTIFY_EVENT || t == SCROLL_EVENT ||
         (t >= TOUCH_BEGIN_EVENT && t <= TOUCHPAD_PINCH_EVENT);
}

static int key_event(int t) {
  return t == KEY_PRESS_EVENT || t == KEY_RELEASE_EVENT;
}

static int has_xy(int t) {
  return pointer_event(t) || t == CONFIGURE_EVENT;
}

static Value event_type(Value e) {
  return zx_get(e, "type");
}

static Value event_window(Value e) {
  return zx_get(e, "window");
}

static Value event_sequence(Value e) {
  int t = kind(e);
  return t >= TOUCH_BEGIN_EVENT && t <= TOUCH_CANCEL_EVENT ? zx_get(e, "sequence")
                                                           : zx_null();
}

static Value event_time(Value e) {
  int t = kind(e);
  return pointer_event(t) || key_event(t) ||
                 (t >= PROPERTY_NOTIFY_EVENT && t <= DROP_FINISHED_EVENT) ||
                 (t >= PAD_BUTTON_PRESS_EVENT && t <= PAD_GROUP_MODE_EVENT)
             ? zx_get(e, "time")
             : zxv_number(0);
}

static Value event_state(Value e) {
  int t = kind(e);
  return pointer_event(t) || key_event(t) ? zx_get(e, "state") : zx_null();
}

static Value coords(Value e) {
  return has_xy(kind(e)) ? zx_props("x", zx_get(e, "x"), "y", zx_get(e, "y"))
                         : zx_null();
}

static Value root_coords(Value e) {
  int t = kind(e);
  return pointer_event(t) || (t >= DRAG_ENTER_EVENT && t <= DROP_FINISHED_EVENT)
             ? zx_props("x_root", zx_get(e, "x_root"), "y_root", zx_get(e, "y_root"))
             : zx_null();
}

static Value event_button(Value e) {
  int t = kind(e);
  return (t >= BUTTON_PRESS_EVENT && t <= BUTTON_RELEASE_EVENT) ||
                 t == PAD_BUTTON_PRESS_EVENT || t == PAD_BUTTON_RELEASE_EVENT
             ? zx_get(e, "button")
             : zx_null();
}

static Value click_count(Value e) {
  int t = kind(e);
  if (t < BUTTON_PRESS_EVENT || t > BUTTON_RELEASE_EVENT) {
    return zx_null();
  }
  return zxv_number(t == BUTTON_RELEASE_EVENT ? 1 : t - BUTTON_PRESS_EVENT + 1);
}

static Value keyval(Value e) {
  return key_event(kind(e)) ? zx_get(e, "keyval") : zx_null();
}

static Value keycode(Value e) {
  return key_event(kind(e)) ? zx_get(e, "hardware_keycode") : zx_null();
}

static Value scroll_direction(Value e) {
  return kind(e) == SCROLL_EVENT && zx_number(zx_get(e, "direction")) != 4
             ? zx_get(e, "direction")
             : zx_null();
}

static Value scroll_deltas(Value e) {
  return kind(e) == SCROLL_EVENT && zx_number(zx_get(e, "direction")) == 4
             ? zx_props("delta_x", zx_get(e, "delta_x"), "delta_y",
                        zx_get(e, "delta_y"))
             : zx_null();
}

static Value scroll_stop(Value e) {
  return zx_bool(kind(e) == SCROLL_EVENT && zxv_truth(zx_get(e, "is_stop")));
}

static Value measure(Value a, Value b, int mode) {
  if (!has_xy(kind(a)) || !has_xy(kind(b))) {
    return zx_null();
  }
  double x = zx_number(zx_get(a, "x")), y = zx_number(zx_get(a, "y"));
  double u = zx_number(zx_get(b, "x")), v = zx_number(zx_get(b, "y"));
  if (mode == 0) {
    return zx_props("x", (x + u) / 2, "y", (y + v) / 2);
  }
  double dx = u - x, dy = v - y;
  if (mode == 1) {
    return zxv_number(sqrt(dx * dx + dy * dy));
  }
  // GDK measures coincident points from the positive vertical axis.
  if (dx == 0 && dy == 0) {
    return zxv_number(1.5707963267948966);
  }
  double angle = atan2(dy, dx);
  return zxv_number(angle < 0 ? angle + 6.283185307179586 : angle);
}

static Value center(Value a, Value b) {
  return measure(a, b, 0);
}

static Value distance(Value a, Value b) {
  return measure(a, b, 1);
}

static Value angle(Value a, Value b) {
  return measure(a, b, 2);
}

// Event records own their variable-length data, but retain references to
// windows, devices, seats, screens and touch sequences when copied.
static Value gd_default_display(void);
static Value pending_events;

static Value event_new(double type) {
  Value e = zx_props("type", type, "window", zx_null(), "send_event", zx_bool(0),
                     "time", 0, "state", 0, "x", 0, "y", 0, "x_root", 0, "y_root", 0);
  int t = (int)type;
  if (key_event(t)) {
    zx_set(e, "hardware_keycode", 0);
    zx_set(e, "keyval", 0);
    zx_set(e, "group", 0);
    zx_set(e, "is_modifier", zx_bool(0));
  }
  if (t == SCROLL_EVENT) {
    zx_set(e, "direction", 0);
    zx_set(e, "delta_x", 0);
    zx_set(e, "delta_y", 0);
    zx_set(e, "is_stop", zx_bool(0));
  }
  if (t >= TOUCH_BEGIN_EVENT && t <= TOUCH_CANCEL_EVENT) {
    zx_set(e, "sequence", zx_null());
  }
  if ((t >= BUTTON_PRESS_EVENT && t <= BUTTON_RELEASE_EVENT) ||
      t == PAD_BUTTON_PRESS_EVENT || t == PAD_BUTTON_RELEASE_EVENT) {
    zx_set(e, "button", 0);
  }
  return e;
}

static Value event_copy(Value e) {
  Value keys = zxv_keys(e), copy = zx_object();
  for (int i = 0; i < zx_length(keys); i++) {
    Value key = zx_get(keys, i), v = zx_get(e, key);
    if (zxv_equal(key, zx("axes")) && zxv_is_array(v)) {
      v = zx_method(v, "slice", 0);
    }
    zx_set(copy, key, v);
  }
  return copy;
}

static void event_free(Value e) {
  Value keys = zxv_keys(e);
  for (int i = 0; i < zx_length(keys); i++) {
    zxv_delete_property(e, zx_get(keys, i));
  }
}

// Entries carry their display separately so a copied event retains its native fields.
static int queued_index(Value display) {
  for (int i = 0; i < zx_length(pending_events); i++) {
    Value owner = zx_get(zx_get(pending_events, i), "display");
    if (!zx_truth(display) || zxv_equal(owner, display)) {
      return i;
    }
  }
  return -1;
}

static Value display_has_pending(Value display) {
  return zx_bool(queued_index(display) >= 0);
}

static Value events_pending(void) {
  return zx_bool(zx_length(pending_events) > 0);
}

static void display_put_event(Value display, Value e) {
  zxv_append(pending_events, zx_props("display", display, "event", event_copy(e)));
}

static void event_put(Value e) {
  Value w = event_window(e),
        screen = zx_truth(w) ? zx_get(w, "screen") : zx_get(e, "screen");
  Value display = zx_truth(screen) ? zx_get(screen, "display") : zx_null();
  display_put_event(zx_truth(display) ? display : gd_default_display(), e);
}

static Value display_peek_event(Value display) {
  int i = queued_index(display);
  return i >= 0 ? event_copy(zx_get(zx_get(pending_events, i), "event")) : zx_null();
}

static Value event_peek(void) {
  return display_peek_event(zx_null());
}

static Value display_get_event(Value display) {
  int i = queued_index(display);
  if (i < 0) {
    return zx_null();
  }
  Value e = zx_get(zx_get(pending_events, i), "event");
  zxv_splice(pending_events, i, 1, zx_array());
  return e;
}

static Value event_get(void) {
  return display_get_event(zx_null());
}

static Value event_handler, handler_data, handler_notify;

static void event_handler_set(Value handler, Value data, Value notify) {
  Value previous = handler_notify, previous_data = handler_data;
  event_handler = handler;
  handler_data = data;
  handler_notify = notify;
  if (zx_truth(previous)) {
    zx_call(previous, previous_data);
  }
}

// One main-context turn. Dequeue before calling out so nested turns see the
// next event and a handler can replace itself without affecting this call.
static Value dispatch_event(void) {
  Value e = event_get();
  if (!zx_truth(e)) {
    return zx_bool(0);
  }
  if (zx_truth(event_handler)) {
    zx_call(event_handler, e, handler_data);
  }
  event_free(e);
  return zx_bool(1);
}

static Value event_axis(Value e, double axis) {
  int t = kind(e);
  int axes = t == MOTION_NOTIFY_EVENT || t == BUTTON_PRESS_EVENT ||
             t == BUTTON_RELEASE_EVENT ||
             (t >= TOUCH_BEGIN_EVENT && t <= TOUCH_CANCEL_EVENT);
  if (!axes && t != ENTER_NOTIFY_EVENT && t != LEAVE_NOTIFY_EVENT &&
      t != SCROLL_EVENT) {
    return zx_null();
  }
  if (axis == 1) {
    return zx_get(e, "x");
  }
  if (axis == 2) {
    return zx_get(e, "y");
  }
  Value values = zx_get(e, "axes"), device = zx_get(e, "device");
  if (!axes || !zxv_is_array(values) || !zx_truth(device)) {
    return zx_null();
  }
  Value uses = zx_get(device, "uses");
  if (zxv_is_array(uses)) {
    for (int i = 0; i < zx_length(uses) && i < zx_length(values); i++) {
      Value use = zx_get(uses, i);
      if (zxv_value_type(use) == ZXV_OBJECT) {
        use = zx_get(use, "use");
      }
      if (zx_number(use) == axis) {
        return zx_get(values, i);
      }
    }
  }
  return zx_null();
}

static Value event_context(Value e) {
  return zx_bool(kind(e) == BUTTON_PRESS_EVENT && zx_number(zx_get(e, "button")) == 3 &&
                 !((int)zx_number(zx_get(e, "state")) & 0x300));
}

static Value event_emulated(Value e) {
  return zx_bool(zx_truth(zx_get(e, "pointer_emulated")));
}

static double event_scancode(Value e) {
  Value v = zx_get(e, "scancode");
  return zx_truth(v) ? zx_number(v) : 0;
}

static void event_set_device(Value e, Value v) {
  zx_set(e, "device", v);
}

static Value event_get_device(Value e) {
  Value v = zx_get(e, "device");
  return zx_truth(v) ? v : zx_null();
}

static void event_set_source_device(Value e, Value v) {
  zx_set(e, "source_device", v);
}

static Value event_get_source_device(Value e) {
  Value v = zx_get(e, "source_device");
  return zx_truth(v) ? v : event_get_device(e);
}

static void event_set_device_tool(Value e, Value v) {
  zx_set(e, "device_tool", v);
}

static Value event_get_device_tool(Value e) {
  Value v = zx_get(e, "device_tool");
  return zx_truth(v) ? v : zx_null();
}

static void event_set_screen(Value e, Value v) {
  zx_set(e, "screen", v);
}

static Value event_get_screen(Value e) {
  Value v = zx_get(e, "screen");
  return zx_truth(v)                     ? v
         : zx_truth(zx_get(e, "window")) ? zx_get(zx_get(e, "window"), "screen")
                                         : zx_null();
}

static Value event_get_seat(Value e) {
  Value d = event_get_device(e), s = zx_get(e, "seat");
  if (!zx_truth(s) && zx_truth(d)) {
    s = zx_get(d, "seat");
  }
  return zx_truth(s) ? s : zx_null();
}

extern zx_value gdk_display_has_pending(zx_value display);
extern void gdk_display_put_event(zx_value display, zx_value event);
extern zx_value gdk_display_peek_event(zx_value display);
extern zx_value gdk_display_get_event(zx_value display);
extern zx_value gdk_event_new(double type);
extern zx_value gdk_event_copy(zx_value event);
extern void gdk_event_free(zx_value event);
extern zx_value gdk_events_pending(void);
extern void gdk_event_handler_set(zx_value handler, zx_value data, zx_value notify);
extern zx_value gtk3_dispatch_event(void);
extern void gdk_event_put(zx_value event);
extern zx_value gdk_event_peek(void);
extern zx_value gdk_event_get(void);
extern zx_value gdk_event_get_axis(zx_value event, double axis);
extern zx_value gdk_event_triggers_context_menu(zx_value event);
extern zx_value gdk_event_get_pointer_emulated(zx_value event);
extern double gdk_event_get_scancode(zx_value event);
extern void gdk_event_set_device(zx_value event, zx_value value);
extern zx_value gdk_event_get_device(zx_value event);
extern void gdk_event_set_source_device(zx_value event, zx_value value);
extern zx_value gdk_event_get_source_device(zx_value event);
extern void gdk_event_set_device_tool(zx_value event, zx_value value);
extern zx_value gdk_event_get_device_tool(zx_value event);
extern void gdk_event_set_screen(zx_value event, zx_value value);
extern zx_value gdk_event_get_screen(zx_value event);
extern zx_value gdk_event_get_seat(zx_value event);

#include "gdk-color.h"
#include "gdk-display.h"
#include "gdk-launch.h"
#include "gdk-device.h"
#include "gdk-frame.h"
#include "gdk-window.h"
#include "keyvals.h"
#include "gdk-keymap.h"
#include "gdk-selection.h"
#include "gdk-drag.h"

extern zx_value gdk_keyval_name(double value);
extern double gdk_keyval_from_name(zx_value name);
extern double gdk_keyval_to_unicode(double value);
extern double gdk_unicode_to_keyval(double value);
extern double gdk_keyval_to_upper(double value);
extern double gdk_keyval_to_lower(double value);
extern zx_value gdk_keyval_convert_case(double value);
extern zx_value gdk_keyval_is_upper(double value);
extern zx_value gdk_keyval_is_lower(double value);
extern zx_value gdk_event_get_event_type(zx_value event);
extern zx_value gdk_event_get_event_sequence(zx_value event);
extern zx_value gdk_event_get_coords(zx_value event);
extern zx_value gdk_event_get_root_coords(zx_value event);
extern zx_value gdk_event_get_click_count(zx_value event);
extern zx_value gdk_event_get_keyval(zx_value event);
extern zx_value gdk_event_get_keycode(zx_value event);
extern zx_value gdk_event_get_scroll_direction(zx_value event);
extern zx_value gdk_event_get_scroll_deltas(zx_value event);
extern zx_value gdk_event_get_window(zx_value event);
extern zx_value gdk_event_get_time(zx_value event);
extern zx_value gdk_event_get_state(zx_value event);
extern zx_value gdk_event_get_button(zx_value event);
extern zx_value gdk_event_is_scroll_stop_event(zx_value event);
extern zx_value gdk_events_get_center(zx_value event, zx_value other);
extern zx_value gdk_events_get_distance(zx_value event, zx_value other);
extern zx_value gdk_events_get_angle(zx_value event, zx_value other);
extern double GDK_NOTHING;
extern double GDK_DELETE;
extern double GDK_DESTROY;
extern double GDK_EXPOSE;
extern double GDK_MOTION_NOTIFY;
extern double GDK_BUTTON_PRESS;
extern double GDK_2BUTTON_PRESS;
extern double GDK_DOUBLE_BUTTON_PRESS;
extern double GDK_3BUTTON_PRESS;
extern double GDK_TRIPLE_BUTTON_PRESS;
extern double GDK_BUTTON_RELEASE;
extern double GDK_KEY_PRESS;
extern double GDK_KEY_RELEASE;
extern double GDK_ENTER_NOTIFY;
extern double GDK_LEAVE_NOTIFY;
extern double GDK_FOCUS_CHANGE;
extern double GDK_CONFIGURE;
extern double GDK_MAP;
extern double GDK_UNMAP;
extern double GDK_PROPERTY_NOTIFY;
extern double GDK_SELECTION_CLEAR;
extern double GDK_SELECTION_REQUEST;
extern double GDK_SELECTION_NOTIFY;
extern double GDK_PROXIMITY_IN;
extern double GDK_PROXIMITY_OUT;
extern double GDK_DRAG_ENTER;
extern double GDK_DRAG_LEAVE;
extern double GDK_DRAG_MOTION;
extern double GDK_DRAG_STATUS;
extern double GDK_DROP_START;
extern double GDK_DROP_FINISHED;
extern double GDK_CLIENT_EVENT;
extern double GDK_VISIBILITY_NOTIFY;
extern double GDK_SCROLL;
extern double GDK_WINDOW_STATE;
extern double GDK_SETTING;
extern double GDK_OWNER_CHANGE;
extern double GDK_GRAB_BROKEN;
extern double GDK_DAMAGE;
extern double GDK_TOUCH_BEGIN;
extern double GDK_TOUCH_UPDATE;
extern double GDK_TOUCH_END;
extern double GDK_TOUCH_CANCEL;
extern double GDK_TOUCHPAD_SWIPE;
extern double GDK_TOUCHPAD_PINCH;
extern double GDK_PAD_BUTTON_PRESS;
extern double GDK_PAD_BUTTON_RELEASE;
extern double GDK_PAD_RING;
extern double GDK_PAD_STRIP;
extern double GDK_PAD_GROUP_MODE;
extern double GDK_SCROLL_UP;
extern double GDK_SCROLL_DOWN;
extern double GDK_SCROLL_LEFT;
extern double GDK_SCROLL_RIGHT;
extern double GDK_SCROLL_SMOOTH;

extern zx_value gdk_window_constrain_size(zx_value geometry, double flags, double width,
                                          double height);
extern double GDK_HINT_POS;
extern double GDK_HINT_MIN_SIZE;
extern double GDK_HINT_MAX_SIZE;
extern double GDK_HINT_BASE_SIZE;
extern double GDK_HINT_ASPECT;
extern double GDK_HINT_RESIZE_INC;
extern double GDK_HINT_WIN_GRAVITY;
extern double GDK_HINT_USER_POS;
extern double GDK_HINT_USER_SIZE;

static void zx_module_init(void) {
  zxv_declared_public();
  register_gdk_color();
  register_gdk_display();
  register_gdk_launch();
  register_gdk_device();
  register_gdk_frame();
  register_gdk_window();
  register_gdk_keymap();
  register_gdk_selection();
  register_gdk_drag();
  pending_events = zx_array();
  event_handler = handler_data = handler_notify = zx_null();
  zxv_export("gdk_event_handler_set", zxv_callback(event_handler_set));
  zxv_export("gtk3_dispatch_event", zxv_callback(dispatch_event));
  zxv_export("gdk_display_has_pending", zxv_callback(display_has_pending));
  zxv_export("gdk_display_put_event", zxv_callback(display_put_event));
  zxv_export("gdk_display_peek_event", zxv_callback(display_peek_event));
  zxv_export("gdk_display_get_event", zxv_callback(display_get_event));

  zxv_export("gdk_event_new", zxv_callback(event_new));
  zxv_export("gdk_event_copy", zxv_callback(event_copy));
  zxv_export("gdk_event_free", zxv_callback(event_free));
  zxv_export("gdk_events_pending", zxv_callback(events_pending));
  zxv_export("gdk_event_put", zxv_callback(event_put));
  zxv_export("gdk_event_peek", zxv_callback(event_peek));
  zxv_export("gdk_event_get", zxv_callback(event_get));
  zxv_export("gdk_event_get_axis", zxv_callback(event_axis));
  zxv_export("gdk_event_triggers_context_menu", zxv_callback(event_context));
  zxv_export("gdk_event_get_pointer_emulated", zxv_callback(event_emulated));
  zxv_export("gdk_event_get_scancode", zxv_callback(event_scancode));
  zxv_export("gdk_event_set_device", zxv_callback(event_set_device));
  zxv_export("gdk_event_get_device", zxv_callback(event_get_device));
  zxv_export("gdk_event_set_source_device", zxv_callback(event_set_source_device));
  zxv_export("gdk_event_get_source_device", zxv_callback(event_get_source_device));
  zxv_export("gdk_event_set_device_tool", zxv_callback(event_set_device_tool));
  zxv_export("gdk_event_get_device_tool", zxv_callback(event_get_device_tool));
  zxv_export("gdk_event_set_screen", zxv_callback(event_set_screen));
  zxv_export("gdk_event_get_screen", zxv_callback(event_get_screen));
  zxv_export("gdk_event_get_seat", zxv_callback(event_get_seat));

  zxv_export("gdk_keyval_name", zxv_callback(key_name));
  zxv_export("gdk_keyval_from_name", zxv_callback(key_from_name));
  zxv_export("gdk_keyval_to_unicode", zxv_callback(to_unicode));
  zxv_export("gdk_unicode_to_keyval", zxv_callback(from_unicode));
  zxv_export("gdk_keyval_to_upper", zxv_callback(upper_key));
  zxv_export("gdk_keyval_to_lower", zxv_callback(lower_key));
  zxv_export("gdk_keyval_convert_case", zxv_callback(key_case));
  zxv_export("gdk_keyval_is_upper", zxv_callback(is_upper));
  zxv_export("gdk_keyval_is_lower", zxv_callback(is_lower));

  zxv_export("gdk_window_constrain_size", zxv_callback(constrain));
  zxv_export("GDK_HINT_POS", zxv_number(1));
  zxv_export("GDK_HINT_MIN_SIZE", zxv_number(2));
  zxv_export("GDK_HINT_MAX_SIZE", zxv_number(4));
  zxv_export("GDK_HINT_BASE_SIZE", zxv_number(8));
  zxv_export("GDK_HINT_ASPECT", zxv_number(16));
  zxv_export("GDK_HINT_RESIZE_INC", zxv_number(32));
  zxv_export("GDK_HINT_WIN_GRAVITY", zxv_number(64));
  zxv_export("GDK_HINT_USER_POS", zxv_number(128));
  zxv_export("GDK_HINT_USER_SIZE", zxv_number(256));
  zxv_export("gdk_event_get_event_type", zxv_callback(event_type));
  zxv_export("gdk_event_get_event_sequence", zxv_callback(event_sequence));
  zxv_export("gdk_event_get_coords", zxv_callback(coords));
  zxv_export("gdk_event_get_root_coords", zxv_callback(root_coords));
  zxv_export("gdk_event_get_click_count", zxv_callback(click_count));
  zxv_export("gdk_event_get_keyval", zxv_callback(keyval));
  zxv_export("gdk_event_get_keycode", zxv_callback(keycode));
  zxv_export("gdk_event_get_scroll_direction", zxv_callback(scroll_direction));
  zxv_export("gdk_event_get_scroll_deltas", zxv_callback(scroll_deltas));
  zxv_export("gdk_event_get_window", zxv_callback(event_window));
  zxv_export("gdk_event_get_time", zxv_callback(event_time));
  zxv_export("gdk_event_get_state", zxv_callback(event_state));
  zxv_export("gdk_event_get_button", zxv_callback(event_button));
  zxv_export("gdk_event_is_scroll_stop_event", zxv_callback(scroll_stop));
  zxv_export("gdk_events_get_center", zxv_callback(center));
  zxv_export("gdk_events_get_distance", zxv_callback(distance));
  zxv_export("gdk_events_get_angle", zxv_callback(angle));
  zxv_export("GDK_NOTHING", zxv_number(-1));
  zxv_export("GDK_DELETE", zxv_number(0));
  zxv_export("GDK_DESTROY", zxv_number(1));
  zxv_export("GDK_EXPOSE", zxv_number(2));
  zxv_export("GDK_MOTION_NOTIFY", zxv_number(3));
  zxv_export("GDK_BUTTON_PRESS", zxv_number(4));
  zxv_export("GDK_2BUTTON_PRESS", zxv_number(5));
  zxv_export("GDK_DOUBLE_BUTTON_PRESS", zxv_number(5));
  zxv_export("GDK_3BUTTON_PRESS", zxv_number(6));
  zxv_export("GDK_TRIPLE_BUTTON_PRESS", zxv_number(6));
  zxv_export("GDK_BUTTON_RELEASE", zxv_number(7));
  zxv_export("GDK_KEY_PRESS", zxv_number(8));
  zxv_export("GDK_KEY_RELEASE", zxv_number(9));
  zxv_export("GDK_ENTER_NOTIFY", zxv_number(10));
  zxv_export("GDK_LEAVE_NOTIFY", zxv_number(11));
  zxv_export("GDK_FOCUS_CHANGE", zxv_number(12));
  zxv_export("GDK_CONFIGURE", zxv_number(13));
  zxv_export("GDK_MAP", zxv_number(14));
  zxv_export("GDK_UNMAP", zxv_number(15));
  zxv_export("GDK_PROPERTY_NOTIFY", zxv_number(16));
  zxv_export("GDK_SELECTION_CLEAR", zxv_number(17));
  zxv_export("GDK_SELECTION_REQUEST", zxv_number(18));
  zxv_export("GDK_SELECTION_NOTIFY", zxv_number(19));
  zxv_export("GDK_PROXIMITY_IN", zxv_number(20));
  zxv_export("GDK_PROXIMITY_OUT", zxv_number(21));
  zxv_export("GDK_DRAG_ENTER", zxv_number(22));
  zxv_export("GDK_DRAG_LEAVE", zxv_number(23));
  zxv_export("GDK_DRAG_MOTION", zxv_number(24));
  zxv_export("GDK_DRAG_STATUS", zxv_number(25));
  zxv_export("GDK_DROP_START", zxv_number(26));
  zxv_export("GDK_DROP_FINISHED", zxv_number(27));
  zxv_export("GDK_CLIENT_EVENT", zxv_number(28));
  zxv_export("GDK_VISIBILITY_NOTIFY", zxv_number(29));
  zxv_export("GDK_SCROLL", zxv_number(31));
  zxv_export("GDK_WINDOW_STATE", zxv_number(32));
  zxv_export("GDK_SETTING", zxv_number(33));
  zxv_export("GDK_OWNER_CHANGE", zxv_number(34));
  zxv_export("GDK_GRAB_BROKEN", zxv_number(35));
  zxv_export("GDK_DAMAGE", zxv_number(36));
  zxv_export("GDK_TOUCH_BEGIN", zxv_number(37));
  zxv_export("GDK_TOUCH_UPDATE", zxv_number(38));
  zxv_export("GDK_TOUCH_END", zxv_number(39));
  zxv_export("GDK_TOUCH_CANCEL", zxv_number(40));
  zxv_export("GDK_TOUCHPAD_SWIPE", zxv_number(41));
  zxv_export("GDK_TOUCHPAD_PINCH", zxv_number(42));
  zxv_export("GDK_PAD_BUTTON_PRESS", zxv_number(43));
  zxv_export("GDK_PAD_BUTTON_RELEASE", zxv_number(44));
  zxv_export("GDK_PAD_RING", zxv_number(45));
  zxv_export("GDK_PAD_STRIP", zxv_number(46));
  zxv_export("GDK_PAD_GROUP_MODE", zxv_number(47));
  zxv_export("GDK_SCROLL_UP", zxv_number(0));
  zxv_export("GDK_SCROLL_DOWN", zxv_number(1));
  zxv_export("GDK_SCROLL_LEFT", zxv_number(2));
  zxv_export("GDK_SCROLL_RIGHT", zxv_number(3));
  zxv_export("GDK_SCROLL_SMOOTH", zxv_number(4));
}
