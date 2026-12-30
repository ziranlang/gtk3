#ifndef GTK3_LAYOUT_H
#define GTK3_LAYOUT_H

static double metric(Value obj, Value name) {
  Value x = zx_get(obj, name);
  return zxv_is_number(x) ? zx_number(x) : 0;
}

static double larger(double a, double b) {
  return a > b ? a : b;
}

static Value drawing_area(void) {
  return widget();
}

static Value button_label(Value text) {
  Value v = button_new();
  set_text(v, text);
  return v;
}

static Value window_new(double type) {
  Value v = widget();
  zx_set(v, "gtkClass", "GtkWindow");
  zx_set(v, "window", 1);
  track_window(v);
  zx_set(v, "type", type);
  zx_set(v, "title", zx_null());
  zx_set(v, "defaultWidth", -1);
  zx_set(v, "defaultHeight", -1);
  return v;
}

static void window_title(Value v, Value title) {
  zx_set(v, "title", title);
}

static Value get_title(Value v) {
  return zx_get(v, "title");
}

static double window_type(Value v) {
  return metric(v, zx("type"));
}

static void default_size(Value v, double width, double height) {
  if (width >= -1 && height >= -1) {
    zx_set(v, "defaultWidth", width == 0 ? 1 : width);
    zx_set(v, "defaultHeight", height == 0 ? 1 : height);
  }
}

static Value get_default_size(Value v) {
  return zx_props("width", zx_get(v, "defaultWidth"), "height",
                  zx_get(v, "defaultHeight"));
}

static Value bin_child(Value v) {
  Value a = zx_get(v, "children");
  if (zxv_length(a)) {
    return zx_get(a, 0);
  }
  return zx_null();
}

static double border(Value v) {
  return metric(v, zx("border"));
}

static void set_border(Value v, double width) {
  if (width >= 0 && width <= 65535) {
    zx_set(v, "border", width);
  }
}

static Value packing(Value box, Value child) {
  if (!zx_equal(parent(child), box)) {
    return zx_null();
  }
  return zx_props("expand", zx_bool(zxv_truth(zx_get(child, "packExpand"))), "fill",
                  zx_bool(!zxv_truth(zx_get(child, "noFill"))), "padding",
                  metric(child, zx("packPad")), "pack_type", metric(child, zx("end")));
}

static void set_packing(Value box, Value child, Value expand, Value fill, double pad,
                        double end) {
  if (!zx_equal(parent(child), box) || pad < 0) {
    return;
  }
  zx_set(child, "packExpand", zx_bool(zxv_truth(expand)));
  zx_set(child, "noFill", zx_bool(!zxv_truth(fill)));
  zx_set(child, "packPad", pad);
  zx_set(child, "end", end == 1 ? 1 : 0);
}

static void pack_start(Value box, Value child, Value expand, Value fill, double pad) {
  if (zxv_truth(parent(child))) {
    return;
  }
  add_child(box, child);
  set_packing(box, child, expand, fill, pad, 0);
}

static void pack_end(Value box, Value child, Value expand, Value fill, double pad) {
  if (zxv_truth(parent(child))) {
    return;
  }
  add_child(box, child);
  set_packing(box, child, expand, fill, pad, 1);
}

static void reorder_child(Value v, Value child, double pos) {
  Value items = zx_get(v, "children");
  int i = zxv_index(items, child, 0);
  if (i < 0) {
    return;
  }
  zxv_splice(items, i, 1, zxv_undefined());
  if (pos < 0 || pos > zxv_length(items)) {
    pos = zxv_length(items);
  }
  zxv_splice(items, pos, 0, zx_list(child));
}

static Value box_children(Value v) {
  Value items = children(v), out = zx_array();
  for (int end = 0; end < 2; end++) {
    for (int i = 0; i < zxv_length(items); i++) {
      Value c = zx_get(items, end ? zxv_length(items) - 1 - i : i);
      if (metric(c, zx("end")) == end) {
        zxv_append(out, c);
      }
    }
  }
  return out;
}

static void intrinsic(Value v, double w, double h) {
  if (w >= 0 && h >= 0) {
    zx_set(v, "contentWidth", w);
    zx_set(v, "contentHeight", h);
  }
}

static void accel_measure_label(Value label);

static double leaf_size(Value v, int vertical) {
  if (!vertical && zx_equal(zx_get(v, "gtkClass"), "GtkAccelLabel")) {
    accel_measure_label(v);
  }
  Value measured = zx_get(v, vertical ? zx("contentHeight") : zx("contentWidth"));
  if (zxv_is_number(measured)) {
    return zx_number(measured);
  }
  if (zxv_truth(zx_get(v, "entry"))) {
    return vertical ? 34 : 168;
  }
  Value text = zx_get(v, "text");
  int button = zxv_truth(zx_get(v, "button"));
  if (vertical) {
    return button ? 34 : (zxv_is_string(text) ? 17 : 0);
  }
  double w = zxv_is_string(text) ? zxv_length(text) * 8 : 0;
  return button ? larger(36, w + 34) : w;
}

static double margin(Value v, int axis, int end) {
  return metric(v, axis ? (end ? zx("bottom") : zx("top"))
                        : (end ? zx("endMargin") : zx("start")));
}

static double preferred(Value v, int axis) {
  if (!zxv_truth(visible(v)) && !zxv_truth(zx_get(v, "window"))) {
    return 0;
  }
  Value items = zx_get(v, "children");
  double result = leaf_size(v, axis), sum = 0, largest = 0;
  int n = 0;
  int along = zxv_truth(zx_get(v, "box")) && get_orientation(v) == axis;
  for (int i = 0; i < zxv_length(items); i++) {
    Value c = zx_get(items, i);
    if (!zxv_truth(visible(c))) {
      continue;
    }
    double size = preferred(c, axis);
    if (along) {
      size += 2 * metric(c, zx("packPad"));
    }
    sum += size;
    largest = larger(largest, size);
    n++;
  }
  if (along && n) {
    result =
        (zxv_truth(get_homogeneous(v)) ? largest * n : sum) + (n - 1) * get_spacing(v);
  } else {
    result = larger(result, largest);
  }
  result = larger(result + 2 * border(v), metric(v, axis ? zx("height") : zx("width")));
  return result + margin(v, axis, 0) + margin(v, axis, 1);
}

static Value pref_axis(Value v, int axis) {
  double n = preferred(v, axis);
  return zx_props("minimum", n, "natural", n);
}

static Value pref_width(Value v) {
  return pref_axis(v, 0);
}

static Value pref_height(Value v) {
  return pref_axis(v, 1);
}

static Value requisition(Value v) {
  return zx_props("width", preferred(v, 0), "height", preferred(v, 1));
}

static Value pref_size(Value v) {
  return zx_props("minimum", requisition(v), "natural", requisition(v));
}

static Value bounds(Value v) {
  Value box = zx_get(v, "allocation");
  if (!zxv_truth(box)) {
    return rect(-1, -1, 1, 1);
  }
  return rect(metric(box, zx("x")), metric(box, zx("y")), metric(box, zx("width")),
              metric(box, zx("height")));
}

static double alloc_width(Value v) {
  return metric(bounds(v), zx("width"));
}

static double alloc_height(Value v) {
  return metric(bounds(v), zx("height"));
}

static Value expands(Value v, double axis) {
  Value name = axis ? zx("vexpand") : zx("hexpand");
  Value flag = zx_get(v, name);
  if (!zxv_truth(visible(v))) {
    return zx_bool(0);
  }
  if (!zx_equal(flag, zxv_undefined())) {
    return flag;
  }
  Value items = zx_get(v, "children");
  for (int i = 0; i < zxv_length(items); i++) {
    Value child = zx_get(items, i);
    if (zxv_truth(expands(child, axis))) {
      return zx_bool(1);
    }
  }
  return zx_bool(0);
}

static int flexible(Value c, int axis) {
  return zxv_truth(zx_get(c, "packExpand")) || zxv_truth(expands(c, axis));
}

static void allocate(Value v, Value area) {
  if (!zxv_truth(visible(v))) {
    return;
  }
  Value box = bounds(v), next = rect(0, 0, 1, 1);
  for (int axis = 0; axis < 2; axis++) {
    Value dim = axis ? zx("height") : zx("width"), coord = axis ? zx("y") : zx("x");
    double start = margin(v, axis, 0), end = margin(v, axis, 1),
           pos = metric(area, coord) + start, extent = metric(area, dim) - start - end;
    double align = metric(v, axis ? zx("valign") : zx("halign")),
           request = preferred(v, axis) - start - end;
    if (align > 0 && align < 4 && extent > request) {
      if (align == 2) {
        pos += extent - request;
      }
      if (align == 3) {
        pos += (int)((extent - request) / 2);
      }
      extent = request;
    }
    zx_set(next, coord, pos + border(v));
    zx_set(next, dim, larger(1, extent - 2 * border(v)));
  }
  zx_set(v, "allocation", next);
  int vertical = metric(v, zx("orientation")) == 1;
  double x = metric(next, zx("x")), y = metric(next, zx("y")),
         w = metric(next, zx("width")), h = metric(next, zx("height"));
  Value items = children(v);
  for (int j = zxv_length(items) - 1; j >= 0; j--) {
    Value flag = zx_get(zx_get(items, j), "gtk_child_visible");
    if (zx_equal(flag, zx_bool(0))) {
      zxv_splice(items, j, 1, zxv_undefined());
    }
  }
  if (zx_equal(zx_get(v, "gtkClass"), "GtkFixed") ||
      zx_equal(zx_get(v, "gtkClass"), "GtkLayout")) {
    for (int i = 0; i < zxv_length(items); i++) {
      Value c = zx_get(items, i);
      allocate(c, rect(x + metric(c, zx("fixedX")), y + metric(c, zx("fixedY")),
                       preferred(c, 0), preferred(c, 1)));
    }
    if (!zxv_truth(rectangle_equal(box, next))) {
      dispatch(v, zx("size-allocate"), 1, bounds(v), zx_null(), zx_null());
    }
    return;
  }
  if (zx_equal(zx_get(v, "gtkClass"), "GtkGrid") ||
      zx_equal(zx_get(v, "gtkClass"), "GtkTable") ||
      zx_equal(zx_get(v, "gtkClass"), "GtkFlowBox")) {
    int flow = zx_equal(zx_get(v, "gtkClass"), "GtkFlowBox"), n = zxv_length(items),
        columns = larger(1, metric(v, zx("gtk_columns"))),
        rows = larger(1, metric(v, zx("gtk_rows")));
    double dx = metric(v, zx("gtk_column_spacing")),
           dy = metric(v, zx("gtk_row_spacing"));
    if (flow) {
      int max = zxv_is_number(zx_get(v, "gtk_max_children_per_line"))
                    ? metric(v, zx("gtk_max_children_per_line"))
                    : 7;
      columns = larger(1, n < max ? n : max);
      rows = larger(1, (n + columns - 1) / columns);
    } else {
      for (int i = 0; i < n; i++) {
        Value a = zx_get(zx_get(items, i), "gridArea");
        if (zxv_truth(a)) {
          columns = larger(columns, metric(a, zx("x")) + metric(a, zx("width")));
          rows = larger(rows, metric(a, zx("y")) + metric(a, zx("height")));
        }
      }
    }
    double cw = (w + dx) / columns, rh = (h + dy) / rows;
    for (int i = 0; i < n; i++) {
      Value c = zx_get(items, i),
            r = flow ? rect(i % columns, i / columns, 1, 1) : zx_get(c, "gridArea");
      if (zxv_truth(r)) {
        allocate(c, rect(x + metric(r, zx("x")) * cw, y + metric(r, zx("y")) * rh,
                         cw * metric(r, zx("width")) - dx,
                         rh * metric(r, zx("height")) - dy));
      }
    }
    if (!zxv_truth(rectangle_equal(box, next))) {
      dispatch(v, zx("size-allocate"), 1, bounds(v), zx_null(), zx_null());
    }
    return;
  }
  int count = 0, flex = 0;
  double needed = 0;
  for (int i = 0; i < zxv_length(items); i++) {
    Value c = zx_get(items, i);
    if (!zxv_truth(visible(c))) {
      continue;
    }
    count++;
    if (flexible(c, vertical)) {
      flex++;
    }
    needed += preferred(c, vertical) + 2 * metric(c, zx("packPad"));
  }
  double gap = metric(v, zx("spacing")),
         available = (vertical ? h : w) - gap * (count - 1),
         extra = larger(0, available - needed), front = vertical ? y : x,
         back = front + (vertical ? h : w);
  int same = zxv_truth(get_homogeneous(v));
  int parts = same ? count : flex;
  double pool = same ? available : extra;
  int share = parts ? (int)(pool / parts) : 0, remainder = pool - share * parts;
  for (int group = 0; group < 2; group++) {
    for (int i = 0; i < zxv_length(items); i++) {
      Value c = zx_get(items, i);
      if (!zxv_truth(visible(c)) || metric(c, zx("end")) != group) {
        continue;
      }
      if (!zxv_truth(zx_get(v, "box"))) {
        allocate(c, rect(x, y, w, h));
        continue;
      }
      double pad = metric(c, zx("packPad")), request = preferred(c, vertical),
             slot = same ? 0 : request + 2 * pad;
      if (same || flexible(c, vertical)) {
        slot += share;
        if (remainder > 0) {
          slot++;
          remainder--;
        }
      }
      double pos = group ? back - slot : front;
      if (group) {
        back -= slot + gap;
      } else {
        front += slot + gap;
      }
      double length = larger(1, slot - 2 * pad);
      if (zxv_truth(zx_get(c, "noFill"))) {
        pos += (int)((slot - request) / 2);
        length = request;
      } else {
        pos += pad;
      }
      allocate(c, vertical ? rect(x, pos, w, length) : rect(pos, y, length, h));
    }
  }
  if (!zxv_truth(rectangle_equal(box, next))) {
    dispatch(v, zx("size-allocate"), 1, bounds(v), zx_null(), zx_null());
  }
}

static double get_margin_start(Value v) {
  return metric(v, zx("start"));
}

static void set_margin_start(Value v, double x) {
  zx_set(v, "start", x);
}

static double get_margin_end(Value v) {
  return metric(v, zx("endMargin"));
}

static void set_margin_end(Value v, double x) {
  zx_set(v, "endMargin", x);
}

static double get_margin_top(Value v) {
  return metric(v, zx("top"));
}

static void set_margin_top(Value v, double x) {
  zx_set(v, "top", x);
}

static double get_margin_bottom(Value v) {
  return metric(v, zx("bottom"));
}

static void set_margin_bottom(Value v, double x) {
  zx_set(v, "bottom", x);
}

static double get_halign(Value v) {
  return metric(v, zx("halign"));
}

static void set_halign(Value v, double x) {
  zx_set(v, "halign", x);
}

static double get_valign(Value v) {
  return metric(v, zx("valign"));
}

static void set_valign(Value v, double x) {
  zx_set(v, "valign", x);
}

static Value get_hexpand(Value v) {
  return zx_bool(zxv_truth(zx_get(v, "hexpand")));
}

static void set_hexpand(Value v, Value x) {
  zx_set(v, "gtk_hexpand_set", zx_bool(1));
  zx_set(v, "hexpand", zx_bool(zxv_truth(x)));
}

static Value get_vexpand(Value v) {
  return zx_bool(zxv_truth(zx_get(v, "vexpand")));
}

static void set_vexpand(Value v, Value x) {
  zx_set(v, "gtk_vexpand_set", zx_bool(1));
  zx_set(v, "vexpand", zx_bool(zxv_truth(x)));
}
#endif
