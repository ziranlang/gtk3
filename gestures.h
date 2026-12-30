// GTK 3.24.49 controller state on portable GDK event records. Reuse the view
// signal dispatcher and ZX values so no GObject or display is needed at runtime.
#include <math.h>

static Value controller_create(Value w, Value kind) {
  Value c = zx_props("widget", w, "gtkClass", kind, "phase", 2, "button", 1, "points",
                     zx_array(), "scale", 1);
  zx_set(c, "peers", zx_list(c));
  Value controllers = zx_get(w, "controllers");
  if (!zxv_is_array(controllers)) {
    controllers = zx_array();
    zx_set(w, "controllers", controllers);
  }
  zxv_append(controllers, c);
  return c;
}

static Value controller_field(Value c, Value key) {
  Value v = zx_get(c, key);
  return zx_equal(v, zxv_undefined()) ? zx_null() : v;
}

static double controller_num(Value c, Value key) {
  Value v = zx_get(c, key);
  return zxv_truth(v) ? zx_number(v) : 0;
}

static Value api_gesture_drag_new(Value w) {
  return controller_create(w, zx("GtkGestureDrag"));
}

static Value api_gesture_long_press_new(Value w) {
  return controller_create(w, zx("GtkGestureLongPress"));
}

static Value api_gesture_multi_press_new(Value w) {
  return controller_create(w, zx("GtkGestureMultiPress"));
}

static Value api_gesture_rotate_new(Value w) {
  return controller_create(w, zx("GtkGestureRotate"));
}

static Value api_gesture_stylus_new(Value w) {
  return controller_create(w, zx("GtkGestureStylus"));
}

static Value api_gesture_swipe_new(Value w) {
  return controller_create(w, zx("GtkGestureSwipe"));
}

static Value api_gesture_zoom_new(Value w) {
  return controller_create(w, zx("GtkGestureZoom"));
}

static Value api_event_controller_motion_new(Value w) {
  return controller_create(w, zx("GtkEventControllerMotion"));
}

static Value api_event_controller_key_new(Value w) {
  return controller_create(w, zx("GtkEventControllerKey"));
}

static Value api_event_controller_get_widget(Value c) {
  return controller_field(c, zx("widget"));
}

static double api_event_controller_get_propagation_phase(Value c) {
  return controller_num(c, zx("phase"));
}

static Value api_event_controller_key_get_im_context(Value c) {
  return controller_field(c, zx("im"));
}

static void api_event_controller_key_set_im_context(Value c, Value v) {
  zx_set(c, "im", v);
}

static double api_event_controller_scroll_get_flags(Value c) {
  return controller_num(c, zx("flags"));
}

static void api_event_controller_scroll_set_flags(Value c, double v) {
  zx_set(c, "flags", v);
}

static Value api_gesture_get_window(Value c) {
  return controller_field(c, zx("window"));
}

static void api_gesture_set_window(Value c, Value v) {
  zx_set(c, "window", v);
}

static Value api_gesture_get_device(Value c) {
  return controller_field(c, zx("device"));
}

static Value api_gesture_get_last_updated_sequence(Value c) {
  return controller_field(c, zx("last"));
}

static Value api_gesture_single_get_current_sequence(Value c) {
  return controller_field(c, zx("current"));
}

static double api_gesture_single_get_current_button(Value c) {
  return controller_num(c, zx("pressed"));
}

static double api_gesture_single_get_button(Value c) {
  return controller_num(c, zx("button"));
}

static void api_gesture_single_set_button(Value c, double v) {
  zx_set(c, "button", v);
}

static double api_gesture_single_get_touch_only(Value c) {
  return controller_num(c, zx("touchOnly"));
}

static void api_gesture_single_set_touch_only(Value c, double v) {
  zx_set(c, "touchOnly", v != 0);
}

static double api_gesture_single_get_exclusive(Value c) {
  return controller_num(c, zx("exclusive"));
}

static void api_gesture_single_set_exclusive(Value c, double v) {
  zx_set(c, "exclusive", v != 0);
}

static double api_gesture_pan_get_orientation(Value c) {
  return controller_num(c, zx("orientation"));
}

static void api_gesture_pan_set_orientation(Value c, double v) {
  zx_set(c, "orientation", v);
}

static double api_gesture_zoom_get_scale_delta(Value c) {
  return controller_num(c, zx("scale"));
}

static double api_gesture_rotate_get_angle_delta(Value c) {
  return controller_num(c, zx("angle"));
}

static Value api_gesture_pan_new(Value w, double orientation) {
  Value c = controller_create(w, zx("GtkGesturePan"));
  api_gesture_pan_set_orientation(c, orientation);
  return c;
}

static Value api_event_controller_scroll_new(Value w, double flags) {
  Value c = controller_create(w, zx("GtkEventControllerScroll"));
  api_event_controller_scroll_set_flags(c, flags);
  return c;
}

static Value api_pad_controller_new(Value w, Value group, Value pad) {
  Value c = controller_create(w, zx("GtkPadController"));
  zx_set(c, "phase", 1);
  zx_set(c, "actions", group);
  zx_set(c, "pad", pad);
  zx_set(c, "entries", zx_array());
  return c;
}

static void api_pad_controller_set_action(Value c, double type, double index,
                                          double mode, Value label, Value action) {
  zxv_append(zx_get(c, "entries"), zx_props("type", type, "index", index, "mode", mode,
                                            "label", label, "action_name", action));
}

static void api_pad_controller_set_action_entries(Value c, Value entries) {
  for (int i = 0; i < zxv_length(entries); i++) {
    Value a = zx_get(entries, i);
    api_pad_controller_set_action(
        c, zx_number(zx_get(a, "type")), zx_number(zx_get(a, "index")),
        zx_number(zx_get(a, "mode")), zx_get(a, "label"), zx_get(a, "action_name"));
  }
}

static Value gesture_rect(Value area) {
  return zxv_truth(area)
             ? zx_props("x", zx_get(area, "x"), "y", zx_get(area, "y"), "width",
                        zx_get(area, "width"), "height", zx_get(area, "height"))
             : zx_null();
}

static Value api_gesture_multi_press_get_area(Value c) {
  return gesture_rect(zx_get(c, "area"));
}

static void api_gesture_multi_press_set_area(Value c, Value area) {
  zx_set(c, "area", gesture_rect(area));
}

static Value api_gesture_get_group(Value c) {
  Value a = zx_get(c, "peers");
  return zxv_range(a, 0, zxv_length(a));
}

static double api_gesture_is_grouped_with(Value c, Value other) {
  return zx_equal(zx_get(c, "peers"), zx_get(other, "peers"));
}

static void api_gesture_ungroup(Value c) {
  Value a = zx_get(c, "peers");
  zxv_splice(a, zxv_index(a, c, 0), 1, zxv_undefined());
  zx_set(c, "peers", zx_list(c));
}

static void api_gesture_group(Value c, Value other) {
  if (api_gesture_is_grouped_with(c, other) ||
      !zx_equal(zx_get(c, "widget"), zx_get(other, "widget"))) {
    return;
  }
  api_gesture_ungroup(other);
  Value a = zx_get(c, "peers");
  zxv_splice(a, zxv_index(a, c, 0), 0, zx_list(other));
  zx_set(other, "peers", a);
}

static Value gesture_contact(Value c, Value seq) {
  Value a = zx_get(c, "points");
  for (int i = 0; i < zxv_length(a); i++) {
    Value p = zx_get(a, i);
    if (zx_equal(zx_get(p, "id"), seq)) {
      return p;
    }
  }
  return zx_null();
}

static int gesture_live(Value p) {
  return zxv_truth(p) && !zx_equal(zx_get(p, "state"), 2) &&
         !zxv_truth(zx_get(p, "ended"));
}

static Value api_gesture_get_sequences(Value c) {
  Value ids = zx_array(), a = zx_get(c, "points");
  for (int i = 0; i < zxv_length(a); i++) {
    Value p = zx_get(a, i);
    if (gesture_live(p)) {
      zxv_append(ids, zx_get(p, "id"));
    }
  }
  return ids;
}

static double api_gesture_get_sequence_state(Value c, Value seq) {
  Value p = gesture_contact(c, seq);
  return zxv_truth(p) ? zx_number(zx_get(p, "state")) : 0;
}

static double api_gesture_handles_sequence(Value c, Value seq) {
  return gesture_live(gesture_contact(c, seq));
}

static double api_gesture_is_active(Value c) {
  return zxv_length(api_gesture_get_sequences(c)) > 0;
}

static double api_gesture_is_recognized(Value c) {
  return zxv_truth(zx_get(c, "recognized"));
}

static void gesture_signal(Value c, Value name, Value seq) {
  dispatch(c, name, 1, seq, zx_null(), zx_null());
}

static double api_gesture_set_sequence_state(Value c, Value seq, double state) {
  Value p = gesture_contact(c, seq);
  if (!zxv_truth(p) || state <= api_gesture_get_sequence_state(c, seq) || state > 2) {
    return 0;
  }
  zx_set(p, "state", state);
  dispatch(c, zx("sequence-state-changed"), 2, seq, zx(state), zx_null());
  if (state == 2 && api_gesture_is_recognized(c)) {
    zx_set(c, "recognized", 0);
    gesture_signal(c, zx("end"), seq);
  }
  return 1;
}

static double api_gesture_set_state(Value c, double state) {
  Value ids = api_gesture_get_sequences(c);
  int changed = 0;
  for (int i = 0; i < zxv_length(ids); i++) {
    changed |= (int)api_gesture_set_sequence_state(c, zx_get(ids, i), state);
  }
  return changed;
}

static Value api_gesture_get_last_event(Value c, Value seq) {
  Value p = gesture_contact(c, seq);
  return zxv_truth(p) ? zx_get(p, "event") : zx_null();
}

static Value gesture_xy(double x, double y) {
  return zx_props("x", x, "y", y);
}

static Value api_gesture_get_point(Value c, Value seq) {
  Value e = api_gesture_get_last_event(c, seq);
  return zxv_truth(e) ? gesture_xy(zx_number(zx_get(e, "x")), zx_number(zx_get(e, "y")))
                      : zx_null();
}

static Value api_gesture_get_bounding_box(Value c) {
  Value ids = api_gesture_get_sequences(c);
  int l = 0, r = 0, t = 0, b = 0;
  if (!zxv_length(ids)) {
    return zx_null();
  }
  for (int i = 0; i < zxv_length(ids); i++) {
    Value e = api_gesture_get_last_event(c, zx_get(ids, i));
    int x = zx_number(zx_get(e, "x")), y = zx_number(zx_get(e, "y"));
    if (!i || x < l) {
      l = x;
    }
    if (!i || x > r) {
      r = x;
    }
    if (!i || y < t) {
      t = y;
    }
    if (!i || y > b) {
      b = y;
    }
  }
  return zx_props("x", l, "y", t, "width", r - l, "height", b - t);
}

static Value api_gesture_get_bounding_box_center(Value c) {
  Value r = api_gesture_get_bounding_box(c);
  return zxv_truth(r)
             ? gesture_xy(zx_number(zx_get(r, "x")) + zx_number(zx_get(r, "width")) / 2,
                          zx_number(zx_get(r, "y")) +
                              zx_number(zx_get(r, "height")) / 2)
             : zx_null();
}

static Value api_gesture_drag_get_start_point(Value c) {
  return api_gesture_is_active(c)
             ? gesture_xy(zx_number(zx_get(c, "sx")), zx_number(zx_get(c, "sy")))
             : zx_null();
}

static Value api_gesture_drag_get_offset(Value c) {
  Value e = api_gesture_get_last_event(c, api_gesture_single_get_current_sequence(c));
  return api_gesture_is_active(c) && zxv_truth(e)
             ? gesture_xy(zx_number(zx_get(e, "x")) - zx_number(zx_get(c, "sx")),
                          zx_number(zx_get(e, "y")) - zx_number(zx_get(c, "sy")))
             : zx_null();
}

static Value api_gesture_swipe_get_velocity(Value c) {
  Value a = zx_get(c, "history");
  if (!api_gesture_is_recognized(c) || !zxv_truth(a) || !zxv_length(a)) {
    return zx_null();
  }
  Value first = zx_get(a, 0), last = zx_get(a, zxv_length(a) - 1);
  double dt = zx_number(zx_get(last, "time")) - zx_number(zx_get(first, "time"));
  double rate = dt ? 1000 / dt : 0;
  return zx_props("velocity_x",
                  (zx_number(zx_get(last, "x")) - zx_number(zx_get(first, "x"))) * rate,
                  "velocity_y",
                  (zx_number(zx_get(last, "y")) - zx_number(zx_get(first, "y"))) *
                      rate);
}

static Value api_gesture_stylus_get_axis(Value c, double axis) {
  Value e = zx_get(c, "stylus");
  if (!zxv_truth(e)) {
    return zx_null();
  }
  if (axis == 1 || axis == 2) {
    return axis == 1 ? zx_get(e, "x") : zx_get(e, "y");
  }
  Value axes = zx_get(e, "axes");
  return zxv_truth(axes) ? controller_field(axes, zx(axis)) : zx_null();
}

static Value api_gesture_stylus_get_axes(Value c, Value axes) {
  if (!zxv_truth(zx_get(c, "stylus"))) {
    return zx_null();
  }
  Value result = zx_array();
  for (int i = 0; i < zxv_length(axes); i++) {
    double axis = zx_number(zx_get(axes, i));
    if (!axis) {
      break;
    }
    Value v = api_gesture_stylus_get_axis(c, axis);
    zxv_append(result, zxv_truth(v) ? v : zx(0));
  }
  return result;
}

static Value api_gesture_stylus_get_device_tool(Value c) {
  Value e = zx_get(c, "stylus");
  return zxv_truth(e) ? controller_field(e, zx("device_tool")) : zx_null();
}

static void api_event_controller_reset(Value c) {
  Value points = zx_get(c, "points");
  zx_set(c, "points", zx_array());
  for (int i = 0; i < zxv_length(points); i++) {
    gesture_signal(c, zx("cancel"), zx_get(zx_get(points, i), "id"));
  }
  zx_set(c, "pressed", 0);
  zx_set(c, "recognized", 0);
  zx_set(c, "device", zx_null());
  zx_set(c, "current", zx_null());
  zx_set(c, "last", zx_null());
  zx_set(c, "count", 0);
  zx_set(c, "scale", 1);
  zx_set(c, "angle", 0);
  zx_set(c, "keys", zx_array());
  zx_set(c, "scrolling", 0);
}

static void api_event_controller_set_propagation_phase(Value c, double phase) {
  zx_set(c, "phase", phase);
  if (!phase) {
    api_event_controller_reset(c);
  }
}

static double api_event_controller_key_get_group(Value c) {
  Value e = zx_get(c, "keyEvent");
  return zxv_truth(e) ? controller_num(e, zx("group")) : 0;
}

static int controller_key(Value c, Value e) {
  int press = zx_equal(zx_get(e, "type"), 8);
  Value k = zx_get(e, "keyval"), code = zx_get(e, "hardware_keycode"),
        state = zx_get(e, "state"), keys = zx_get(c, "keys");
  if (!zxv_truth(keys)) {
    keys = zx_array();
    zx_set(c, "keys", keys);
  }
  Value prev = zx_get(c, "keyEvent");
  zx_set(c, "keyEvent", e);
  int handled = 0;
  Value im = zx_get(c, "im");
  if (zxv_truth(im) && zxv_truth(zx_get(im, "filter_keypress")) &&
      zxv_truth(zx_call(zx_get(im, "filter_keypress"), e))) {
    emit_signal(c, zx("im-update"));
    handled = 1;
  } else if (!press) {
    dispatch(c, zx("key-released"), 3, k, code, state);
    int i = zxv_index(keys, k, 0);
    if (i >= 0) {
      zxv_splice(keys, i, 1, zxv_undefined());
      handled = 1;
    }
  } else {
    Value list = zx_get(c, "handlers");
    if (zxv_truth(list)) {
      Value a = zxv_range(list, 0, zxv_length(list));
      for (int after = 0; after < 2 && !handled; after++) {
        for (int i = 0; i < zxv_length(a) && !handled; i++) {
          Value h = zx_get(a, i), cb = zx_get(h, "callback");
          if (zxv_truth(cb) && !zxv_truth(zx_get(h, "blocked")) &&
              zx_equal(zx_get(h, "name"), "key-pressed") &&
              zx_number(zx_get(h, "after")) == after) {
            handled = zxv_truth(zx_call(cb, c, k, code, state, zx_get(h, "data")));
          }
        }
      }
    }
    if (handled && zxv_index(keys, k, 0) < 0) {
      zxv_append(keys, k);
    }
  }
  zx_set(c, "keyEvent", prev);
  return handled;
}

static double api_event_controller_key_forward(Value c, Value w) {
  Value e = zx_get(c, "keyEvent"), a = zx_get(w, "controllers");
  if (!zxv_truth(e) || !zxv_truth(a)) {
    return 0;
  }
  for (int i = zxv_length(a) - 1; i >= 0; i--) {
    Value dest = zx_get(a, i);
    if (zx_equal(zx_get(dest, "gtkClass"), "GtkEventControllerKey") &&
        !zxv_truth(zx_get(dest, "keyEvent")) &&
        api_event_controller_get_propagation_phase(dest) && controller_key(dest, e)) {
      return 1;
    }
  }
  return 0;
}

static int controller_pad(Value c, Value e, int type) {
  Value pad = zx_get(c, "pad");
  if ((type != 43 && type != 45 && type != 46) ||
      (zxv_truth(pad) && !zx_equal(pad, zx_get(e, "source_device")))) {
    return 0;
  }
  Value a = zx_get(c, "entries"), best = zx_null();
  int score = 0;
  for (int i = 0; i < zxv_length(a); i++) {
    Value entry = zx_get(a, i), index = zx_get(entry, "index"),
          mode = zx_get(entry, "mode");
    if (!zx_equal(zx_get(entry, "type"), type == 43 ? 0 : type - 44)) {
      continue;
    }
    int rank = 1;
    if (zx_equal(index, type == 43 ? zx_get(e, "button") : zx_get(e, "index"))) {
      rank += 2;
    } else if (!zx_equal(index, -1)) {
      continue;
    }
    if (zx_equal(mode, zx_get(e, "mode"))) {
      rank++;
    } else if (!zx_equal(mode, -1)) {
      continue;
    }
    if (rank >= score) {
      best = entry;
      score = rank;
    }
  }
  if (!score) {
    return 0;
  }
  Value group = zx_get(c, "actions"), action = zx_get(best, "action_name"),
        arg = type == 43 ? zx_null() : zx_get(e, "value");
  Value fn = zx_get(group, action);
  if (zxv_truth(fn)) {
    zx_call(fn, arg);
  } else {
    dispatch(group, zx("activate"), 2, action, arg, zx_null());
  }
  return 1;
}

static int controller_scroll(Value c, Value e) {
  int flags = api_event_controller_scroll_get_flags(c),
      d = controller_num(e, zx("direction"));
  double x = d == 4 ? controller_num(e, zx("delta_x")) : (d == 3) - (d == 2),
         y = d == 4 ? controller_num(e, zx("delta_y")) : (d == 1) - (d == 0);
  if (!(flags & 1)) {
    y = 0;
  }
  if (!(flags & 2)) {
    x = 0;
  }
  if (!x && !y && !zxv_truth(zx_get(e, "is_stop"))) {
    return 0;
  }
  if (d == 4 && !zxv_truth(zx_get(c, "scrolling"))) {
    zx_set(c, "scrolling", 1);
    zx_set(c, "scrollTime", controller_num(e, zx("time")));
    zx_set(c, "totalX", 0);
    zx_set(c, "totalY", 0);
    emit_signal(c, zx("scroll-begin"));
  }
  if (d == 4 && (flags & 4)) {
    x += controller_num(c, zx("fracX"));
    y += controller_num(c, zx("fracY"));
    zx_set(c, "fracX", x - (int)x);
    zx_set(c, "fracY", y - (int)y);
    x = (int)x;
    y = (int)y;
  }
  if (x || y) {
    dispatch(c, zx("scroll"), 2, zx(x), zx(y), zx_null());
    zx_set(c, "totalX", controller_num(c, zx("totalX")) + x);
    zx_set(c, "totalY", controller_num(c, zx("totalY")) + y);
  }
  if (zxv_truth(zx_get(e, "is_stop")) && zxv_truth(zx_get(c, "scrolling"))) {
    zx_set(c, "scrolling", 0);
    emit_signal(c, zx("scroll-end"));
    if (flags & 8) {
      double dt = controller_num(e, zx("time")) - controller_num(c, zx("scrollTime")),
             f = dt > 0 ? 1000 / dt : 0;
      dispatch(c, zx("decelerate"), 2, zx(controller_num(c, zx("totalX")) * f),
               zx(controller_num(c, zx("totalY")) * f), zx_null());
    }
  }
  return 1;
}

static void gesture_pair(Value c, int begin, int zoom) {
  Value ids = api_gesture_get_sequences(c);
  Value a = api_gesture_get_last_event(c, zx_get(ids, 0)),
        b = api_gesture_get_last_event(c, zx_get(ids, 1));
  double dx = controller_num(b, zx("x")) - controller_num(a, zx("x")),
         dy = controller_num(b, zx("y")) - controller_num(a, zx("y")),
         distance = sqrt(dx * dx + dy * dy), angle = atan2(dy, dx);
  if (angle <= 0) {
    angle += 6.283185307179586;
  }
  if (begin) {
    zx_set(c, "distance", distance);
    zx_set(c, "initial", angle);
    zx_set(c, "angle", 0);
    zx_set(c, "scale", 1);
  } else if (zoom) {
    double initial = controller_num(c, zx("distance"));
    if (initial) {
      zx_set(c, "scale", distance / initial);
      gesture_signal(c, zx("scale-changed"), zx(distance / initial));
    }
  } else {
    double delta = angle - controller_num(c, zx("initial"));
    zx_set(c, "angle", delta);
    dispatch(c, zx("angle-changed"), 2, zx(angle), zx(delta), zx_null());
  }
}

static void gesture_single_event(Value c, Value kind, Value e, int begin, int end) {
  double x = controller_num(e, zx("x")), y = controller_num(e, zx("y")),
         time = controller_num(e, zx("time"));
  double dx = x - controller_num(c, zx("sx")), dy = y - controller_num(c, zx("sy"));
  if (begin) {
    zx_set(c, "sx", x);
    zx_set(c, "sy", y);
    zx_set(c, "startTime", time);
    zx_set(c, "fired", 0);
    zx_set(c, "history", zx_array());
  }
  if (zx_equal(kind, "GtkGestureDrag") || zx_equal(kind, "GtkGesturePan")) {
    dispatch(c,
             begin ? zx("drag-begin")
             : end ? zx("drag-end")
                   : zx("drag-update"),
             2, zx(begin ? x : dx), zx(begin ? y : dy), zx_null());
    if (!begin && !end && zx_equal(kind, "GtkGesturePan")) {
      int vertical = api_gesture_pan_get_orientation(c);
      double d = vertical ? dy : dx, other = vertical ? dx : dy;
      if (fabs(other) > 2 * fabs(d)) {
        api_gesture_set_state(c, 2);
      } else if (fabs(d) > 2 * fabs(other)) {
        dispatch(c, zx("pan"), 2, zx((vertical ? 2 : 0) + (d > 0)), zx(fabs(d)),
                 zx_null());
      }
    }
  } else if (zx_equal(kind, "GtkGestureSwipe")) {
    Value h = zx_get(c, "history");
    zxv_append(h, zx_props("time", time, "x", x, "y", y));
    while (zxv_length(h) > 2 && time - controller_num(zx_get(h, 1), zx("time")) > 150) {
      zxv_splice(h, 0, 1, zxv_undefined());
    }
    if (end) {
      Value v = api_gesture_swipe_get_velocity(c);
      if (zxv_truth(v)) {
        dispatch(c, zx("swipe"), 2, zx_get(v, "velocity_x"), zx_get(v, "velocity_y"),
                 zx_null());
      }
    }
  } else if (zx_equal(kind, "GtkGestureMultiPress")) {
    Value r = zx_get(c, "area");
    double l = zxv_truth(r) ? controller_num(r, zx("x")) : 0,
           t = zxv_truth(r) ? controller_num(r, zx("y")) : 0;
    int outside =
        zxv_truth(r) && (x < l || y < t || x >= l + controller_num(r, zx("width")) ||
                         y >= t + controller_num(r, zx("height")));
    int count = controller_num(c, zx("count"));
    if (!end && count &&
        (outside || fabs(dx) > 5 || fabs(dy) > 5 ||
         (begin && time - controller_num(c, zx("previous")) > 250))) {
      emit_signal(c, zx("stopped"));
      count = 0;
      zx_set(c, "count", 0);
    }
    if (begin) {
      zx_set(c, "previous", time);
      zx_set(c, "count", ++count);
      zx_set(c, "releaseCount", count);
      dispatch(c, zx("pressed"), 3, zx(count), zx(x), zx(y));
    } else if (end) {
      dispatch(c, zx("released"), 3, zx_get(c, "releaseCount"), zx(x), zx(y));
    }
  } else if (zx_equal(kind, "GtkGestureLongPress") && !zxv_truth(zx_get(c, "fired"))) {
    if (!begin && (fabs(dx) > 8 || fabs(dy) > 8)) {
      zx_set(c, "fired", 1);
      emit_signal(c, zx("cancelled"));
    } else if (time - controller_num(c, zx("startTime")) >= 500) {
      zx_set(c, "fired", 1);
      dispatch(c, zx("pressed"), 2, zx(x), zx(y), zx_null());
    } else if (end) {
      emit_signal(c, zx("cancelled"));
    }
  }
}

static double api_event_controller_handle_event(Value c, Value e) {
  int type = controller_num(e, zx("type"));
  Value kind = zx_get(c, "gtkClass");
  if (zx_equal(kind, "GtkEventControllerKey")) {
    return (type == 8 || type == 9) ? controller_key(c, e) : 0;
  }
  if (zx_equal(kind, "GtkEventControllerScroll")) {
    return type == 31 ? controller_scroll(c, e) : 0;
  }
  if (zx_equal(kind, "GtkPadController")) {
    return controller_pad(c, e, type);
  }
  if (zx_equal(kind, "GtkEventControllerMotion")) {
    if (type == 3 || type == 10) {
      dispatch(c, type == 3 ? zx("motion") : zx("enter"), 2, zx_get(e, "x"),
               zx_get(e, "y"), zx_null());
    } else if (type == 11) {
      emit_signal(c, zx("leave"));
    }
    return 0;
  }
  if (zx_equal(kind, "GtkGestureStylus")) {
    if ((type != 3 && type != 4 && type != 7) || !zxv_truth(zx_get(e, "device_tool"))) {
      return 0;
    }
    zx_set(c, "stylus", e);
    Value name = type == 4                                     ? zx("down")
                 : type == 7                                   ? zx("up")
                 : ((int)controller_num(e, zx("state")) & 256) ? zx("motion")
                                                               : zx("proximity");
    dispatch(c, name, 2, zx_get(e, "x"), zx_get(e, "y"), zx_null());
    zx_set(c, "stylus", zx_null());
    return 1;
  }
  int touch = type >= 37 && type <= 40, begin = type == 4 || type == 37,
      end = type == 7 || type == 39 || type == 40,
      zoom = zx_equal(kind, "GtkGestureZoom"),
      pair = zoom || zx_equal(kind, "GtkGestureRotate");
  // A touchpad pinch reports one logical sequence with a scale relative to
  // its beginning and incremental angle deltas, unlike touchscreen contacts.
  int pinch = type == 42 && pair && controller_num(e, zx("n_fingers")) == 2;
  int phase = controller_num(e, zx("phase"));
  if (pinch) {
    begin = phase == 0;
    end = phase == 2 || phase == 3;
  }
  if (!touch && type != 3 && !begin && !end && !pinch) {
    return 0;
  }
  Value seq = touch ? zx_get(e, "sequence") : zx_null(), points = zx_get(c, "points"),
        p = gesture_contact(c, seq), device = controller_field(e, zx("device"));
  if (zxv_length(points) && !zx_equal(device, zx_get(c, "device"))) {
    return 0;
  }
  if (!pair) {
    int button = touch       ? 1
                 : type == 3 ? api_gesture_single_get_current_button(c)
                             : controller_num(e, zx("button"));
    int wanted = api_gesture_single_get_button(c);
    if ((!touch && api_gesture_single_get_touch_only(c)) ||
        (touch && api_gesture_single_get_exclusive(c) &&
         !zxv_truth(zx_get(e, "emulating_pointer"))) ||
        (wanted && button != wanted)) {
      return 0;
    }
    if (begin && !zxv_length(points)) {
      zx_set(c, "pressed", button);
      zx_set(c, "current", seq);
    }
  }
  if (begin && !zxv_truth(p)) {
    p = zx_props("id", seq, "state", 0);
    zxv_append(points, p);
    zx_set(c, "device", device);
  }
  if (!zxv_truth(p)) {
    return 0;
  }
  zx_set(p, "event", e);
  zx_set(c, "last", seq);
  int active = api_gesture_is_recognized(c);
  int n = zxv_length(api_gesture_get_sequences(c));
  if (type == 40 || (pinch && phase == 3)) {
    gesture_signal(c, zx("cancel"), seq);
  } else if (active && end) {
    if (!pair) {
      gesture_single_event(c, kind, e, 0, 1);
    }
    gesture_signal(c, zx("end"), seq);
  } else if (!end && n == (pair && !pinch ? 2 : 1) && gesture_live(p)) {
    zx_set(c, "recognized", 1);
    if (pinch) {
      if (zoom) {
        double scale = begin ? 1 : controller_num(e, zx("scale"));
        zx_set(c, "scale", scale);
        if (!begin) {
          gesture_signal(c, zx("scale-changed"), zx(scale));
        }
      } else {
        double angle = begin ? 0
                             : controller_num(c, zx("angle")) +
                                   controller_num(e, zx("angle_delta"));
        zx_set(c, "angle", angle);
        if (!begin) {
          dispatch(c, zx("angle-changed"), 2, zx(angle), zx(angle), zx_null());
        }
      }
    } else if (pair) {
      gesture_pair(c, !active, zoom);
    } else {
      gesture_single_event(c, kind, e, !active, 0);
    }
    gesture_signal(c, active ? zx("update") : zx("begin"), seq);
  } else if (active && !end) {
    zx_set(c, "recognized", 0);
    gesture_signal(c, zx("end"), seq);
  }
  if (end) {
    zx_set(c, "recognized", 0);
    int i = zxv_index(points, p, 0);
    if (i >= 0) {
      zxv_splice(points, i, 1, zxv_undefined());
    }
    if (!zxv_length(points)) {
      zx_set(c, "device", zx_null());
      zx_set(c, "pressed", 0);
      zx_set(c, "current", zx_null());
    }
    zx_set(c, "scale", 1);
    zx_set(c, "angle", 0);
    return 0;
  }
  return api_gesture_is_recognized(c) && api_gesture_get_sequence_state(c, seq) == 1;
}
