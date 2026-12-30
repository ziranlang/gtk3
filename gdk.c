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

// GDK uses both historical X keysyms and Unicode-tagged key values. Case
// conversion of tagged characters can produce a historical keysym again.
typedef struct {
  unsigned first, last, stride, mapped;
} KeyRange;

#include "keymap.h"
#define translate(table, key, other)                                                   \
  key_lookup(table, sizeof(table) / sizeof(table[0]), key, other)

static unsigned key_lookup(const KeyRange *table, int count, unsigned key,
                           unsigned other) {
  int start = 0;
  while (start < count) {
    int mid = start + (count - start) / 2;
    const KeyRange *row = table + mid;
    if (key < row->first) {
      count = mid;
    } else if (key > row->last) {
      start = mid + 1;
    } else {
      unsigned offset = key - row->first;
      return offset % row->stride ? other : row->mapped + offset;
    }
  }
  return other;
}

static int tagged(unsigned key) {
  return (key >> 24) == 1;
}

static double to_unicode(double value) {
  unsigned key = (unsigned)value;
  return tagged(key) ? key & 0xffffff : translate(key_unicode, key, 0);
}

static double from_unicode(double value) {
  unsigned code = (unsigned)value;
  return translate(unicode_key, code, code | 0x1000000);
}

static double upper_key(double value) {
  unsigned key = (unsigned)value;
  return tagged(key) ? translate(unicode_upper, key, from_unicode(key & 0xffffff))
                     : translate(key_upper, key, key);
}

static double lower_key(double value) {
  unsigned key = (unsigned)value;
  return tagged(key) ? translate(unicode_lower, key, from_unicode(key & 0xffffff))
                     : translate(key_lower, key, key);
}

static Value key_case(double value) {
  return zx_props("lower", lower_key(value), "upper", upper_key(value));
}

static Value is_upper(double value) {
  return zx_bool(value != 0 && value == upper_key(value));
}

static Value is_lower(double value) {
  return zx_bool(value != 0 && value == lower_key(value));
}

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
