#ifndef GTK3_AREA_H
#define GTK3_AREA_H

// GTK 3.24.49 cell layouts use the same renderer list as columns and icon views.
static Value api_cell_layout_get_area(Value l) {
  Value a = zx_get(l, "gtk_area");
  return zxv_truth(a) ? a : l;
}

static Value api_cell_area_has_renderer(Value a, Value c) {
  return zx_bool(zxv_index(renderers(a), c, 0) >= 0);
}

static void area_pack(Value a, Value c, Value expand, Value align, Value fixed,
                      int end) {
  if (zxv_truth(zx_get(c, "layout"))) {
    return;
  }
  pack_cell(a, c, expand, end);
  zx_set(c, "align", align);
  zx_set(c, "fixed-size", fixed);
}

static void api_cell_area_box_pack_start(Value a, Value c, Value e, Value l, Value f) {
  area_pack(a, c, e, l, f, 0);
}

static void api_cell_area_box_pack_end(Value a, Value c, Value e, Value l, Value f) {
  area_pack(a, c, e, l, f, 1);
}

static void api_cell_area_add(Value a, Value c) {
  area_pack(a, c, zx_bool(0), zx_bool(0), zx_bool(1), 0);
}

static void api_cell_area_foreach(Value a, Value cb, Value data) {
  Value list = list_cells(a);
  for (int i = 0; i < zxv_length(list); i++) {
    if (zxv_truth(zx_call(cb, zx_get(list, i), data))) {
      break;
    }
  }
}

static double api_cell_area_attribute_get_column(Value a, Value c, Value name) {
  return zxv_truth(api_cell_area_has_renderer(a, c)) &&
                 zxv_index(zx_get(c, "names"), name, 0) >= 0
             ? metric(zx_get(c, "attributes"), name)
             : -1;
}

static void api_cell_area_attribute_connect(Value a, Value c, Value name, double col) {
  if (api_cell_area_attribute_get_column(a, c, name) < 0) {
    add_attr(a, c, name, col);
  }
}

static void api_cell_area_attribute_disconnect(Value a, Value c, Value name) {
  Value names = zx_get(c, "names");
  int i = zxv_index(names, name, 0);
  if (i >= 0 && zxv_truth(api_cell_area_has_renderer(a, c))) {
    zxv_splice(names, i, 1, zxv_undefined());
    zx_set(zx_get(c, "attributes"), name, zxv_undefined());
  }
}

static void api_cell_layout_set_attributes(Value l, Value c, Value attrs) {
  Value a = api_cell_layout_get_area(l), keys = zxv_property_keys(attrs);
  clear_attrs(a, c);
  for (int i = 0; i < zxv_length(keys); i++) {
    Value k = zx_get(keys, i);
    add_attr(a, c, k, metric(attrs, k));
  }
}

static Value api_cell_area_get_current_path_string(Value a) {
  return control_get(a, zx("cellPath"), zx_null());
}

static void api_cell_area_apply_attributes(Value a, Value m, Value it, Value expander,
                                           Value expanded) {
  if (!zxv_truth(valid_iter(m, it))) {
    return;
  }
  zx_set(a, "cellPath", path_string(model_path(m, it)));
  apply_cells(a, m, it, expander, expanded);
  dispatch(a, zx("apply-attributes"), 3, m, it, expander);
}

static Value api_cell_area_get_focus_cell(Value a) {
  return control_get(a, zx("focusCell"), zx_null());
}

static void api_cell_area_set_focus_cell(Value a, Value c) {
  if (zxv_truth(c) && !zxv_truth(api_cell_area_has_renderer(a, c))) {
    return;
  }
  zx_set(a, "focusCell", c);
  dispatch(a, zx("focus-changed"), 2, c, api_cell_area_get_current_path_string(a),
           zx_null());
}

static Value area_siblings(Value c) {
  Value s = zx_get(c, "focusSiblings");
  if (!zxv_truth(s)) {
    s = zx_array();
    zx_set(c, "focusSiblings", s);
  }
  return s;
}

static Value api_cell_area_get_focus_siblings(Value a, Value c) {
  return zxv_truth(api_cell_area_has_renderer(a, c)) ? path_copy(area_siblings(c))
                                                     : zx_array();
}

static Value api_cell_area_is_focus_sibling(Value a, Value c, Value s) {
  return zx_bool(zxv_truth(api_cell_area_has_renderer(a, c)) &&
                 zxv_index(area_siblings(c), s, 0) >= 0);
}

static Value api_cell_area_get_focus_from_sibling(Value a, Value s) {
  Value list = renderers(a);
  for (int i = 0; i < zxv_length(list); i++) {
    Value c = zx_get(list, i);
    if (zxv_truth(api_cell_area_is_focus_sibling(a, c, s))) {
      return c;
    }
  }
  return zx_null();
}

static void api_cell_area_add_focus_sibling(Value a, Value c, Value s) {
  if (!zx_equal(c, s) && zxv_truth(api_cell_area_has_renderer(a, c)) &&
      zxv_truth(api_cell_area_has_renderer(a, s)) &&
      !zxv_truth(api_cell_area_is_focus_sibling(a, c, s))) {
    zxv_splice(area_siblings(c), 0, 0, zx_list(s));
  }
}

static void api_cell_area_remove_focus_sibling(Value a, Value c, Value s) {
  Value list = area_siblings(c);
  if (zxv_truth(api_cell_area_is_focus_sibling(a, c, s))) {
    zxv_splice(list, zxv_index(list, s, 0), 1, zxv_undefined());
  }
}

static void api_cell_area_remove(Value a, Value c) {
  if (!zxv_truth(api_cell_area_has_renderer(a, c))) {
    return;
  }
  Value list = renderers(a);
  for (int i = 0; i < zxv_length(list); i++) {
    api_cell_area_remove_focus_sibling(a, zx_get(list, i), c);
  }
  zx_set(c, "focusSiblings", zx_array());
  if (zx_equal(api_cell_area_get_focus_cell(a), c)) {
    api_cell_area_set_focus_cell(a, zx_null());
  }
  drop_cell(a, c);
}

static Value area_next(Value a, Value current, int step) {
  Value list = renderers(a);
  int i = zxv_index(list, current, 0);
  if (i < 0 && step < 0) {
    i = zxv_length(list);
  }
  for (i += step; i >= 0 && i < zxv_length(list); i += step) {
    Value c = zx_get(list, i);
    if (zxv_truth(can_activate_cell(c)) &&
        !zxv_truth(api_cell_area_get_focus_from_sibling(a, c))) {
      return c;
    }
  }
  return zx_null();
}

static Value api_cell_area_is_activatable(Value a) {
  return zx_bool(zxv_truth(area_next(a, zx_null(), 1)));
}

static int area_vertical(Value a) {
  return metric(a, zx("orientation")) == 1;
}

static Value api_cell_area_focus(Value a, double dir) {
  Value old = api_cell_area_get_focus_cell(a);
  if (zxv_truth(old) && dir >= 2 && (dir < 4) != area_vertical(a)) {
    return zx_bool(0);
  }
  Value c = area_next(a, old, dir == 1 || dir == 2 || dir == 4 ? -1 : 1);
  api_cell_area_set_focus_cell(a, c);
  return zx_bool(zxv_truth(c));
}

// Native varargs are represented by property maps and arrays of requested names.
static Value area_specs(Value klass) {
  Value specs = zx_get(klass, "cellSpecs");
  if (!zxv_truth(specs)) {
    specs = zx_array();
    Value names = zx_list("expand", "align", "fixed-size", "pack-type");
    for (int i = 0; i < 4; i++) {
      zxv_append(specs, zx_props("name", zx_get(names, i), "id", i + 1, "default_value",
                                 i == 3 ? zx(0) : zx_bool(i == 2)));
    }
    zx_set(klass, "cellSpecs", specs);
  }
  return specs;
}

static Value api_cell_area_class_list_cell_properties(Value klass) {
  return path_copy(area_specs(klass));
}

static Value api_cell_area_class_find_cell_property(Value klass, Value key) {
  Value list = area_specs(klass);
  for (int i = 0; i < zxv_length(list); i++) {
    Value p = zx_get(list, i);
    if (zx_equal(zx_get(p, "name"), key)) {
      return p;
    }
  }
  return zx_null();
}

static void api_cell_area_class_install_cell_property(Value klass, double id,
                                                      Value spec) {
  if (id > 0 &&
      !zxv_truth(api_cell_area_class_find_cell_property(klass, zx_get(spec, "name")))) {
    zx_set(spec, "id", id);
    zxv_append(area_specs(klass), spec);
  }
}

static Value api_cell_area_cell_get_property(Value a, Value c, Value k) {
  Value p = api_cell_area_class_find_cell_property(a, k);
  if (!zxv_truth(p) || !zxv_truth(api_cell_area_has_renderer(a, c))) {
    return zx_null();
  }
  if (zx_equal(k, "pack-type")) {
    return zx(metric(c, zx("end")));
  }
  return control_get(c, k, zx_get(p, "default_value"));
}

static void api_cell_area_cell_set_property(Value a, Value c, Value k, Value v) {
  if (!zxv_truth(api_cell_area_has_renderer(a, c)) ||
      !zxv_truth(api_cell_area_class_find_cell_property(a, k))) {
    return;
  }
  if (zx_equal(k, "pack-type")) {
    zx_set(c, "end", zxv_truth(v) ? 1 : 0);
    cell_reorder(a, c, zxv_length(renderers(a)) - 1);
  } else {
    zx_set(c, k, v);
  }
}

static Value api_cell_area_cell_get(Value a, Value c, Value keys) {
  Value out = zx_object();
  for (int i = 0; i < zxv_length(keys); i++) {
    Value k = zx_get(keys, i);
    zx_set(out, k, api_cell_area_cell_get_property(a, c, k));
  }
  return out;
}

static void api_cell_area_cell_set(Value a, Value c, Value props) {
  Value keys = zxv_property_keys(props);
  for (int i = 0; i < zxv_length(keys); i++) {
    Value k = zx_get(keys, i);
    api_cell_area_cell_set_property(a, c, k, zx_get(props, k));
  }
}

static Value api_cell_area_cell_get_valist(Value a, Value c, Value first, Value rest) {
  Value keys = path_copy(rest);
  zxv_splice(keys, 0, 0, zx_list(first));
  return api_cell_area_cell_get(a, c, keys);
}

static void api_cell_area_cell_set_valist(Value a, Value c, Value key, Value args) {
  for (int i = 0; i < zxv_length(args) && zxv_truth(key); i += 2) {
    api_cell_area_cell_set_property(a, c, key, zx_get(args, i));
    key = zx_get(args, i + 1);
  }
}

static void api_cell_area_add_with_properties(Value a, Value c, Value props) {
  api_cell_area_add(a, c);
  api_cell_area_cell_set(a, c, props);
}

static Value area_pair(double minimum, double natural) {
  return zx_props("minimum", minimum, "natural", natural);
}

static Value area_dims(double width, double height) {
  return zx_props("width", width, "height", height);
}

static void api_cell_area_context_reset(Value ctx) {
  zx_set(ctx, "width", 0);
  zx_set(ctx, "height", 0);
  zx_set(ctx, "w", area_pair(0, 0));
  zx_set(ctx, "h", area_pair(0, 0));
  zx_set(ctx, "groups", zx_array());
  zx_set(ctx, "constrained", zx_object());
}

static Value api_cell_area_create_context(Value a) {
  Value ctx = zx_props("area", a);
  api_cell_area_context_reset(ctx);
  return ctx;
}

static Value api_cell_area_copy_context(Value a, Value old) {
  Value ctx = api_cell_area_create_context(a);
  zx_set(ctx, "groups", path_copy(zx_get(old, "groups")));
  return ctx;
}

static Value api_cell_area_context_get_area(Value ctx) {
  return zx_get(ctx, "area");
}

static void api_cell_area_context_allocate(Value ctx, double w, double h) {
  zx_set(ctx, "width", w);
  zx_set(ctx, "height", h);
}

static Value api_cell_area_context_get_allocation(Value ctx) {
  return area_dims(metric(ctx, zx("width")), metric(ctx, zx("height")));
}

static Value area_push(Value ctx, Value key, double m, double n) {
  Value old = zx_get(ctx, key);
  if (zxv_truth(old)) {
    m = larger(m, metric(old, zx("minimum")));
    n = larger(n, metric(old, zx("natural")));
  }
  Value size = area_pair(m, n);
  zx_set(ctx, key, size);
  return size;
}

static void api_cell_area_context_push_preferred_width(Value ctx, double m, double n) {
  area_push(ctx, zx("w"), m, n);
}

static void api_cell_area_context_push_preferred_height(Value ctx, double m, double n) {
  area_push(ctx, zx("h"), m, n);
}

static Value api_cell_area_context_get_preferred_width(Value ctx) {
  return zx_get(ctx, "w");
}

static Value api_cell_area_context_get_preferred_height(Value ctx) {
  return zx_get(ctx, "h");
}

static Value area_constraint(int vertical, double size) {
  return zx_join(vertical ? zx("h") : zx("w"), zxv_to_string(zx(size)));
}

static Value api_cell_area_context_get_preferred_width_for_height(Value ctx, double h) {
  return control_get(zx_get(ctx, "constrained"), area_constraint(0, h),
                     area_pair(0, 0));
}

static Value api_cell_area_context_get_preferred_height_for_width(Value ctx, double w) {
  return control_get(zx_get(ctx, "constrained"), area_constraint(1, w),
                     area_pair(0, 0));
}

static void api_cell_renderer_set_alignment(Value c, double x, double y) {
  if (x >= 0 && x <= 1 && y >= 0 && y <= 1) {
    zx_set(c, "xalign", x);
    zx_set(c, "yalign", y);
  }
}

static Value api_cell_renderer_get_alignment(Value c) {
  return zx_props(
      "xalign",
      control_get(c, zx("xalign"), zx(zx_equal(zx_get(c, "kind"), "text") ? 0 : 0.5)),
      "yalign", control_get(c, zx("yalign"), zx(0.5)));
}

static double api_cell_renderer_get_request_mode(Value c) {
  return metric(c, zx("requestMode"));
}

static double api_cell_renderer_get_state(Value c, Value w, double flags) {
  int state = (int)api_widget_get_state_flags(w) & ~(1 | 2 | 4 | 32);
  int f = flags;
  if (f & 1) {
    state |= 4;
  }
  if (f & 2) {
    state |= 2;
  }
  if ((f & 4) || !zxv_truth(renderer_get_sensitive(c))) {
    state |= 8;
  }
  if ((f & 16) && zxv_truth(api_widget_is_focus(w))) {
    state |= 32;
  }
  return state;
}

static void api_cell_renderer_text_set_fixed_height_from_font(Value c, double rows) {
  if (rows >= -1) {
    zx_set(c, "fontRows", rows);
  }
}

static void api_cell_renderer_class_set_accessible_type(Value klass, Value type) {
  zx_set(klass, "accessibleType", type);
}

// Match the ZX view's font metrics and use the renderer's explicit dimensions first.
static double area_extent(Value c, Value w, int vertical, double constraint) {
  Value kind = zx_get(c, "kind");
  double fixed = metric(c, vertical ? zx("fixedH") : zx("fixedW"));
  if (fixed >= 0) {
    return fixed;
  }
  double pad = 2 * metric(c, vertical ? zx("ypad") : zx("xpad"));
  if (zx_equal(kind, "spinner")) {
    return 16 + pad;
  }
  if (zx_equal(kind, "progress")) {
    return (vertical ? 19 : 36) + pad;
  }
  if (zx_equal(kind, "pixbuf")) {
    Value img = zx_get(c, "pixbuf");
    return pad + (zxv_truth(img) ? cell_extent(c, vertical) : 0);
  }
  if (zx_equal(kind, "text")) {
    double line = metric(w, zx("lineHeight"));
    if (line <= 0) {
      line = 19;
    }
    double width = zxv_truth(zx_get(c, "text"))
                       ? cell_extent(c, 0) - 2 * metric(c, zx("xpad"))
                       : 0;
    double wrap = metric(c, zx("wrap-width"));
    if (!vertical) {
      return pad + (wrap > 0 && width > wrap ? wrap : width);
    }
    double rows = metric(c, zx("fontRows"));
    if (rows <= 0) {
      rows = 1;
      if (wrap > 0) {
        if (constraint > 0) {
          wrap = larger(1, constraint - 2 * metric(c, zx("xpad")));
        }
        rows = larger(1, (int)((width + wrap - 1) / wrap));
      }
    }
    return pad + rows * line;
  }
  return cell_extent(c, vertical);
}

static Value api_cell_area_request_renderer(Value a, Value c, double orientation,
                                            Value w, double constraint) {
  double n = area_extent(c, w, orientation == 1, constraint);
  return area_pair(n, n);
}

static Value api_cell_renderer_get_preferred_width(Value c, Value w) {
  return api_cell_area_request_renderer(zx_null(), c, 0, w, -1);
}

static Value api_cell_renderer_get_preferred_height(Value c, Value w) {
  return api_cell_area_request_renderer(zx_null(), c, 1, w, -1);
}

static Value api_cell_renderer_get_preferred_width_for_height(Value c, Value w,
                                                              double h) {
  return api_cell_area_request_renderer(zx_null(), c, 0, w, h);
}

static Value api_cell_renderer_get_preferred_height_for_width(Value c, Value w,
                                                              double width) {
  return api_cell_area_request_renderer(zx_null(), c, 1, w, width);
}

static Value api_cell_renderer_get_preferred_size(Value c, Value w) {
  double x = area_extent(c, w, 0, -1), y = area_extent(c, w, 1, x);
  return zx_props("minimum", area_dims(x, y), "natural", area_dims(x, y));
}

static Value api_cell_renderer_get_size(Value c, Value w, Value r) {
  double x = 0, y = 0, width = area_extent(c, w, 0, -1),
         height = area_extent(c, w, 1, width);
  if (zxv_truth(r)) {
    Value align = api_cell_renderer_get_alignment(c);
    double ax = metric(align, zx("xalign"));
    if (api_widget_get_direction(w) == 2) {
      ax = 1 - ax;
    }
    x = larger(0, (int)((metric(r, zx("width")) - width) * ax));
    y = larger(0,
               (int)((metric(r, zx("height")) - height) * metric(align, zx("yalign"))));
  }
  return zx_props("x_offset", x, "y_offset", y, "width", width, "height", height);
}

static Value api_cell_renderer_get_aligned_area(Value c, Value w, double flags,
                                                Value r) {
  Value size = api_cell_renderer_get_size(c, w, r);
  return rect(metric(r, zx("x")) + metric(size, zx("x_offset")),
              metric(r, zx("y")) + metric(size, zx("y_offset")),
              clamp(metric(size, zx("width")), 0, metric(r, zx("width"))),
              clamp(metric(size, zx("height")), 0, metric(r, zx("height"))));
}

static double api_cell_area_get_request_mode(Value a) {
  return area_vertical(a) ? 1 : 0;
}

static Value area_measure(Value a, Value ctx, Value w, int vertical,
                          double constraint) {
  Value list = renderers(a), groups = zx_get(ctx, "groups");
  int major = area_vertical(a) == vertical, count = 0;
  double total = 0, gap = api_cell_area_box_get_spacing(a);
  for (int i = 0; i < zxv_length(list); i++) {
    Value c = zx_get(list, i);
    if (!zxv_truth(renderer_get_visible(c))) {
      continue;
    }
    double n = area_extent(c, w, vertical, constraint);
    if (major) {
      if (count++) {
        total += gap;
      }
      total += n;
      zx_set(groups, i, larger(metric(groups, zx(i)), n));
    } else {
      total = larger(total, n);
    }
  }
  if (constraint < 0) {
    area_push(ctx, vertical ? zx("h") : zx("w"), total, total);
  } else {
    area_push(zx_get(ctx, "constrained"), area_constraint(vertical, constraint), total,
              total);
  }
  return area_pair(total, total);
}

static Value api_cell_area_get_preferred_width(Value a, Value ctx, Value w) {
  return area_measure(a, ctx, w, 0, -1);
}

static Value api_cell_area_get_preferred_height(Value a, Value ctx, Value w) {
  return area_measure(a, ctx, w, 1, -1);
}

static Value api_cell_area_get_preferred_width_for_height(Value a, Value ctx, Value w,
                                                          double height) {
  return area_measure(a, ctx, w, 0, height);
}

static Value api_cell_area_get_preferred_height_for_width(Value a, Value ctx, Value w,
                                                          double width) {
  return area_measure(a, ctx, w, 1, width);
}

static Value api_cell_area_inner_cell_area(Value a, Value w, Value r) {
  double p = metric(w, zx("focusPadding"));
  return rect(metric(r, zx("x")) + p, metric(r, zx("y")) + p,
              larger(0, metric(r, zx("width")) - 2 * p),
              larger(0, metric(r, zx("height")) - 2 * p));
}

// Collect allocations before calling out so a callback can remove a renderer.
static Value area_allocations(Value a, Value ctx, Value w, Value r, Value bg) {
  Value cells = renderers(a), out = zx_array(), groups = zx_get(ctx, "groups");
  int v = area_vertical(a), rtl = !v && api_widget_get_direction(w) == 2, expand = 0;
  double gap = api_cell_area_box_get_spacing(a), x = metric(r, zx("x")),
         y = metric(r, zx("y")), width = metric(r, zx("width")),
         height = metric(r, zx("height")), available = v ? height : width;
  for (int i = 0; i < zxv_length(cells); i++) {
    Value c = zx_get(cells, i);
    if (!zxv_truth(renderer_get_visible(c))) {
      continue;
    }
    double n = area_extent(c, w, v, -1);
    if (zxv_truth(control_get(c, zx("fixed-size"), zx_bool(1))) ||
        zxv_truth(zx_get(c, "align"))) {
      n = larger(n, metric(groups, zx(i)));
    }
    if (zxv_truth(zx_get(c, "expand"))) {
      expand++;
    }
    available -= n + (zxv_length(out) ? gap : 0);
    zxv_append(out, zx_props("renderer", c, "extent", n));
  }
  double offset = 0;
  int count = zxv_length(out);
  for (int i = 0; i < count; i++) {
    Value item = zx_get(out, i), c = zx_get(item, "renderer");
    double n = metric(item, zx("extent"));
    if (expand && zxv_truth(zx_get(c, "expand"))) {
      double share = (int)(larger(0, available) / expand);
      n += share;
      available -= share;
      expand--;
    }
    if (i == count - 1) {
      n = larger(0, (v ? height : width) - offset);
    }
    double left = rtl ? x + width - offset - n : x + (v ? 0 : offset),
           top = y + (v ? offset : 0);
    Value allocation = rect(left, top, v ? width : n, v ? n : height);
    zx_set(item, "allocation", allocation);
    double bx = metric(bg, zx("x")), by = metric(bg, zx("y")),
           right = bx + metric(bg, zx("width")), bottom = by + metric(bg, zx("height"));
    if (v) {
      if (i) {
        by = top;
      }
      if (i < count - 1) {
        bottom = top + n;
      }
    } else {
      if (rtl ? i < count - 1 : i > 0) {
        bx = left;
      }
      if (rtl ? i > 0 : i < count - 1) {
        right = left + n;
      }
    }
    zx_set(item, "background", rect(bx, by, right - bx, bottom - by));
    offset += n + gap;
  }
  return out;
}

static void api_cell_area_foreach_alloc(Value a, Value ctx, Value w, Value r, Value bg,
                                        Value cb, Value data) {
  Value items = area_allocations(a, ctx, w, r, bg);
  for (int i = 0; i < zxv_length(items); i++) {
    Value item = zx_get(items, i);
    if (zxv_truth(zx_call(cb, zx_get(item, "renderer"), zx_get(item, "allocation"),
                          zx_get(item, "background"), data))) {
      break;
    }
  }
}

static Value api_cell_area_get_cell_allocation(Value a, Value ctx, Value w, Value c,
                                               Value r) {
  Value list = area_allocations(a, ctx, w, r, r);
  for (int i = 0; i < zxv_length(list); i++) {
    Value item = zx_get(list, i);
    if (zx_equal(c, zx_get(item, "renderer"))) {
      return zx_get(item, "allocation");
    }
  }
  return rect(0, 0, 0, 0);
}

static Value api_cell_area_get_cell_at_position(Value a, Value ctx, Value w, Value r,
                                                double x, double y) {
  Value list = area_allocations(a, ctx, w, r, r);
  for (int i = 0; i < zxv_length(list); i++) {
    Value item = zx_get(list, i);
    if (inside(zx_get(item, "allocation"), x, y, 0, 0)) {
      return item;
    }
  }
  return zx_null();
}

static Value api_cell_renderer_activate(Value c, Value event, Value w, Value path,
                                        Value bg, Value r, double flags) {
  if (!zx_equal(zx_get(c, "kind"), "active") ||
      !zxv_truth(renderer_get_activatable(c))) {
    return zx_bool(0);
  }
  dispatch(c, zx("toggled"), 1, path, zx_null(), zx_null());
  return zx_bool(1);
}

static Value api_cell_area_get_edit_widget(Value a) {
  Value e = zx_get(a, "areaEditor");
  return editor_live(e) ? e : zx_null();
}

static Value api_cell_area_get_edited_cell(Value a) {
  Value e = api_cell_area_get_edit_widget(a);
  return zxv_truth(e) ? zx_get(e, "renderer") : zx_null();
}

static void api_cell_area_stop_editing(Value a, Value canceled) {
  Value e = api_cell_area_get_edit_widget(a);
  if (zxv_truth(e)) {
    Value c = zx_get(e, "renderer");
    zx_set(a, "areaEditor", zx_null());
    finish_editor(e, zxv_truth(canceled));
    dispatch(a, zx("remove-editable"), 2, c, e, zx_null());
  }
}

static Value api_cell_area_activate_cell(Value a, Value w, Value c, Value event,
                                         Value r, double flags) {
  if (!zxv_truth(can_activate_cell(c))) {
    return zx_bool(0);
  }
  Value path = api_cell_area_get_current_path_string(a),
        inner = api_cell_area_inner_cell_area(a, w, r);
  if (!zxv_truth(zx_get(c, "editable"))) {
    return api_cell_renderer_activate(c, event, w, path, r, inner, flags);
  }
  api_cell_area_stop_editing(a, zx_bool(1));
  Value e = start_text_edit(c, event, w, path, r, inner, flags);
  if (!zxv_truth(e)) {
    return zx_bool(0);
  }
  zx_set(a, "areaEditor", e);
  dispatch(a, zx("add-editable"), 3, c, e, inner);
  return zx_bool(1);
}

static Value api_cell_area_activate(Value a, Value ctx, Value w, Value r, double flags,
                                    Value edit_only) {
  Value c = api_cell_area_get_focus_cell(a);
  if (!zxv_truth(c)) {
    c = area_next(a, zx_null(), 1);
  }
  if (!zxv_truth(c) || (zxv_truth(edit_only) && !zxv_truth(zx_get(c, "editable")))) {
    return zx_bool(0);
  }
  return api_cell_area_activate_cell(
      a, w, c, zx_null(), api_cell_area_get_cell_allocation(a, ctx, w, c, r), flags);
}

static double api_cell_area_event(Value a, Value ctx, Value w, Value event, Value r,
                                  double flags) {
  if (zx_equal(zx_get(event, "key"), "Escape") &&
      zxv_truth(api_cell_area_get_edit_widget(a))) {
    api_cell_area_stop_editing(a, zx_bool(1));
    return 1;
  }
  if (metric(event, zx("button")) != 1) {
    return 0;
  }
  Value item = api_cell_area_get_cell_at_position(a, ctx, w, r, metric(event, zx("x")),
                                                  metric(event, zx("y")));
  if (!zxv_truth(item)) {
    return 0;
  }
  Value c = zx_get(item, "renderer"),
        focus = api_cell_area_get_focus_from_sibling(a, c);
  if (zxv_truth(focus)) {
    c = focus;
  }
  api_cell_area_set_focus_cell(a, c);
  return zxv_truth(api_cell_area_activate_cell(
      a, w, c, event, api_cell_area_get_cell_allocation(a, ctx, w, c, r), flags));
}

static void api_cell_renderer_render(Value c, Value cr, Value w, Value bg, Value r,
                                     double flags) {
  if (!zxv_truth(renderer_get_visible(c))) {
    return;
  }
  Value state = zx_props("selected", zx_bool((int)flags & 1), "focused",
                         zx_bool((int)flags & 16), "background", bg);
  Value node = cell_node(w, state, zx_get(c, "layout"), c, r, 0);
  Value children = zx_get(cr, "children");
  if (!zxv_truth(children)) {
    children = zx_array();
    zx_set(cr, "children", children);
  }
  zxv_append(children, node);
}

static void api_cell_area_render(Value a, Value ctx, Value w, Value cr, Value bg,
                                 Value r, double flags, Value paint_focus) {
  Value items = area_allocations(a, ctx, w, r, bg);
  for (int i = 0; i < zxv_length(items); i++) {
    Value item = zx_get(items, i), c = zx_get(item, "renderer");
    int f = flags;
    if (!zxv_truth(paint_focus) || !zx_equal(c, api_cell_area_get_focus_cell(a))) {
      f &= ~16;
    }
    api_cell_renderer_render(
        c, cr, w, zx_get(item, "background"),
        api_cell_area_inner_cell_area(a, w, zx_get(item, "allocation")), f);
  }
}
#endif
