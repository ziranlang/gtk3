// Child identity, rather than an integer cursor, survives page insertion and moves.
static double child_count(Value v) {
  return zxv_length(zx_get(v, "children"));
}

static Value child_at(Value v, double i) {
  return index_ok(i) && i < child_count(v) ? zx_get(zx_get(v, "children"), i)
                                           : zx_null();
}

static double child_number(Value v, Value child) {
  return zxv_index(zx_get(v, "children"), child, 0);
}

static double put_child(Value v, Value child, double pos) {
  if (zxv_truth(parent(child))) {
    return -1;
  }
  add_child(v, child);
  if (!zx_equal(parent(child), v)) {
    return -1;
  }
  if (pos >= 0 && pos < child_count(v) - 1) {
    reorder_child(v, child, pos);
  }
  invalidate_paint(v);
  return child_number(v, child);
}

static Value page_child(Value v, double i) {
  return child_at(v, i < 0 ? child_count(v) - 1 : i);
}

static double page_index(Value v) {
  return child_number(v, zx_get(v, "currentPage"));
}

static void switch_page(Value v, double i) {
  Value child = page_child(v, i);
  if (!zxv_truth(child) || !zxv_truth(visible(child)) ||
      zx_equal(child, zx_get(v, "currentPage"))) {
    return;
  }
  zx_set(v, "currentPage", child);
  invalidate_paint(v);
  if (zx_equal(zx_get(v, "gtkClass"), "GtkAssistant")) {
    dispatch(v, zx("prepare"), 1, child, zx_null(), zx_null());
  } else {
    dispatch(v, zx("switch-page"), 2, child, zx(child_number(v, child)), zx_null());
  }
}

static void advance_page(Value v, int delta) {
  int i = page_index(v) + delta;
  while (i >= 0 && i < child_count(v)) {
    if (zxv_truth(visible(child_at(v, i)))) {
      switch_page(v, i);
      return;
    }
    i += delta;
  }
}

static void remove_page(Value v, double i) {
  Value child = page_child(v, i);
  if (!zxv_truth(child)) {
    return;
  }
  int selected = zx_equal(child, zx_get(v, "currentPage"));
  int old = child_number(v, child);
  remove_child(v, child);
  if (selected) {
    zx_set(v, "currentPage", zx_null());
    switch_page(v, old < child_count(v) ? old : -1);
  }
  dispatch(v, zx("page-removed"), 2, child, zx(old), zx_null());
  invalidate_paint(v);
}

static double insert_page(Value v, Value child, Value tab, Value menu, double pos) {
  int i = put_child(v, child, pos);
  if (i >= 0) {
    zx_set(child, "tab", tab);
    zx_set(child, "menuLabel", menu);
    dispatch(v, zx("page-added"), 2, child, zx(i), zx_null());
    if (page_index(v) < 0) {
      switch_page(v, i);
    }
  }
  return i;
}

static double api_notebook_insert_page_menu(Value v, Value child, Value tab, Value menu,
                                            double pos) {
  return insert_page(v, child, tab, menu, pos);
}

static double api_notebook_append_page_menu(Value v, Value child, Value tab,
                                            Value menu) {
  return insert_page(v, child, tab, menu, -1);
}

static double api_notebook_prepend_page_menu(Value v, Value child, Value tab,
                                             Value menu) {
  return insert_page(v, child, tab, menu, 0);
}

static double api_notebook_insert_page(Value v, Value child, Value tab, double pos) {
  return insert_page(v, child, tab, zx_null(), pos);
}

static double api_notebook_append_page(Value v, Value child, Value tab) {
  return insert_page(v, child, tab, zx_null(), -1);
}

static double api_notebook_prepend_page(Value v, Value child, Value tab) {
  return insert_page(v, child, tab, zx_null(), 0);
}

static double api_notebook_page_num(Value v, Value child) {
  return child_number(v, child);
}

static void api_notebook_reorder_child(Value v, Value child, double pos) {
  if (child_number(v, child) >= 0) {
    reorder_child(v, child, pos);
    dispatch(v, zx("page-reordered"), 2, child, zx(child_number(v, child)), zx_null());
    invalidate_paint(v);
  }
}

static void api_notebook_detach_tab(Value v, Value child) {
  if (child_number(v, child) >= 0) {
    remove_page(v, child_number(v, child));
  }
}

static void api_notebook_popup_enable(Value v) {
  zx_set(v, "popupEnabled", 1);
}

static void api_notebook_popup_disable(Value v) {
  zx_set(v, "popupEnabled", 0);
}

static void api_notebook_set_action_widget(Value v, Value w, double pack) {
  zx_set(v, pack ? "endAction" : "startAction", w);
  invalidate_paint(v);
}

static Value api_notebook_get_action_widget(Value v, double pack) {
  return control_get(v, pack ? zx("endAction") : zx("startAction"), zx_null());
}

static double api_assistant_insert_page(Value v, Value child, double pos) {
  return insert_page(v, child, zx_null(), zx_null(), pos);
}

static double api_assistant_append_page(Value v, Value child) {
  return api_assistant_insert_page(v, child, -1);
}

static double api_assistant_prepend_page(Value v, Value child) {
  return api_assistant_insert_page(v, child, 0);
}

static void api_assistant_commit(Value v) {
  zx_set(v, "committedPage", zx_get(v, "currentPage"));
}

static void api_assistant_previous_page(Value v) {
  if (!zx_equal(zx_get(v, "currentPage"), zx_get(v, "committedPage"))) {
    advance_page(v, -1);
  }
}

static Value page_property(Value v, Value child, Value key, Value def) {
  return zx_equal(parent(child), v) ? control_get(child, key, def) : def;
}

static void set_page_property(Value v, Value child, Value key, Value val) {
  if (zx_equal(parent(child), v)) {
    zx_set(child, key, val);
    invalidate_paint(v);
  }
}

static Value page_text(Value label) {
  return zxv_truth(label) && zxv_is_string(text_of(label)) ? text_of(label) : zx_null();
}

static void api_stack_add_titled(Value v, Value child, Value name, Value title) {
  if (put_child(v, child, -1) >= 0) {
    zx_set(child, "stackName", name);
    zx_set(child, "stackTitle", title);
    if (page_index(v) < 0) {
      switch_page(v, child_number(v, child));
    }
  }
}

static void api_stack_add_named(Value v, Value child, Value name) {
  api_stack_add_titled(v, child, name, zx_null());
}

static Value api_stack_get_child_by_name(Value v, Value name) {
  for (int i = 0; i < child_count(v); i++) {
    Value c = child_at(v, i);
    if (zx_equal(zx_get(c, "stackName"), name)) {
      return c;
    }
  }
  return zx_null();
}

static Value api_stack_get_visible_child(Value v) {
  return page_index(v) < 0 ? zx_null() : zx_get(v, "currentPage");
}

static void api_stack_set_visible_child(Value v, Value child) {
  int i = child_number(v, child);
  if (i >= 0) {
    switch_page(v, i);
  }
}

static Value api_stack_get_visible_child_name(Value v) {
  Value c = api_stack_get_visible_child(v);
  return zxv_truth(c) ? zx_get(c, "stackName") : zx_null();
}

static void api_stack_set_visible_child_name(Value v, Value name) {
  api_stack_set_visible_child(v, api_stack_get_child_by_name(v, name));
}

static void api_stack_set_visible_child_full(Value v, Value name, double transition) {
  zx_set(v, "lastTransition", transition);
  api_stack_set_visible_child_name(v, name);
}

static void api_stack_set_homogeneous(Value v, Value b) {
  control_set(v, zx("gtk_hhomogeneous"), b);
  control_set(v, zx("gtk_vhomogeneous"), b);
}

static Value api_stack_get_homogeneous(Value v) {
  return zx_bool(zxv_truth(control_get(v, zx("gtk_hhomogeneous"), zx_bool(1))) &&
                 zxv_truth(control_get(v, zx("gtk_vhomogeneous"), zx_bool(1))));
}

static void pane_pack(Value v, Value child, Value resize, Value shrink, int second) {
  Value key = second ? zx("second") : zx("first");
  Value prev = zx_get(v, key);
  if (zxv_truth(prev) && zx_equal(parent(prev), v)) {
    return;
  }
  if (put_child(v, child, second ? -1 : 0) >= 0) {
    zx_set(v, key, child);
    zx_set(child, "resize", resize);
    zx_set(child, "shrink", shrink);
  }
}

static void api_paned_pack1(Value v, Value c, Value resize, Value shrink) {
  pane_pack(v, c, resize, shrink, 0);
}

static void api_paned_pack2(Value v, Value c, Value resize, Value shrink) {
  pane_pack(v, c, resize, shrink, 1);
}

static void api_paned_add1(Value v, Value c) {
  pane_pack(v, c, zx_bool(0), zx_bool(1), 0);
}

static void api_paned_add2(Value v, Value c) {
  pane_pack(v, c, zx_bool(1), zx_bool(1), 1);
}

static Value api_paned_get_child1(Value v) {
  Value c = zx_get(v, "first");
  return zxv_truth(c) && zx_equal(parent(c), v) ? c : zx_null();
}

static Value api_paned_get_child2(Value v) {
  Value c = zx_get(v, "second");
  return zxv_truth(c) && zx_equal(parent(c), v) ? c : zx_null();
}

static void api_grid_attach(Value v, Value c, double x, double y, double w, double h) {
  if (w > 0 && h > 0 && put_child(v, c, -1) >= 0) {
    zx_set(c, "gridArea", rect(x, y, w, h));
  }
}

static Value api_grid_get_child_at(Value v, double x, double y) {
  for (int i = child_count(v) - 1; i >= 0; i--) {
    Value c = child_at(v, i), area = zx_get(c, "gridArea");
    if (zxv_truth(area) && inside(area, x, y, 0, 0)) {
      return c;
    }
  }
  return zx_null();
}

static void grid_line(Value v, double pos, int vertical, int delta) {
  Value key = vertical ? zx("x") : zx("y"),
        size = vertical ? zx("width") : zx("height");
  for (int i = child_count(v) - 1; i >= 0; i--) {
    Value c = child_at(v, i), a = zx_get(c, "gridArea");
    if (!zxv_truth(a)) {
      continue;
    }
    double start = metric(a, key), n = metric(a, size);
    if (start > pos || (delta > 0 && start == pos)) {
      zx_set(a, key, start + delta);
    } else if (start + n > pos) {
      if (n + delta < 1) {
        remove_child(v, c);
      } else {
        zx_set(a, size, n + delta);
      }
    }
  }
  invalidate_paint(v);
}

static void api_grid_insert_row(Value v, double i) {
  grid_line(v, i, 0, 1);
}

static void api_grid_remove_row(Value v, double i) {
  grid_line(v, i, 0, -1);
}

static void api_grid_insert_column(Value v, double i) {
  grid_line(v, i, 1, 1);
}

static void api_grid_remove_column(Value v, double i) {
  grid_line(v, i, 1, -1);
}

static void api_grid_attach_next_to(Value v, Value c, Value sibling, double side,
                                    double w, double h) {
  Value a = zxv_truth(sibling) ? zx_get(sibling, "gridArea") : rect(0, 0, 0, 0);
  if (!zxv_truth(a)) {
    return;
  }
  double x = metric(a, zx("x")), y = metric(a, zx("y"));
  api_grid_attach(v, c,
                  side == 0   ? x - w
                  : side == 1 ? x + metric(a, zx("width"))
                              : x,
                  side == 2   ? y - h
                  : side == 3 ? y + metric(a, zx("height"))
                              : y,
                  w, h);
}

static void api_grid_insert_next_to(Value v, Value c, double side) {
  Value a = zx_get(c, "gridArea");
  if (zxv_truth(a) && zx_equal(parent(c), v)) {
    double pos = metric(a, side < 2 ? zx("x") : zx("y"));
    if (side == 1 || side == 3) {
      pos += metric(a, side < 2 ? zx("width") : zx("height"));
    }
    grid_line(v, pos, side < 2, 1);
  }
}

static void api_grid_set_row_baseline_position(Value v, double row, double pos) {
  zx_set(v, zx_join("baseline-", zxv_to_string(zx(row))), pos);
}

static double api_grid_get_row_baseline_position(Value v, double row) {
  return zx_number(control_get(v, zx_join("baseline-", zxv_to_string(zx(row))), zx(1)));
}
