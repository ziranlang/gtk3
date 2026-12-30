// Independent ZX implementation. Behavioral reference: GTK 3.24.49
// gdkwindow.c and gdkoffscreenwindow.c (LGPL-2.1+). Keep window identity,
// stacking and damage in shared Value records, independent of X11 and GObject.
static Value gd_default_root(void);
static Value gd_device_seat(Value display);

static int gw_num(Value w, Value k) {
  Value v = zx_get(w, k);
  return zxv_is_number(v) ? (int)zx_number(v) : 0;
}

static int gw_kind(Value w) {
  return gw_num(w, zx("window_type"));
}

static int gw_dead(Value w) {
  return !zxv_truth(w) || zxv_truth(zx_get(w, "destroyed"));
}

static Value gw_parent(Value w) {
  return zx_get(w, "parent");
}

static Value gw_stack(Value w) {
  return zx_get(w, "children");
}

static Value gw_point(double x, double y) {
  return zx_props("x", x, "y", y);
}

static Value gw_rect(double x, double y, double width, double height) {
  return zx_props("x", x, "y", y, "width", width, "height", height);
}

static int gw_has(Value w, Value ancestor) {
  while (zxv_truth(w)) {
    if (zx_equal(w, ancestor)) {
      return 1;
    }
    w = gw_parent(w);
  }
  return 0;
}

static void gw_unlink(Value w) {
  Value list = gw_stack(gw_parent(w));
  int i = zxv_index(list, w, 0);
  if (i >= 0) {
    zxv_splice(list, i, 1, zxv_undefined());
  }
}

// Coalesce pending transitions against the last state delivered to the client.
static void gw_synthesize(Value w, double unset, double set) {
  if (gw_dead(w)) {
    return;
  }
  int previous = gw_num(w, zx("state"));
  int next = (previous | (int)set) & ~(int)unset;
  if (previous == next) {
    return;
  }
  zx_set(w, "state", next);
  if (gw_kind(w) != 1 && gw_kind(w) != 3) {
    return;
  }
  for (int i = 0; i < zx_length(pending_events); i++) {
    Value e = zx_get(zx_get(pending_events, i), "event");
    if (kind(e) == WINDOW_STATE_EVENT && zxv_equal(event_window(e), w)) {
      previous = gw_num(e, zx("new_window_state")) ^ gw_num(e, zx("changed_mask"));
      zxv_splice(pending_events, i, 1, zx_array());
      break;
    }
  }
  Value e = event_new(WINDOW_STATE_EVENT);
  zx_set(e, "window", w);
  zx_set(e, "changed_mask", previous ^ next);
  zx_set(e, "new_window_state", next);
  event_put(e);
}

static void gw_state(Value w, int mask, int on) {
  gw_synthesize(w, on ? 0 : mask, on ? mask : 0);
}

static Value gw_optional(Value w, Value key) {
  Value v = zx_get(w, key);
  return zx_equal(v, zxv_undefined()) ? zx_null() : v;
}

static Value gw_new(Value p, Value a, double flags) {
  int mask = (int)flags, t = gw_kind(a);
  if (!zxv_truth(p)) {
    p = gd_default_root();
  }
  if (gw_dead(p) || t < 1 || t > 6 || t == 4) {
    return zx_null();
  }
  int input = gw_num(a, zx("wclass")) == 1;
  if (input) {
    t = gw_kind(p) ? 2 : 3;
  }
  int width = gw_num(a, zx("width")), height = gw_num(a, zx("height"));
  Value w =
      gw_rect(mask & 4 ? gw_num(a, zx("x")) : 0, mask & 8 ? gw_num(a, zx("y")) : 0,
              width > 0 ? width : 1, height > 0 ? height : 1);
  zx_set(w, "window_type", t);
  zx_set(w, "parent", p);
  zx_set(w, "children", zx_array());
  zx_set(w, "screen", zx_get(p, "screen"));
  zx_set(w, "display", zx_get(p, "display"));
  zx_set(w, "scale_factor", zx_get(p, "scale_factor"));
  zx_set(w, "visual", mask & 32 ? zx_get(a, "visual") : zx_get(p, "visual"));
  zx_set(w, "state", 1);
  zx_set(w, "input_only", zx_bool(input));
  zx_set(w, "native", zx_bool(!gw_kind(p) || t == 5));
  zx_set(w, "events", gw_num(a, zx("event_mask")));
  zx_set(w, "accept_focus", zx_bool(1));
  zx_set(w, "focus_on_map", zx_bool(1));
  zx_set(w, "event_compression", zx_bool(1));
  zx_set(w, "type_hint", mask & 256 ? gw_num(a, zx("type_hint")) : 0);
  if (mask & 2) {
    zx_set(w, "title", zx_get(a, "title"));
  }
  if (mask & 16) {
    zx_set(w, "cursor", zx_get(a, "cursor"));
  }
  if (mask & 128) {
    zx_set(w, "override_redirect", zx_get(a, "override_redirect"));
  }
  if (!gw_kind(p)) {
    zx_set(w, "frame_clock", gf_new());
  }
  zxv_splice(gw_stack(p), 0, 0, zx_list(w));
  return w;
}

static double gw_get_window_type(Value w) {
  return gw_num(w, zx("window_type"));
}

static double gw_get_width(Value w) {
  return gw_num(w, zx("width"));
}

static double gw_get_height(Value w) {
  return gw_num(w, zx("height"));
}

static double gw_get_scale_factor(Value w) {
  return gw_num(w, zx("scale_factor"));
}

static double gw_get_state(Value w) {
  return gw_num(w, zx("state"));
}

static double gw_get_events(Value w) {
  return gw_num(w, zx("events"));
}

static double gw_get_type_hint(Value w) {
  return gw_num(w, zx("type_hint"));
}

static double gw_get_fullscreen_mode(Value w) {
  return gw_num(w, zx("fullscreen_mode"));
}

static Value gw_get_parent(Value w) {
  return gw_optional(w, zx("parent"));
}

static Value gw_get_display(Value w) {
  return gw_optional(w, zx("display"));
}

static Value gw_get_screen(Value w) {
  return gw_optional(w, zx("screen"));
}

static Value gw_get_visual(Value w) {
  return gw_optional(w, zx("visual"));
}

static Value gw_get_user_data(Value w) {
  return gw_optional(w, zx("user_data"));
}

static Value gw_get_cursor(Value w) {
  return gw_optional(w, zx("cursor"));
}

static Value gw_get_background_pattern(Value w) {
  return gw_optional(w, zx("background_pattern"));
}

static Value gw_get_group(Value w) {
  return gw_optional(w, zx("group"));
}

static Value gw_get_decorations(Value w) {
  return gw_optional(w, zx("decorations"));
}

static Value gw_is_destroyed(Value w) {
  return zx_bool(zxv_truth(zx_get(w, "destroyed")));
}

static Value gw_is_input_only(Value w) {
  return zx_bool(zxv_truth(zx_get(w, "input_only")));
}

static Value gw_has_native(Value w) {
  return zx_bool(zxv_truth(zx_get(w, "native")));
}

static Value gw_get_accept_focus(Value w) {
  return zx_bool(zxv_truth(zx_get(w, "accept_focus")));
}

static Value gw_get_focus_on_map(Value w) {
  return zx_bool(zxv_truth(zx_get(w, "focus_on_map")));
}

static Value gw_get_event_compression(Value w) {
  return zx_bool(zxv_truth(zx_get(w, "event_compression")));
}

static Value gw_get_support_multidevice(Value w) {
  return zx_bool(zxv_truth(zx_get(w, "support_multidevice")));
}

static Value gw_get_pass_through(Value w) {
  return zx_bool(zxv_truth(zx_get(w, "pass_through")));
}

static Value gw_get_composited(Value w) {
  return zx_bool(zxv_truth(zx_get(w, "composited")));
}

static Value gw_get_modal_hint(Value w) {
  return zx_bool(zxv_truth(zx_get(w, "modal_hint")));
}

static void gw_set_events(Value w, double value) {
  if (!gw_dead(w)) {
    zx_set(w, "events", value);
  }
}

static void gw_set_type_hint(Value w, double value) {
  if (!gw_dead(w)) {
    zx_set(w, "type_hint", value);
  }
}

static void gw_set_fullscreen_mode(Value w, double value) {
  if (!gw_dead(w)) {
    zx_set(w, "fullscreen_mode", value);
  }
}

static void gw_set_decorations(Value w, double value) {
  if (!gw_dead(w)) {
    zx_set(w, "decorations", value);
  }
}

static void gw_set_functions(Value w, double value) {
  if (!gw_dead(w)) {
    zx_set(w, "functions", value);
  }
}

static void gw_set_accept_focus(Value w, Value value) {
  if (!gw_dead(w)) {
    zx_set(w, "accept_focus", zx_bool(zxv_truth(value)));
  }
}

static void gw_set_focus_on_map(Value w, Value value) {
  if (!gw_dead(w)) {
    zx_set(w, "focus_on_map", zx_bool(zxv_truth(value)));
  }
}

static void gw_set_event_compression(Value w, Value value) {
  if (!gw_dead(w)) {
    zx_set(w, "event_compression", zx_bool(zxv_truth(value)));
  }
}

static void gw_set_support_multidevice(Value w, Value value) {
  if (!gw_dead(w)) {
    zx_set(w, "support_multidevice", zx_bool(zxv_truth(value)));
  }
}

static void gw_set_pass_through(Value w, Value value) {
  if (!gw_dead(w)) {
    zx_set(w, "pass_through", zx_bool(zxv_truth(value)));
  }
}

static void gw_set_composited(Value w, Value value) {
  if (!gw_dead(w)) {
    zx_set(w, "composited", zx_bool(zxv_truth(value)));
  }
}

static void gw_set_modal_hint(Value w, Value value) {
  if (!gw_dead(w)) {
    zx_set(w, "modal_hint", zx_bool(zxv_truth(value)));
  }
}

static void gw_set_override_redirect(Value w, Value value) {
  if (!gw_dead(w)) {
    zx_set(w, "override_redirect", zx_bool(zxv_truth(value)));
  }
}

static void gw_set_skip_pager_hint(Value w, Value value) {
  if (!gw_dead(w)) {
    zx_set(w, "skip_pager_hint", zx_bool(zxv_truth(value)));
  }
}

static void gw_set_skip_taskbar_hint(Value w, Value value) {
  if (!gw_dead(w)) {
    zx_set(w, "skip_taskbar_hint", zx_bool(zxv_truth(value)));
  }
}

static void gw_set_urgency_hint(Value w, Value value) {
  if (!gw_dead(w)) {
    zx_set(w, "urgency_hint", zx_bool(zxv_truth(value)));
  }
}

static void gw_set_user_data(Value w, Value value) {
  if (!gw_dead(w)) {
    zx_set(w, "user_data", value);
  }
}

static void gw_set_cursor(Value w, Value value) {
  if (!gw_dead(w)) {
    zx_set(w, "cursor", value);
  }
}

static void gw_set_background_pattern(Value w, Value value) {
  if (!gw_dead(w)) {
    zx_set(w, "background_pattern", value);
  }
}

static void gw_set_group(Value w, Value value) {
  if (!gw_dead(w)) {
    zx_set(w, "group", value);
  }
}

static void gw_set_title(Value w, Value value) {
  if (!gw_dead(w)) {
    zx_set(w, "title", value);
  }
}

static void gw_set_role(Value w, Value value) {
  if (!gw_dead(w)) {
    zx_set(w, "role", value);
  }
}

static void gw_set_icon_name(Value w, Value value) {
  if (!gw_dead(w)) {
    zx_set(w, "icon_name", value);
  }
}

static void gw_set_icon_list(Value w, Value value) {
  if (!gw_dead(w)) {
    zx_set(w, "icon_list", value);
  }
}

static void gw_set_startup_id(Value w, Value value) {
  if (!gw_dead(w)) {
    zx_set(w, "startup_id", value);
  }
}

static void gw_set_transient_for(Value w, Value value) {
  if (!gw_dead(w)) {
    zx_set(w, "transient_for", value);
  }
}

static void gw_set_opaque_region(Value w, Value value) {
  if (!gw_dead(w)) {
    zx_set(w, "opaque_region", value);
  }
}

static void gw_set_invalidate_handler(Value w, Value value) {
  if (!gw_dead(w)) {
    zx_set(w, "invalidate_handler", value);
  }
}

static void gw_set_opacity(Value w, double value) {
  zx_set(w, "opacity", value < 0 ? 0 : value > 1 ? 1 : value);
}

static void gw_set_geometry_hints(Value w, Value hints, double mask) {
  zx_set(w, "geometry_hints", hints);
  zx_set(w, "hint_mask", mask);
}

static void gw_set_shadow_width(Value w, double left, double right, double top,
                                double bottom) {
  zx_set(w, "shadow",
         zx_props("left", left, "right", right, "top", top, "bottom", bottom));
}

static Value gw_get_effective_parent(Value w) {
  return gw_kind(w) == 5 ? gw_optional(w, zx("embedder")) : gw_get_parent(w);
}

static Value gw_get_toplevel(Value w) {
  while (gw_kind(w) == 2) {
    Value p = gw_get_parent(w);
    if (!zxv_truth(p) || !gw_kind(p)) {
      break;
    }
    w = p;
  }
  return w;
}

static Value gw_get_effective_toplevel(Value w) {
  while (gw_kind(w) == 2 || gw_kind(w) == 5) {
    Value p = gw_get_effective_parent(w);
    if (!zxv_truth(p) || !gw_kind(p)) {
      break;
    }
    w = p;
  }
  return w;
}

static Value gw_get_frame_clock(Value w) {
  return gw_optional(gw_get_toplevel(w), zx("frame_clock"));
}

static Value gw_is_visible(Value w) {
  return zx_bool(!gw_dead(w) && !(gw_num(w, zx("state")) & 1));
}

static Value gw_is_viewable(Value w) {
  while (gw_kind(w)) {
    if (!zxv_truth(gw_is_visible(w))) {
      return zx_bool(0);
    }
    w = gw_parent(w);
  }
  return zx_bool(1);
}

static Value gw_peek_children(Value w) {
  return gw_stack(w);
}

static Value gw_get_children(Value w) {
  Value out = zx_array(), list = gw_stack(w);
  for (int i = 0; i < zxv_length(list); i++) {
    Value c = zx_get(list, i);
    zxv_append(out, c);
  }
  return out;
}

static Value gw_get_children_with_user_data(Value w, Value data) {
  Value out = zx_array(), list = gw_stack(w);
  for (int i = 0; i < zxv_length(list); i++) {
    Value c = zx_get(list, i);
    if (zx_equal(gw_get_user_data(c), data)) {
      zxv_append(out, c);
    }
  }
  return out;
}

static void gw_restack(Value w, Value sibling, Value above) {
  if (gw_dead(w) || !gw_kind(w) || zx_equal(w, sibling)) {
    return;
  }
  Value list = gw_stack(gw_parent(w));
  if (zxv_truth(sibling) && zxv_index(list, sibling, 0) < 0) {
    return;
  }
  gw_unlink(w);
  int pos = zxv_truth(sibling) ? zxv_index(list, sibling, 0) + !zxv_truth(above)
                               : (zxv_truth(above) ? 0 : zxv_length(list));
  zxv_splice(list, pos, 0, zx_list(w));
}

static void gw_raise(Value w) {
  gw_restack(w, zx_null(), zx_bool(1));
}

static void gw_lower(Value w) {
  gw_restack(w, zx_null(), zx_bool(0));
}

static void gw_invalidate_rect(Value w, Value rect, Value children);

static void gw_show_unraised(Value w) {
  if (!zxv_truth(gw_is_visible(w))) {
    gw_state(w, 1, 0);
    if (!gw_kind(gw_parent(w))) {
      gw_state(w, 128, 1);
    }
    gw_invalidate_rect(w, zx_null(), zx_bool(1));
  }
}

static void gw_show(Value w) {
  gw_raise(w);
  gw_show_unraised(w);
}

static void gw_hide(Value w) {
  gw_state(w, 1, 1);
}

static void gw_withdraw(Value w) {
  gw_hide(w);
}

static void gw_iconify(Value w) {
  gw_state(w, 2, 1);
}

static void gw_deiconify(Value w) {
  gw_state(w, 2, 0);
}

static void gw_maximize(Value w) {
  gw_state(w, 4, 1);
}

static void gw_unmaximize(Value w) {
  gw_state(w, 4, 0);
}

static void gw_stick(Value w) {
  gw_state(w, 8, 1);
}

static void gw_unstick(Value w) {
  gw_state(w, 8, 0);
}

static void gw_fullscreen(Value w) {
  gw_state(w, 16, 1);
}

static void gw_unfullscreen(Value w) {
  gw_state(w, 16, 0);
}

static void gw_set_keep_above(Value w, Value enable) {
  if (zxv_truth(enable)) {
    gw_state(w, 64, 0);
  }
  gw_state(w, 32, zxv_truth(enable));
}

static void gw_set_keep_below(Value w, Value enable) {
  if (zxv_truth(enable)) {
    gw_state(w, 32, 0);
  }
  gw_state(w, 64, zxv_truth(enable));
}

static void gw_fullscreen_on_monitor(Value w, double monitor) {
  zx_set(w, "fullscreen_monitor", monitor);
  gw_fullscreen(w);
}

static void gw_focus(Value w, double time) {
  Value s = gw_get_screen(w);
  gw_state(zx_get(s, "active_window"), 128, 0);
  zx_set(s, "active_window", w);
  zx_set(s, "focus_time", time);
  gw_state(w, 128, 1);
}

static void gw_destroy(Value w) {
  if (gw_dead(w) || !gw_kind(w)) {
    return;
  }
  Value children = gw_stack(w);
  while (zxv_length(children)) {
    gw_destroy(zx_get(children, 0));
  }
  gw_hide(w);
  gw_unlink(w);
  Value screen = gw_get_screen(w);
  if (zx_equal(zx_get(screen, "active_window"), w)) {
    zx_set(screen, "active_window", zx_null());
  }
  zx_set(w, "destroyed", zx_bool(1));
  zx_set(w, "parent", zx_null());
  zx_set(w, "embedder", zx_null());
  zx_set(w, "surface", zx_null());
}

static void gw_destroy_notify(Value w) {
  gw_destroy(w);
}

static Value gw_get_position(Value w) {
  return gw_point(gw_num(w, zx("x")), gw_num(w, zx("y")));
}

static Value gw_get_geometry(Value w) {
  return gw_rect(gw_num(w, zx("x")), gw_num(w, zx("y")), gw_get_width(w),
                 gw_get_height(w));
}

static void gw_move(Value w, double x, double y) {
  if (!gw_dead(w) && gw_kind(w)) {
    zx_set(w, "x", x);
    zx_set(w, "y", y);
  }
}

static void gw_resize(Value w, double width, double height) {
  if (gw_dead(w) || !gw_kind(w)) {
    return;
  }
  if (width < 1) {
    width = 1;
  }
  if (height < 1) {
    height = 1;
  }
  if (width != gw_get_width(w) || height != gw_get_height(w)) {
    zx_set(w, "width", width);
    zx_set(w, "height", height);
    zx_set(w, "surface", zx_null());
  }
}

static void gw_move_resize(Value w, double x, double y, double width, double height) {
  gw_move(w, x, y);
  gw_resize(w, width, height);
}

static void gw_reparent(Value w, Value p, double x, double y) {
  if (!zxv_truth(p)) {
    p = gd_default_root();
  }
  if (gw_dead(w) || gw_dead(p) || !gw_kind(w) || gw_has(p, w)) {
    return;
  }
  gw_unlink(w);
  zx_set(w, "parent", p);
  zxv_splice(gw_stack(p), 0, 0, zx_list(w));
  if (gw_kind(w) != 5) {
    if (gw_kind(p)) {
      if (gw_kind(w) != 2) {
        zx_set(w, "saved_type", gw_kind(w));
      }
      zx_set(w, "window_type", 2);
    } else {
      int t = gw_num(w, zx("saved_type"));
      zx_set(w, "window_type", t ? t : 1);
      zx_set(w, "native", zx_bool(1));
    }
  }
  gw_move(w, x, y);
}

static Value gw_offscreen_window_get_embedder(Value w) {
  return gw_optional(w, zx("embedder"));
}

static void gw_offscreen_window_set_embedder(Value w, Value embedder) {
  if (gw_kind(w) != 5 || gw_dead(w)) {
    return;
  }
  Value p = embedder;
  while (zxv_truth(p)) {
    if (zx_equal(w, p)) {
      return;
    }
    p = gw_get_effective_parent(p);
  }
  zx_set(w, "embedder", embedder);
}

static Value gw_coords_to_parent(Value w, double x, double y) {
  if (gw_kind(w) == 5) {
    Value fn = zx_get(w, "to_embedder");
    if (zxv_truth(fn)) {
      return zx_call(fn, w, x, y);
    }
    return gw_point(x, y);
  }
  return gw_point(x + gw_num(w, zx("x")), y + gw_num(w, zx("y")));
}

static Value gw_coords_from_parent(Value w, double x, double y) {
  if (gw_kind(w) == 5) {
    Value fn = zx_get(w, "from_embedder");
    if (zxv_truth(fn)) {
      return zx_call(fn, w, x, y);
    }
    return gw_point(x, y);
  }
  return gw_point(x - gw_num(w, zx("x")), y - gw_num(w, zx("y")));
}

static Value gw_get_root_coords(Value w, double x, double y) {
  while (zxv_truth(w) && gw_kind(w)) {
    Value point = gw_coords_to_parent(w, x, y);
    x = zx_number(zx_get(point, "x"));
    y = zx_number(zx_get(point, "y"));
    w = gw_get_effective_parent(w);
  }
  return gw_point((int)x, (int)y);
}

static Value gw_get_origin(Value w) {
  return gw_get_root_coords(w, 0, 0);
}

static Value gw_get_frame_extents(Value w) {
  w = gw_get_toplevel(w);
  Value r = gw_get_origin(w);
  zx_set(r, "width", gw_get_width(w));
  zx_set(r, "height", gw_get_height(w));
  return r;
}

static Value gw_get_root_origin(Value w) {
  Value r = gw_get_frame_extents(w);
  return gw_point(gw_num(r, zx("x")), gw_num(r, zx("y")));
}

static Value gw_ensure_native(Value w) {
  if (gw_dead(w) || gw_kind(gw_get_toplevel(w)) == 5) {
    return zx_bool(0);
  }
  zx_set(w, "native", zx_bool(1));
  return zx_bool(1);
}

static Value gw_device_entry(Value w, Value key) {
  Value devices = zx_get(w, "devices");
  if (!zxv_truth(devices)) {
    devices = zx_array();
    zx_set(w, "devices", devices);
  }
  for (int i = 0; i < zxv_length(devices); i++) {
    Value item = zx_get(devices, i);
    if (zx_equal(zx_get(item, "key"), key)) {
      return item;
    }
  }
  Value entry = zx_props("key", key);
  zxv_append(devices, entry);
  return entry;
}

static void gw_set_device_cursor(Value w, Value device, Value value) {
  zx_set(gw_device_entry(w, device), "device_cursor", value);
}

static Value gw_get_device_cursor(Value w, Value device) {
  return gw_optional(gw_device_entry(w, device), zx("device_cursor"));
}

static void gw_set_device_events(Value w, Value device, double value) {
  zx_set(gw_device_entry(w, device), "device_events", value);
}

static double gw_get_device_events(Value w, Value device) {
  return gw_num(gw_device_entry(w, device), zx("device_events"));
}

static void gw_set_source_events(Value w, double source, double value) {
  zx_set(gw_device_entry(w, zx(source)), "source_events", value);
}

static double gw_get_source_events(Value w, double source) {
  return gw_num(gw_device_entry(w, zx(source)), zx("source_events"));
}

static Value gw_pointer(Value w) {
  Value seat = gd_device_seat(gw_get_display(w));
  return zxv_truth(seat) ? zx_get(seat, "pointer") : zx_null();
}

static Value gw_hit(Value w, double x, double y) {
  Value list = gw_stack(w);
  for (int i = 0; i < zxv_length(list); i++) {
    Value c = zx_get(list, i);
    if (!zxv_truth(gw_is_viewable(c)) || zxv_truth(gw_get_pass_through(c)) ||
        gw_kind(c) == 5) {
      continue;
    }
    double dx = x - gw_num(c, zx("x")), dy = y - gw_num(c, zx("y"));
    if (dx >= 0 && dy >= 0 && dx < gw_get_width(c) && dy < gw_get_height(c)) {
      return c;
    }
  }
  return zx_null();
}

static Value gw_get_device_position_double(Value w, Value device) {
  if (!zxv_truth(device)) {
    return zx_null();
  }
  Value origin = gw_get_origin(w);
  double x = zx_number(zx_get(device, "x")) - gw_num(origin, zx("x")),
         y = zx_number(zx_get(device, "y")) - gw_num(origin, zx("y"));
  return zx_props("x", x, "y", y, "mask", gw_num(device, zx("mask")), "window",
                  gw_hit(w, x, y));
}

static Value gw_get_device_position(Value w, Value device) {
  Value r = gw_get_device_position_double(w, device);
  if (!zxv_truth(r)) {
    return zx_null();
  }
  zx_set(r, "x", gw_num(r, zx("x")));
  zx_set(r, "y", gw_num(r, zx("y")));
  return r;
}

static Value gw_get_pointer(Value w) {
  return gw_get_device_position(w, gw_pointer(w));
}

static Value gw_at_pointer(void) {
  Value w = gd_default_root(), r = gw_get_pointer(w);
  if (!zxv_truth(r)) {
    return zx_null();
  }
  while (zxv_truth(zx_get(r, "window"))) {
    w = zx_get(r, "window");
    r = gw_get_pointer(w);
  }
  zx_set(r, "window", w);
  return r;
}

// Regions are arrays of disjoint half-open pixel rectangles.
static int gw_max(int a, int b) {
  return a > b ? a : b;
}

static int gw_min(int a, int b) {
  return a < b ? a : b;
}

static void gw_piece(Value out, int x, int y, int right, int bottom) {
  if (x < right && y < bottom) {
    zxv_append(out, gw_rect(x, y, right - x, bottom - y));
  }
}

static Value gw_cut(Value list, Value rect, int subtract) {
  Value out = zx_array();
  int x = gw_num(rect, zx("x")), y = gw_num(rect, zx("y"));
  for (int i = 0; i < zxv_length(list); i++) {
    Value a = zx_get(list, i);
    int l = gw_num(a, zx("x")), t = gw_num(a, zx("y")), r = l + gw_get_width(a),
        b = t + gw_get_height(a);
    int il = gw_max(l, x), it = gw_max(t, y), ir = gw_min(r, x + gw_get_width(rect)),
        ib = gw_min(b, y + gw_get_height(rect));
    if (!subtract) {
      gw_piece(out, il, it, ir, ib);
    } else if (il >= ir || it >= ib) {
      zxv_append(out, a);
    } else {
      gw_piece(out, l, t, r, it);
      gw_piece(out, l, it, il, ib);
      gw_piece(out, ir, it, r, ib);
      gw_piece(out, l, ib, r, b);
    }
  }
  return out;
}

static void gw_union(Value list, Value r) {
  Value parts = zx_list(r);
  for (int i = 0; i < zxv_length(list) && zxv_length(parts); i++) {
    parts = gw_cut(parts, zx_get(list, i), 1);
  }
  for (int i = 0; i < zxv_length(parts); i++) {
    zxv_append(list, zx_get(parts, i));
  }
}

static Value gw_offset(Value r, int x, int y) {
  return gw_rect(gw_num(r, zx("x")) + x, gw_num(r, zx("y")) + y, gw_get_width(r),
                 gw_get_height(r));
}

static Value gw_bounds(Value w) {
  return gw_rect(0, 0, gw_get_width(w), gw_get_height(w));
}

static Value gw_shift(Value region, int x, int y) {
  Value out = zx_array();
  for (int i = 0; i < zxv_length(region); i++) {
    zxv_append(out, gw_offset(zx_get(region, i), x, y));
  }
  return out;
}

static Value gw_is_shaped(Value w) {
  return zx_bool(zxv_is_array(zx_get(w, "shape")));
}

static void gw_shape_combine_region(Value w, Value region, double x, double y) {
  zx_set(w, "shape", zxv_is_array(region) ? gw_shift(region, x, y) : zx_null());
}

static void gw_set_child_shapes(Value w) {
  Value out = zx_array();
  Value list = gw_stack(w);
  for (int i = 0; i < zxv_length(list); i++) {
    Value c = zx_get(list, i);
    if (!zxv_truth(gw_is_visible(c))) {
      continue;
    }
    Value shape = zx_get(c, "shape");
    if (!zxv_is_array(shape)) {
      gw_union(out, gw_get_geometry(c));
    } else {
      for (int j = 0; j < zxv_length(shape); j++) {
        gw_union(out,
                 gw_offset(zx_get(shape, j), gw_num(c, zx("x")), gw_num(c, zx("y"))));
      }
    }
  }
  zx_set(w, "shape", out);
}

static void gw_merge_child_shapes(Value w) {
  Value out = zx_get(w, "shape");
  if (!zxv_is_array(out)) {
    out = zx_list(gw_bounds(w));
  }
  Value list = gw_stack(w);
  for (int i = 0; i < zxv_length(list); i++) {
    Value c = zx_get(list, i);
    if (!zxv_truth(gw_is_visible(c))) {
      continue;
    }
    Value shape = zx_get(c, "shape");
    if (!zxv_is_array(shape)) {
      gw_union(out, gw_get_geometry(c));
    } else {
      for (int j = 0; j < zxv_length(shape); j++) {
        gw_union(out,
                 gw_offset(zx_get(shape, j), gw_num(c, zx("x")), gw_num(c, zx("y"))));
      }
    }
  }
  zx_set(w, "shape", out);
}

static void gw_input_shape_combine_region(Value w, Value region, double x, double y) {
  zx_set(w, "input_shape", zxv_is_array(region) ? gw_shift(region, x, y) : zx_null());
}

static void gw_set_child_input_shapes(Value w) {
  Value out = zx_array();
  Value list = gw_stack(w);
  for (int i = 0; i < zxv_length(list); i++) {
    Value c = zx_get(list, i);
    if (!zxv_truth(gw_is_visible(c))) {
      continue;
    }
    Value shape = zx_get(c, "input_shape");
    if (!zxv_is_array(shape)) {
      gw_union(out, gw_get_geometry(c));
    } else {
      for (int j = 0; j < zxv_length(shape); j++) {
        gw_union(out,
                 gw_offset(zx_get(shape, j), gw_num(c, zx("x")), gw_num(c, zx("y"))));
      }
    }
  }
  zx_set(w, "input_shape", out);
}

static void gw_merge_child_input_shapes(Value w) {
  Value out = zx_get(w, "input_shape");
  if (!zxv_is_array(out)) {
    out = zx_list(gw_bounds(w));
  }
  Value list = gw_stack(w);
  for (int i = 0; i < zxv_length(list); i++) {
    Value c = zx_get(list, i);
    if (!zxv_truth(gw_is_visible(c))) {
      continue;
    }
    Value shape = zx_get(c, "input_shape");
    if (!zxv_is_array(shape)) {
      gw_union(out, gw_get_geometry(c));
    } else {
      for (int j = 0; j < zxv_length(shape); j++) {
        gw_union(out,
                 gw_offset(zx_get(shape, j), gw_num(c, zx("x")), gw_num(c, zx("y"))));
      }
    }
  }
  zx_set(w, "input_shape", out);
}

static Value gw_get_visible_region(Value w) {
  if (!zxv_truth(gw_is_viewable(w)) || zxv_truth(gw_is_input_only(w))) {
    return zx_array();
  }
  Value out = zxv_truth(gw_is_shaped(w)) ? gw_cut(zx_get(w, "shape"), gw_bounds(w), 0)
                                         : zx_list(gw_bounds(w));
  int x = 0, y = 0;
  while (gw_kind(w) == 2) {
    x -= gw_num(w, zx("x"));
    y -= gw_num(w, zx("y"));
    w = gw_parent(w);
    out = gw_cut(out, gw_rect(x, y, gw_get_width(w), gw_get_height(w)), 0);
  }
  return out;
}

static Value gw_get_clip_region(Value w) {
  return gw_get_visible_region(w);
}

static void gw_damage(Value w, Value region, int recurse, Value func, Value data) {
  if (gw_dead(w) || !zxv_truth(gw_is_viewable(w))) {
    return;
  }
  // Client-side children share the backing window's damage queue.
  Value owner = w;
  int dx = 0, dy = 0;
  while (!zxv_truth(gw_has_native(owner)) && gw_kind(owner) == 2) {
    dx += gw_num(owner, zx("x"));
    dy += gw_num(owner, zx("y"));
    owner = gw_parent(owner);
  }
  Value visible = gw_get_visible_region(w), dirty = zx_get(owner, "dirty");
  if (!zxv_is_array(dirty)) {
    dirty = zx_array();
    zx_set(owner, "dirty", dirty);
  }
  Value handler = zx_get(w, "invalidate_handler");
  if (zxv_truth(handler)) {
    zx_call(handler, w, region);
  }
  for (int i = 0; i < zxv_length(visible); i++) {
    Value parts = gw_cut(region, zx_get(visible, i), 0);
    for (int j = 0; j < zxv_length(parts); j++) {
      gw_union(dirty, gw_offset(zx_get(parts, j), dx, dy));
    }
  }
  if (!recurse) {
    return;
  }
  Value list = gw_get_children(w);
  for (int i = 0; i < zxv_length(list); i++) {
    Value c = zx_get(list, i);
    if (!zxv_truth(func) || zxv_truth(zx_call(func, c, data))) {
      gw_damage(c, gw_shift(region, -gw_num(c, zx("x")), -gw_num(c, zx("y"))), 1, func,
                data);
    }
  }
}

static void gw_invalidate_maybe_recurse(Value w, Value region, Value func, Value data) {
  gw_damage(w, region, 1, func, data);
}

static void gw_invalidate_region(Value w, Value region, Value children) {
  gw_damage(w, region, zxv_truth(children), zx_null(), zx_null());
}

static void gw_invalidate_rect(Value w, Value rect, Value children) {
  gw_invalidate_region(w, zx_list(zxv_truth(rect) ? rect : gw_bounds(w)), children);
}

static Value gw_get_update_area(Value w) {
  Value owner = w;
  int dx = 0, dy = 0;
  while (!zxv_truth(gw_has_native(owner)) && gw_kind(owner) == 2) {
    dx += gw_num(owner, zx("x"));
    dy += gw_num(owner, zx("y"));
    owner = gw_parent(owner);
  }
  Value dirty = zx_get(owner, "dirty");
  if (!zxv_is_array(dirty) || !zxv_length(dirty)) {
    return zx_null();
  }
  Value visible = gw_get_visible_region(w), out = zx_array();
  for (int i = 0; i < zxv_length(visible); i++) {
    Value parts = gw_cut(dirty, gw_offset(zx_get(visible, i), dx, dy), 0);
    for (int j = 0; j < zxv_length(parts); j++) {
      gw_union(out, zx_get(parts, j));
    }
  }
  if (!zxv_length(out)) {
    return zx_null();
  }
  // A parent's update must not consume pending exposure on its children.
  Value consumed = out, children = gw_stack(w);
  for (int i = 0; i < zxv_length(children); i++) {
    Value c = zx_get(children, i);
    if (zxv_truth(gw_has_native(c))) {
      continue;
    }
    Value clip = gw_get_visible_region(c);
    for (int j = 0; j < zxv_length(clip); j++) {
      consumed = gw_cut(
          consumed,
          gw_offset(zx_get(clip, j), dx + gw_num(c, zx("x")), dy + gw_num(c, zx("y"))),
          1);
    }
  }
  for (int i = 0; i < zxv_length(consumed); i++) {
    dirty = gw_cut(dirty, zx_get(consumed, i), 1);
  }
  zx_set(owner, "dirty", dirty);
  return gw_shift(out, -dx, -dy);
}

static void gw_freeze_updates(Value w) {
  zx_set(w, "freeze", gw_max(0, gw_num(w, zx("freeze")) + (1)));
}

static void gw_thaw_updates(Value w) {
  zx_set(w, "freeze", gw_max(0, gw_num(w, zx("freeze")) + (-1)));
}

static void gw_freeze_toplevel_updates_libgtk_only(Value w) {
  w = gw_get_toplevel(w);
  zx_set(w, "freeze", gw_max(0, gw_num(w, zx("freeze")) + (1)));
}

static void gw_thaw_toplevel_updates_libgtk_only(Value w) {
  w = gw_get_toplevel(w);
  zx_set(w, "freeze", gw_max(0, gw_num(w, zx("freeze")) + (-1)));
}

static void gw_process_updates(Value w, Value children) {
  if (gw_num(w, zx("freeze")) || gw_num(gw_get_toplevel(w), zx("freeze"))) {
    return;
  }
  Value area = gw_get_update_area(w), fn = zx_get(w, "expose");
  if (zxv_truth(area) && zxv_truth(fn)) {
    zx_call(fn, w, area);
  }
  if (zxv_truth(children)) {
    Value list = gw_get_children(w);
    for (int i = 0; i < zxv_length(list); i++) {
      gw_process_updates(zx_get(list, i), children);
    }
  }
}

static void gw_process_all_updates(void) {
  gw_process_updates(gd_default_root(), zx_bool(1));
}

static void gw_scroll(Value w, double dx, double dy) {
  Value list = gw_stack(w);
  for (int i = 0; i < zxv_length(list); i++) {
    Value c = zx_get(list, i);
    gw_move(c, gw_num(c, zx("x")) + dx, gw_num(c, zx("y")) + dy);
  }
  Value bounds = gw_bounds(w);
  gw_invalidate_region(w, gw_cut(zx_list(bounds), gw_offset(bounds, dx, dy), 1),
                       zx_bool(0));
}

// Sparse pixel storage. Unwritten cells are transparent, or black for RGB.
static Value gw_image(int format, int width, int height, int scale) {
  if (width < 0 || height < 0 || format < 0 || format > 5) {
    return zx_null();
  }
  Value image = zx_props("width", width, "height", height, "format", format, "scale",
                         scale, "pixels", zx_object());
  zx_set(image, "stride",
         ((width * (format == 3   ? 1
                    : format == 2 ? 8
                    : format == 4 ? 16
                                  : 32) +
           31) /
          32) *
             4);
  return image;
}

static Value gw_create_similar_image_surface(Value w, double format, double width,
                                             double height, double scale) {
  return gw_image(format, width, height, scale > 0 ? scale : gw_get_scale_factor(w));
}

static Value gw_create_similar_surface(Value w, double content, double width,
                                       double height) {
  int s = gw_get_scale_factor(w);
  return gw_image(content == 4096   ? 1
                  : content == 8192 ? 2
                                    : 0,
                  width * s, height * s, s);
}

static Value gw_offscreen_window_get_surface(Value w) {
  if (gw_dead(w) || gw_kind(w) != 5) {
    return zx_null();
  }
  Value surface = zx_get(w, "surface");
  if (!zxv_truth(surface)) {
    surface = gw_create_similar_surface(
        w, gw_num(gw_get_visual(w), zx("depth")) == 32 ? 12288 : 4096, gw_get_width(w),
        gw_get_height(w));
    zx_set(w, "surface", surface);
  }
  return surface;
}

static void gw_set_background_rgba(Value w, Value color) {
  gw_set_background_pattern(w, zxv_truth(color) ? zx_props("rgba", color) : zx_null());
}

static void gw_set_background(Value w, Value color) {
  gw_set_background_rgba(w, zx_props("red", gw_num(color, zx("red")) / 65535.0, "green",
                                     gw_num(color, zx("green")) / 65535.0, "blue",
                                     gw_num(color, zx("blue")) / 65535.0, "alpha", 1));
}

static Value gw_begin_draw_frame(Value w, Value region) {
  if (gw_dead(w) || zxv_truth(zx_get(w, "drawing"))) {
    return zx_null();
  }
  Value clip = gw_cut(region, gw_bounds(w), 0);
  Value ctx = zx_props("window", w, "clip", clip, "valid", zx_bool(1));
  if (gw_kind(w) == 5) {
    zx_set(ctx, "surface", gw_offscreen_window_get_surface(w));
  }
  zx_set(w, "drawing", ctx);
  return ctx;
}

static void gw_end_draw_frame(Value w, Value context) {
  if (zxv_truth(context) && zx_equal(zx_get(w, "drawing"), context)) {
    zx_set(context, "valid", zx_bool(0));
    zx_set(w, "drawing", zx_null());
    Value embedder = gw_offscreen_window_get_embedder(w);
    if (zxv_truth(embedder)) {
      gw_invalidate_rect(embedder, zx_null(), zx_bool(0));
    }
  }
}

static void gw_begin_paint_region(Value w, Value region) {
  gw_begin_draw_frame(w, region);
}

static void gw_begin_paint_rect(Value w, Value rect) {
  gw_begin_paint_region(w, zx_list(rect));
}

static void gw_end_paint(Value w) {
  gw_end_draw_frame(w, zx_get(w, "drawing"));
}

static void gw_move_region(Value w, Value region, double dx, double dy) {
  Value source = gw_cut(region, gw_bounds(w), 0), dest = gw_shift(source, dx, dy);
  for (int i = 0; i < zxv_length(dest); i++) {
    source = gw_cut(source, zx_get(dest, i), 1);
  }
  gw_invalidate_region(w, source, zx_bool(0));
  gw_invalidate_region(w, dest, zx_bool(0));
}

static double gw_anchor(int gravity, int vertical) {
  if (gravity < 1 || gravity > 9) {
    return 0;
  }
  return (vertical ? (gravity - 1) / 3 : (gravity - 1) % 3) * .5;
}

static Value gw_place(double start, double size, double extent, double anchor,
                      double own, double delta, int flip, int slide, int resize,
                      double limit) {
  double pos = start + size * anchor + delta - extent * own;
  if (flip && (pos < 0 || pos + extent > limit)) {
    double alt = start + size * (1 - anchor) - delta - extent * (1 - own);
    if (alt >= 0 && alt + extent <= limit) {
      pos = alt;
    }
  }
  if (slide) {
    if (pos + extent > limit) {
      pos = limit - extent;
    }
    if (pos < 0) {
      pos = 0;
    }
  }
  if (resize) {
    if (pos < 0) {
      extent += pos;
      pos = 0;
    }
    if (pos + extent > limit) {
      extent = limit - pos;
    }
  }
  return gw_point((int)pos, (int)extent);
}

static void gw_move_to_rect(Value w, Value rect, double anchor, double gravity,
                            double hints, double dx, double dy) {
  Value p = zx_get(w, "transient_for");
  if (!zxv_truth(p)) {
    return;
  }
  Value start = gw_get_root_coords(p, gw_num(rect, zx("x")), gw_num(rect, zx("y"))),
        s = gw_get_screen(w);
  int mask = (int)hints;
  Value x = gw_place(gw_num(start, zx("x")), gw_get_width(rect), gw_get_width(w),
                     gw_anchor(anchor, 0), gw_anchor(gravity, 0), dx, mask & 1,
                     mask & 4, mask & 16, gw_get_width(s));
  Value y = gw_place(gw_num(start, zx("y")), gw_get_height(rect), gw_get_height(w),
                     gw_anchor(anchor, 1), gw_anchor(gravity, 1), dy, mask & 2,
                     mask & 8, mask & 32, gw_get_height(s));
  gw_move_resize(w, gw_num(x, zx("x")), gw_num(y, zx("x")), gw_num(x, zx("y")),
                 gw_num(y, zx("y")));
}

// Save the original rectangle for the whole grab. Repeated motion must not
// accumulate rounding errors or move the opposite edge after a size clamp.
static Value gw_drag_motion(Value device) {
  Value drag = zx_get(device, "drag"), w = zx_get(drag, "window");
  if (gw_dead(w) || !zxv_truth(gw_is_viewable(w))) {
    gd_input_device_ungrab(device, 0);
    return zx_null();
  }
  int edge = gw_num(drag, zx("edge"));
  int dx = gw_num(device, zx("x")) - gw_num(drag, zx("root_x")),
      dy = gw_num(device, zx("y")) - gw_num(drag, zx("root_y"));
  int x = gw_num(drag, zx("x")), y = gw_num(drag, zx("y")), width = gw_get_width(drag),
      height = gw_get_height(drag);
  if (edge < 0) {
    gw_move(w, x + dx, y + dy);
    return zx_null();
  }
  int left = edge == 0 || edge == 3 || edge == 5,
      right = edge == 2 || edge == 4 || edge == 7;
  int top = edge < 3, bottom = edge > 4;
  int next_w = gw_max(1, width + (right - left) * dx),
      next_h = gw_max(1, height + (bottom - top) * dy);
  if (gw_num(w, zx("hint_mask"))) {
    Value size = constrain(zx_get(w, "geometry_hints"), gw_num(w, zx("hint_mask")),
                           next_w, next_h);
    next_w = gw_get_width(size);
    next_h = gw_get_height(size);
  }
  gw_move_resize(w, left ? x + width - next_w : x, top ? y + height - next_h : y,
                 next_w, next_h);
  return zx_null();
}

static void gw_start_drag(Value w, double edge, Value device, double button, double x,
                          double y, double time) {
  if (gw_dead(w) || !zxv_truth(device) ||
      !zx_equal(gw_get_display(w), zx_get(device, "display")) ||
      !zx_equal(w, gw_get_toplevel(w)) ||
      gd_input_device_grab(device, w, 0, zx_bool(0), 516, zx_null(), time)) {
    return;
  }
  Value drag = gw_get_geometry(w);
  zx_set(drag, "window", w);
  zx_set(drag, "edge", edge);
  zx_set(drag, "button", button);
  zx_set(drag, "root_x", x);
  zx_set(drag, "root_y", y);
  zx_set(device, "drag", drag);
  zx_set(device, "drag_motion", zxv_callback(gw_drag_motion));
}

static void gw_begin_move_drag_for_device(Value w, Value device, double button,
                                          double x, double y, double time) {
  gw_start_drag(w, -1, device, button, x, y, time);
}

static void gw_begin_move_drag(Value w, double button, double x, double y,
                               double time) {
  gw_start_drag(w, -1, gw_pointer(w), button, x, y, time);
}

static void gw_begin_resize_drag_for_device(Value w, double edge, Value device,
                                            double button, double x, double y,
                                            double time) {
  if (edge >= 0 && edge <= 7) {
    gw_start_drag(w, edge, device, button, x, y, time);
  }
}

static void gw_begin_resize_drag(Value w, double edge, double button, double x,
                                 double y, double time) {
  gw_begin_resize_drag_for_device(w, edge, gw_pointer(w), button, x, y, time);
}

static void gw_register_dnd(Value w) {
  if (!gw_dead(w)) {
    zx_set(w, "dnd", zx_bool(1));
  }
}

static Value gw_get_drag_protocol(Value w) {
  int local = !gw_dead(w) && zxv_truth(zx_get(w, "dnd"));
  return zx_props("protocol", local ? 6 : 0, "target", local ? w : zx_null());
}

static void gw_geometry_changed(Value w) {
  Value p = gw_get_effective_parent(w);
  if (zxv_truth(p) && gw_kind(w) == 5) {
    gw_invalidate_rect(p, zx_null(), zx_bool(0));
  }
}

static void gw_mark_paint_from_clip(Value w, Value cr) {
  Value drawing = zx_get(w, "drawing"), clip = zx_get(cr, "clip");
  if (!zxv_truth(drawing) || !zxv_is_array(clip)) {
    return;
  }
  Value painted = zx_get(drawing, "painted");
  if (!zxv_is_array(painted)) {
    painted = zx_array();
    zx_set(drawing, "painted", painted);
  }
  Value bounds = zx_get(drawing, "clip");
  for (int i = 0; i < zxv_length(bounds); i++) {
    Value parts = gw_cut(clip, zx_get(bounds, i), 0);
    for (int j = 0; j < zxv_length(parts); j++) {
      gw_union(painted, zx_get(parts, j));
    }
  }
}

extern void gdk_window_begin_move_drag_for_device(zx_value w, zx_value device,
                                                  double button, double x, double y,
                                                  double time);
extern void gdk_window_begin_move_drag(zx_value w, double button, double x, double y,
                                       double time);
extern void gdk_window_begin_resize_drag_for_device(zx_value w, double edge,
                                                    zx_value device, double button,
                                                    double x, double y, double time);
extern void gdk_window_begin_resize_drag(zx_value w, double edge, double button,
                                         double x, double y, double time);
extern void gdk_window_register_dnd(zx_value w);
extern zx_value gdk_window_get_drag_protocol(zx_value w);
extern void gdk_window_geometry_changed(zx_value w);
extern void gdk_window_mark_paint_from_clip(zx_value w, zx_value cr);
extern zx_value gdk_window_new(zx_value p, zx_value a, double flags);
extern double gdk_window_get_window_type(zx_value w);
extern double gdk_window_get_width(zx_value w);
extern double gdk_window_get_height(zx_value w);
extern double gdk_window_get_scale_factor(zx_value w);
extern void gdk_synthesize_window_state(zx_value window, double unset_flags, double set_flags);
extern double gdk_window_get_state(zx_value w);
extern double gdk_window_get_events(zx_value w);
extern double gdk_window_get_type_hint(zx_value w);
extern double gdk_window_get_fullscreen_mode(zx_value w);
extern zx_value gdk_window_get_parent(zx_value w);
extern zx_value gdk_window_get_display(zx_value w);
extern zx_value gdk_window_get_screen(zx_value w);
extern zx_value gdk_window_get_visual(zx_value w);
extern zx_value gdk_window_get_user_data(zx_value w);
extern zx_value gdk_window_get_cursor(zx_value w);
extern zx_value gdk_window_get_background_pattern(zx_value w);
extern zx_value gdk_window_get_group(zx_value w);
extern zx_value gdk_window_get_decorations(zx_value w);
extern zx_value gdk_window_is_destroyed(zx_value w);
extern zx_value gdk_window_is_input_only(zx_value w);
extern zx_value gdk_window_has_native(zx_value w);
extern zx_value gdk_window_get_accept_focus(zx_value w);
extern zx_value gdk_window_get_focus_on_map(zx_value w);
extern zx_value gdk_window_get_event_compression(zx_value w);
extern zx_value gdk_window_get_support_multidevice(zx_value w);
extern zx_value gdk_window_get_pass_through(zx_value w);
extern zx_value gdk_window_get_composited(zx_value w);
extern zx_value gdk_window_get_modal_hint(zx_value w);
extern void gdk_window_set_events(zx_value w, double value);
extern void gdk_window_set_type_hint(zx_value w, double value);
extern void gdk_window_set_fullscreen_mode(zx_value w, double value);
extern void gdk_window_set_decorations(zx_value w, double value);
extern void gdk_window_set_functions(zx_value w, double value);
extern void gdk_window_set_accept_focus(zx_value w, zx_value value);
extern void gdk_window_set_focus_on_map(zx_value w, zx_value value);
extern void gdk_window_set_event_compression(zx_value w, zx_value value);
extern void gdk_window_set_support_multidevice(zx_value w, zx_value value);
extern void gdk_window_set_pass_through(zx_value w, zx_value value);
extern void gdk_window_set_composited(zx_value w, zx_value value);
extern void gdk_window_set_modal_hint(zx_value w, zx_value value);
extern void gdk_window_set_override_redirect(zx_value w, zx_value value);
extern void gdk_window_set_skip_pager_hint(zx_value w, zx_value value);
extern void gdk_window_set_skip_taskbar_hint(zx_value w, zx_value value);
extern void gdk_window_set_urgency_hint(zx_value w, zx_value value);
extern void gdk_window_set_user_data(zx_value w, zx_value value);
extern void gdk_window_set_cursor(zx_value w, zx_value value);
extern void gdk_window_set_background_pattern(zx_value w, zx_value value);
extern void gdk_window_set_group(zx_value w, zx_value value);
extern void gdk_window_set_title(zx_value w, zx_value value);
extern void gdk_window_set_role(zx_value w, zx_value value);
extern void gdk_window_set_icon_name(zx_value w, zx_value value);
extern void gdk_window_set_icon_list(zx_value w, zx_value value);
extern void gdk_window_set_startup_id(zx_value w, zx_value value);
extern void gdk_window_set_transient_for(zx_value w, zx_value value);
extern void gdk_window_set_opaque_region(zx_value w, zx_value value);
extern void gdk_window_set_invalidate_handler(zx_value w, zx_value value);
extern void gdk_window_set_opacity(zx_value w, double value);
extern void gdk_window_set_geometry_hints(zx_value w, zx_value hints, double mask);
extern void gdk_window_set_shadow_width(zx_value w, double left, double right,
                                        double top, double bottom);
extern zx_value gdk_window_get_effective_parent(zx_value w);
extern zx_value gdk_window_get_toplevel(zx_value w);
extern zx_value gdk_window_get_effective_toplevel(zx_value w);
extern zx_value gdk_window_get_frame_clock(zx_value w);
extern zx_value gdk_window_is_visible(zx_value w);
extern zx_value gdk_window_is_viewable(zx_value w);
extern zx_value gdk_window_peek_children(zx_value w);
extern zx_value gdk_window_get_children(zx_value w);
extern zx_value gdk_window_get_children_with_user_data(zx_value w, zx_value data);
extern void gdk_window_restack(zx_value w, zx_value sibling, zx_value above);
extern void gdk_window_raise(zx_value w);
extern void gdk_window_lower(zx_value w);
extern void gdk_window_show_unraised(zx_value w);
extern void gdk_window_show(zx_value w);
extern void gdk_window_hide(zx_value w);
extern void gdk_window_withdraw(zx_value w);
extern void gdk_window_iconify(zx_value w);
extern void gdk_window_deiconify(zx_value w);
extern void gdk_window_maximize(zx_value w);
extern void gdk_window_unmaximize(zx_value w);
extern void gdk_window_stick(zx_value w);
extern void gdk_window_unstick(zx_value w);
extern void gdk_window_fullscreen(zx_value w);
extern void gdk_window_unfullscreen(zx_value w);
extern void gdk_window_set_keep_above(zx_value w, zx_value enable);
extern void gdk_window_set_keep_below(zx_value w, zx_value enable);
extern void gdk_window_fullscreen_on_monitor(zx_value w, double monitor);
extern void gdk_window_focus(zx_value w, double time);
extern void gdk_window_destroy(zx_value w);
extern void gdk_window_destroy_notify(zx_value w);
extern zx_value gdk_window_get_position(zx_value w);
extern zx_value gdk_window_get_geometry(zx_value w);
extern void gdk_window_move(zx_value w, double x, double y);
extern void gdk_window_resize(zx_value w, double width, double height);
extern void gdk_window_move_resize(zx_value w, double x, double y, double width,
                                   double height);
extern void gdk_window_reparent(zx_value w, zx_value p, double x, double y);
extern zx_value gdk_offscreen_window_get_embedder(zx_value w);
extern void gdk_offscreen_window_set_embedder(zx_value w, zx_value embedder);
extern zx_value gdk_window_coords_to_parent(zx_value w, double x, double y);
extern zx_value gdk_window_coords_from_parent(zx_value w, double x, double y);
extern zx_value gdk_window_get_root_coords(zx_value w, double x, double y);
extern zx_value gdk_window_get_origin(zx_value w);
extern zx_value gdk_window_get_frame_extents(zx_value w);
extern zx_value gdk_window_get_root_origin(zx_value w);
extern zx_value gdk_window_ensure_native(zx_value w);
extern void gdk_window_set_device_cursor(zx_value w, zx_value device, zx_value value);
extern zx_value gdk_window_get_device_cursor(zx_value w, zx_value device);
extern void gdk_window_set_device_events(zx_value w, zx_value device, double value);
extern double gdk_window_get_device_events(zx_value w, zx_value device);
extern void gdk_window_set_source_events(zx_value w, double source, double value);
extern double gdk_window_get_source_events(zx_value w, double source);
extern zx_value gdk_window_get_device_position_double(zx_value w, zx_value device);
extern zx_value gdk_window_get_device_position(zx_value w, zx_value device);
extern zx_value gdk_window_get_pointer(zx_value w);
extern zx_value gdk_window_at_pointer(void);
extern zx_value gdk_window_is_shaped(zx_value w);
extern void gdk_window_shape_combine_region(zx_value w, zx_value region, double x,
                                            double y);
extern void gdk_window_set_child_shapes(zx_value w);
extern void gdk_window_merge_child_shapes(zx_value w);
extern void gdk_window_input_shape_combine_region(zx_value w, zx_value region, double x,
                                                  double y);
extern void gdk_window_set_child_input_shapes(zx_value w);
extern void gdk_window_merge_child_input_shapes(zx_value w);
extern zx_value gdk_window_get_visible_region(zx_value w);
extern zx_value gdk_window_get_clip_region(zx_value w);
extern void gdk_window_invalidate_maybe_recurse(zx_value w, zx_value region,
                                                zx_value func, zx_value data);
extern void gdk_window_invalidate_region(zx_value w, zx_value region,
                                         zx_value children);
extern void gdk_window_invalidate_rect(zx_value w, zx_value rect, zx_value children);
extern zx_value gdk_window_get_update_area(zx_value w);
extern void gdk_window_freeze_updates(zx_value w);
extern void gdk_window_thaw_updates(zx_value w);
extern void gdk_window_freeze_toplevel_updates_libgtk_only(zx_value w);
extern void gdk_window_thaw_toplevel_updates_libgtk_only(zx_value w);
extern void gdk_window_process_updates(zx_value w, zx_value children);
extern void gdk_window_process_all_updates(void);
extern void gdk_window_scroll(zx_value w, double dx, double dy);
extern zx_value gdk_window_create_similar_image_surface(zx_value w, double format,
                                                        double width, double height,
                                                        double scale);
extern zx_value gdk_window_create_similar_surface(zx_value w, double content,
                                                  double width, double height);
extern zx_value gdk_offscreen_window_get_surface(zx_value w);
extern void gdk_window_set_background_rgba(zx_value w, zx_value color);
extern void gdk_window_set_background(zx_value w, zx_value color);
extern zx_value gdk_window_begin_draw_frame(zx_value w, zx_value region);
extern void gdk_window_end_draw_frame(zx_value w, zx_value context);
extern void gdk_window_begin_paint_region(zx_value w, zx_value region);
extern void gdk_window_begin_paint_rect(zx_value w, zx_value rect);
extern void gdk_window_end_paint(zx_value w);
extern void gdk_window_move_region(zx_value w, zx_value region, double dx, double dy);
extern void gdk_window_move_to_rect(zx_value w, zx_value rect, double anchor,
                                    double gravity, double hints, double dx, double dy);
extern double GDK_WINDOW_ROOT;
extern double GDK_WINDOW_TOPLEVEL;
extern double GDK_WINDOW_CHILD;
extern double GDK_WINDOW_TEMP;
extern double GDK_WINDOW_FOREIGN;
extern double GDK_WINDOW_OFFSCREEN;
extern double GDK_WINDOW_SUBSURFACE;
extern double GDK_INPUT_OUTPUT;
extern double GDK_INPUT_ONLY;
extern double GDK_WA_TITLE;
extern double GDK_WA_X;
extern double GDK_WA_Y;
extern double GDK_WA_CURSOR;
extern double GDK_WA_VISUAL;
extern double GDK_WA_WMCLASS;
extern double GDK_WA_NOREDIR;
extern double GDK_WA_TYPE_HINT;
extern double GDK_WINDOW_STATE_WITHDRAWN;
extern double GDK_WINDOW_STATE_ICONIFIED;
extern double GDK_WINDOW_STATE_MAXIMIZED;
extern double GDK_WINDOW_STATE_STICKY;
extern double GDK_WINDOW_STATE_FULLSCREEN;
extern double GDK_WINDOW_STATE_ABOVE;
extern double GDK_WINDOW_STATE_BELOW;
extern double GDK_WINDOW_STATE_FOCUSED;
extern double GDK_WINDOW_STATE_TILED;
extern double GDK_WINDOW_STATE_TOP_TILED;
extern double GDK_WINDOW_STATE_TOP_RESIZABLE;
extern double GDK_WINDOW_STATE_RIGHT_TILED;
extern double GDK_WINDOW_STATE_RIGHT_RESIZABLE;
extern double GDK_WINDOW_STATE_BOTTOM_TILED;
extern double GDK_WINDOW_STATE_BOTTOM_RESIZABLE;
extern double GDK_WINDOW_STATE_LEFT_TILED;
extern double GDK_WINDOW_STATE_LEFT_RESIZABLE;
extern double GDK_WINDOW_TYPE_HINT_NORMAL;
extern double GDK_WINDOW_TYPE_HINT_DIALOG;
extern double GDK_WINDOW_TYPE_HINT_MENU;
extern double GDK_WINDOW_TYPE_HINT_TOOLBAR;
extern double GDK_WINDOW_TYPE_HINT_SPLASHSCREEN;
extern double GDK_WINDOW_TYPE_HINT_UTILITY;
extern double GDK_WINDOW_TYPE_HINT_DOCK;
extern double GDK_WINDOW_TYPE_HINT_DESKTOP;
extern double GDK_WINDOW_TYPE_HINT_DROPDOWN_MENU;
extern double GDK_WINDOW_TYPE_HINT_POPUP_MENU;
extern double GDK_WINDOW_TYPE_HINT_TOOLTIP;
extern double GDK_WINDOW_TYPE_HINT_NOTIFICATION;
extern double GDK_WINDOW_TYPE_HINT_COMBO;
extern double GDK_WINDOW_TYPE_HINT_DND;
extern double GDK_WINDOW_EDGE_NORTH_WEST;
extern double GDK_WINDOW_EDGE_NORTH;
extern double GDK_WINDOW_EDGE_NORTH_EAST;
extern double GDK_WINDOW_EDGE_WEST;
extern double GDK_WINDOW_EDGE_EAST;
extern double GDK_WINDOW_EDGE_SOUTH_WEST;
extern double GDK_WINDOW_EDGE_SOUTH;
extern double GDK_WINDOW_EDGE_SOUTH_EAST;
extern double GDK_FULLSCREEN_ON_CURRENT_MONITOR;
extern double GDK_FULLSCREEN_ON_ALL_MONITORS;
#define register_gdk_window()                                                          \
  zxv_export("gdk_window_begin_move_drag_for_device",                                  \
             zxv_callback(gw_begin_move_drag_for_device));                             \
  zxv_export("gdk_window_begin_move_drag", zxv_callback(gw_begin_move_drag));          \
  zxv_export("gdk_window_begin_resize_drag_for_device",                                \
             zxv_callback(gw_begin_resize_drag_for_device));                           \
  zxv_export("gdk_window_begin_resize_drag", zxv_callback(gw_begin_resize_drag));      \
  zxv_export("gdk_window_register_dnd", zxv_callback(gw_register_dnd));                \
  zxv_export("gdk_window_get_drag_protocol", zxv_callback(gw_get_drag_protocol));      \
  zxv_export("gdk_window_geometry_changed", zxv_callback(gw_geometry_changed));        \
  zxv_export("gdk_window_mark_paint_from_clip",                                        \
             zxv_callback(gw_mark_paint_from_clip));                                   \
  zxv_export("gdk_window_new", zxv_callback(gw_new));                                  \
  zxv_export("gdk_window_get_window_type", zxv_callback(gw_get_window_type));          \
  zxv_export("gdk_window_get_width", zxv_callback(gw_get_width));                      \
  zxv_export("gdk_window_get_height", zxv_callback(gw_get_height));                    \
  zxv_export("gdk_window_get_scale_factor", zxv_callback(gw_get_scale_factor));        \
  zxv_export("gdk_synthesize_window_state", zxv_callback(gw_synthesize)); \
  zxv_export("gdk_window_get_state", zxv_callback(gw_get_state));                      \
  zxv_export("gdk_window_get_events", zxv_callback(gw_get_events));                    \
  zxv_export("gdk_window_get_type_hint", zxv_callback(gw_get_type_hint));              \
  zxv_export("gdk_window_get_fullscreen_mode", zxv_callback(gw_get_fullscreen_mode));  \
  zxv_export("gdk_window_get_parent", zxv_callback(gw_get_parent));                    \
  zxv_export("gdk_window_get_display", zxv_callback(gw_get_display));                  \
  zxv_export("gdk_window_get_screen", zxv_callback(gw_get_screen));                    \
  zxv_export("gdk_window_get_visual", zxv_callback(gw_get_visual));                    \
  zxv_export("gdk_window_get_user_data", zxv_callback(gw_get_user_data));              \
  zxv_export("gdk_window_get_cursor", zxv_callback(gw_get_cursor));                    \
  zxv_export("gdk_window_get_background_pattern",                                      \
             zxv_callback(gw_get_background_pattern));                                 \
  zxv_export("gdk_window_get_group", zxv_callback(gw_get_group));                      \
  zxv_export("gdk_window_get_decorations", zxv_callback(gw_get_decorations));          \
  zxv_export("gdk_window_is_destroyed", zxv_callback(gw_is_destroyed));                \
  zxv_export("gdk_window_is_input_only", zxv_callback(gw_is_input_only));              \
  zxv_export("gdk_window_has_native", zxv_callback(gw_has_native));                    \
  zxv_export("gdk_window_get_accept_focus", zxv_callback(gw_get_accept_focus));        \
  zxv_export("gdk_window_get_focus_on_map", zxv_callback(gw_get_focus_on_map));        \
  zxv_export("gdk_window_get_event_compression",                                       \
             zxv_callback(gw_get_event_compression));                                  \
  zxv_export("gdk_window_get_support_multidevice",                                     \
             zxv_callback(gw_get_support_multidevice));                                \
  zxv_export("gdk_window_get_pass_through", zxv_callback(gw_get_pass_through));        \
  zxv_export("gdk_window_get_composited", zxv_callback(gw_get_composited));            \
  zxv_export("gdk_window_get_modal_hint", zxv_callback(gw_get_modal_hint));            \
  zxv_export("gdk_window_set_events", zxv_callback(gw_set_events));                    \
  zxv_export("gdk_window_set_type_hint", zxv_callback(gw_set_type_hint));              \
  zxv_export("gdk_window_set_fullscreen_mode", zxv_callback(gw_set_fullscreen_mode));  \
  zxv_export("gdk_window_set_decorations", zxv_callback(gw_set_decorations));          \
  zxv_export("gdk_window_set_functions", zxv_callback(gw_set_functions));              \
  zxv_export("gdk_window_set_accept_focus", zxv_callback(gw_set_accept_focus));        \
  zxv_export("gdk_window_set_focus_on_map", zxv_callback(gw_set_focus_on_map));        \
  zxv_export("gdk_window_set_event_compression",                                       \
             zxv_callback(gw_set_event_compression));                                  \
  zxv_export("gdk_window_set_support_multidevice",                                     \
             zxv_callback(gw_set_support_multidevice));                                \
  zxv_export("gdk_window_set_pass_through", zxv_callback(gw_set_pass_through));        \
  zxv_export("gdk_window_set_composited", zxv_callback(gw_set_composited));            \
  zxv_export("gdk_window_set_modal_hint", zxv_callback(gw_set_modal_hint));            \
  zxv_export("gdk_window_set_override_redirect",                                       \
             zxv_callback(gw_set_override_redirect));                                  \
  zxv_export("gdk_window_set_skip_pager_hint", zxv_callback(gw_set_skip_pager_hint));  \
  zxv_export("gdk_window_set_skip_taskbar_hint",                                       \
             zxv_callback(gw_set_skip_taskbar_hint));                                  \
  zxv_export("gdk_window_set_urgency_hint", zxv_callback(gw_set_urgency_hint));        \
  zxv_export("gdk_window_set_user_data", zxv_callback(gw_set_user_data));              \
  zxv_export("gdk_window_set_cursor", zxv_callback(gw_set_cursor));                    \
  zxv_export("gdk_window_set_background_pattern",                                      \
             zxv_callback(gw_set_background_pattern));                                 \
  zxv_export("gdk_window_set_group", zxv_callback(gw_set_group));                      \
  zxv_export("gdk_window_set_title", zxv_callback(gw_set_title));                      \
  zxv_export("gdk_window_set_role", zxv_callback(gw_set_role));                        \
  zxv_export("gdk_window_set_icon_name", zxv_callback(gw_set_icon_name));              \
  zxv_export("gdk_window_set_icon_list", zxv_callback(gw_set_icon_list));              \
  zxv_export("gdk_window_set_startup_id", zxv_callback(gw_set_startup_id));            \
  zxv_export("gdk_window_set_transient_for", zxv_callback(gw_set_transient_for));      \
  zxv_export("gdk_window_set_opaque_region", zxv_callback(gw_set_opaque_region));      \
  zxv_export("gdk_window_set_invalidate_handler",                                      \
             zxv_callback(gw_set_invalidate_handler));                                 \
  zxv_export("gdk_window_set_opacity", zxv_callback(gw_set_opacity));                  \
  zxv_export("gdk_window_set_geometry_hints", zxv_callback(gw_set_geometry_hints));    \
  zxv_export("gdk_window_set_shadow_width", zxv_callback(gw_set_shadow_width));        \
  zxv_export("gdk_window_get_effective_parent",                                        \
             zxv_callback(gw_get_effective_parent));                                   \
  zxv_export("gdk_window_get_toplevel", zxv_callback(gw_get_toplevel));                \
  zxv_export("gdk_window_get_effective_toplevel",                                      \
             zxv_callback(gw_get_effective_toplevel));                                 \
  zxv_export("gdk_window_get_frame_clock", zxv_callback(gw_get_frame_clock));          \
  zxv_export("gdk_window_is_visible", zxv_callback(gw_is_visible));                    \
  zxv_export("gdk_window_is_viewable", zxv_callback(gw_is_viewable));                  \
  zxv_export("gdk_window_peek_children", zxv_callback(gw_peek_children));              \
  zxv_export("gdk_window_get_children", zxv_callback(gw_get_children));                \
  zxv_export("gdk_window_get_children_with_user_data",                                 \
             zxv_callback(gw_get_children_with_user_data));                            \
  zxv_export("gdk_window_restack", zxv_callback(gw_restack));                          \
  zxv_export("gdk_window_raise", zxv_callback(gw_raise));                              \
  zxv_export("gdk_window_lower", zxv_callback(gw_lower));                              \
  zxv_export("gdk_window_show_unraised", zxv_callback(gw_show_unraised));              \
  zxv_export("gdk_window_show", zxv_callback(gw_show));                                \
  zxv_export("gdk_window_hide", zxv_callback(gw_hide));                                \
  zxv_export("gdk_window_withdraw", zxv_callback(gw_withdraw));                        \
  zxv_export("gdk_window_iconify", zxv_callback(gw_iconify));                          \
  zxv_export("gdk_window_deiconify", zxv_callback(gw_deiconify));                      \
  zxv_export("gdk_window_maximize", zxv_callback(gw_maximize));                        \
  zxv_export("gdk_window_unmaximize", zxv_callback(gw_unmaximize));                    \
  zxv_export("gdk_window_stick", zxv_callback(gw_stick));                              \
  zxv_export("gdk_window_unstick", zxv_callback(gw_unstick));                          \
  zxv_export("gdk_window_fullscreen", zxv_callback(gw_fullscreen));                    \
  zxv_export("gdk_window_unfullscreen", zxv_callback(gw_unfullscreen));                \
  zxv_export("gdk_window_set_keep_above", zxv_callback(gw_set_keep_above));            \
  zxv_export("gdk_window_set_keep_below", zxv_callback(gw_set_keep_below));            \
  zxv_export("gdk_window_fullscreen_on_monitor",                                       \
             zxv_callback(gw_fullscreen_on_monitor));                                  \
  zxv_export("gdk_window_focus", zxv_callback(gw_focus));                              \
  zxv_export("gdk_window_destroy", zxv_callback(gw_destroy));                          \
  zxv_export("gdk_window_destroy_notify", zxv_callback(gw_destroy_notify));            \
  zxv_export("gdk_window_get_position", zxv_callback(gw_get_position));                \
  zxv_export("gdk_window_get_geometry", zxv_callback(gw_get_geometry));                \
  zxv_export("gdk_window_move", zxv_callback(gw_move));                                \
  zxv_export("gdk_window_resize", zxv_callback(gw_resize));                            \
  zxv_export("gdk_window_move_resize", zxv_callback(gw_move_resize));                  \
  zxv_export("gdk_window_reparent", zxv_callback(gw_reparent));                        \
  zxv_export("gdk_offscreen_window_get_embedder",                                      \
             zxv_callback(gw_offscreen_window_get_embedder));                          \
  zxv_export("gdk_offscreen_window_set_embedder",                                      \
             zxv_callback(gw_offscreen_window_set_embedder));                          \
  zxv_export("gdk_window_coords_to_parent", zxv_callback(gw_coords_to_parent));        \
  zxv_export("gdk_window_coords_from_parent", zxv_callback(gw_coords_from_parent));    \
  zxv_export("gdk_window_get_root_coords", zxv_callback(gw_get_root_coords));          \
  zxv_export("gdk_window_get_origin", zxv_callback(gw_get_origin));                    \
  zxv_export("gdk_window_get_frame_extents", zxv_callback(gw_get_frame_extents));      \
  zxv_export("gdk_window_get_root_origin", zxv_callback(gw_get_root_origin));          \
  zxv_export("gdk_window_ensure_native", zxv_callback(gw_ensure_native));              \
  zxv_export("gdk_window_set_device_cursor", zxv_callback(gw_set_device_cursor));      \
  zxv_export("gdk_window_get_device_cursor", zxv_callback(gw_get_device_cursor));      \
  zxv_export("gdk_window_set_device_events", zxv_callback(gw_set_device_events));      \
  zxv_export("gdk_window_get_device_events", zxv_callback(gw_get_device_events));      \
  zxv_export("gdk_window_set_source_events", zxv_callback(gw_set_source_events));      \
  zxv_export("gdk_window_get_source_events", zxv_callback(gw_get_source_events));      \
  zxv_export("gdk_window_get_device_position_double",                                  \
             zxv_callback(gw_get_device_position_double));                             \
  zxv_export("gdk_window_get_device_position", zxv_callback(gw_get_device_position));  \
  zxv_export("gdk_window_get_pointer", zxv_callback(gw_get_pointer));                  \
  zxv_export("gdk_window_at_pointer", zxv_callback(gw_at_pointer));                    \
  zxv_export("gdk_window_is_shaped", zxv_callback(gw_is_shaped));                      \
  zxv_export("gdk_window_shape_combine_region",                                        \
             zxv_callback(gw_shape_combine_region));                                   \
  zxv_export("gdk_window_set_child_shapes", zxv_callback(gw_set_child_shapes));        \
  zxv_export("gdk_window_merge_child_shapes", zxv_callback(gw_merge_child_shapes));    \
  zxv_export("gdk_window_input_shape_combine_region",                                  \
             zxv_callback(gw_input_shape_combine_region));                             \
  zxv_export("gdk_window_set_child_input_shapes",                                      \
             zxv_callback(gw_set_child_input_shapes));                                 \
  zxv_export("gdk_window_merge_child_input_shapes",                                    \
             zxv_callback(gw_merge_child_input_shapes));                               \
  zxv_export("gdk_window_get_visible_region", zxv_callback(gw_get_visible_region));    \
  zxv_export("gdk_window_get_clip_region", zxv_callback(gw_get_clip_region));          \
  zxv_export("gdk_window_invalidate_maybe_recurse",                                    \
             zxv_callback(gw_invalidate_maybe_recurse));                               \
  zxv_export("gdk_window_invalidate_region", zxv_callback(gw_invalidate_region));      \
  zxv_export("gdk_window_invalidate_rect", zxv_callback(gw_invalidate_rect));          \
  zxv_export("gdk_window_get_update_area", zxv_callback(gw_get_update_area));          \
  zxv_export("gdk_window_freeze_updates", zxv_callback(gw_freeze_updates));            \
  zxv_export("gdk_window_thaw_updates", zxv_callback(gw_thaw_updates));                \
  zxv_export("gdk_window_freeze_toplevel_updates_libgtk_only",                         \
             zxv_callback(gw_freeze_toplevel_updates_libgtk_only));                    \
  zxv_export("gdk_window_thaw_toplevel_updates_libgtk_only",                           \
             zxv_callback(gw_thaw_toplevel_updates_libgtk_only));                      \
  zxv_export("gdk_window_process_updates", zxv_callback(gw_process_updates));          \
  zxv_export("gdk_window_process_all_updates", zxv_callback(gw_process_all_updates));  \
  zxv_export("gdk_window_scroll", zxv_callback(gw_scroll));                            \
  zxv_export("gdk_window_create_similar_image_surface",                                \
             zxv_callback(gw_create_similar_image_surface));                           \
  zxv_export("gdk_window_create_similar_surface",                                      \
             zxv_callback(gw_create_similar_surface));                                 \
  zxv_export("gdk_offscreen_window_get_surface",                                       \
             zxv_callback(gw_offscreen_window_get_surface));                           \
  zxv_export("gdk_window_set_background_rgba", zxv_callback(gw_set_background_rgba));  \
  zxv_export("gdk_window_set_background", zxv_callback(gw_set_background));            \
  zxv_export("gdk_window_begin_draw_frame", zxv_callback(gw_begin_draw_frame));        \
  zxv_export("gdk_window_end_draw_frame", zxv_callback(gw_end_draw_frame));            \
  zxv_export("gdk_window_begin_paint_region", zxv_callback(gw_begin_paint_region));    \
  zxv_export("gdk_window_begin_paint_rect", zxv_callback(gw_begin_paint_rect));        \
  zxv_export("gdk_window_end_paint", zxv_callback(gw_end_paint));                      \
  zxv_export("gdk_window_move_region", zxv_callback(gw_move_region));                  \
  zxv_export("gdk_window_move_to_rect", zxv_callback(gw_move_to_rect));                \
  zxv_export("GDK_WINDOW_ROOT", zxv_number(0));                                        \
  zxv_export("GDK_WINDOW_TOPLEVEL", zxv_number(1));                                    \
  zxv_export("GDK_WINDOW_CHILD", zxv_number(2));                                       \
  zxv_export("GDK_WINDOW_TEMP", zxv_number(3));                                        \
  zxv_export("GDK_WINDOW_FOREIGN", zxv_number(4));                                     \
  zxv_export("GDK_WINDOW_OFFSCREEN", zxv_number(5));                                   \
  zxv_export("GDK_WINDOW_SUBSURFACE", zxv_number(6));                                  \
  zxv_export("GDK_INPUT_OUTPUT", zxv_number(0));                                       \
  zxv_export("GDK_INPUT_ONLY", zxv_number(1));                                         \
  zxv_export("GDK_WA_TITLE", zxv_number(2));                                           \
  zxv_export("GDK_WA_X", zxv_number(4));                                               \
  zxv_export("GDK_WA_Y", zxv_number(8));                                               \
  zxv_export("GDK_WA_CURSOR", zxv_number(16));                                         \
  zxv_export("GDK_WA_VISUAL", zxv_number(32));                                         \
  zxv_export("GDK_WA_WMCLASS", zxv_number(64));                                        \
  zxv_export("GDK_WA_NOREDIR", zxv_number(128));                                       \
  zxv_export("GDK_WA_TYPE_HINT", zxv_number(256));                                     \
  zxv_export("GDK_WINDOW_STATE_WITHDRAWN", zxv_number(1));                             \
  zxv_export("GDK_WINDOW_STATE_ICONIFIED", zxv_number(2));                             \
  zxv_export("GDK_WINDOW_STATE_MAXIMIZED", zxv_number(4));                             \
  zxv_export("GDK_WINDOW_STATE_STICKY", zxv_number(8));                                \
  zxv_export("GDK_WINDOW_STATE_FULLSCREEN", zxv_number(16));                           \
  zxv_export("GDK_WINDOW_STATE_ABOVE", zxv_number(32));                                \
  zxv_export("GDK_WINDOW_STATE_BELOW", zxv_number(64));                                \
  zxv_export("GDK_WINDOW_STATE_FOCUSED", zxv_number(128));                             \
  zxv_export("GDK_WINDOW_STATE_TILED", zxv_number(256));                               \
  zxv_export("GDK_WINDOW_STATE_TOP_TILED", zxv_number(512));                           \
  zxv_export("GDK_WINDOW_STATE_TOP_RESIZABLE", zxv_number(1024));                      \
  zxv_export("GDK_WINDOW_STATE_RIGHT_TILED", zxv_number(2048));                        \
  zxv_export("GDK_WINDOW_STATE_RIGHT_RESIZABLE", zxv_number(4096));                    \
  zxv_export("GDK_WINDOW_STATE_BOTTOM_TILED", zxv_number(8192));                       \
  zxv_export("GDK_WINDOW_STATE_BOTTOM_RESIZABLE", zxv_number(16384));                  \
  zxv_export("GDK_WINDOW_STATE_LEFT_TILED", zxv_number(32768));                        \
  zxv_export("GDK_WINDOW_STATE_LEFT_RESIZABLE", zxv_number(65536));                    \
  zxv_export("GDK_WINDOW_TYPE_HINT_NORMAL", zxv_number(0));                            \
  zxv_export("GDK_WINDOW_TYPE_HINT_DIALOG", zxv_number(1));                            \
  zxv_export("GDK_WINDOW_TYPE_HINT_MENU", zxv_number(2));                              \
  zxv_export("GDK_WINDOW_TYPE_HINT_TOOLBAR", zxv_number(3));                           \
  zxv_export("GDK_WINDOW_TYPE_HINT_SPLASHSCREEN", zxv_number(4));                      \
  zxv_export("GDK_WINDOW_TYPE_HINT_UTILITY", zxv_number(5));                           \
  zxv_export("GDK_WINDOW_TYPE_HINT_DOCK", zxv_number(6));                              \
  zxv_export("GDK_WINDOW_TYPE_HINT_DESKTOP", zxv_number(7));                           \
  zxv_export("GDK_WINDOW_TYPE_HINT_DROPDOWN_MENU", zxv_number(8));                     \
  zxv_export("GDK_WINDOW_TYPE_HINT_POPUP_MENU", zxv_number(9));                        \
  zxv_export("GDK_WINDOW_TYPE_HINT_TOOLTIP", zxv_number(10));                          \
  zxv_export("GDK_WINDOW_TYPE_HINT_NOTIFICATION", zxv_number(11));                     \
  zxv_export("GDK_WINDOW_TYPE_HINT_COMBO", zxv_number(12));                            \
  zxv_export("GDK_WINDOW_TYPE_HINT_DND", zxv_number(13));                              \
  zxv_export("GDK_WINDOW_EDGE_NORTH_WEST", zxv_number(0));                             \
  zxv_export("GDK_WINDOW_EDGE_NORTH", zxv_number(1));                                  \
  zxv_export("GDK_WINDOW_EDGE_NORTH_EAST", zxv_number(2));                             \
  zxv_export("GDK_WINDOW_EDGE_WEST", zxv_number(3));                                   \
  zxv_export("GDK_WINDOW_EDGE_EAST", zxv_number(4));                                   \
  zxv_export("GDK_WINDOW_EDGE_SOUTH_WEST", zxv_number(5));                             \
  zxv_export("GDK_WINDOW_EDGE_SOUTH", zxv_number(6));                                  \
  zxv_export("GDK_WINDOW_EDGE_SOUTH_EAST", zxv_number(7));                             \
  zxv_export("GDK_FULLSCREEN_ON_CURRENT_MONITOR", zxv_number(0));                      \
  zxv_export("GDK_FULLSCREEN_ON_ALL_MONITORS", zxv_number(1));
