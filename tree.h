// Work from node references so callbacks can move or remove rows during traversal.
static void api_tree_view_map_expanded_rows(Value v, Value fn, Value data) {
  Value model = view_model(v), pending = zx_array();
  for (int i = 0; i < count(v); i++) {
    if (zxv_truth(expanded_row(v, visible_path(v, i)))) {
      zxv_append(pending, zx_get(row(v, i), "node"));
    }
  }
  for (int i = 0; i < zxv_length(pending) && zx_equal(view_model(v), model); i++) {
    Value path = node_path(model, zx_get(pending, i));
    if (zxv_truth(path) && zxv_truth(expanded_row(v, path))) {
      zx_call(fn, v, path, data);
    }
  }
}

static void tree_callback(Value v, Value key, Value fn, Value data, Value destroy) {
  Value old = zx_get(v, key);
  if (zxv_truth(old) && zxv_truth(zx_get(old, "destroy"))) {
    zx_call(zx_get(old, "destroy"), zx_get(old, "data"));
  }
  zx_set(v, key, zx_props("fn", fn, "data", data, "destroy", destroy));
  invalidate_paint(v);
}

static Value tree_callback_part(Value v, Value key, Value part) {
  Value cb = zx_get(v, key);
  return zxv_truth(cb) ? zx_get(cb, part) : zx_null();
}

static void api_tree_selection_set_select_function(Value s, Value fn, Value data,
                                                   Value destroy) {
  tree_callback(s, zx("selectFn"), fn, data, destroy);
}

static Value api_tree_selection_get_select_function(Value s) {
  return tree_callback_part(s, zx("selectFn"), zx("fn"));
}

static Value api_tree_selection_get_user_data(Value s) {
  return tree_callback_part(s, zx("selectFn"), zx("data"));
}

static void api_tree_view_set_row_separator_func(Value v, Value fn, Value data,
                                                 Value destroy) {
  tree_callback(v, zx("separatorFn"), fn, data, destroy);
}

static Value api_tree_view_get_row_separator_func(Value v) {
  return tree_callback_part(v, zx("separatorFn"), zx("fn"));
}

static void api_tree_view_set_search_equal_func(Value v, Value fn, Value data,
                                                Value destroy) {
  tree_callback(v, zx("searchFn"), fn, data, destroy);
}

static Value api_tree_view_get_search_equal_func(Value v) {
  return tree_callback_part(v, zx("searchFn"), zx("fn"));
}

static double api_tree_view_insert_column_with_attributes(Value v, double pos,
                                                          Value title, Value c,
                                                          Value attr, double col) {
  return insert_column(v, with_attr(title, c, attr, col), pos);
}

static double api_tree_view_insert_column_with_data_func(Value v, double pos,
                                                         Value title, Value c, Value fn,
                                                         Value data, Value destroy) {
  Value column = column_new();
  col_set_title(column, title);
  cell_start(column, c, zx_bool(1));
  data_func(column, c, fn, data);
  zx_set(c, "dataDestroy", destroy);
  return insert_column(v, column, pos);
}

static void api_tree_view_column_set_attributes(Value col, Value cell, Value attr,
                                                double index) {
  clear_attrs(col, cell);
  add_attr(col, cell, attr, index);
}

static Value api_tree_view_column_cell_is_visible(Value col) {
  Value cells = renderers(col);
  for (int i = 0; i < zxv_length(cells); i++) {
    if (zxv_truth(zx_get(zx_get(cells, i), "visible"))) {
      return zx_bool(1);
    }
  }
  return zx_bool(0);
}

static void api_tree_view_column_focus_cell(Value col, Value cell) {
  if (zxv_index(renderers(col), cell, 0) >= 0) {
    zx_set(col, "focusedCell", cell);
    Value v = col_get_tree_view(col);
    if (zxv_truth(v) && zx_equal(zx_get(v, "focusColumn"), col)) {
      zx_set(v, "focusCell", cell);
    }
  }
}

static void api_tree_view_column_queue_resize(Value c) {
  Value v = col_get_tree_view(c);
  if (zxv_truth(v)) {
    invalidate_paint(v);
  }
}

static void api_tree_view_columns_autosize(Value v) {
  for (int i = 0; i < n_columns(v); i++) {
    Value col = get_column(v, i);
    if (col_get_sizing(col) != 2) {
      col_set_fixed_width(col, -1);
    }
  }
  invalidate_paint(v);
}

static Value api_tree_view_column_cell_get_position(Value col, Value cell) {
  Value cells = renderers(col);
  double x = 0;
  for (int i = 0; i < zxv_length(cells); i++) {
    Value c = zx_get(cells, i);
    if (!zxv_truth(zx_get(c, "visible"))) {
      continue;
    }
    double width = cell_extent(c, 0);
    if (zx_equal(c, cell)) {
      return zx_props("x_offset", control_get(c, zx("paintX"), zx(x)), "width",
                      control_get(c, zx("paintWidth"), zx(width)));
    }
    x += width + col_get_spacing(col);
  }
  return zx_null();
}

static Value api_tree_view_column_cell_get_size(Value col, Value area) {
  Value cells = renderers(col);
  double w = 0, h = 0;
  for (int i = 0; i < zxv_length(cells); i++) {
    Value c = zx_get(cells, i);
    if (zxv_truth(zx_get(c, "visible"))) {
      if (w) {
        w += col_get_spacing(col);
      }
      w += cell_extent(c, 0);
      h = larger(h, cell_extent(c, 1));
    }
  }
  return zx_props("x_offset", 0, "y_offset", 0, "width", w, "height", h);
}

static Value api_tree_view_get_visible_rect(Value v) {
  return rect(metric(v, zx("scrollX")), metric(v, zx("scrollY")), alloc_width(v),
              larger(0, alloc_height(v) - metric(v, zx("header"))));
}

static Value api_tree_view_get_cell_area(Value v, Value path, Value col) {
  Value area = bound_area(v, path, col);
  if (!zxv_truth(area)) {
    return rect(0, 0, 0, 0);
  }
  double indent = tree_indent(v, col, path);
  return rect(metric(area, zx("x")) + indent + 2, metric(area, zx("y")) + 1,
              larger(0, metric(area, zx("width")) - indent - 4),
              larger(0, metric(area, zx("height")) - 2));
}

static void api_tree_view_scroll_to_point(Value v, double x, double y) {
  set_scroll(v, x < 0 ? metric(v, zx("scrollX")) : clamp_axis(x, metric(v, zx("maxX"))),
             y < 0 ? metric(v, zx("scrollY")) : clamp_axis(y, metric(v, zx("maxY"))),
             metric(v, zx("header")));
}

static void api_tree_view_scroll_to_cell(Value v, Value path, Value col, Value align,
                                         double ry, double rx) {
  if (!zxv_truth(zx_get(v, "painted"))) {
    zx_set(v, "pendingTree",
           zx_props("path", path, "column", col, "align", align, "ry", ry, "rx", rx));
    return;
  }
  int i = zxv_truth(path) ? position_of(v, path) : -1;
  double x = metric(v, zx("scrollX")), y = metric(v, zx("scrollY")),
         h = metric(v, zx("rowHeight"));
  if (i >= 0) {
    y += reveal_axis(i * h - y, h, alloc_height(v) - metric(v, zx("header")),
                     zxv_truth(align), ry);
  }
  if (zxv_truth(col)) {
    x += reveal_axis(column_offset(col), column_width(col), alloc_width(v),
                     zxv_truth(align), rx);
  }
  api_tree_view_scroll_to_point(v, larger(x, 0), larger(y, 0));
}

static void api_tree_view_set_drag_dest_row(Value v, Value path, double pos) {
  zx_set(v, "dropRow",
         zxv_truth(path) ? zx_props("path", path_copy(path), "pos", pos) : zx_null());
  invalidate_paint(v);
}

static Value api_tree_view_get_drag_dest_row(Value v) {
  return control_get(v, zx("dropRow"), zx_null());
}

static Value api_tree_view_get_dest_row_at_pos(Value v, double x, double y) {
  Value h = hit(v, x, y - metric(v, zx("header")));
  if (!zxv_truth(h)) {
    return zx_null();
  }
  double f = metric(h, zx("cell_y")) / larger(1, metric(v, zx("rowHeight")));
  return zx_props("path", zx_get(h, "path"), "pos",
                  f < 0.25   ? 0
                  : f < 0.5  ? 2
                  : f < 0.75 ? 3
                             : 1);
}

static Value api_tree_view_get_tooltip_context(Value v, double x, double y,
                                               Value keyboard) {
  Value h = zxv_truth(keyboard) ? cursor(v) : hit(v, x, y - metric(v, zx("header")));
  if (!zxv_truth(h)) {
    return zx_null();
  }
  Value path = zx_get(h, "path");
  return zx_props("path", path, "model", view_model(v), "iter",
                  model_iter(view_model(v), path));
}

static Value tree_key(Value v, Value e) {
  if (zxv_truth(active_editor(v)) || zx_equal(zx_get(e, "key"), "F2")) {
    return edit_key(v, e);
  }
  if (!zxv_truth(is_sensitive(v)) || !count(v)) {
    return zx_bool(0);
  }
  Value key = zx_get(e, "key"), cur = cursor(v),
        path = zxv_truth(cur) ? zx_get(cur, "path") : visible_path(v, 0),
        col = zxv_truth(cur) ? zx_get(cur, "column") : display_column(v, 0);
  int i = position_of(v, path), next = i, ctrl = zxv_truth(zx_get(e, "ctrlKey")),
      shift = zxv_truth(zx_get(e, "shiftKey"));
  if (zx_equal(key, "ArrowDown")) {
    next = zxv_truth(cur) ? i + 1 : 0;
  } else if (zx_equal(key, "ArrowUp")) {
    next = i - 1;
  } else if (zx_equal(key, "Home")) {
    next = 0;
  } else if (zx_equal(key, "End")) {
    next = count(v) - 1;
  } else if (zx_equal(key, "ArrowRight") || zx_equal(key, "+")) {
    if (zxv_truth(expand_row(v, path, zx_bool(0)))) {
      return zx_bool(1);
    }
    if (!zxv_truth(expanded_row(v, path))) {
      return zx_bool(0);
    }
    next++;
  } else if (zx_equal(key, "ArrowLeft") || zx_equal(key, "-")) {
    if (zxv_truth(collapse_row(v, path))) {
      return zx_bool(1);
    }
    if (path_depth(path) < 2) {
      return zx_bool(0);
    }
    path_up(path);
    next = position_of(v, path);
  } else if (zx_equal(key, "Enter")) {
    row_activated(v, path, col);
    return zx_bool(1);
  } else if (zx_equal(key, " ")) {
    select_target(v, i, ctrl, shift);
    return zx_bool(1);
  } else if (zxv_is_string(key) && zxv_length(key) == 1 &&
             zxv_truth(control_get(v, zx("gtk_enable_search"), zx_bool(1))) &&
             zxv_truth(view_model(v))) {
    Value cb = zx_get(v, "searchFn"), m = view_model(v);
    int index = metric(v, zx("gtk_search_column"));
    if (index < 0) {
      return zx_bool(0);
    }
    next = -1;
    for (int j = 0; j < count(v); j++) {
      Value it = model_iter(m, visible_path(v, j));
      if (zxv_truth(cb) && zxv_truth(zx_get(cb, "fn"))) {
        if (!zxv_truth(
                zx_call(zx_get(cb, "fn"), m, index, key, it, zx_get(cb, "data")))) {
          next = j;
          break;
        }
      } else {
        Value text = model_value(m, it, index);
        if (zxv_is_string(text) && zx_equal(zxv_units(text, 0, 1), key)) {
          next = j;
          break;
        }
      }
    }
  } else {
    return zx_bool(0);
  }
  if (!valid(v, next) || !can_mark(v, next)) {
    return zx_bool(0);
  }
  zx_set(v, "focusRow", row(v, next));
  zx_set(v, "focusColumn", col);
  zx_set(v, "focusCell", zx_null());
  if (!ctrl) {
    select_target(v, next, 0, shift);
  }
  api_tree_view_scroll_to_cell(v, visible_path(v, next), col, zx_bool(0), 0, 0);
  invalidate_paint(v);
  return zx_bool(1);
}
