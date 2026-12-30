// Store the active model node, so inserting items ahead of it preserves selection.
static Value api_combo_box_get_active_iter(Value v) {
  Value it = zx_get(v, "activeIter"), m = view_model(v);
  return zxv_truth(m) && zxv_truth(it) && zxv_truth(valid_iter(m, it)) ? iter_copy(it)
                                                                       : zx_null();
}

static double api_combo_box_get_active(Value v) {
  Value it = api_combo_box_get_active_iter(v);
  return zxv_truth(it) ? metric(zx_get(it, "node"), zx("index")) : -1;
}

static void api_combo_box_set_active_iter(Value v, Value it) {
  Value m = view_model(v);
  if (zxv_truth(it) && (!zxv_truth(m) || !zxv_truth(valid_iter(m, it)))) {
    return;
  }
  Value old = api_combo_box_get_active_iter(v);
  if (!zxv_truth(it) && !zxv_truth(old)) {
    return;
  }
  if (zxv_truth(it) && zxv_truth(old) &&
      zx_equal(zx_get(it, "node"), zx_get(old, "node"))) {
    return;
  }
  zx_set(v, "activeIter", zxv_truth(it) ? iter_copy(it) : zx_null());
  invalidate_paint(v);
  emit_signal(v, zx("changed"));
}

static void api_combo_box_set_active(Value v, double i) {
  Value m = view_model(v);
  if (i == -1) {
    api_combo_box_set_active_iter(v, zx_null());
  } else if (zxv_truth(m) && index_ok(i)) {
    api_combo_box_set_active_iter(v, iter_nth(m, zx_null(), i));
  } else if (!zxv_truth(m)) {
    zx_set(v, "pendingIndex", i);
  }
}

static void api_combo_box_set_model(Value v, Value m) {
  api_combo_box_set_active_iter(v, zx_null());
  zx_set(v, "model", m);
  if (zxv_truth(m) && zxv_is_number(zx_get(v, "pendingIndex"))) {
    api_combo_box_set_active(v, metric(v, zx("pendingIndex")));
    zx_set(v, "pendingIndex", zx_null());
  }
}

static Value combo_string(Value v, Value key) {
  Value it = api_combo_box_get_active_iter(v);
  int col = zx_number(control_get(v, key, zx(-1)));
  return zxv_truth(it) && col >= 0 ? model_value(view_model(v), it, col) : zx_null();
}

static Value api_combo_box_get_active_id(Value v) {
  return combo_string(v, zx("gtk_id_column"));
}

static Value api_combo_box_set_active_id(Value v, Value id) {
  Value m = view_model(v);
  int col = zx_number(control_get(v, zx("gtk_id_column"), zx(-1)));
  if (!zxv_is_string(id)) {
    api_combo_box_set_active(v, -1);
    return zx_bool(1);
  }
  if (zxv_truth(m) && col >= 0) {
    for (int i = 0; i < iter_count(m, zx_null()); i++) {
      Value it = iter_nth(m, zx_null(), i);
      if (zx_equal(model_value(m, it, col), id)) {
        api_combo_box_set_active_iter(v, it);
        return zx_bool(1);
      }
    }
  }
  return zx_bool(0);
}

static Value api_combo_box_get_has_entry(Value v) {
  return zx_bool(zxv_truth(zx_get(v, "hasEntry")));
}

static Value api_combo_box_text_get_active_text(Value v) {
  return combo_string(v, zx("gtk_entry_text_column"));
}

static void api_combo_box_text_insert(Value v, double i, Value id, Value text) {
  if (zxv_is_string(text)) {
    list_insert_values(view_model(v), i, zx_list(0, 1), zx_list(text, id), 2);
    invalidate_paint(v);
  }
}

static void api_combo_box_text_append(Value v, Value id, Value text) {
  api_combo_box_text_insert(v, -1, id, text);
}

static void api_combo_box_text_prepend(Value v, Value id, Value text) {
  api_combo_box_text_insert(v, 0, id, text);
}

static void api_combo_box_text_insert_text(Value v, double i, Value text) {
  api_combo_box_text_insert(v, i, zx_null(), text);
}

static void api_combo_box_text_append_text(Value v, Value text) {
  api_combo_box_text_insert_text(v, -1, text);
}

static void api_combo_box_text_prepend_text(Value v, Value text) {
  api_combo_box_text_insert_text(v, 0, text);
}

static void api_combo_box_text_remove(Value v, double index) {
  Value m = view_model(v), it = iter_nth(m, zx_null(), index);
  if (zxv_truth(it)) {
    if (api_combo_box_get_active(v) == index) {
      api_combo_box_set_active(v, -1);
    }
    store_remove(m, it);
    invalidate_paint(v);
  }
}

static void api_combo_box_text_remove_all(Value v) {
  api_combo_box_set_active(v, -1);
  store_clear(view_model(v));
  invalidate_paint(v);
}

static Value member_list(Value v, Value name) {
  Value list = zx_get(v, name);
  if (!zxv_truth(list)) {
    list = zx_array();
    zx_set(v, name, list);
  }
  return list;
}

static void member_add(Value v, Value key, Value x) {
  Value list = member_list(v, key);
  if (zxv_index(list, x, 0) < 0) {
    zxv_append(list, x);
    invalidate_paint(v);
  }
}

static void member_remove(Value v, Value key, Value x) {
  Value list = member_list(v, key);
  int i = zxv_index(list, x, 0);
  if (i >= 0) {
    zxv_splice(list, i, 1, zxv_undefined());
    invalidate_paint(v);
  }
}

static Value member_copy(Value v, Value key) {
  Value list = member_list(v, key);
  return zxv_range(list, 0, zxv_length(list));
}

static Value api_action_group_get_action(Value v, Value name) {
  Value a = member_list(v, zx("actions"));
  for (int i = 0; i < zxv_length(a); i++) {
    Value action = zx_get(a, i);
    if (zx_equal(zx_get(action, "gtk_name"), name)) {
      return action;
    }
  }
  return zx_null();
}

static void api_action_group_add_action(Value v, Value a) {
  if (!zxv_truth(api_action_group_get_action(v, zx_get(a, "gtk_name")))) {
    member_add(v, zx("actions"), a);
    zx_set(a, "actionGroup", v);
  }
}

static void api_action_group_add_action_with_accel(Value v, Value a, Value accel) {
  api_action_group_add_action(v, a);
  zx_set(a, "gtk_accel_path",
         zx_join("<Actions>/", zx_get(v, "gtk_name"), "/", zx_get(a, "gtk_name")));
  zx_set(a, "accelerator", accel);
}

static void api_action_group_remove_action(Value v, Value a) {
  if (zx_equal(zx_get(a, "actionGroup"), v)) {
    member_remove(v, zx("actions"), a);
    zx_set(a, "actionGroup", zx_null());
  }
}

static Value api_action_group_list_actions(Value v) {
  return member_copy(v, zx("actions"));
}

static Value api_action_group_get_name(Value v) {
  return zx_get(v, "gtk_name");
}

static Value api_action_get_name(Value v) {
  return zx_get(v, "gtk_name");
}

static Value action_flag(Value v, Value key) {
  Value g = zx_get(v, "actionGroup");
  return zx_bool(zxv_truth(control_get(v, key, zx_bool(1))) &&
                 (!zxv_truth(g) || zxv_truth(control_get(g, key, zx_bool(1)))));
}

static Value api_action_is_sensitive(Value v) {
  return action_flag(v, zx("property_sensitive"));
}

static Value api_action_is_visible(Value v) {
  return action_flag(v, zx("property_visible"));
}

static Value api_action_get_short_label(Value v) {
  return control_get(v, zx("gtk_short_label"),
                     control_get(v, zx("gtk_label"), zx_null()));
}

static void api_action_block_activate(Value v) {
  zx_set(v, "blockCount", metric(v, zx("blockCount")) + 1);
}

static void api_action_unblock_activate(Value v) {
  zx_set(v, "blockCount", larger(0, metric(v, zx("blockCount")) - 1));
}

static void api_action_activate(Value v) {
  if (!metric(v, zx("blockCount")) && zxv_truth(api_action_is_sensitive(v))) {
    if (zx_equal(zx_get(v, "gtkClass"), "GtkToggleAction")) {
      control_set(v, zx("active"), zx_bool(!zxv_truth(zx_get(v, "active"))));
    }
    emit_signal(v, zx("activate"));
  }
}

static void api_action_set_accel_group(Value v, Value group) {
  zx_set(v, "gtk_accel_group", group);
}

static Value api_widget_get_style_context(Value v) {
  Value s = zx_get(v, "context");
  if (!zxv_truth(s)) {
    s = zx_props("gtkClass", "GtkStyleContext", "widget", v);
    zx_set(v, "context", s);
  }
  return s;
}

static Value api_style_context_has_class(Value v, Value name) {
  return zx_bool(zxv_index(member_list(v, zx("classes")), name, 0) >= 0);
}

static void api_style_context_save(Value v) {
  Value snapshot =
      zx_props("classes", member_copy(v, zx("classes")), "state",
               zx_get(v, "gtk_state"), "direction", zx_get(v, "gtk_direction"),
               "junction", zx_get(v, "gtk_junction_sides"));
  zxv_append(member_list(v, zx("saved")), snapshot);
}

static void api_style_context_restore(Value v) {
  Value stack = member_list(v, zx("saved"));
  int n = zxv_length(stack);
  if (n) {
    Value s = zx_get(stack, n - 1);
    zx_set(v, "classes", zx_get(s, "classes"));
    zx_set(v, "gtk_state", zx_get(s, "state"));
    zx_set(v, "gtk_direction", zx_get(s, "direction"));
    zx_set(v, "gtk_junction_sides", zx_get(s, "junction"));
    zxv_splice(stack, n - 1, 1, zxv_undefined());
  }
}

static void api_menu_shell_append(Value v, Value item) {
  put_child(v, item, -1);
}

static void api_menu_shell_prepend(Value v, Value item) {
  put_child(v, item, 0);
}

static void api_menu_shell_insert(Value v, Value item, double pos) {
  put_child(v, item, pos);
}

static void api_menu_reorder_child(Value v, Value item, double pos) {
  if (zx_equal(parent(item), v)) {
    reorder_child(v, item, pos);
    invalidate_paint(v);
  }
}

static Value api_menu_shell_get_selected_item(Value v) {
  Value item = zx_get(v, "selectedItem");
  return zxv_truth(item) && zx_equal(parent(item), v) ? item : zx_null();
}

static void api_menu_shell_deselect(Value v) {
  Value old = api_menu_shell_get_selected_item(v);
  if (zxv_truth(old)) {
    zx_set(v, "selectedItem", zx_null());
    emit_signal(old, zx("deselect"));
    invalidate_paint(v);
  }
}

static void api_menu_shell_select_item(Value v, Value item) {
  if (zx_equal(parent(item), v) &&
      !zx_equal(api_menu_shell_get_selected_item(v), item)) {
    api_menu_shell_deselect(v);
    zx_set(v, "selectedItem", item);
    emit_signal(item, zx("select"));
    invalidate_paint(v);
  }
}

static void api_menu_shell_select_first(Value v, Value sensitive_only) {
  for (int i = 0; i < child_count(v); i++) {
    Value item = child_at(v, i);
    if (zxv_truth(visible(item)) &&
        (!zxv_truth(sensitive_only) || zxv_truth(is_sensitive(item)))) {
      api_menu_shell_select_item(v, item);
      return;
    }
  }
}

static void api_menu_shell_deactivate(Value v) {
  api_menu_shell_deselect(v);
  emit_signal(v, zx("deactivate"));
}

static void api_menu_shell_cancel(Value v) {
  api_menu_shell_deactivate(v);
  emit_signal(v, zx("selection-done"));
}

static void api_menu_item_activate(Value item) {
  if (zxv_truth(is_sensitive(item))) {
    Value cls = zx_get(item, "gtkClass");
    if (zx_equal(cls, "GtkCheckMenuItem") || zx_equal(cls, "GtkRadioMenuItem")) {
      control_set(item, zx("active"), zx_bool(!zxv_truth(zx_get(item, "active"))));
    }
    emit_signal(item, zx("activate"));
  }
}

static void api_menu_shell_activate_item(Value v, Value item, Value force) {
  if (zx_equal(parent(item), v)) {
    if (zxv_truth(force)) {
      api_menu_shell_deactivate(v);
    }
    api_menu_item_activate(item);
    emit_signal(v, zx("selection-done"));
  }
}

static void api_menu_set_active(Value v, double i) {
  Value item = child_at(v, i);
  if (zxv_truth(item)) {
    zx_set(v, "activeItem", item);
  }
}

static Value api_menu_get_active(Value v) {
  Value c = zx_get(v, "activeItem");
  return zxv_truth(c) && zx_equal(parent(c), v) ? c : child_at(v, 0);
}

static void api_toolbar_insert(Value v, Value item, double pos) {
  put_child(v, item, pos);
}

static void api_toolbar_unset_style(Value v) {
  control_set(v, zx("gtk_style"), zx(3));
}

static void api_toolbar_unset_icon_size(Value v) {
  control_set(v, zx("gtk_icon_size"), zx(3));
}

static void api_tool_item_group_insert(Value v, Value item, double pos) {
  put_child(v, item, pos);
}

static void api_tool_item_group_set_item_position(Value v, Value item, double pos) {
  api_menu_reorder_child(v, item, pos);
}

static void api_action_bar_pack_start(Value v, Value c) {
  pack_start(v, c, zx_bool(0), zx_bool(1), 0);
}

static void api_action_bar_pack_end(Value v, Value c) {
  pack_end(v, c, zx_bool(0), zx_bool(1), 0);
}

static void api_header_bar_pack_start(Value v, Value c) {
  api_action_bar_pack_start(v, c);
}

static void api_header_bar_pack_end(Value v, Value c) {
  api_action_bar_pack_end(v, c);
}

// ListBox and FlowBox both select wrapper children, never their embedded widgets.
static int is_flow(Value v) {
  return zx_equal(zx_get(v, "gtkClass"), "GtkFlowBox");
}

static void list_insert_child(Value v, Value child, double pos) {
  if (zxv_truth(parent(child))) {
    return;
  }
  Value cls = is_flow(v) ? zx("GtkFlowBoxChild") : zx("GtkListBoxRow");
  if (!zx_equal(zx_get(child, "gtkClass"), cls)) {
    Value wrapper = widget();
    zx_set(wrapper, "gtkClass", cls);
    add_child(wrapper, child);
    show(wrapper);
    child = wrapper;
  }
  put_child(v, child, pos);
}

static void api_list_box_prepend(Value v, Value child) {
  list_insert_child(v, child, 0);
}

static double list_child_index(Value child) {
  Value p = parent(child);
  return zxv_truth(p) ? child_number(p, child) : -1;
}

static Value list_child_selected(Value child) {
  return zx_bool(zxv_truth(parent(child)) && zxv_truth(zx_get(child, "listSelected")));
}

static Value list_selection(Value v) {
  Value out = zx_array();
  for (int i = 0; i < child_count(v); i++) {
    Value c = child_at(v, i);
    if (zxv_truth(list_child_selected(c))) {
      zxv_append(out, c);
    }
  }
  return out;
}

static Value api_list_box_get_selected_row(Value v) {
  Value a = list_selection(v);
  return zxv_length(a) ? zx_get(a, 0) : zx_null();
}

static void list_change(Value v, Value target, int select, int all) {
  int mode = zx_number(control_get(v, zx("gtk_selection_mode"), zx(1))), changed = 0;
  if (select && (!mode || (all && mode != 3))) {
    return;
  }
  if (!all && (!zxv_truth(target) || !zx_equal(parent(target), v) ||
               !zxv_truth(control_get(target, zx("gtk_selectable"), zx_bool(1))))) {
    return;
  }
  for (int i = 0; i < child_count(v); i++) {
    Value c = child_at(v, i);
    int old = zxv_truth(list_child_selected(c));
    int next = old;
    if (all || zx_equal(c, target)) {
      next = select && zxv_truth(control_get(c, zx("gtk_selectable"), zx_bool(1)));
    } else if (select && mode != 3) {
      next = 0;
    }
    if (old != next) {
      zx_set(c, "listSelected", next);
      changed = 1;
    }
  }
  if (changed) {
    invalidate_paint(v);
    if (!is_flow(v)) {
      dispatch(v, zx("row-selected"), 1, select && !all ? target : zx_null(), zx_null(),
               zx_null());
    }
    emit_signal(v, is_flow(v) ? zx("selected-children-changed")
                              : zx("selected-rows-changed"));
  }
}

static void list_mode(Value v, double mode) {
  double old = zx_number(control_get(v, zx("gtk_selection_mode"), zx(1)));
  if (mode < 0 || mode > 3 || old == mode) {
    return;
  }
  if (!mode || old == 3) {
    list_change(v, zx_null(), 0, 1);
  }
  control_set(v, zx("gtk_selection_mode"), zx(mode));
}

static void list_foreach_selected(Value v, Value fn, Value data) {
  Value selected = list_selection(v);
  for (int i = 0; i < zxv_length(selected); i++) {
    Value c = zx_get(selected, i);
    if (zx_equal(parent(c), v)) {
      zx_call(fn, v, c, data);
    }
  }
}

static void api_list_box_row_set_selectable(Value child, Value b) {
  if (!zxv_truth(b) && zxv_truth(list_child_selected(child))) {
    list_change(parent(child), child, 0, 0);
  }
  control_set(child, zx("gtk_selectable"), zx_bool(zxv_truth(b)));
}

static Value api_list_box_get_row_at_y(Value v, double y) {
  for (int i = 0; i < child_count(v); i++) {
    Value c = child_at(v, i), a = bounds(c);
    double top = metric(a, zx("y")) - metric(bounds(v), zx("y"));
    if (zxv_truth(visible(c)) && y >= top && y < top + alloc_height(c)) {
      return c;
    }
  }
  return zx_null();
}

static Value api_flow_box_get_child_at_pos(Value v, double x, double y) {
  for (int i = 0; i < child_count(v); i++) {
    Value c = child_at(v, i);
    if (zxv_truth(visible(c)) && inside(bounds(c), x + metric(bounds(v), zx("x")),
                                        y + metric(bounds(v), zx("y")), 0, 0)) {
      return c;
    }
  }
  return zx_null();
}

static void api_list_box_set_placeholder(Value v, Value child) {
  control_set(v, zx("placeholder"), child);
}
