// State shared by interface methods, constructors and the painted controls.
static Value control_get(Value v, Value name, Value initial) {
  Value value = zx_get(v, name);
  return zx_equal(value, zxv_undefined()) ? initial : value;
}

static void group_join(Value v, Value group) {
  Value old = zx_get(v, "gtk_group");
  if (zxv_truth(old)) {
    int i = zxv_index(old, v, 0);
    if (i >= 0) {
      zxv_splice(old, i, 1, zxv_undefined());
    }
  }
  if (!zxv_is_array(group)) {
    group = zx_array();
  }
  zx_set(v, "gtk_group", group);
  zx_set(v, "active", zx_bool(!zxv_length(group)));
  zxv_splice(group, 0, 0, zx_list(v));
}

static void control_set(Value v, Value key, Value value) {
  if (zx_equal(key, "gtk_group")) {
    group_join(v, value);
    return;
  }
  if (zx_equal(key, "gtk_fraction") || zx_equal(key, "gtk_progress_fraction") ||
      zx_equal(key, "gtk_alignment")) {
    value = zx(clamp(zx_number(value), 0, 1));
    if (zx_equal(key, "gtk_fraction")) {
      zx_set(v, "pulse", zx_null());
    }
  }
  if (zx_equal(key, "gtk_position") && zxv_truth(zx_get(v, "entry"))) {
    int n = a_offset(text_of(v), -1, 1);
    double x = zx_number(value);
    value = zx(x < 0 || x > n ? n : x);
    zx_set(v, "selectionAnchor", value);
  }
  if (zx_equal(key, "gtk_label") && zxv_is_string(value)) {
    zx_set(v, "text", value);
  }
  if (zx_equal(key, "gtk_tooltip_text") || zx_equal(key, "gtk_tooltip_markup")) {
    zx_set(v, "gtk_has_tooltip", zx_bool(zxv_is_string(value) && zxv_length(value)));
  }
  if (zx_equal(key, "active") && zxv_truth(zx_get(v, "gtk_group")) &&
      zxv_truth(value)) {
    Value group = zx_get(v, "gtk_group");
    for (int i = 0; i < zxv_length(group); i++) {
      Value member = zx_get(group, i);
      if (!zx_equal(v, member) && zxv_truth(zx_get(member, "active"))) {
        zx_set(member, "active", zx_bool(0));
        emit_signal(member, zx("toggled"));
      }
    }
  }
  if (zx_equal(zx_get(v, "gtkClass"), "GtkSwitch") &&
      (zx_equal(key, "gtk_state") || zx_equal(key, "active"))) {
    if (zx_equal(zx_get(v, key), value)) {
      return;
    }
    zx_set(v, "gtk_state", value);
    zx_set(v, "active", value);
    invalidate_paint(v);
    if (zx_equal(key, "active")) {
      dispatch(v, zx("state-set"), 1, value, zx_null(), zx_null());
    }
    return;
  }
  if (zx_equal(key, "gtk_reveal_child")) {
    zx_set(v, "revealed", value);
  }
  if (zx_equal(key, "gtk_buffer") && zxv_truth(value) &&
      zxv_truth(zx_get(v, "entry"))) {
    zx_set(v, "text", control_get(value, zx("text"), zx("")));
  }
  if (zx_equal(key, "gtk_adjustment") && !zxv_truth(value)) {
    value = adjustment_new(0, 0, 0, 0, 0, 0);
  }
  if (zx_equal(zx_get(v, key), value)) {
    return;
  }
  zx_set(v, key, value);
  if (zx_equal(key, "gtk_collapsed")) {
    tools_changed(v);
  }
  invalidate_paint(v);
  if (zx_equal(key, "active")) {
    emit_signal(v, zx("toggled"));
  }
  if (zx_equal(key, "gtk_modified")) {
    emit_signal(v, zx("modified-changed"));
  }
}

static void make_range(Value v) {
  double low = metric(v, zx("gtk_min")), high = metric(v, zx("gtk_max")),
         step = metric(v, zx("gtk_step"));
  zx_set(v, "gtk_adjustment", adjustment_new(low, low, high, step, step * 10, 0));
  int digits = 0;
  while (step > 0 && step < 1 && digits < 20) {
    step *= 10;
    digits++;
  }
  zx_set(v, "gtk_digits", digits);
}

static void image_assign(Value v, int storage, Value data, Value size) {
  zx_set(v, "storage", zxv_truth(data) ? storage : 0);
  zx_set(v, "source", data);
  zx_set(v, "iconSize", size);
  if (!zxv_truth(data)) {
    intrinsic(v, 0, 0);
  } else if (zxv_is_string(data)) {
    intrinsic(v, 16, 16);
  } else {
    intrinsic(v, larger(1, metric(data, zx("width"))),
              larger(1, metric(data, zx("height"))));
  }
  invalidate_paint(v);
}

static void control_init(Value v) {
  if (zx_equal(zx_get(v, "gtkClass"), "GtkToolPalette")) {
    zx_set(v, "orientation", 1);
  }
  Value cls = zx_get(v, "gtkClass");
  if (zx_equal(cls, "GtkSwitch")) {
    intrinsic(v, 50, 26);
  }
  if (zx_equal(cls, "GtkProgressBar") || zx_equal(cls, "GtkLevelBar") ||
      zx_equal(cls, "GtkScale") || zx_equal(cls, "GtkScrollbar") ||
      zx_equal(cls, "GtkHScale") || zx_equal(cls, "GtkVScale") ||
      zx_equal(cls, "GtkHScrollbar") || zx_equal(cls, "GtkVScrollbar")) {
    int vertical = get_orientation(v) != 0;
    int bar = zx_equal(cls, "GtkProgressBar") || zx_equal(cls, "GtkLevelBar");
    zx_set(v, "track", bar ? 2 : 1);
    intrinsic(v, vertical ? (bar ? 18 : 34) : 120, vertical ? 120 : (bar ? 18 : 34));
  }
  if (zx_equal(cls, "GtkListBox") || zx_equal(cls, "GtkMenu") ||
      zx_equal(cls, "GtkActionBar") || zx_equal(cls, "GtkHeaderBar") ||
      zx_equal(cls, "GtkToolbar")) {
    zx_set(v, "box", 1);
    zx_set(v, "orientation",
           zx_equal(cls, "GtkListBox") || zx_equal(cls, "GtkMenu") ? 1 : 0);
    zx_set(v, "spacing", 0);
    zx_set(v, "homogeneous", zx_bool(0));
  }
  if (zx_equal(cls, "GtkNotebook") || zx_equal(cls, "GtkAssistant") ||
      zx_equal(cls, "GtkStack")) {
    zx_set(v, "pages", 1);
  }
  if (zx_equal(cls, "GtkLinkButton") && !zxv_is_string(text_of(v))) {
    set_text(v, zx_get(v, "gtk_uri"));
  }
  if (zx_equal(cls, "GtkEntryBuffer")) {
    Value text = control_get(v, zx("gtk_initial_chars"), zx(""));
    if (!zxv_is_string(text)) {
      text = zx("");
    }
    zx_set(v, "text",
           zxv_units(text, 0, a_offset(text, metric(v, zx("gtk_n_initial_chars")), 0)));
  }
  if (zx_equal(cls, "GtkComboBoxText")) {
    zx_set(v, "model", list_new(2, zx_list("string", "string")));
    zx_set(v, "gtk_id_column", 1);
    zx_set(v, "gtk_entry_text_column", 0);
  }
  if (zx_equal(cls, "GtkBorder")) {
    zx_set(v, "left", 0);
    zx_set(v, "right", 0);
    zx_set(v, "top", 0);
    zx_set(v, "bottom", 0);
  }
  if (zx_equal(cls, "GtkRequisition")) {
    zx_set(v, "width", 0);
    zx_set(v, "height", 0);
  }
}

// Range, scale buttons and spin buttons keep a shared GtkAdjustment.
static Value adjustment_for(Value v) {
  Value a = zx_get(v, "gtk_adjustment");
  if (!zxv_truth(a)) {
    a = adjustment_new(0, 0, 0, 0, 0, 0);
    zx_set(v, "gtk_adjustment", a);
  }
  return a;
}

static double range_read(Value v) {
  return get_value(adjustment_for(v));
}

static void range_write(Value v, double x) {
  Value a = adjustment_for(v);
  double old = get_value(a);
  if (zxv_truth(control_get(v, zx("gtk_restrict_to_fill_level"), zx_bool(1))) &&
      zxv_is_number(zx_get(v, "gtk_fill_level")) &&
      x > metric(v, zx("gtk_fill_level"))) {
    x = metric(v, zx("gtk_fill_level"));
  }
  set_value(a, x);
  if (old != get_value(a)) {
    invalidate_paint(v);
    emit_signal(v, zx("value-changed"));
  }
}

static void range_limits(Value v, double low, double high) {
  Value a = adjustment_for(v);
  if (low <= high) {
    configure(a, get_value(a), low, high, get_step_increment(a), get_page_increment(a),
              get_page_size(a));
  }
}

static void range_steps(Value v, double step, double page) {
  Value a = adjustment_for(v);
  set_step_increment(a, step);
  set_page_increment(a, page);
}

static void api_spin_button_configure(Value v, Value a, double climb, double digits) {
  if (zxv_truth(a)) {
    zx_set(v, "gtk_adjustment", a);
  }
  zx_set(v, "gtk_climb_rate", climb);
  zx_set(v, "gtk_digits", digits);
  invalidate_paint(v);
}

static Value api_spin_button_get_range(Value v) {
  Value a = adjustment_for(v);
  return zx_props("min", get_lower(a), "max", get_upper(a));
}

static Value api_spin_button_get_increments(Value v) {
  Value a = adjustment_for(v);
  return zx_props("step", get_step_increment(a), "page", get_page_increment(a));
}

static double api_spin_button_get_value_as_int(Value v) {
  double n = range_read(v);
  int floor = (int)n;
  if (n < floor) {
    floor--;
  }
  return n - floor > 0.5 ? floor + 1 : floor;
}

static void api_spin_button_spin(Value v, double direction, double increment) {
  Value a = adjustment_for(v);
  double x = range_read(v), low = get_lower(a), high = get_upper(a),
         step = increment ? increment : get_step_increment(a);
  if (direction == 0) {
    x += step;
  } else if (direction == 1) {
    x -= step;
  } else if (direction == 2) {
    x += get_page_increment(a);
  } else if (direction == 3) {
    x -= get_page_increment(a);
  } else if (direction == 4) {
    x = low;
  } else if (direction == 5) {
    x = high;
  } else if (direction == 6) {
    x += increment;
  }
  if (zxv_truth(zx_get(v, "gtk_wrap")) &&
      ((x > high && range_read(v) == high) || (x < low && range_read(v) == low))) {
    x = x > high ? low : high;
    range_write(v, x);
    emit_signal(v, zx("wrapped"));
  } else {
    range_write(v, x);
  }
}

static void api_progress_bar_pulse(Value v) {
  double step = zx_number(control_get(v, zx("gtk_pulse_step"), zx(0.1)));
  double x =
      metric(v, zx("pulse")) + (zxv_truth(zx_get(v, "backwards")) ? -step : step);
  if (x >= 1 || x <= 0) {
    zx_set(v, "backwards", x >= 1);
  }
  zx_set(v, "pulse", clamp(x, 0, 1));
  invalidate_paint(v);
}

static void api_entry_progress_pulse(Value v) {
  double x = metric(v, zx("gtk_progress_fraction")) +
             zx_number(control_get(v, zx("gtk_progress_pulse_step"), zx(0.1)));
  control_set(v, zx("gtk_progress_fraction"), zx(x > 1 ? 0 : x));
}

static void api_spinner_start(Value v) {
  control_set(v, zx("active"), zx_bool(1));
}

static void api_spinner_stop(Value v) {
  control_set(v, zx("active"), zx_bool(0));
}

static Value api_revealer_get_child_revealed(Value v) {
  return zx_bool(zxv_truth(zx_get(v, "revealed")));
}

static void api_button_set_alignment(Value v, double x, double y) {
  zx_set(v, "gtk_xalign", clamp(x, 0, 1));
  zx_set(v, "gtk_yalign", clamp(y, 0, 1));
  invalidate_paint(v);
}

static Value api_button_get_alignment(Value v) {
  return zx_props("xalign", control_get(v, zx("gtk_xalign"), zx(0.5)), "yalign",
                  control_get(v, zx("gtk_yalign"), zx(0.5)));
}

static Value api_label_get_label(Value v) {
  return control_get(v, zx("gtk_label"), text_of(v));
}

static double api_widget_get_margin_left(Value v) {
  return get_margin_start(v);
}

static double api_widget_get_margin_right(Value v) {
  return get_margin_end(v);
}

static void api_widget_set_margin_left(Value v, double n) {
  set_margin_start(v, n);
}

static void api_widget_set_margin_right(Value v, double n) {
  set_margin_end(v, n);
}

static double api_window_get_opacity(Value v) {
  return opacity(v);
}

static void api_window_set_opacity(Value v, double n) {
  set_opacity(v, n);
}

static Value api_widget_get_name(Value v) {
  return control_get(v, zx("widget_name"),
                     control_get(v, zx("gtkClass"), zx("GtkWidget")));
}

static void api_widget_set_parent(Value v, Value p) {
  add_child(p, v);
}

static void api_widget_unparent(Value v) {
  Value owner = parent(v);
  if (zxv_truth(owner)) {
    remove_child(owner, v);
    invalidate_paint(owner);
  }
}

static void api_widget_reparent(Value v, Value p) {
  if (!zx_equal(v, p) && !zxv_truth(ancestor(p, v))) {
    api_widget_unparent(v);
    add_child(p, v);
  }
}

static Value api_widget_is_toplevel(Value v) {
  return zx_bool(zxv_truth(zx_get(v, "window")));
}

static Value api_widget_hide_on_delete(Value v) {
  hide(v);
  return zx_bool(1);
}

static void api_widget_grab_focus(Value v) {
  if (zxv_truth(is_sensitive(v))) {
    Value top = top_level(v);
    zx_set(top, "gtk_focus", v);
    if (zxv_truth(zx_get(top, "redraw"))) {
      zxv_focus(semantic_id(v));
    }
    invalidate_paint(top);
  }
}

static Value api_widget_is_focus(Value v) {
  return zx_bool(zx_equal(zx_get(top_level(v), "gtk_focus"), v));
}

static void api_widget_grab_default(Value v) {
  if (zxv_truth(zx_get(v, "gtk_can_default"))) {
    zx_set(top_level(v), "defaultWidget", v);
  }
}

static void api_window_set_default(Value v, Value child) {
  zx_set(v, "defaultWidget", child);
}

static Value api_window_get_default_widget(Value v) {
  return control_get(v, zx("defaultWidget"), zx_null());
}

static Value api_widget_has_default(Value v) {
  return zx_bool(zx_equal(api_window_get_default_widget(top_level(v)), v));
}

static void api_window_maximize(Value v) {
  control_set(v, zx("maximized"), zx_bool(1));
}

static void api_window_unmaximize(Value v) {
  control_set(v, zx("maximized"), zx_bool(0));
}

static Value api_window_is_maximized(Value v) {
  return control_get(v, zx("maximized"), zx_bool(0));
}

static void api_window_resize(Value v, double w, double h) {
  if (w > 0 && h > 0) {
    zx_set(v, "resizeW", w);
    zx_set(v, "resizeH", h);
    allocate(v, rect(0, 0, w, h));
    invalidate_paint(v);
  }
}

static Value api_window_get_size(Value v) {
  return zx_props("width", control_get(v, zx("resizeW"), zx(alloc_width(v))), "height",
                  control_get(v, zx("resizeH"), zx(alloc_height(v))));
}

static void api_widget_set_allocation(Value v, Value a) {
  zx_set(v, "allocation", a);
}

static void api_widget_set_clip(Value v, Value a) {
  zx_set(v, "clip", a);
}

static Value api_widget_get_clip(Value v) {
  return control_get(v, zx("clip"), bounds(v));
}

static Value api_widget_intersect(Value v, Value a) {
  return intersection(bounds(v), a);
}

static void api_widget_size_allocate_with_baseline(Value v, Value a, double baseline) {
  allocate(v, a);
  zx_set(v, "baseline", baseline);
}

static double api_widget_get_allocated_baseline(Value v) {
  return zx_number(control_get(v, zx("baseline"), zx(-1)));
}

static Value api_widget_get_allocated_size(Value v) {
  return zx_props("allocation", bounds(v), "baseline",
                  api_widget_get_allocated_baseline(v));
}

static Value api_widget_get_valign_with_baseline(Value v) {
  return zx(get_valign(v));
}

static void api_widget_add_events(Value v, double mask) {
  zx_set(v, "widget_events", (int)metric(v, zx("widget_events")) | (int)mask);
}

static void api_container_foreach(Value v, Value callback, Value data) {
  Value kids = box_children(v);
  for (int i = 0; i < zxv_length(kids); i++) {
    zx_call(callback, zx_get(kids, i), data);
  }
}

static void api_container_set_focus_chain(Value v, Value chain) {
  zx_set(v, "chain", zxv_range(chain, 0, zxv_length(chain)));
}

static Value api_container_get_focus_chain(Value v) {
  Value chain = zx_get(v, "chain");
  return zxv_truth(chain) ? zxv_range(chain, 0, zxv_length(chain)) : zx_null();
}

static void api_container_unset_focus_chain(Value v) {
  zx_set(v, "chain", zx_null());
}

static Value api_widget_list_mnemonic_labels(Value v) {
  Value list = zx_get(v, "labels");
  return zxv_truth(list) ? zxv_range(list, 0, zxv_length(list)) : zx_array();
}

static void api_widget_add_mnemonic_label(Value v, Value label) {
  Value list = api_widget_list_mnemonic_labels(v);
  if (zxv_index(list, label, 0) < 0) {
    zxv_append(list, label);
    zx_set(v, "labels", list);
  }
}

static void api_widget_remove_mnemonic_label(Value v, Value label) {
  Value list = api_widget_list_mnemonic_labels(v);
  int i = zxv_index(list, label, 0);
  if (i >= 0) {
    zxv_splice(list, i, 1, zxv_undefined());
    zx_set(v, "labels", list);
  }
}

static Value entry_icon(Value v, double i) {
  Value key = i ? zx("secondaryIcon") : zx("primaryIcon");
  Value slot = zx_get(v, key);
  if (!zxv_truth(slot)) {
    slot = zx_object();
    zx_set(v, key, slot);
  }
  return slot;
}

static Value image_read(Value v, int type) {
  return metric(v, zx("storage")) == type ? zx_get(v, "source") : zx_null();
}

static void api_image_clear(Value v) {
  image_assign(v, 0, zx_null(), zx(0));
}
