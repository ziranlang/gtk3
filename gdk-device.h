// Independent ZX implementation of GTK 3.24.49 input records. Semantics from
// gdkdevice.c and gdkseatdefault.c (LGPL-2.1-or-later). No host GDK dependency.
// A display's devices array describes a master pair, attached slaves and
// floating devices. Keep mutable mappings separate for each opened display.
static Value gd_device_seat(Value display) {
  if (!zxv_truth(display)) {
    return zx_null();
  }
  Value seat = zx_get(display, "seat");
  if (zxv_truth(seat)) {
    return seat;
  }
  Value devices = zx_get(display, "devices");
  if (!zxv_is_array(devices) || !zxv_length(devices)) {
    return zx_null();
  }
  Value slaves = zx_array(), floating = zx_array(), masters = zx_array();
  seat = zx_props("display", display, "slaves", slaves, "pointer", zx_null(),
                  "keyboard", zx_null());
  Value manager = zx_props("display", display, "seat", seat, "floating", floating,
                           "masters", masters);
  zx_set(seat, "manager", manager);
  for (int i = 0; i < zxv_length(devices); i++) {
    Value descriptor = zx_get(devices, i), device = gd_copy(descriptor);
    int type = gd_number(device, zx("device_type")),
        keyboard = gd_number(device, zx("source")) == 4;
    zx_set(device, "display", display);
    zx_set(device, "seat", type == 2 ? zx_null() : seat);
    zx_set(device, "keys",
           zxv_truth(zx_get(descriptor, "keys")) ? gd_copy(zx_get(descriptor, "keys"))
                                                 : zx_object());
    Value uses = zx_get(descriptor, "uses"), history = zx_get(descriptor, "history");
    zx_set(device, "uses", zxv_is_array(uses) ? gd_list(uses) : zx_array());
    if (!zxv_is_array(zx_get(device, "labels"))) {
      zx_set(device, "labels", zx_array());
    }
    zx_set(device, "history", zxv_is_array(history) ? gd_list(history) : zx_array());
    if (type == 0) {
      zx_set(seat, keyboard ? "keyboard" : "pointer", device);
      zxv_append(masters, device);
    } else {
      zxv_append(type == 1 ? slaves : floating, device);
    }
  }
  Value p = zx_get(seat, "pointer"), k = zx_get(seat, "keyboard");
  if (zxv_truth(p)) {
    zx_set(p, "associated", k);
  }
  if (zxv_truth(k)) {
    zx_set(k, "associated", p);
  }
  for (int i = 0; i < zxv_length(slaves); i++) {
    Value d = zx_get(slaves, i);
    zx_set(d, "associated", gd_number(d, zx("source")) == 4 ? k : p);
  }
  zx_set(display, "seat", seat);
  return seat;
}

static Value gd_input_optional(Value obj, Value field) {
  Value v = zx_get(obj, field);
  return zxv_truth(v) ? v : zx_null();
}

static Value gd_input_display_get_default_seat(Value display) {
  return gd_device_seat(display);
}

static Value gd_input_display_list_seats(Value display) {
  Value seat = gd_device_seat(display);
  return zxv_truth(seat) ? zx_list(seat) : zx_array();
}

static Value gd_input_display_get_device_manager(Value display) {
  Value seat = gd_device_seat(display);
  return zxv_truth(seat) ? zx_get(seat, "manager") : zx_null();
}

static Value gd_input_device_manager_get_client_pointer(Value manager) {
  return zx_get(zx_get(manager, "seat"), "pointer");
}

static Value gd_input_device_manager_list_devices(Value manager, double type) {
  Value seat = zx_get(manager, "seat");
  if (type != 0 && type != 1 && type != 2) {
    return zx_array();
  }
  if (type == 0) {
    return gd_list(zx_get(manager, "masters"));
  }
  Value list = type == 1 ? zx_get(seat, "slaves") : zx_get(manager, "floating");
  return zxv_range(list, 0, zxv_length(list));
}

static int gd_input_cap(Value device) {
  int source = zx_number(zx_get(device, "source"));
  if (source == 4) {
    return 8;
  }
  if (source == 5) {
    return 2;
  }
  // GdkSeatDefault in 3.24.49 groups every other source as pointer.
  return 1;
}

static Value gd_input_display_list_devices(Value display) {
  Value seat = gd_device_seat(display);
  if (!zxv_truth(seat)) {
    return zx_array();
  }
  Value out = zxv_truth(zx_get(seat, "pointer")) ? zx_list(zx_get(seat, "pointer"))
                                                 : zx_array(),
        slaves = zx_get(seat, "slaves");
  for (int i = 0; i < zxv_length(slaves); i++) {
    Value d = zx_get(slaves, i);
    if (gd_input_cap(d) & 7) {
      zxv_append(out, d);
    }
  }
  return out;
}

static double gd_input_seat_get_capabilities(Value seat) {
  int mask = 0;
  Value list = zx_get(seat, "slaves");
  for (int i = 0; i < zxv_length(list); i++) {
    mask |= gd_input_cap(zx_get(list, i));
  }
  return mask;
}

static Value gd_input_seat_get_slaves(Value seat, double capabilities) {
  Value out = zx_array(), list = zx_get(seat, "slaves");
  for (int i = 0; i < zxv_length(list); i++) {
    Value d = zx_get(list, i);
    if (gd_input_cap(d) & (int)capabilities) {
      zxv_append(out, d);
    }
  }
  return out;
}

static Value gd_input_device_list_slave_devices(Value device) {
  Value seat = zx_get(device, "seat");
  if (!zxv_truth(seat)) {
    return zx_array();
  }
  Value out = zx_array(), list = zx_get(seat, "slaves");
  for (int i = 0; i < zxv_length(list); i++) {
    Value d = zx_get(list, i);
    if (zx_equal(zx_get(d, "associated"), device)) {
      zxv_append(out, d);
    }
  }
  return out;
}

static Value gd_input_device_set_mode(Value device, double mode) {
  if (mode == 0 && zx_number(zx_get(device, "device_type")) == 0) {
    return zx_bool(0);
  }
  zx_set(device, "mode", mode);
  return zx_bool(1);
}

static Value gd_input_device_get_key(Value device, double index) {
  Value key = zx_get(zx_get(device, "keys"), index);
  if (!zxv_truth(key)) {
    return zx_null();
  }
  return zx_props("keyval", zx_get(key, "keyval"), "modifiers",
                  zx_get(key, "modifiers"));
}

static void gd_input_device_set_key(Value device, double index, double keyval,
                                    double modifiers) {
  if (index >= 0 && index < zx_number(zx_get(device, "n_keys"))) {
    zx_set(zx_get(device, "keys"), index,
           keyval || modifiers ? zx_props("keyval", keyval, "modifiers", modifiers)
                               : zx_null());
  }
}

static double gd_input_device_get_n_axes(Value device) {
  return zxv_length(zx_get(device, "labels"));
}

static Value gd_input_device_list_axes(Value device) {
  return zxv_range(zx_get(device, "labels"), 0, gd_input_device_get_n_axes(device));
}

static double gd_input_device_get_axis_use(Value device, double index) {
  return index >= 0 && index < gd_input_device_get_n_axes(device)
             ? zx_number(zx_get(zx_get(device, "uses"), index))
             : 0;
}

static void gd_input_device_set_axis_use(Value device, double index, double use) {
  if (index >= 0 && index < gd_input_device_get_n_axes(device)) {
    zx_set(zx_get(device, "uses"), index, use);
  }
}

static Value gd_input_axis(Value fields, Value axes, Value match) {
  int i = zxv_index(fields, match, 0);
  return i >= 0 && i < zxv_length(axes) ? zx_get(axes, i) : zx_null();
}

static Value gd_input_device_get_axis(Value device, Value axes, double use) {
  return gd_input_axis(zx_get(device, "uses"), axes, zx(use));
}

static Value gd_input_device_get_axis_value(Value device, Value axes, Value label) {
  return gd_input_axis(zx_get(device, "labels"), axes, label);
}

// Pads expose mode counts by group and a group index per button/ring/strip.
static double gd_input_device_pad_get_n_groups(Value pad) {
  return zxv_length(zx_get(pad, "groups"));
}

static double gd_input_device_pad_get_group_n_modes(Value pad, double group) {
  return group >= 0 && group < gd_input_device_pad_get_n_groups(pad)
             ? zx_number(zx_get(zx_get(pad, "groups"), group))
             : -1;
}

static double gd_input_device_pad_get_n_features(Value pad, double feature) {
  return zxv_length(zx_get(zx_get(pad, "features"), feature));
}

static double gd_input_device_pad_get_feature_group(Value pad, double feature,
                                                    double index) {
  return index >= 0 && index < gd_input_device_pad_get_n_features(pad, feature)
             ? zx_number(zx_get(zx_get(zx_get(pad, "features"), feature), index))
             : -1;
}

static Value gd_input_device_get_position_double(Value device) {
  return zx_props("screen", zx_get(zx_get(device, "display"), "screen"), "x",
                  zx_get(device, "x"), "y", zx_get(device, "y"));
}

static Value gd_input_round(Value pos) {
  if (!zxv_truth(pos)) {
    return zx_null();
  }
  zx_set(pos, "x", round(zx_number(zx_get(pos, "x"))));
  zx_set(pos, "y", round(zx_number(zx_get(pos, "y"))));
  return pos;
}

static Value gd_input_device_get_position(Value device) {
  return gd_input_round(gd_input_device_get_position_double(device));
}

static Value gw_hit(Value w, double x, double y);

static Value gd_input_device_get_window_at_position_double(Value device) {
  if (!zxv_truth(device)) {
    return zx_null();
  }
  Value pos = gd_input_device_get_position_double(device),
        root = zx_get(zx_get(pos, "screen"), "root"), window = root;
  double x = zx_number(zx_get(pos, "x")), y = zx_number(zx_get(pos, "y"));
  while (zxv_truth(window)) {
    Value hit = gw_hit(window, x, y);
    if (!zxv_truth(hit)) {
      break;
    }
    x -= gd_number(hit, zx("x"));
    y -= gd_number(hit, zx("y"));
    window = hit;
  }
  if (zx_equal(window, root)) {
    return zx_props("window", zx_null(), "x", -1, "y", -1);
  }
  return zx_props("window", window, "x", x, "y", y);
}

static Value gd_input_device_get_window_at_position(Value device) {
  return gd_input_round(gd_input_device_get_window_at_position_double(device));
}

static Value gd_input_local_axes(Value window, Value axes) {
  Value result = zxv_range(axes, 0, zxv_length(axes));
  double x = zx_number(zx_get(axes, 0)), y = zx_number(zx_get(axes, 1));
  while (zxv_truth(window)) {
    x -= gd_number(window, zx("x"));
    y -= gd_number(window, zx("y"));
    window = zx_get(window, "parent");
  }
  zx_set(result, 0, x);
  zx_set(result, 1, y);
  return result;
}

static Value gd_input_device_get_state(Value device, Value window) {
  Value axes = zx_list(zx_get(device, "x"), zx_get(device, "y"));
  Value values = zx_get(device, "values");
  for (int i = 2; i < gd_input_device_get_n_axes(device); i++) {
    zxv_append(axes, zx_get(values, i));
  }
  return zx_props("axes", gd_input_local_axes(window, axes), "mask",
                  zx_get(device, "mask"));
}

static Value gd_input_device_get_history(Value device, Value window, double start,
                                         double stop) {
  Value list = zx_get(device, "history"), out = zx_array();
  for (int i = 0; i < zxv_length(list); i++) {
    Value sample = zx_get(list, i);
    double time = zx_number(zx_get(sample, "time"));
    if (time < start || (stop && time > stop)) {
      continue;
    }
    Value axes = gd_input_local_axes(window, zx_get(sample, "axes"));
    double x = zx_number(zx_get(axes, 0)), y = zx_number(zx_get(axes, 1));
    if (x >= 0 && y >= 0 && x < zx_number(zx_get(window, "width")) &&
        y < zx_number(zx_get(window, "height"))) {
      zxv_append(out, zx_props("time", time, "axes", axes));
    }
  }
  return zxv_length(out) ? out : zx_null();
}

static void gd_input_device_free_history(Value events, double count) {
  if (zxv_truth(events) && count > 0) {
    zxv_splice(events, 0, count, zxv_undefined());
  }
}

static void gd_input_device_warp(Value device, Value screen, double x, double y) {
  if (!zxv_truth(device) ||
      !zx_equal(zx_get(zx_get(device, "display"), "screen"), screen) ||
      zx_number(zx_get(device, "source")) == 4) {
    return;
  }
  Value root = zx_get(screen, "root");
  double w = gd_number(root, zx("width")), h = gd_number(root, zx("height"));
  zx_set(device, "x", x < 0 ? 0 : w > 0 && x >= w ? w - 1 : (int)x);
  zx_set(device, "y", y < 0 ? 0 : h > 0 && y >= h ? h - 1 : (int)y);
  Value motion = zx_get(device, "drag_motion");
  if (zxv_truth(motion)) {
    zx_call(motion, device);
  }
}

static Value gd_input_pointer(Value display) {
  Value seat = gd_device_seat(display);
  return zxv_truth(seat) ? zx_get(seat, "pointer") : zx_null();
}

static Value gd_input_display_get_pointer(Value display) {
  Value p = gd_input_pointer(display);
  if (!zxv_truth(p)) {
    return zx_null();
  }
  Value pos = gd_input_device_get_position(p);
  zx_set(pos, "mask", zx_get(p, "mask"));
  return pos;
}

static Value gd_input_display_get_window_at_pointer(Value display) {
  return gd_input_device_get_window_at_position(gd_input_pointer(display));
}

static void gd_input_display_warp_pointer(Value display, Value screen, double x,
                                          double y) {
  gd_input_device_warp(gd_input_pointer(display), screen, x, y);
}

// Explicit grabs are shared by the device, seat and legacy display interfaces.
static int gd_input_stale(Value device, double time) {
  double last = gd_number(device, zx("grab_time"));
  return time && last &&
         ((time < last && last - time < 2147483648.0) ||
          (time > last && time - last > 2147483648.0));
}

static double gd_input_device_grab(Value device, Value window, double ownership,
                                   Value owner_events, double mask, Value cursor,
                                   double time) {
  if (!zxv_truth(device) || !zxv_truth(window)) {
    return 5;
  }
  for (Value w = window; zxv_truth(w); w = zx_get(w, "parent")) {
    if (zx_equal(w, zx_get(zx_get(zx_get(device, "display"), "screen"), "root"))) {
      break;
    }
    if (zxv_truth(zx_get(w, "destroyed")) || ((int)gd_number(w, zx("state")) & 1)) {
      return 3;
    }
  }
  if (gd_input_stale(device, time)) {
    return 2;
  }
  zx_set(device, "grab",
         zx_props("window", window, "ownership", ownership, "owner_events",
                  owner_events, "event_mask", mask, "cursor", cursor));
  if (time) {
    zx_set(device, "grab_time", time);
  }
  return 0;
}

static void gd_input_device_ungrab(Value device, double time) {
  if (zxv_truth(device) && !gd_input_stale(device, time)) {
    zx_set(device, "grab", zx_null());
    zx_set(device, "drag_motion", zx_null());
    zx_set(device, "drag", zx_null());
  }
}

static Value gd_input_display_device_is_grabbed(Value display, Value device) {
  return zx_bool(zxv_truth(device) && zx_equal(zx_get(device, "display"), display) &&
                 zxv_truth(zx_get(device, "grab")));
}

static Value gd_input_device_grab_info_libgtk_only(Value display, Value device) {
  if (!zxv_truth(gd_input_display_device_is_grabbed(display, device))) {
    return zx_null();
  }
  Value grab = zx_get(device, "grab");
  return zx_props("grab_window", zx_get(grab, "window"), "owner_events",
                  zx_get(grab, "owner_events"));
}

static double gd_input_seat_grab(Value seat, Value window, double capabilities,
                                 Value owner_events, Value cursor, Value event,
                                 Value prepare, Value data) {
  int caps = (int)capabilities;
  Value p = zx_get(seat, "pointer"), k = zx_get(seat, "keyboard");
  double time = zxv_truth(event) ? gd_number(event, zx("time")) : 0;
  int visible = !((int)gd_number(window, zx("state")) & 1);
  if (zxv_truth(prepare)) {
    zx_call(prepare, seat, window, data);
  }
  if ((int)gd_number(window, zx("state")) & 1) {
    return 3;
  }
  int status = 0;
  if (caps & 7) {
    int mask = caps & 5
                   ? (1 << 2) | (3 << 8) | (3 << 12) | (3 << 18) | (1 << 21) | (3 << 23)
                   : 0;
    if (caps & 2) {
      mask |= 1 << 22;
    }
    status = gd_input_device_grab(p, window, 0, owner_events, mask, cursor, time);
  }
  if (!status && (caps & 8)) {
    status = gd_input_device_grab(k, window, 0, owner_events, (3 << 10) | (1 << 14),
                                  cursor, time);
    if (status && (caps & 7)) {
      gd_input_device_ungrab(p, time);
    }
  }
  if (status && !visible) {
    zx_set(window, "state", (int)gd_number(window, zx("state")) | 1);
  }
  return status;
}

static void gd_input_seat_ungrab(Value seat) {
  gd_input_device_ungrab(zx_get(seat, "pointer"), 0);
  gd_input_device_ungrab(zx_get(seat, "keyboard"), 0);
}

static Value gd_input_display_pointer_is_grabbed(Value display) {
  return gd_input_display_device_is_grabbed(display, gd_input_pointer(display));
}

static void gd_input_display_pointer_ungrab(Value display, double time) {
  gd_input_device_ungrab(gd_input_pointer(display), time);
}

static void gd_input_display_keyboard_ungrab(Value display, double time) {
  Value seat = gd_device_seat(display);
  if (zxv_truth(seat)) {
    gd_input_device_ungrab(zx_get(seat, "keyboard"), time);
  }
}

static Value gd_input_pointer_is_grabbed(void) {
  return gd_input_display_pointer_is_grabbed(gd_default_display());
}

static void gd_input_pointer_ungrab(double time) {
  gd_input_display_pointer_ungrab(gd_default_display(), time);
}

static void gd_input_keyboard_ungrab(double time) {
  gd_input_display_keyboard_ungrab(gd_default_display(), time);
}

static double gd_input_keyboard_grab(Value window, Value owner_events, double time) {
  Value seat = gd_device_seat(gd_default_display());
  if (!zxv_truth(seat)) {
    return 5;
  }
  return gd_input_device_grab(zx_get(seat, "keyboard"), window, 0, owner_events,
                              3 << 10, zx_null(), time);
}

static double gd_input_pointer_grab(Value window, Value owner_events, double mask,
                                    Value confine_to, Value cursor, double time) {
  Value p = gd_input_pointer(gd_default_display());
  double status = gd_input_device_grab(p, window, 0, owner_events, mask, cursor, time);
  if (!status) {
    zx_set(zx_get(p, "grab"), "confine_to", confine_to);
  }
  return status;
}

// Device properties
static Value gd_input_device_get_name(Value item) {
  return zx_get(item, "name");
}

static Value gd_input_device_get_seat(Value item) {
  return zx_get(item, "seat");
}

static Value gd_input_device_get_display(Value item) {
  return zx_get(item, "display");
}

static double gd_input_device_get_source(Value item) {
  return zx_number(zx_get(item, "source"));
}

static double gd_input_device_get_mode(Value item) {
  return zx_number(zx_get(item, "mode"));
}

static Value gd_input_device_get_has_cursor(Value item) {
  return zx_get(item, "has_cursor");
}

static double gd_input_device_get_device_type(Value item) {
  return zx_number(zx_get(item, "device_type"));
}

static Value gd_input_device_get_associated_device(Value item) {
  return gd_input_optional(item, zx("associated"));
}

static double gd_input_device_get_n_keys(Value item) {
  return zx_number(zx_get(item, "n_keys"));
}

static double gd_input_device_get_axes(Value item) {
  return zx_number(zx_get(item, "axes"));
}

static Value gd_input_device_get_vendor_id(Value item) {
  return gd_input_optional(item, zx("vendor_id"));
}

static Value gd_input_device_get_product_id(Value item) {
  return gd_input_optional(item, zx("product_id"));
}

static Value gd_input_device_get_last_event_window(Value item) {
  return gd_input_optional(item, zx("last_event_window"));
}

static Value gd_input_device_manager_get_display(Value item) {
  return zx_get(item, "display");
}

static Value gd_input_seat_get_display(Value item) {
  return zx_get(item, "display");
}

static Value gd_input_seat_get_pointer(Value item) {
  return zx_get(item, "pointer");
}

static Value gd_input_seat_get_keyboard(Value item) {
  return zx_get(item, "keyboard");
}

static double gd_input_device_tool_get_tool_type(Value item) {
  return zx_number(zx_get(item, "tool_type"));
}

static double gd_input_device_tool_get_hardware_id(Value item) {
  return zx_number(zx_get(item, "hardware_id"));
}

static double gd_input_device_tool_get_serial(Value item) {
  return zx_number(zx_get(item, "serial"));
}

extern zx_value gdk_display_get_default_seat(zx_value display);
extern zx_value gdk_display_list_seats(zx_value display);
extern zx_value gdk_display_get_device_manager(zx_value display);
extern zx_value gdk_device_manager_get_client_pointer(zx_value manager);
extern zx_value gdk_device_manager_list_devices(zx_value manager, double type);
extern zx_value gdk_display_list_devices(zx_value display);
extern double gdk_seat_get_capabilities(zx_value seat);
extern zx_value gdk_seat_get_slaves(zx_value seat, double capabilities);
extern zx_value gdk_device_list_slave_devices(zx_value device);
extern zx_value gdk_device_set_mode(zx_value device, double mode);
extern zx_value gdk_device_get_key(zx_value device, double index);
extern void gdk_device_set_key(zx_value device, double index, double keyval,
                               double modifiers);
extern double gdk_device_get_n_axes(zx_value device);
extern zx_value gdk_device_list_axes(zx_value device);
extern double gdk_device_get_axis_use(zx_value device, double index);
extern void gdk_device_set_axis_use(zx_value device, double index, double use);
extern zx_value gdk_device_get_axis(zx_value device, zx_value axes, double use);
extern zx_value gdk_device_get_axis_value(zx_value device, zx_value axes,
                                          zx_value label);
extern double gdk_device_pad_get_n_groups(zx_value pad);
extern double gdk_device_pad_get_group_n_modes(zx_value pad, double group);
extern double gdk_device_pad_get_n_features(zx_value pad, double feature);
extern double gdk_device_pad_get_feature_group(zx_value pad, double feature,
                                               double index);
extern zx_value gdk_device_get_position_double(zx_value device);
extern zx_value gdk_device_get_position(zx_value device);
extern zx_value gdk_device_get_window_at_position_double(zx_value device);
extern zx_value gdk_device_get_window_at_position(zx_value device);
extern zx_value gdk_device_get_state(zx_value device, zx_value window);
extern zx_value gdk_device_get_history(zx_value device, zx_value window, double start,
                                       double stop);
extern void gdk_device_free_history(zx_value events, double count);
extern void gdk_device_warp(zx_value device, zx_value screen, double x, double y);
extern zx_value gdk_display_get_pointer(zx_value display);
extern zx_value gdk_display_get_window_at_pointer(zx_value display);
extern void gdk_display_warp_pointer(zx_value display, zx_value screen, double x,
                                     double y);
extern double gdk_device_grab(zx_value device, zx_value window, double ownership,
                              zx_value owner_events, double mask, zx_value cursor,
                              double time);
extern void gdk_device_ungrab(zx_value device, double time);
extern zx_value gdk_display_device_is_grabbed(zx_value display, zx_value device);
extern zx_value gdk_device_grab_info_libgtk_only(zx_value display, zx_value device);
extern double gdk_seat_grab(zx_value seat, zx_value window, double capabilities,
                            zx_value owner_events, zx_value cursor, zx_value event,
                            zx_value prepare, zx_value data);
extern void gdk_seat_ungrab(zx_value seat);
extern zx_value gdk_display_pointer_is_grabbed(zx_value display);
extern void gdk_display_pointer_ungrab(zx_value display, double time);
extern void gdk_display_keyboard_ungrab(zx_value display, double time);
extern zx_value gdk_pointer_is_grabbed(void);
extern void gdk_pointer_ungrab(double time);
extern void gdk_keyboard_ungrab(double time);
extern double gdk_keyboard_grab(zx_value window, zx_value owner_events, double time);
extern double gdk_pointer_grab(zx_value window, zx_value owner_events, double mask,
                               zx_value confine_to, zx_value cursor, double time);
extern zx_value gdk_device_get_name(zx_value item);
extern zx_value gdk_device_get_seat(zx_value item);
extern zx_value gdk_device_get_display(zx_value item);
extern double gdk_device_get_source(zx_value item);
extern double gdk_device_get_mode(zx_value item);
extern zx_value gdk_device_get_has_cursor(zx_value item);
extern double gdk_device_get_device_type(zx_value item);
extern zx_value gdk_device_get_associated_device(zx_value item);
extern double gdk_device_get_n_keys(zx_value item);
extern double gdk_device_get_axes(zx_value item);
extern zx_value gdk_device_get_vendor_id(zx_value item);
extern zx_value gdk_device_get_product_id(zx_value item);
extern zx_value gdk_device_get_last_event_window(zx_value item);
extern zx_value gdk_device_manager_get_display(zx_value item);
extern zx_value gdk_seat_get_display(zx_value item);
extern zx_value gdk_seat_get_pointer(zx_value item);
extern zx_value gdk_seat_get_keyboard(zx_value item);
extern double gdk_device_tool_get_tool_type(zx_value item);
extern double gdk_device_tool_get_hardware_id(zx_value item);
extern double gdk_device_tool_get_serial(zx_value item);
extern double GDK_SOURCE_MOUSE;
extern double GDK_SOURCE_PEN;
extern double GDK_SOURCE_ERASER;
extern double GDK_SOURCE_CURSOR;
extern double GDK_SOURCE_KEYBOARD;
extern double GDK_SOURCE_TOUCHSCREEN;
extern double GDK_SOURCE_TOUCHPAD;
extern double GDK_SOURCE_TRACKPOINT;
extern double GDK_SOURCE_TABLET_PAD;
extern double GDK_MODE_DISABLED;
extern double GDK_MODE_SCREEN;
extern double GDK_MODE_WINDOW;
extern double GDK_DEVICE_TYPE_MASTER;
extern double GDK_DEVICE_TYPE_SLAVE;
extern double GDK_DEVICE_TYPE_FLOATING;
extern double GDK_DEVICE_PAD_FEATURE_BUTTON;
extern double GDK_DEVICE_PAD_FEATURE_RING;
extern double GDK_DEVICE_PAD_FEATURE_STRIP;
extern double GDK_DEVICE_TOOL_TYPE_UNKNOWN;
extern double GDK_DEVICE_TOOL_TYPE_PEN;
extern double GDK_DEVICE_TOOL_TYPE_ERASER;
extern double GDK_DEVICE_TOOL_TYPE_BRUSH;
extern double GDK_DEVICE_TOOL_TYPE_PENCIL;
extern double GDK_DEVICE_TOOL_TYPE_AIRBRUSH;
extern double GDK_DEVICE_TOOL_TYPE_MOUSE;
extern double GDK_DEVICE_TOOL_TYPE_LENS;
extern double GDK_GRAB_SUCCESS;
extern double GDK_GRAB_ALREADY_GRABBED;
extern double GDK_GRAB_INVALID_TIME;
extern double GDK_GRAB_NOT_VIEWABLE;
extern double GDK_GRAB_FROZEN;
extern double GDK_GRAB_FAILED;
extern double GDK_OWNERSHIP_NONE;
extern double GDK_OWNERSHIP_WINDOW;
extern double GDK_OWNERSHIP_APPLICATION;
extern double GDK_AXIS_IGNORE;
extern double GDK_AXIS_X;
extern double GDK_AXIS_FLAG_X;
extern double GDK_AXIS_Y;
extern double GDK_AXIS_FLAG_Y;
extern double GDK_AXIS_PRESSURE;
extern double GDK_AXIS_FLAG_PRESSURE;
extern double GDK_AXIS_XTILT;
extern double GDK_AXIS_FLAG_XTILT;
extern double GDK_AXIS_YTILT;
extern double GDK_AXIS_FLAG_YTILT;
extern double GDK_AXIS_WHEEL;
extern double GDK_AXIS_FLAG_WHEEL;
extern double GDK_AXIS_DISTANCE;
extern double GDK_AXIS_FLAG_DISTANCE;
extern double GDK_AXIS_ROTATION;
extern double GDK_AXIS_FLAG_ROTATION;
extern double GDK_AXIS_SLIDER;
extern double GDK_AXIS_FLAG_SLIDER;
extern double GDK_AXIS_LAST;
extern double GDK_SEAT_CAPABILITY_NONE;
extern double GDK_SEAT_CAPABILITY_POINTER;
extern double GDK_SEAT_CAPABILITY_TOUCH;
extern double GDK_SEAT_CAPABILITY_TABLET_STYLUS;
extern double GDK_SEAT_CAPABILITY_KEYBOARD;
extern double GDK_SEAT_CAPABILITY_ALL_POINTING;
extern double GDK_SEAT_CAPABILITY_ALL;

// ZX requires exports directly in zx_module_init.
#define register_gdk_device()                                                          \
  zxv_export("gdk_display_get_default_seat",                                           \
             zxv_callback(gd_input_display_get_default_seat));                         \
  zxv_export("gdk_display_list_seats", zxv_callback(gd_input_display_list_seats));     \
  zxv_export("gdk_display_get_device_manager",                                         \
             zxv_callback(gd_input_display_get_device_manager));                       \
  zxv_export("gdk_device_manager_get_client_pointer",                                  \
             zxv_callback(gd_input_device_manager_get_client_pointer));                \
  zxv_export("gdk_device_manager_list_devices",                                        \
             zxv_callback(gd_input_device_manager_list_devices));                      \
  zxv_export("gdk_display_list_devices", zxv_callback(gd_input_display_list_devices)); \
  zxv_export("gdk_seat_get_capabilities",                                              \
             zxv_callback(gd_input_seat_get_capabilities));                            \
  zxv_export("gdk_seat_get_slaves", zxv_callback(gd_input_seat_get_slaves));           \
  zxv_export("gdk_device_list_slave_devices",                                          \
             zxv_callback(gd_input_device_list_slave_devices));                        \
  zxv_export("gdk_device_set_mode", zxv_callback(gd_input_device_set_mode));           \
  zxv_export("gdk_device_get_key", zxv_callback(gd_input_device_get_key));             \
  zxv_export("gdk_device_set_key", zxv_callback(gd_input_device_set_key));             \
  zxv_export("gdk_device_get_n_axes", zxv_callback(gd_input_device_get_n_axes));       \
  zxv_export("gdk_device_list_axes", zxv_callback(gd_input_device_list_axes));         \
  zxv_export("gdk_device_get_axis_use", zxv_callback(gd_input_device_get_axis_use));   \
  zxv_export("gdk_device_set_axis_use", zxv_callback(gd_input_device_set_axis_use));   \
  zxv_export("gdk_device_get_axis", zxv_callback(gd_input_device_get_axis));           \
  zxv_export("gdk_device_get_axis_value",                                              \
             zxv_callback(gd_input_device_get_axis_value));                            \
  zxv_export("gdk_device_pad_get_n_groups",                                            \
             zxv_callback(gd_input_device_pad_get_n_groups));                          \
  zxv_export("gdk_device_pad_get_group_n_modes",                                       \
             zxv_callback(gd_input_device_pad_get_group_n_modes));                     \
  zxv_export("gdk_device_pad_get_n_features",                                          \
             zxv_callback(gd_input_device_pad_get_n_features));                        \
  zxv_export("gdk_device_pad_get_feature_group",                                       \
             zxv_callback(gd_input_device_pad_get_feature_group));                     \
  zxv_export("gdk_device_get_position_double",                                         \
             zxv_callback(gd_input_device_get_position_double));                       \
  zxv_export("gdk_device_get_position", zxv_callback(gd_input_device_get_position));   \
  zxv_export("gdk_device_get_window_at_position_double",                               \
             zxv_callback(gd_input_device_get_window_at_position_double));             \
  zxv_export("gdk_device_get_window_at_position",                                      \
             zxv_callback(gd_input_device_get_window_at_position));                    \
  zxv_export("gdk_device_get_state", zxv_callback(gd_input_device_get_state));         \
  zxv_export("gdk_device_get_history", zxv_callback(gd_input_device_get_history));     \
  zxv_export("gdk_device_free_history", zxv_callback(gd_input_device_free_history));   \
  zxv_export("gdk_device_warp", zxv_callback(gd_input_device_warp));                   \
  zxv_export("gdk_display_get_pointer", zxv_callback(gd_input_display_get_pointer));   \
  zxv_export("gdk_display_get_window_at_pointer",                                      \
             zxv_callback(gd_input_display_get_window_at_pointer));                    \
  zxv_export("gdk_display_warp_pointer", zxv_callback(gd_input_display_warp_pointer)); \
  zxv_export("gdk_device_grab", zxv_callback(gd_input_device_grab));                   \
  zxv_export("gdk_device_ungrab", zxv_callback(gd_input_device_ungrab));               \
  zxv_export("gdk_display_device_is_grabbed",                                          \
             zxv_callback(gd_input_display_device_is_grabbed));                        \
  zxv_export("gdk_device_grab_info_libgtk_only",                                       \
             zxv_callback(gd_input_device_grab_info_libgtk_only));                     \
  zxv_export("gdk_seat_grab", zxv_callback(gd_input_seat_grab));                       \
  zxv_export("gdk_seat_ungrab", zxv_callback(gd_input_seat_ungrab));                   \
  zxv_export("gdk_display_pointer_is_grabbed",                                         \
             zxv_callback(gd_input_display_pointer_is_grabbed));                       \
  zxv_export("gdk_display_pointer_ungrab",                                             \
             zxv_callback(gd_input_display_pointer_ungrab));                           \
  zxv_export("gdk_display_keyboard_ungrab",                                            \
             zxv_callback(gd_input_display_keyboard_ungrab));                          \
  zxv_export("gdk_pointer_is_grabbed", zxv_callback(gd_input_pointer_is_grabbed));     \
  zxv_export("gdk_pointer_ungrab", zxv_callback(gd_input_pointer_ungrab));             \
  zxv_export("gdk_keyboard_ungrab", zxv_callback(gd_input_keyboard_ungrab));           \
  zxv_export("gdk_keyboard_grab", zxv_callback(gd_input_keyboard_grab));               \
  zxv_export("gdk_pointer_grab", zxv_callback(gd_input_pointer_grab));                 \
  zxv_export("gdk_device_get_name", zxv_callback(gd_input_device_get_name));           \
  zxv_export("gdk_device_get_seat", zxv_callback(gd_input_device_get_seat));           \
  zxv_export("gdk_device_get_display", zxv_callback(gd_input_device_get_display));     \
  zxv_export("gdk_device_get_source", zxv_callback(gd_input_device_get_source));       \
  zxv_export("gdk_device_get_mode", zxv_callback(gd_input_device_get_mode));           \
  zxv_export("gdk_device_get_has_cursor",                                              \
             zxv_callback(gd_input_device_get_has_cursor));                            \
  zxv_export("gdk_device_get_device_type",                                             \
             zxv_callback(gd_input_device_get_device_type));                           \
  zxv_export("gdk_device_get_associated_device",                                       \
             zxv_callback(gd_input_device_get_associated_device));                     \
  zxv_export("gdk_device_get_n_keys", zxv_callback(gd_input_device_get_n_keys));       \
  zxv_export("gdk_device_get_axes", zxv_callback(gd_input_device_get_axes));           \
  zxv_export("gdk_device_get_vendor_id", zxv_callback(gd_input_device_get_vendor_id)); \
  zxv_export("gdk_device_get_product_id",                                              \
             zxv_callback(gd_input_device_get_product_id));                            \
  zxv_export("gdk_device_get_last_event_window",                                       \
             zxv_callback(gd_input_device_get_last_event_window));                     \
  zxv_export("gdk_device_manager_get_display",                                         \
             zxv_callback(gd_input_device_manager_get_display));                       \
  zxv_export("gdk_seat_get_display", zxv_callback(gd_input_seat_get_display));         \
  zxv_export("gdk_seat_get_pointer", zxv_callback(gd_input_seat_get_pointer));         \
  zxv_export("gdk_seat_get_keyboard", zxv_callback(gd_input_seat_get_keyboard));       \
  zxv_export("gdk_device_tool_get_tool_type",                                          \
             zxv_callback(gd_input_device_tool_get_tool_type));                        \
  zxv_export("gdk_device_tool_get_hardware_id",                                        \
             zxv_callback(gd_input_device_tool_get_hardware_id));                      \
  zxv_export("gdk_device_tool_get_serial",                                             \
             zxv_callback(gd_input_device_tool_get_serial));                           \
  zxv_export("GDK_SOURCE_MOUSE", zxv_number(0));                                       \
  zxv_export("GDK_SOURCE_PEN", zxv_number(1));                                         \
  zxv_export("GDK_SOURCE_ERASER", zxv_number(2));                                      \
  zxv_export("GDK_SOURCE_CURSOR", zxv_number(3));                                      \
  zxv_export("GDK_SOURCE_KEYBOARD", zxv_number(4));                                    \
  zxv_export("GDK_SOURCE_TOUCHSCREEN", zxv_number(5));                                 \
  zxv_export("GDK_SOURCE_TOUCHPAD", zxv_number(6));                                    \
  zxv_export("GDK_SOURCE_TRACKPOINT", zxv_number(7));                                  \
  zxv_export("GDK_SOURCE_TABLET_PAD", zxv_number(8));                                  \
  zxv_export("GDK_MODE_DISABLED", zxv_number(0));                                      \
  zxv_export("GDK_MODE_SCREEN", zxv_number(1));                                        \
  zxv_export("GDK_MODE_WINDOW", zxv_number(2));                                        \
  zxv_export("GDK_DEVICE_TYPE_MASTER", zxv_number(0));                                 \
  zxv_export("GDK_DEVICE_TYPE_SLAVE", zxv_number(1));                                  \
  zxv_export("GDK_DEVICE_TYPE_FLOATING", zxv_number(2));                               \
  zxv_export("GDK_DEVICE_PAD_FEATURE_BUTTON", zxv_number(0));                          \
  zxv_export("GDK_DEVICE_PAD_FEATURE_RING", zxv_number(1));                            \
  zxv_export("GDK_DEVICE_PAD_FEATURE_STRIP", zxv_number(2));                           \
  zxv_export("GDK_DEVICE_TOOL_TYPE_UNKNOWN", zxv_number(0));                           \
  zxv_export("GDK_DEVICE_TOOL_TYPE_PEN", zxv_number(1));                               \
  zxv_export("GDK_DEVICE_TOOL_TYPE_ERASER", zxv_number(2));                            \
  zxv_export("GDK_DEVICE_TOOL_TYPE_BRUSH", zxv_number(3));                             \
  zxv_export("GDK_DEVICE_TOOL_TYPE_PENCIL", zxv_number(4));                            \
  zxv_export("GDK_DEVICE_TOOL_TYPE_AIRBRUSH", zxv_number(5));                          \
  zxv_export("GDK_DEVICE_TOOL_TYPE_MOUSE", zxv_number(6));                             \
  zxv_export("GDK_DEVICE_TOOL_TYPE_LENS", zxv_number(7));                              \
  zxv_export("GDK_GRAB_SUCCESS", zxv_number(0));                                       \
  zxv_export("GDK_GRAB_ALREADY_GRABBED", zxv_number(1));                               \
  zxv_export("GDK_GRAB_INVALID_TIME", zxv_number(2));                                  \
  zxv_export("GDK_GRAB_NOT_VIEWABLE", zxv_number(3));                                  \
  zxv_export("GDK_GRAB_FROZEN", zxv_number(4));                                        \
  zxv_export("GDK_GRAB_FAILED", zxv_number(5));                                        \
  zxv_export("GDK_OWNERSHIP_NONE", zxv_number(0));                                     \
  zxv_export("GDK_OWNERSHIP_WINDOW", zxv_number(1));                                   \
  zxv_export("GDK_OWNERSHIP_APPLICATION", zxv_number(2));                              \
  zxv_export("GDK_AXIS_IGNORE", zxv_number(0));                                        \
  zxv_export("GDK_AXIS_X", zxv_number(1));                                             \
  zxv_export("GDK_AXIS_FLAG_X", zxv_number(2));                                        \
  zxv_export("GDK_AXIS_Y", zxv_number(2));                                             \
  zxv_export("GDK_AXIS_FLAG_Y", zxv_number(4));                                        \
  zxv_export("GDK_AXIS_PRESSURE", zxv_number(3));                                      \
  zxv_export("GDK_AXIS_FLAG_PRESSURE", zxv_number(8));                                 \
  zxv_export("GDK_AXIS_XTILT", zxv_number(4));                                         \
  zxv_export("GDK_AXIS_FLAG_XTILT", zxv_number(16));                                   \
  zxv_export("GDK_AXIS_YTILT", zxv_number(5));                                         \
  zxv_export("GDK_AXIS_FLAG_YTILT", zxv_number(32));                                   \
  zxv_export("GDK_AXIS_WHEEL", zxv_number(6));                                         \
  zxv_export("GDK_AXIS_FLAG_WHEEL", zxv_number(64));                                   \
  zxv_export("GDK_AXIS_DISTANCE", zxv_number(7));                                      \
  zxv_export("GDK_AXIS_FLAG_DISTANCE", zxv_number(128));                               \
  zxv_export("GDK_AXIS_ROTATION", zxv_number(8));                                      \
  zxv_export("GDK_AXIS_FLAG_ROTATION", zxv_number(256));                               \
  zxv_export("GDK_AXIS_SLIDER", zxv_number(9));                                        \
  zxv_export("GDK_AXIS_FLAG_SLIDER", zxv_number(512));                                 \
  zxv_export("GDK_AXIS_LAST", zxv_number(10));                                         \
  zxv_export("GDK_SEAT_CAPABILITY_NONE", zxv_number(0));                               \
  zxv_export("GDK_SEAT_CAPABILITY_POINTER", zxv_number(1));                            \
  zxv_export("GDK_SEAT_CAPABILITY_TOUCH", zxv_number(2));                              \
  zxv_export("GDK_SEAT_CAPABILITY_TABLET_STYLUS", zxv_number(4));                      \
  zxv_export("GDK_SEAT_CAPABILITY_KEYBOARD", zxv_number(8));                           \
  zxv_export("GDK_SEAT_CAPABILITY_ALL_POINTING", zxv_number(7));                       \
  zxv_export("GDK_SEAT_CAPABILITY_ALL", zxv_number(15))
