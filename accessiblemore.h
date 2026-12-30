#ifndef GTK3_ACCESSIBLEMORE_H
#define GTK3_ACCESSIBLEMORE_H

// GTK 3.24.49 gtk/a11y (LGPL-2.1-or-later) defines the cell interfaces.
// Reuse the ZX view's row identities, renderer layout, signals and ATK cache.
// No GTK, GObject or ATK runtime is linked into the image.
static Value api_container_cell_accessible_new(void) {
  return zx_props("role", ROLE_TABLE_CELL, "cellChildren", zx_array(), "widget",
                  zx_null());
}

static Value api_renderer_cell_accessible_new(Value renderer) {
  return zx_props("role", ROLE_TABLE_CELL, "cellRenderer", renderer, "widget",
                  zx_null());
}

static void am_atk_object_set_parent(Value a, Value p) {
  zx_set(a, "explicitParent", 1);
  zx_set(a, "atkParent", p);
  emit_signal(a, zx("notify::accessible-parent"));
}

static void api_container_cell_accessible_add_child(Value a, Value child) {
  zxv_append(zx_get(a, "cellChildren"), child);
  am_atk_object_set_parent(child, a);
}

static void api_container_cell_accessible_remove_child(Value a, Value child) {
  member_remove(a, zx("cellChildren"), child);
  am_atk_object_set_parent(child, zx_null());
}

static Value api_container_cell_accessible_get_children(Value a) {
  Value children = zx_get(a, "cellChildren");
  if (!zxv_truth(children) && a_item(a) && a_pos(a) >= 0 && a_tree(a)) {
    Value cells = renderers(zx_get(a, "column"));
    if (zxv_length(cells) > 1) {
      children = zx_array();
      zx_set(a, "cellChildren", children);
      for (int i = 0; i < zxv_length(cells); i++) {
        Value child = api_renderer_cell_accessible_new(zx_get(cells, i));
        zx_set(child, "cellOwner", a);
        zx_set(child, "widget", a_widget(a));
        api_container_cell_accessible_add_child(a, child);
      }
    }
  }
  return zxv_truth(children) ? children : zx_null();
}

static void api_accessible_set_widget(Value a, Value w) {
  if (zx_equal(a_widget(a), w)) {
    return;
  }
  Value children = zx_get(a, "cellChildren");
  zx_set(a, "widget", w);
  if (zxv_truth(children)) {
    for (int i = 0; i < zxv_length(children); i++) {
      api_accessible_set_widget(zx_get(children, i), w);
    }
  }
  emit_signal(a, zx("notify::widget"));
}

static void am_destroy_widget(Value w, Value a) {
  api_accessible_set_widget(a, zx_null());
}

static void api_accessible_connect_widget_destroyed(Value a) {
  Value w = a_widget(a);
  if (zxv_truth(w)) {
    signal_connect(w, zx("destroy"), zxv_callback(am_destroy_widget), a);
  }
}

static Value am_accessible_widget(Value a) {
  if (a_item(a)) {
    return a_dead(a) ? zx_null() : a_widget(a);
  }
  return accessible_widget(a);
}

static Value api_notebook_page_accessible_new(Value notebook, Value child) {
  Value page =
      zx_props("role", 36, "isPage", 1, "notebook", notebook, "pageChild", child);
  am_atk_object_set_parent(accessible(child), page);
  return page;
}

static void api_notebook_page_accessible_invalidate(Value page) {
  Value child = zx_get(page, "pageChild");
  if (zxv_truth(child)) {
    am_atk_object_set_parent(accessible(child), zx_null());
    zx_set(page, "pageChild", zx_null());
    zx_set(page, "notebook", zx_null());
    emit_signal(page, zx("state-change::defunct"));
  }
}

static Value am_atk_get_root(void) {
  Value root = record_field(environment(), zx("atkRoot"));
  zx_set(root, "role", 73);
  zx_set(root, "isRoot", 1);
  return root;
}

static Value api_toplevel_accessible_get_children(Value root) {
  Value windows = api_window_list_toplevels(), out = zx_array();
  for (int i = 0; i < zxv_length(windows); i++) {
    Value w = zx_get(windows, i);
    if (zxv_truth(visible(w)) && !zxv_truth(parent(w))) {
      zxv_append(out, w);
    }
  }
  return out;
}

static Value am_a_parent(Value a) {
  if (zxv_truth(zx_get(a, "isPage"))) {
    return zx_get(a, "notebook");
  }
  if (zxv_truth(zx_get(a, "isRoot"))) {
    return zx_null();
  }
  if (zxv_truth(zx_get(a, "cellRenderer")) || zxv_truth(zx_get(a, "cellChildren"))) {
    // GtkCellAccessible's virtual parent is assigned during tree initialization.
    Value owner = zx_get(a, "cellOwner");
    if (zxv_truth(owner)) {
      return owner;
    }
    if (!a_item(a)) {
      return zx_null();
    }
  }
  if (zxv_truth(zx_get(a, "explicitParent"))) {
    return zx_get(a, "atkParent");
  }
  if (zxv_truth(a_widget(a)) && zxv_truth(zx_get(a_widget(a), "window")) &&
      zxv_truth(visible(a_widget(a)))) {
    return am_atk_get_root();
  }
  return a_parent(a);
}

static double am_a_index(Value a) {
  if (zxv_truth(zx_get(a, "isPage"))) {
    Value book = zx_get(a, "notebook");
    return zxv_truth(book)
               ? api_notebook_page_num(a_widget(book), zx_get(a, "pageChild"))
               : -1;
  }
  Value owner = zx_get(a, "cellOwner");
  if (zxv_truth(owner)) {
    return zxv_index(zx_get(owner, "cellChildren"), a, 0);
  }
  if (zxv_truth(zx_get(a, "isRoot")) || !zxv_truth(a_widget(a))) {
    return -1;
  }
  return a_index(a);
}

static double am_a_count(Value a) {
  if (zxv_truth(zx_get(a, "isRoot"))) {
    return zxv_length(api_toplevel_accessible_get_children(a));
  }
  if (zxv_truth(zx_get(a, "isPage"))) {
    return 1;
  }
  if (zxv_truth(zx_get(a, "cellRenderer"))) {
    return 0;
  }
  Value children = api_container_cell_accessible_get_children(a);
  if (zxv_truth(children)) {
    return zxv_length(children);
  }
  return zxv_truth(a_widget(a)) ? a_count(a) : 0;
}

static Value am_a_child(Value a, double i) {
  if (!index_ok(i) || i >= am_a_count(a)) {
    return zx_null();
  }
  if (zxv_truth(zx_get(a, "isRoot"))) {
    return accessible(zx_get(api_toplevel_accessible_get_children(a), i));
  }
  if (zxv_truth(zx_get(a, "isPage"))) {
    return accessible(zx_get(a, "pageChild"));
  }
  Value children = zx_get(a, "cellChildren");
  return zxv_truth(children) ? zx_get(children, i) : a_child(a, i);
}

static Value am_a_name(Value a) {
  if (zxv_is_string(zx_get(a, "name"))) {
    return zx_get(a, "name");
  }
  if (zxv_truth(zx_get(a, "isPage"))) {
    Value book = zx_get(a, "notebook");
    return zxv_truth(book)
               ? api_notebook_get_tab_label_text(a_widget(book), zx_get(a, "pageChild"))
               : zx_null();
  }
  if (!zxv_truth(a_widget(a))) {
    return zx_null();
  }
  return a_name(a);
}

static Value am_a_states(Value a) {
  if (zxv_truth(zx_get(a, "isPage"))) {
    Value child = zx_get(a, "pageChild");
    if (!zxv_truth(child)) {
      return zx_list(STATE_DEFUNCT);
    }
    Value states = a_states(accessible(child));
    zxv_append(states, zx(STATE_SELECTABLE));
    return states;
  }
  if (zxv_truth(zx_get(a, "isRoot"))) {
    return zx_array();
  }
  if (!zxv_truth(a_widget(a))) {
    return zx_list(STATE_DEFUNCT);
  }
  Value owner = zx_get(a, "cellOwner");
  return a_states(zxv_truth(owner) ? owner : a);
}

static Value am_cell(Value p, Value cell) {
  Value owner = zx_get(cell, "cellOwner");
  Value a = zxv_truth(owner) ? owner : cell;
  if (!zxv_truth(p) || !zxv_truth(zx_get(a, "column")) ||
      !zx_equal(a_widget(p), a_widget(a)) || a_pos(a) < 0 || a_col_index(a) < 0) {
    return zx_null();
  }
  return a;
}

static double api_cell_accessible_parent_get_child_index(Value p, Value cell) {
  Value a = am_cell(p, cell);
  return zxv_truth(a) ? a_index(a) : -1;
}

static Value api_cell_accessible_parent_get_cell_position(Value p, Value cell) {
  Value a = am_cell(p, cell);
  return zxv_truth(a) ? zx_props("row", a_pos(a), "column", a_col_index(a)) : zx_null();
}

static Value api_cell_accessible_parent_get_column_header_cells(Value p, Value cell) {
  Value a = am_cell(p, cell);
  return zxv_truth(a) ? zx_list(table_header(p, a_col_index(a))) : zx_null();
}

static Value api_cell_accessible_parent_get_row_header_cells(Value p, Value cell) {
  // GtkTreeViewAccessible installs only the column header method. GTK returns NULL
  // when the optional row-header method is absent.
  Value a = am_cell(p, cell);
  return zxv_truth(a) ? control_get(zx_get(a, "state"), zx("rowHeaders"), zx_null())
                      : zx_null();
}

static double api_cell_accessible_parent_get_renderer_state(Value p, Value cell) {
  Value a = am_cell(p, cell);
  if (!zxv_truth(a)) {
    return 0;
  }
  Value v = a_widget(a), c = zx_get(a, "column"), s = zx_get(a, "state");
  int flags = zxv_truth(zx_get(s, "selected")) ? 1 : 0;
  if (zxv_truth(zx_get(s, "prelit"))) {
    flags |= 2;
  }
  if (zxv_truth(col_get_sort_indicator(c))) {
    flags |= 8;
  }
  if (zxv_truth(api_widget_has_focus(v)) && zx_equal(zx_get(v, "focusRow"), s) &&
      zx_equal(zx_get(v, "focusColumn"), c)) {
    flags |= 16;
  }
  if (a_branch(a) && zxv_length(zx_get(zx_get(s, "node"), "kids"))) {
    flags |= 32;
    if (zxv_truth(expanded_row(v, visible_path(v, a_pos(a))))) {
      flags |= 64;
    }
  }
  return flags;
}

static void api_cell_accessible_parent_expand_collapse(Value p, Value cell) {
  Value a = am_cell(p, cell);
  if (!zxv_truth(a) || !a_branch(a)) {
    return;
  }
  Value v = a_widget(a), path = visible_path(v, a_pos(a));
  if (zxv_truth(expanded_row(v, path))) {
    collapse_row(v, path);
  } else {
    expand_row(v, path, zx_bool(0));
  }
}

static void api_cell_accessible_parent_activate(Value p, Value cell) {
  Value a = am_cell(p, cell);
  if (zxv_truth(a)) {
    row_activated(a_widget(a), visible_path(a_widget(a), a_pos(a)),
                  zx_get(a, "column"));
  }
}

static Value api_cell_accessible_parent_grab_focus(Value p, Value cell) {
  Value a = am_cell(p, cell);
  if (!zxv_truth(a)) {
    return zx_bool(0);
  }
  Value v = a_widget(a), path = visible_path(v, a_pos(a)), col = zx_get(a, "column");
  if (zx_equal(a, cell)) {
    tree_cursor(v, path, col, zx_bool(0));
  } else {
    set_cursor_cell(v, path, col, zx_get(cell, "cellRenderer"), zx_bool(0));
  }
  api_widget_grab_focus(v);
  return zx_bool(1);
}

static void api_cell_accessible_parent_edit(Value p, Value cell) {
  // GTK 3.24.49 grabs focus, then emits an unregistered real-select-cursor-row
  // signal. It does not start a renderer editor (verified by the native test).
  api_cell_accessible_parent_grab_focus(p, cell);
}

static Value am_atk_relation_set_new(void) {
  return zx_array();
}

static void api_cell_accessible_parent_update_relationset(Value p, Value cell,
                                                          Value set) {
  Value a = am_cell(p, cell);
  if (!zxv_truth(a) || !zx_equal(a, cell) ||
      !zx_equal(zx_get(a, "column"), expander(a_widget(a)))) {
    return;
  }
  for (int i = zxv_length(set) - 1; i >= 0; i--) {
    int type = relation_type(zx_get(set, i));
    if (type == RELATION_NODE_CHILD_OF || type == RELATION_NODE_PARENT_OF) {
      zxv_splice(set, i, 1, zxv_undefined());
    }
  }
  Value relations = a_relations(a);
  if (!zxv_truth(relation_has(relations, RELATION_NODE_CHILD_OF))) {
    relate(set, RELATION_NODE_CHILD_OF, p);
  }
  for (int i = 0; i < zxv_length(relations); i++) {
    zxv_append(set, zx_get(relations, i));
  }
}

static Value api_cell_accessible_parent_get_cell_area(Value p, Value cell) {
  Value a = am_cell(p, cell);
  if (!zxv_truth(a)) {
    return zx_null();
  }
  Value v = a_widget(a), col = zx_get(a, "column");
  Value r = api_tree_view_get_cell_area(v, visible_path(v, a_pos(a)), col);
  double x = metric(r, zx("x")), width = metric(r, zx("width"));
  if (zx_equal(col, expander(v))) {
    // GTK tree view style property expander-size plus four pixels of padding.
    double inset = zx_number(control_get(v, zx("expander-size"), zx(16))) + 4;
    x += inset;
    width -= inset;
  }
  if (!zx_equal(a, cell)) {
    Value pos =
        api_tree_view_column_cell_get_position(col, zx_get(cell, "cellRenderer"));
    if (zxv_truth(pos)) {
      x += metric(pos, zx("x_offset"));
      width = metric(pos, zx("width"));
    }
  }
  return rect(x, metric(r, zx("y")), width, metric(r, zx("height")));
}

static Value api_cell_accessible_parent_get_cell_extents(Value p, Value cell,
                                                         double coords) {
  Value r = api_cell_accessible_parent_get_cell_area(p, cell);
  if (!zxv_truth(r)) {
    return zx_null();
  }
  Value v = a_widget(p), top = top_level(v),
        viewport = api_tree_view_get_visible_rect(v);
  double x = metric(r, zx("x")), y = metric(r, zx("y")), w = metric(r, zx("width")),
         h = metric(r, zx("height"));
  if (x + w < 0 || y + h < 0 || x > metric(viewport, zx("width")) ||
      y > metric(viewport, zx("height"))) {
    return rect(-2147483648.0, -2147483648.0, w, h);
  }
  Value offset =
      api_widget_translate_coordinates(v, top, x, y + metric(v, zx("header")));
  if (!zxv_truth(offset)) {
    return zx_null();
  }
  x = metric(offset, zx("x"));
  y = metric(offset, zx("y"));
  if (coords != 1) {
    Value origin = api_window_get_position(top);
    x += metric(origin, zx("x"));
    y += metric(origin, zx("y"));
  }
  return rect(x, y, w, h);
}

static Value am_atk_table_cell_get_table(Value cell) {
  Value p = am_a_parent(cell);
  while (zxv_truth(p)) {
    int role = a_role(p);
    if (role == ROLE_TABLE || role == ROLE_TREE_TABLE) {
      return p;
    }
    p = am_a_parent(p);
  }
  return zx_null();
}

static Value am_atk_table_cell_get_position(Value cell) {
  return api_cell_accessible_parent_get_cell_position(am_atk_table_cell_get_table(cell),
                                                      cell);
}

static Value am_atk_table_cell_get_column_header_cells(Value cell) {
  return api_cell_accessible_parent_get_column_header_cells(
      am_atk_table_cell_get_table(cell), cell);
}

static Value am_atk_table_cell_get_row_header_cells(Value cell) {
  return api_cell_accessible_parent_get_row_header_cells(
      am_atk_table_cell_get_table(cell), cell);
}

// GTK tree models have exactly one row and column per accessible cell.
static double am_atk_table_cell_get_row_span(Value cell) {
  return 1;
}

static double am_atk_table_cell_get_column_span(Value cell) {
  return 1;
}

static Value am_atk_table_cell_get_row_column_span(Value cell) {
  Value pos = am_atk_table_cell_get_position(cell);
  if (zxv_truth(pos)) {
    zx_set(pos, "row_span", am_atk_table_cell_get_row_span(cell));
    zx_set(pos, "column_span", am_atk_table_cell_get_column_span(cell));
  }
  return pos;
}
#endif
