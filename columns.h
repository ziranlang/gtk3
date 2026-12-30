#ifndef GTK3_COLUMNS_H
#define GTK3_COLUMNS_H

static Value column_new(void) {
  Value c = zx_object();
  zx_set(c, "title", zx(""));
  zx_set(c, "alignment", 0);
  zx_set(c, "visible", zx_bool(1));
  zx_set(c, "expand", zx_bool(0));
  zx_set(c, "resizable", zx_bool(0));
  zx_set(c, "sizing", 0);
  zx_set(c, "clickable", zx_bool(0));
  zx_set(c, "reorderable", zx_bool(0));
  zx_set(c, "sort_indicator", zx_bool(0));
  zx_set(c, "sort_order", 0);
  zx_set(c, "sort_column_id", -1);
  zx_set(c, "min_width", -1);
  zx_set(c, "max_width", -1);
  zx_set(c, "fixed_width", -1);
  zx_set(c, "spacing", 0);
  zx_set(c, "tree_view", zx_null());
  zx_set(c, "widget", zx_null());
  return c;
}

static Value col_get_title(Value c) {
  return zx_get(c, "title");
}

static void col_set_title(Value c, Value x) {
  zx_set(c, "title", x);
}

static double col_get_alignment(Value c) {
  return zx_number(zx_get(c, "alignment"));
}

static void col_set_alignment(Value c, double x) {
  x = clamp(x, 0, 1);
  zx_set(c, "alignment", x);
}

static Value col_get_visible(Value c) {
  return zx_get(c, "visible");
}

static void col_set_visible(Value c, Value x) {
  zx_set(c, "visible", zx_bool(zxv_truth(x)));
}

static Value col_get_expand(Value c) {
  return zx_get(c, "expand");
}

static void col_set_expand(Value c, Value x) {
  zx_set(c, "expand", zx_bool(zxv_truth(x)));
}

static Value col_get_resizable(Value c) {
  return zx_get(c, "resizable");
}

static void col_set_resizable(Value c, Value x) {
  if (zxv_truth(x) && zx_number(zx_get(c, "sizing")) == 1) {
    zx_set(c, "sizing", 0);
  }
  zx_set(c, "resizable", zx_bool(zxv_truth(x)));
}

static double col_get_sizing(Value c) {
  return zx_number(zx_get(c, "sizing"));
}

static void col_set_sizing(Value c, double x) {
  if (x == 1) {
    zx_set(c, "resizable", zx_bool(0));
  }
  zx_set(c, "sizing", x);
}

static Value col_get_clickable(Value c) {
  return zx_get(c, "clickable");
}

static void col_set_clickable(Value c, Value x) {
  zx_set(c, "clickable", zx_bool(zxv_truth(x)));
}

static Value col_get_reorderable(Value c) {
  return zx_get(c, "reorderable");
}

static void col_set_reorderable(Value c, Value x) {
  zx_set(c, "reorderable", zx_bool(zxv_truth(x)));
}

static Value column_model(Value c) {
  Value v = zx_get(c, "tree_view");
  if (zxv_truth(v)) {
    return view_model(v);
  }
  return zx_null();
}

static void sort_by_column(Value c) {
  Value m = column_model(c);
  double id = zx_number(zx_get(c, "sort_column_id"));
  if (!zxv_truth(m) || id < 0) {
    return;
  }
  if (sort_id(m) != id) {
    set_sort(m, id, 0);
  } else if (!sort_order(m)) {
    set_sort(m, id, 1);
  } else if (zxv_truth(has_default_sort(m))) {
    set_sort(m, -1, 0);
  } else {
    set_sort(m, id, 0);
  }
}

static void column_clicked(Value c) {
  if (!zxv_truth(col_get_clickable(c))) {
    return;
  }
  sort_by_column(c);
  emit_signal(c, zx("clicked"));
}

static Value col_get_sort_indicator(Value c) {
  Value m = column_model(c);
  double id = zx_number(zx_get(c, "sort_column_id"));
  if (id >= 0 && zxv_truth(m)) {
    return zx_bool(sort_id(m) == id);
  }
  return zx_get(c, "sort_indicator");
}

static void col_set_sort_indicator(Value c, Value x) {
  zx_set(c, "sort_indicator", zx_bool(zxv_truth(x)));
}

static double col_get_sort_order(Value c) {
  Value m = column_model(c);
  double id = zx_number(zx_get(c, "sort_column_id"));
  if (id >= 0 && zxv_truth(m) && sort_id(m) == id) {
    return sort_order(m);
  }
  return zx_number(zx_get(c, "sort_order"));
}

static void col_set_sort_order(Value c, double x) {
  zx_set(c, "sort_order", x);
}

static double col_get_sort_column_id(Value c) {
  return zx_number(zx_get(c, "sort_column_id"));
}

static void col_set_sort_column_id(Value c, double x) {
  if (x < -1 || x == col_get_sort_column_id(c)) {
    return;
  }
  zx_set(c, "clickable", zx_bool(x >= 0));
  if (x == -1) {
    zx_set(c, "sort_order", 0);
    zx_set(c, "sort_indicator", zx_bool(0));
  }
  zx_set(c, "sort_column_id", x);
}

static double col_get_min_width(Value c) {
  return zx_number(zx_get(c, "min_width"));
}

static void col_set_min_width(Value c, double x) {
  if (x < -1) {
    return;
  }
  double max = zx_number(zx_get(c, "max_width"));
  if (max != -1 && x > max) {
    zx_set(c, "max_width", x);
  }
  zx_set(c, "min_width", x);
}

static double col_get_max_width(Value c) {
  return zx_number(zx_get(c, "max_width"));
}

static void col_set_max_width(Value c, double x) {
  if (x < -1) {
    return;
  }
  if (x != -1 && x < col_get_min_width(c)) {
    zx_set(c, "min_width", x);
  }
  zx_set(c, "max_width", x);
}

static double col_get_fixed_width(Value c) {
  return zx_number(zx_get(c, "fixed_width"));
}

static void col_set_fixed_width(Value c, double x) {
  if (x < -1) {
    return;
  }
  zx_set(c, "fixed_width", x);
}

static double col_get_spacing(Value c) {
  return zx_number(zx_get(c, "spacing"));
}

static void col_set_spacing(Value c, double x) {
  if (x < 0) {
    return;
  }
  zx_set(c, "spacing", x);
}

static Value col_get_tree_view(Value c) {
  return zx_get(c, "tree_view");
}

static Value col_get_widget(Value c) {
  return zx_get(c, "widget");
}

static void col_set_widget(Value c, Value x) {
  zx_set(c, "widget", x);
}

static double n_columns(Value v) {
  return zxv_length(zx_get(v, "columns"));
}

static Value get_column(Value v, double i) {
  if (!index_ok(i) || i >= n_columns(v)) {
    return zx_null();
  }
  return zx_get(zx_get(v, "columns"), i);
}

static Value column_list(Value v) {
  return zxv_range(zx_get(v, "columns"), 0, n_columns(v));
}

static double insert_column(Value v, Value column, double position) {
  if (zxv_truth(col_get_tree_view(column))) {
    return -1;
  }
  if (position == -1 || position > n_columns(v)) {
    position = n_columns(v);
  }
  if (!index_ok(position)) {
    return -1;
  }
  zxv_splice(zx_get(v, "columns"), position, 0, zx_list(column));
  zx_set(column, "tree_view", v);
  return n_columns(v);
}

static double append_column(Value v, Value c) {
  return insert_column(v, c, -1);
}

static double remove_column(Value v, Value c) {
  Value columns = zx_get(v, "columns");
  int i = zxv_index(columns, c, 0);
  if (i < 0) {
    return -1;
  }
  zxv_splice(columns, i, 1, zxv_undefined());
  zx_set(c, "tree_view", zx_null());
  if (zx_equal(zx_get(v, "expander"), c)) {
    zx_set(v, "expander", zx_null());
  }
  if (zx_equal(zx_get(v, "focusColumn"), c)) {
    zx_set(v, "focusColumn", zx_null());
  }
  return n_columns(v);
}

static void move_column(Value v, Value c, Value base) {
  Value columns = zx_get(v, "columns");
  int from = zxv_index(columns, c, 0), to = 0;
  if (from < 0 || zx_equal(c, base)) {
    return;
  }
  if (zxv_truth(base)) {
    int at = zxv_index(columns, base, 0);
    if (at < 0) {
      return;
    }
    to = at + 1;
  }
  if (to > from) {
    to--;
  }
  zxv_splice(columns, from, 1, zxv_undefined());
  zxv_splice(columns, to, 0, zx_list(c));
}

static void set_expander(Value v, Value c) {
  if (!zxv_truth(c) || zx_equal(col_get_tree_view(c), v)) {
    zx_set(v, "expander", c);
  }
}

static Value expander(Value v) {
  Value c = zx_get(v, "expander");
  if (zxv_truth(c)) {
    return c;
  }
  for (int i = 0; i < n_columns(v); i++) {
    c = get_column(v, i);
    if (zxv_truth(col_get_visible(c))) {
      return c;
    }
  }
  return zx_null();
}

static void set_headers(Value v, Value enabled) {
  zx_set(v, "headers", zx_bool(zxv_truth(enabled)));
}

static Value headers(Value v) {
  return zx_get(v, "headers");
}

static void set_clickable_headers(Value v, Value enabled) {
  for (int i = 0; i < n_columns(v); i++) {
    col_set_clickable(get_column(v, i), enabled);
  }
}

static Value clickable_headers(Value v) {
  for (int i = 0; i < n_columns(v); i++) {
    if (!zxv_truth(col_get_clickable(get_column(v, i)))) {
      return zx_bool(0);
    }
  }
  return zx_bool(1);
}

// Hold the view's row state, so a cursor follows the node through reordering.
static void set_cursor_cell(Value v, Value path, Value column, Value cell,
                            Value editing) {
  double i = position_of(v, path);
  if (!valid(v, i)) {
    return;
  }
  if (zxv_truth(zx_get(v, "tree"))) {
    if (zxv_truth(column) && (!zx_equal(col_get_tree_view(column), v) ||
                              !zxv_truth(col_get_visible(column)))) {
      return;
    }
    mark_all(v, 0);
    select_path(v, i);
  }
  zx_set(v, "focusRow", row(v, i));
  zx_set(v, "focusColumn", column);
  zx_set(v, "focusCell", cell);
  cancel_view_edit(v);
  if (zxv_truth(editing)) {
    edit_cursor(v);
  }
}

static void tree_cursor(Value v, Value path, Value column, Value editing) {
  set_cursor_cell(v, path, column,
                  zxv_truth(column) ? zx_get(column, "focusedCell") : zx_null(),
                  editing);
}

static void icon_cursor(Value v, Value path, Value cell, Value editing) {
  set_cursor_cell(v, path, zx_null(), cell, editing);
}

static Value cursor(Value v) {
  refresh(v);
  Value state = zx_get(v, "focusRow");
  if (!zxv_truth(state)) {
    return zx_null();
  }
  int i = zxv_index(zx_get(v, "rows"), state, 0);
  if (i < 0) {
    return zx_null();
  }
  return zx_props("path", visible_path(v, i), "column", zx_get(v, "focusColumn"),
                  "cell", zx_get(v, "focusCell"));
}
#endif
