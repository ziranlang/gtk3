// The same allocation drives painting, hit testing and range geometry queries.
static Value level_offsets(Value v) {
  Value offsets = zx_get(v, "offsets");
  if (!zxv_truth(offsets)) {
    offsets = zx_props("low", 0.25, "high", 0.75, "full", 1);
    zx_set(v, "offsets", offsets);
  }
  return offsets;
}

static void api_level_bar_add_offset_value(Value v, Value name, double x) {
  if (x >= metric(v, zx("gtk_min_value")) &&
      x <= zx_number(control_get(v, zx("gtk_max_value"), zx(1)))) {
    zx_set(level_offsets(v), name, x);
    invalidate_paint(v);
    dispatch(v, zx("offset-changed"), 1, name, zx_null(), zx_null());
  }
}

static Value api_level_bar_get_offset_value(Value v, Value name) {
  return control_get(level_offsets(v), name, zx_null());
}

static void api_level_bar_remove_offset_value(Value v, Value name) {
  zx_set(level_offsets(v), name, zxv_undefined());
  invalidate_paint(v);
}

static void api_scale_add_mark(Value v, double x, double pos, Value label) {
  Value marks = control_get(v, zx("marks"), zx_array());
  zxv_append(marks, zx_props("value", x, "position", pos, "label", label));
  zx_set(v, "marks", marks);
  invalidate_paint(v);
}

static void api_scale_clear_marks(Value v) {
  zx_set(v, "marks", zx_array());
  invalidate_paint(v);
}

static Value api_range_get_range_rect(Value v) {
  return rect(0, 0, alloc_width(v), alloc_height(v));
}

static double track_fraction(Value v, double x) {
  Value a = adjustment_for(v);
  double span = get_upper(a) - get_page_size(a) - get_lower(a);
  double t = span > 0 ? clamp((x - get_lower(a)) / span, 0, 1) : 0;
  return zxv_truth(zx_get(v, "gtk_inverted")) ? 1 - t : t;
}

static double thumb_size(Value v, double length) {
  Value a = adjustment_for(v);
  double span = get_upper(a) - get_lower(a);
  double n = span > 0 ? length * get_page_size(a) / span : length;
  return clamp(larger(14, n), 0, length);
}

static Value api_range_get_slider_range(Value v) {
  double len = get_orientation(v) ? alloc_height(v) : alloc_width(v);
  double thumb = thumb_size(v, len),
         start = (len - thumb) * track_fraction(v, range_read(v));
  return zx_props("start", start, "end", start + thumb);
}

static void track_move(Value v, Value e) {
  if (!zxv_truth(zx_get(v, "sliding")) || !zxv_truth(is_sensitive(v))) {
    return;
  }
  Value a = adjustment_for(v);
  int vert = get_orientation(v) != 0;
  double len = vert ? alloc_height(v) : alloc_width(v), thumb = thumb_size(v, len);
  if (len <= thumb) {
    return;
  }
  double coord =
      metric(e, vert ? zx("clientY") : zx("clientX")) - metric(v, zx("trackOrigin"));
  double t = clamp((coord - thumb / 2) / (len - thumb), 0, 1);
  if (zxv_truth(zx_get(v, "gtk_inverted"))) {
    t = 1 - t;
  }
  range_write(v, get_lower(a) + t * (get_upper(a) - get_page_size(a) - get_lower(a)));
  redraw(v);
}

static void track_down(Value v, Value e) {
  if (metric(e, zx("button")) != 0 || !zxv_truth(is_sensitive(v))) {
    return;
  }
  Value b = zx_get(e, "box");
  if (!zxv_truth(b)) {
    b = bounds(v);
  }
  zx_set(v, "trackOrigin", metric(b, get_orientation(v) ? zx("y") : zx("x")));
  zx_set(v, "sliding", 1);
  track_move(v, e);
}

static void track_up(Value v) {
  zx_set(v, "sliding", 0);
}

static Value input_key(Value v, Value e) {
  if (!zxv_truth(is_sensitive(v))) {
    return zx_bool(0);
  }
  Value key = zx_get(e, "key");
  if (zxv_truth(zx_get(v, "toggle")) || zx_equal(zx_get(v, "gtkClass"), "GtkSwitch")) {
    if (zx_equal(key, " ") || zx_equal(key, "Enter")) {
      pressed(v);
      return zx_bool(1);
    }
    return zx_bool(0);
  }
  Value a = adjustment_for(v);
  double value = range_read(v), step = get_step_increment(a),
         page = get_page_increment(a);
  if (zxv_truth(zx_get(v, "gtk_inverted"))) {
    step = -step;
    page = -page;
  }
  if (zx_equal(key, "Home")) {
    value = get_lower(a);
  } else if (zx_equal(key, "End")) {
    value = get_upper(a);
  } else if (zx_equal(key, "PageUp")) {
    value += page;
  } else if (zx_equal(key, "PageDown")) {
    value -= page;
  } else if (zx_equal(key, "ArrowRight") || zx_equal(key, "ArrowUp")) {
    value += step;
  } else if (zx_equal(key, "ArrowLeft") || zx_equal(key, "ArrowDown")) {
    value -= step;
  } else {
    return zx_bool(0);
  }
  range_write(v, value);
  redraw(v);
  return zx_bool(1);
}

static void input_part(Value nodes, double x, double y, double w, double h, Value color,
                       double radius, Value text) {
  if (w <= 0 || h <= 0) {
    return;
  }
  Value css =
      zx_join(position_css(x, y, w, h), "pointer-events:none;background-color:", color,
              ";border-radius:", zxv_to_string(zx(radius)),
              "px;text-align:center;line-height:", zxv_to_string(zx(h)), "px;");
  zxv_append(nodes, zx_element("div", zx_props("style", css),
                               zxv_is_string(text) ? zx_list(text) : zx_array()));
}

static void track_part(Value nodes, int vertical, double p, double q, double len,
                       double size, Value color) {
  input_part(nodes, vertical ? q : p, vertical ? p : q, vertical ? size : len,
             vertical ? len : size, color, 3, zx_null());
}

static Value input_face(Value v, Value props) {
  Value cls = zx_get(v, "gtkClass"), nodes = zx_array();
  if (zx_equal(cls, "GtkImage")) {
    observe_paint(v);
    paint_pixbuf(nodes, zx_get(v, "source"), alloc_width(v), alloc_height(v));
    return zx_element("div", props, nodes);
  }
  int sw = zx_equal(cls, "GtkSwitch"), radio = zx_equal(cls, "GtkRadioButton"),
      track = metric(v, zx("track"));
  if (!sw && !radio && !zx_equal(cls, "GtkCheckButton") && !track) {
    return zx_null();
  }
  observe_paint(v);
  double w = alloc_width(v), h = alloc_height(v);
  Value blue = zxv_truth(is_sensitive(v)) ? zx("#3584e4") : zx("#929595");
  if (track != 2) {
    zx_set(props, "tabIndex", 0);
    zx_set(props, "onKeyDown", zx_bind(input_key, v));
  }
  if (!track) {
    int active = zxv_truth(get_active(v));
    zx_set(props, "role", sw ? zx("switch") : (radio ? zx("radio") : zx("checkbox")));
    zx_set(props, "aria-checked", zx_bool(active));
    zx_set(props, "onClick", zx_bind(pressed, v));
    double x = sw ? (w - 46) / 2 : 5, y = (h - 18) / 2;
    input_part(nodes, x, y, sw ? 46 : 18, 18, active ? blue : zx("#b6b6b3"),
               sw || radio ? 10 : 3, zx_null());
    if (sw) {
      input_part(nodes, x + (active ? 30 : 2), y + 2, 14, 14, zx("#fff"), 8, zx_null());
    } else {
      if (!active || radio) {
        input_part(nodes, x + 3, y + 3, 12, 12, zx("#fff"), radio ? 6 : 1, zx_null());
      }
      if (active) {
        input_part(nodes, x + 5, y + 5, 8, 8, radio ? blue : zx("#fff"), radio ? 4 : 1,
                   zx_null());
      }
      input_part(nodes, 26, 0, w - 26, h, zx("transparent"), 0, text_of(v));
    }
    return zx_element("div", props, nodes);
  }
  int vertical = get_orientation(v) != 0;
  double length = vertical ? h : w, mid = (vertical ? w : h) / 2;
  double low = 0, high = 1, x = 0;
  Value label = zx_null();
  if (track == 1) {
    Value a = adjustment_for(v);
    observe_paint(a);
    low = get_lower(a);
    high = get_upper(a) - get_page_size(a);
    x = range_read(v);
    zx_set(props, "role", "slider");
    zx_set(props, "onPointerDown", zx_bind(track_down, v));
    zx_set(props, "onPointerMove", zx_bind(track_move, v));
    zx_set(props, "onPointerUp", zx_bind(track_up, v));
    zx_set(props, "onPointerCancel", zx_bind(track_up, v));
    Value slider = api_range_get_slider_range(v);
    double start = metric(slider, zx("start")), end = metric(slider, zx("end"));
    track_part(nodes, vertical, 0, mid - 2, length, 4, zx("#deddda"));
    track_part(nodes, vertical, start, mid - 7, end - start, 14, blue);
    Value marks = control_get(v, zx("marks"), zx_array());
    for (int i = 0; i < zxv_length(marks); i++) {
      Value mark = zx_get(marks, i);
      double p =
          (length - (end - start)) * track_fraction(v, metric(mark, zx("value"))) +
          (end - start) / 2;
      track_part(nodes, vertical, p,
                 mid + (metric(mark, zx("position")) == 2 ? -13 : 7), 1, 6,
                 zx("#555753"));
    }
    if (zx_equal(cls, "GtkScale") &&
        zxv_truth(control_get(v, zx("gtk_draw_value"), zx_bool(1)))) {
      input_part(nodes, 0, 0, w, 14, zx("transparent"), 0, zxv_to_string(zx(x)));
    }
  } else {
    int level = zx_equal(cls, "GtkLevelBar");
    zx_set(props, "role", level ? zx("meter") : zx("progressbar"));
    if (level) {
      low = metric(v, zx("gtk_min_value"));
      high = zx_number(control_get(v, zx("gtk_max_value"), zx(1)));
      x = metric(v, zx("gtk_value"));
      Value thresholds = level_offsets(v);
      if (x <= metric(thresholds, zx("low"))) {
        blue = zx("#e5a50a");
      } else if (x >= metric(thresholds, zx("full"))) {
        blue = zx("#2ec27e");
      }
    } else {
      x = metric(v, zx("gtk_fraction"));
      if (zxv_truth(zx_get(v, "gtk_show_text"))) {
        label = zx_get(v, "gtk_text");
        if (!zxv_is_string(label)) {
          label = zx_join(zxv_to_string(zx((int)(x * 100 + 0.5))), " %");
        }
      }
    }
    double f = high > low ? clamp((x - low) / (high - low), 0, 1) : 0, start = 0;
    if (zxv_is_number(zx_get(v, "pulse"))) {
      f = 0.2;
      start = 0.8 * metric(v, zx("pulse"));
    }
    if (zxv_truth(zx_get(v, "gtk_inverted"))) {
      start = 1 - start - f;
    }
    track_part(nodes, vertical, 0, mid - 4, length, 8, zx("#deddda"));
    track_part(nodes, vertical, length * start, mid - 4, length * f, 8, blue);
    if (zxv_is_string(label)) {
      input_part(nodes, 0, 0, w, h, zx("transparent"), 0, label);
    }
  }
  zx_set(props, "aria-valuemin", low);
  zx_set(props, "aria-valuemax", high);
  zx_set(props, "aria-valuenow", x);
  return zx_element("div", props, nodes);
}
