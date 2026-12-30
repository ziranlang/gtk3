// Per-ZX-image GTK state. Window records are removed synchronously on destroy.
static Value gtk_environment;

static Value environment(void) {
  if (!zxv_truth(gtk_environment)) {
    gtk_environment =
        zx_props("direction", 1, "screen", zx_object(), "display", zx_object(), "group",
                 zx_object(), "settings", zx_object());
  }
  return gtk_environment;
}

static Value record_copy(Value v) {
  Value r = zx_object(), keys = zxv_property_keys(v);
  for (int i = 0; i < zxv_length(keys); i++) {
    Value k = zx_get(keys, i);
    zx_set(r, k, zx_get(v, k));
  }
  return r;
}

static Value record_field(Value v, Value key) {
  Value r = zx_get(v, key);
  if (!zxv_truth(r)) {
    r = zx_object();
    zx_set(v, key, r);
  }
  return r;
}

static void track_window(Value v) {
  Value env = environment();
  member_add(env, zx("windows"), v);
  zx_set(v, "id", metric(env, zx("nextWindow")) + 1);
  zx_set(env, "nextWindow", zx_get(v, "id"));
}

static Value api_window_list_toplevels(void) {
  return member_copy(environment(), zx("windows"));
}

static void api_widget_realize(Value v) {
  if (zxv_truth(zx_get(v, "realized"))) {
    return;
  }
  Value p = parent(v);
  if (zxv_truth(p)) {
    api_widget_realize(p);
  } else if (!zxv_truth(zx_get(v, "window"))) {
    return;
  }
  zx_set(v, "realized", zx_bool(1));
  Value native = zxv_truth(p) && !zxv_truth(zx_get(v, "has_window"))
                     ? zx_get(p, "nativeWindow")
                     : zx_props("widget", v, "bounds", bounds(v));
  zx_set(v, "nativeWindow", native);
  emit_signal(v, zx("realize"));
}

static void api_widget_map(Value v) {
  if (!zxv_truth(visible(v)) || zxv_truth(zx_get(v, "mapped"))) {
    return;
  }
  api_widget_realize(v);
  if (!zxv_truth(zx_get(v, "realized"))) {
    return;
  }
  zx_set(v, "mapped", zx_bool(1));
  emit_signal(v, zx("map"));
  Value children = box_children(v);
  for (int i = 0; i < zxv_length(children); i++) {
    Value c = zx_get(children, i);
    if (zxv_truth(control_get(c, zx("gtk_child_visible"), zx_bool(1)))) {
      api_widget_map(c);
    }
  }
}

static void api_widget_unmap(Value v) {
  if (!zxv_truth(zx_get(v, "mapped"))) {
    return;
  }
  zx_set(v, "mapped", zx_bool(0));
  Value children = box_children(v);
  for (int i = 0; i < zxv_length(children); i++) {
    api_widget_unmap(zx_get(children, i));
  }
  emit_signal(v, zx("unmap"));
}

static void api_widget_unrealize(Value v) {
  if (!zxv_truth(zx_get(v, "realized"))) {
    return;
  }
  api_widget_unmap(v);
  Value children = box_children(v);
  for (int i = 0; i < zxv_length(children); i++) {
    api_widget_unrealize(zx_get(children, i));
  }
  zx_set(v, "realized", zx_bool(0));
  emit_signal(v, zx("unrealize"));
  zx_set(v, "nativeWindow", zx_null());
}

static void api_widget_destroy(Value v) {
  if (zxv_truth(zx_get(v, "destroying")) || zxv_truth(zx_get(v, "destroyed"))) {
    return;
  }
  zx_set(v, "destroying", 1);
  hide(v);
  api_widget_unrealize(v);
  api_widget_unparent(v);
  member_remove(environment(), zx("windows"), v);
  member_remove(environment(), zx("grabs"), v);
  Value app = zx_get(v, "gtk_application"), group = zx_get(v, "windowGroup");
  if (zxv_truth(app)) {
    member_remove(app, zx("windows"), v);
  }
  if (zxv_truth(group)) {
    member_remove(group, zx("windows"), v);
  }
  emit_signal(v, zx("destroy"));
  if (zx_equal(zx_get(v, "gtkClass"), "GtkListBox") ||
      zx_equal(zx_get(v, "gtkClass"), "GtkFlowBox")) {
    list_dispose(v);
  }
  Value children = member_copy(v, zx("children"));
  for (int i = 0; i < zxv_length(children); i++) {
    api_widget_destroy(zx_get(children, i));
  }
  zx_set(v, "handlers", zx_array());
  zx_set(v, "destroying", 0);
  zx_set(v, "destroyed", 1);
}

static void api_window_close(Value v) {
  emit_signal(v, zx("delete-event"));
  api_widget_destroy(v);
}

static void api_window_present(Value v) {
  Value env = environment(), old = zx_get(env, "activeWindow");
  if (zxv_truth(old)) {
    zx_set(old, "isActive", zx_bool(0));
  }
  zx_set(env, "activeWindow", v);
  zx_set(v, "isActive", zx_bool(1));
  zx_set(v, "iconified", 0);
  show(v);
  api_widget_map(v);
  Value app = zx_get(v, "gtk_application");
  if (zxv_truth(app)) {
    zx_set(app, "activeWindow", v);
  }
  redraw(v);
}

static Value api_widget_get_ancestor(Value v, Value type) {
  while (zxv_truth(v)) {
    if (zx_equal(zx_get(v, "gtkClass"), type) || zx_equal(type, "GtkWidget") ||
        (zx_equal(type, "GtkWindow") && zxv_truth(zx_get(v, "window"))) ||
        (zx_equal(type, "GtkButton") && zxv_truth(zx_get(v, "button")))) {
      return v;
    }
    v = parent(v);
  }
  return zx_null();
}

static Value api_widget_translate_coordinates(Value v, Value dest, double x, double y) {
  if (!zx_equal(top_level(v), top_level(dest)) || !zxv_truth(zx_get(v, "realized")) ||
      !zxv_truth(zx_get(dest, "realized"))) {
    return zx_null();
  }
  Value a = bounds(v), b = bounds(dest);
  return zx_props("x", x + metric(a, zx("x")) - metric(b, zx("x")), "y",
                  y + metric(a, zx("y")) - metric(b, zx("y")));
}

static void api_widget_child_notify(Value v, Value name) {
  if (metric(v, zx("frozen")) > 0) {
    member_add(v, zx("pendingNotify"), name);
  } else {
    dispatch(v, zx("child-notify"), 1, name, zx_null(), zx_null());
  }
}

static void api_widget_freeze_child_notify(Value v) {
  zx_set(v, "frozen", metric(v, zx("frozen")) + 1);
}

static void api_widget_thaw_child_notify(Value v) {
  double n = metric(v, zx("frozen"));
  if (n < 1) {
    return;
  }
  zx_set(v, "frozen", n - 1);
  if (n == 1) {
    Value list = member_list(v, zx("pendingNotify"));
    zx_set(v, "pendingNotify", zx_array());
    for (int i = zxv_length(list) - 1; i >= 0; i--) {
      api_widget_child_notify(v, zx_get(list, i));
    }
  }
}

static double api_widget_get_direction(Value v) {
  double d = metric(v, zx("gtk_direction"));
  return d ? d : metric(environment(), zx("direction"));
}

static double api_widget_get_state_flags(Value v) {
  int flags = metric(v, zx("flags"));
  flags |= api_widget_get_direction(v) == 2 ? 256 : 128;
  if (!zxv_truth(is_sensitive(v))) {
    flags |= 8;
  }
  if (zxv_truth(api_widget_is_focus(v))) {
    flags |= 32;
  }
  if (zxv_truth(zx_get(v, "active")) && zxv_truth(zx_get(v, "toggle"))) {
    flags |= 2048;
  }
  return flags;
}

static double api_widget_get_state(Value v) {
  int f = api_widget_get_state_flags(v);
  if (f & 8) {
    return 4;
  }
  if (f & 1) {
    return 1;
  }
  if (f & 2) {
    return 2;
  }
  if (f & 4) {
    return 3;
  }
  if (f & 16) {
    return 5;
  }
  return (f & 32) ? 6 : 0;
}

static void api_widget_set_state_flags(Value v, double flags, Value clear) {
  int old = api_widget_get_state_flags(v),
      n = (zxv_truth(clear) ? 0 : (int)metric(v, zx("flags"))) | (int)flags;
  zx_set(v, "flags", n & ~392);
  if (zxv_truth(clear) || (n & 8)) {
    set_sensitive(v, zx_bool(!(n & 8)));
  }
  if (old != api_widget_get_state_flags(v)) {
    dispatch(v, zx("state-flags-changed"), 1, zx(old), zx_null(), zx_null());
    invalidate_paint(v);
  }
}

static void api_widget_unset_state_flags(Value v, double flags) {
  api_widget_set_state_flags(v, ((int)api_widget_get_state_flags(v)) & ~(int)flags,
                             zx_bool(1));
}

static void api_widget_set_state(Value v, double state) {
  api_widget_set_state_flags(v, state >= 1 && state <= 6 ? 1 << ((int)state - 1) : 0,
                             zx_bool(1));
}

static Value api_widget_child_focus(Value v, double direction) {
  Value items = control_get(v, zx("focusChain"), box_children(v));
  int reverse = direction == 1 || direction == 2 || direction == 4;
  Value focus = zx_get(top_level(v), "gtk_focus");
  int i = zxv_index(items, focus, 0);
  if (i < 0) {
    i = reverse ? zxv_length(items) : -1;
  }
  for (i += reverse ? -1 : 1; i >= 0 && i < zxv_length(items); i += reverse ? -1 : 1) {
    Value c = zx_get(items, i);
    if (!zxv_truth(visible(c)) || !zxv_truth(is_sensitive(c))) {
      continue;
    }
    if (zxv_truth(zx_get(c, "gtk_can_focus")) || zxv_truth(zx_get(c, "button")) ||
        zxv_truth(zx_get(c, "entry"))) {
      api_widget_grab_focus(c);
      return zx_bool(1);
    }
    if (zxv_truth(api_widget_child_focus(c, direction))) {
      return zx_bool(1);
    }
  }
  return zx_bool(0);
}

static void api_widget_insert_action_group(Value v, Value prefix, Value group) {
  zx_set(record_field(v, zx("actionGroups")), prefix, group);
  if (zxv_truth(group)) {
    member_add(v, zx("prefixes"), prefix);
  } else {
    member_remove(v, zx("prefixes"), prefix);
  }
}

static Value api_widget_get_action_group(Value v, Value prefix) {
  while (zxv_truth(v)) {
    Value g = zx_get(record_field(v, zx("actionGroups")), prefix);
    if (zxv_truth(g)) {
      return g;
    }
    v = parent(v);
  }
  return zx_null();
}

static Value api_widget_list_action_prefixes(Value v) {
  Value out = zx_array();
  while (zxv_truth(v)) {
    Value list = member_list(v, zx("prefixes"));
    for (int i = 0; i < zxv_length(list); i++) {
      Value p = zx_get(list, i);
      if (zxv_index(out, p, 0) < 0) {
        zxv_append(out, p);
      }
    }
    v = parent(v);
  }
  return out;
}

static Value api_grab_get_current(void) {
  Value a = member_list(environment(), zx("grabs"));
  return zxv_length(a) ? zx_get(a, zxv_length(a) - 1) : zx_null();
}

static Value api_window_get_group(Value v) {
  return control_get(v, zx("windowGroup"), zx_get(environment(), "group"));
}

static Value api_window_group_get_current_grab(Value g) {
  Value a = member_list(environment(), zx("grabs"));
  for (int i = zxv_length(a) - 1; i >= 0; i--) {
    Value v = zx_get(a, i);
    if (zx_equal(api_window_get_group(top_level(v)), g)) {
      return v;
    }
  }
  return zx_null();
}

static void api_window_set_application(Value v, Value app) {
  Value old = zx_get(v, "gtk_application");
  if (zx_equal(old, app)) {
    return;
  }
  if (zxv_truth(old)) {
    member_remove(old, zx("windows"), v);
    dispatch(old, zx("window-removed"), 1, v, zx_null(), zx_null());
  }
  zx_set(v, "gtk_application", app);
  if (zxv_truth(app)) {
    member_add(app, zx("windows"), v);
    dispatch(app, zx("window-added"), 1, v, zx_null(), zx_null());
  }
}

static Value api_application_new(Value id, double flags) {
  return zx_props("id", id, "flags", flags, "windows", zx_array(), "gtkClass",
                  "GtkApplication");
}

static Value api_application_get_window_by_id(Value app, double id) {
  Value windows = member_list(app, zx("windows"));
  for (int i = 0; i < zxv_length(windows); i++) {
    Value v = zx_get(windows, i);
    if (metric(v, zx("id")) == id) {
      return v;
    }
  }
  return zx_null();
}

static Value api_application_get_active_window(Value app) {
  Value windows = member_list(app, zx("windows")), v = zx_get(app, "activeWindow");
  if (zxv_index(windows, v, 0) >= 0) {
    return v;
  }
  return zxv_length(windows) ? zx_get(windows, zxv_length(windows) - 1) : zx_null();
}

static void api_application_set_accels_for_action(Value app, Value name, Value accels) {
  Value map = record_field(app, zx("accelerators"));
  zx_set(map, name, zxv_range(accels, 0, zxv_length(accels)));
  if (zxv_length(accels)) {
    member_add(app, zx("actions"), name);
  } else {
    member_remove(app, zx("actions"), name);
  }
}

static Value api_application_get_actions_for_accel(Value app, Value accel) {
  Value names = member_list(app, zx("actions")), out = zx_array(),
        map = record_field(app, zx("accelerators"));
  for (int i = 0; i < zxv_length(names); i++) {
    Value name = zx_get(names, i);
    if (zxv_index(zx_get(map, name), accel, 0) >= 0) {
      zxv_append(out, name);
    }
  }
  return out;
}
