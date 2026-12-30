// Pointer coordinates for icon drops are widget coordinates. GTK distinguishes
// the four outer quarters from a drop into the item itself.
static Value api_icon_view_get_dest_item_at_pos(Value v, double x, double y) {
  Value p = widget_to_bin(v, x, y);
  x = metric(p, zx("x"));
  y = metric(p, zx("y"));
  for (int i = 0; i < count(v); i++) {
    Value r = icon_rect(v, i, zx_null());
    if (!zxv_truth(r) || !inside(r, x, y, 0, 0)) {
      continue;
    }
    double dx = (x - metric(r, zx("x"))) / larger(1, metric(r, zx("width"))),
           dy = (y - metric(r, zx("y"))) / larger(1, metric(r, zx("height")));
    int pos = dx < 0.25 ? 2 : dx > 0.75 ? 3 : dy < 0.25 ? 4 : dy > 0.75 ? 5 : 1;
    return zx_props("path", visible_path(v, i), "pos", pos);
  }
  return zx_null();
}

static void api_icon_view_set_drag_dest_item(Value v, Value path, double pos) {
  api_tree_view_set_drag_dest_row(v, path, pos);
}

static Value api_icon_view_get_drag_dest_item(Value v) {
  return api_tree_view_get_drag_dest_row(v);
}

static Value api_icon_view_get_tooltip_context(Value v, double x, double y,
                                               Value keyboard) {
  Value pt = widget_to_bin(v, x, y),
        c = zxv_truth(keyboard) ? cursor(v)
                                : hit(v, metric(pt, zx("x")), metric(pt, zx("y")));
  if (!zxv_truth(c)) {
    return zx_null();
  }
  Value p = zx_get(c, "path"), m = view_model(v);
  return zx_props("path", p, "model", m, "iter",
                  zxv_truth(m) ? model_iter(m, p) : zx_null(), "x", zx_get(pt, "x"),
                  "y", zx_get(pt, "y"));
}

static void tooltip_rect(Value v, Value tip, Value r) {
  if (!zxv_truth(r)) {
    return;
  }
  Value p = bin_to_widget(v, metric(r, zx("x")), metric(r, zx("y")));
  api_tooltip_set_tip_area(tip, rect(metric(p, zx("x")), metric(p, zx("y")),
                                     metric(r, zx("width")), metric(r, zx("height"))));
}

static void api_icon_view_set_tooltip_cell(Value v, Value tip, Value path, Value cell) {
  tooltip_rect(v, tip, bound_rect(v, path, cell));
}

static void api_icon_view_set_tooltip_item(Value v, Value tip, Value path) {
  api_icon_view_set_tooltip_cell(v, tip, path, zx_null());
}

static void api_tree_view_set_tooltip_cell(Value v, Value tip, Value path, Value col,
                                           Value cell) {
  Value r = api_tree_view_get_cell_area(v, path, col);
  if (zxv_truth(cell)) {
    Value pos = api_tree_view_column_cell_get_position(col, cell);
    if (zxv_truth(pos)) {
      zx_set(r, "x", metric(r, zx("x")) + metric(pos, zx("start")));
      zx_set(r, "width", metric(pos, zx("width")));
    }
  }
  tooltip_rect(v, tip, r);
}

static void api_tree_view_set_tooltip_row(Value v, Value tip, Value path) {
  Value r = bound_area(v, path, zx_null());
  if (zxv_truth(r)) {
    zx_set(r, "x", 0);
    zx_set(r, "width", alloc_width(v));
    tooltip_rect(v, tip, r);
  }
}

static Value api_tree_view_is_blank_at_pos(Value v, double x, double y) {
  Value h = hit(v, x, y);
  if (!zxv_truth(h)) {
    return zx_bool(1);
  }
  Value r = api_tree_view_get_cell_area(v, zx_get(h, "path"), zx_get(h, "column"));
  return zx_bool(!inside(r, x, y, 0, 0));
}

static Value api_tree_view_is_rubber_banding_active(Value v) {
  return zx_bool(zxv_truth(zx_get(v, "drag")));
}

static void api_tree_view_set_column_drag_function(Value v, Value fn, Value data,
                                                   Value destroy) {
  tree_callback(v, zx("columnDrag"), fn, data, destroy);
}

static void api_tree_view_set_search_position_func(Value v, Value fn, Value data,
                                                   Value destroy) {
  tree_callback(v, zx("searchPosition"), fn, data, destroy);
}

static Value api_tree_view_get_search_position_func(Value v) {
  return tree_callback_part(v, zx("searchPosition"), zx("fn"));
}

static void api_tree_view_set_destroy_count_func(Value v, Value fn, Value data,
                                                 Value destroy) {
  tree_callback(v, zx("destroyCount"), fn, data, destroy);
}

static void api_icon_view_enable_model_drag_dest(Value v, Value targets, double n,
                                                 double actions) {
  api_drag_dest_set(v, 0, targets, n, actions);
}

static void api_tree_view_enable_model_drag_dest(Value v, Value targets, double n,
                                                 double actions) {
  api_drag_dest_set(v, 0, targets, n, actions);
}

static void api_icon_view_enable_model_drag_source(Value v, double buttons,
                                                   Value targets, double n,
                                                   double actions) {
  api_drag_source_set(v, buttons, targets, n, actions);
}

static void api_tree_view_enable_model_drag_source(Value v, double buttons,
                                                   Value targets, double n,
                                                   double actions) {
  api_drag_source_set(v, buttons, targets, n, actions);
}

static void api_tree_view_unset_rows_drag_source(Value v) {
  api_drag_source_unset(v);
}

static void api_tree_view_unset_rows_drag_dest(Value v) {
  api_drag_dest_unset(v);
}

static void api_icon_view_unset_model_drag_source(Value v) {
  api_drag_source_unset(v);
}

static void api_icon_view_unset_model_drag_dest(Value v) {
  api_drag_dest_unset(v);
}

static Value api_widget_get_clipboard(Value v, Value selection) {
  return api_clipboard_get_for_display(api_widget_get_display(v), selection);
}

static void api_editable_copy_clipboard(Value v) {
  Value r = api_editable_get_selection_bounds(v);
  if (zxv_truth(r) && zxv_truth(control_get(v, zx("gtk_visibility"), zx_bool(1)))) {
    api_clipboard_set_text(
        api_widget_get_clipboard(v, zx("CLIPBOARD")),
        api_editable_get_chars(v, metric(r, zx("start")), metric(r, zx("end"))), -1);
  }
}

static void api_editable_cut_clipboard(Value v) {
  api_editable_copy_clipboard(v);
  if (zxv_truth(api_editable_get_editable(v))) {
    api_editable_delete_selection(v);
  }
}

static void api_editable_paste_clipboard(Value v) {
  if (!zxv_truth(api_editable_get_editable(v))) {
    return;
  }
  Value text =
      api_clipboard_wait_for_text(api_widget_get_clipboard(v, zx("CLIPBOARD")));
  if (zxv_is_string(text)) {
    api_editable_delete_selection(v);
    double end = api_editable_insert_text(v, text, -1, metric(v, zx("gtk_position")));
    api_editable_select_region(v, end, end);
  }
}

static void api_entry_buffer_emit_inserted_text(Value b, double pos, Value text,
                                                double n) {
  dispatch(b, zx("inserted-text"), 3, zx(pos), text, zx(n));
}

static void api_entry_buffer_emit_deleted_text(Value b, double pos, double n) {
  dispatch(b, zx("deleted-text"), 2, zx(pos), zx(n), zx_null());
}

static void api_entry_set_completion(Value v, Value c) {
  Value old = zx_get(v, "gtk_completion");
  if (zxv_truth(old)) {
    zx_set(old, "owner", zx_null());
  }
  zx_set(v, "gtk_completion", c);
  if (zxv_truth(c)) {
    zx_set(c, "owner", v);
  }
}

static Value api_entry_completion_get_entry(Value c) {
  return control_get(c, zx("owner"), zx_null());
}

static void api_entry_completion_set_match_func(Value c, Value fn, Value data,
                                                Value destroy) {
  tree_callback(c, zx("match"), fn, data, destroy);
}

static Value api_entry_completion_compute_prefix(Value c, Value key) {
  Value m = zx_get(c, "model"), fn = tree_callback_part(c, zx("match"), zx("fn")),
        prefix = zx_null(), matches = zx_array();
  zx_set(c, "matches", matches);
  if (!zxv_truth(m)) {
    return prefix;
  }
  int col = api_entry_completion_get_text_column(c);
  for (int i = 0; i < iter_count(m, zx_null()); i++) {
    Value it = iter_nth(m, zx_null(), i),
          text = col >= 0 ? model_value(m, it, col) : zx_null();
    int accept =
        zxv_truth(fn)
            ? zxv_truth(zx_call(fn, c, key, it,
                                tree_callback_part(c, zx("match"), zx("data"))))
            : zxv_is_string(text) && tm_locate(zx_method(text, "toLowerCase"),
                                               zx_method(key, "toLowerCase"), 0) == 0;
    if (!accept) {
      continue;
    }
    zxv_append(matches, it);
    if (!zxv_is_string(text) || tm_locate(text, key, 0) != 0) {
      continue;
    }
    if (!zxv_is_string(prefix)) {
      prefix = text;
      continue;
    }
    int j = 0;
    while (j < zxv_length(prefix) && j < zxv_length(text) &&
           zxv_char_code(prefix, j) == zxv_char_code(text, j)) {
      j++;
    }
    prefix = zxv_units(prefix, 0, j);
  }
  return prefix;
}

static void api_entry_completion_complete(Value c) {
  Value v = api_entry_completion_get_entry(c);
  if (!zxv_truth(v)) {
    return;
  }
  Value p = api_entry_completion_compute_prefix(c, text_of(v));
  zx_set(c, "completionPrefix", p);
  if (!zxv_length(zx_get(c, "matches"))) {
    emit_signal(c, zx("no-matches"));
  }
}

static Value api_entry_completion_get_completion_prefix(Value c) {
  return control_get(c, zx("completionPrefix"), zx_null());
}

static void api_entry_completion_insert_prefix(Value c) {
  api_entry_completion_complete(c);
  Value v = api_entry_completion_get_entry(c),
        prefix = api_entry_completion_get_completion_prefix(c);
  if (!zxv_truth(v) || !zxv_is_string(prefix)) {
    return;
  }
  int n = a_offset(text_of(v), -1, 1);
  dispatch(c, zx("insert-prefix"), 1, prefix, zx_null(), zx_null());
  set_text(v, prefix);
  api_editable_select_region(v, n, -1);
}

static void completion_action(Value c, double index, Value text, int markup) {
  Value a = member_list(c, zx("completionActions"));
  if (index < 0 || index > zxv_length(a)) {
    index = zxv_length(a);
  }
  zxv_splice(a, index, 0, zx_list(zx_props("text", text, "markup", markup)));
}

static void api_entry_completion_insert_action_text(Value c, double index, Value text) {
  completion_action(c, index, text, 0);
}

static void api_entry_completion_insert_action_markup(Value c, double index,
                                                      Value text) {
  completion_action(c, index, text, 1);
}

static void api_entry_completion_delete_action(Value c, double index) {
  Value a = member_list(c, zx("completionActions"));
  if (index >= 0 && index < zxv_length(a)) {
    zxv_splice(a, index, 1, zxv_undefined());
  }
}

static Value api_entry_get_icon_area(Value v, double i) {
  if (!api_entry_get_icon_storage_type(v, i)) {
    return rect(0, 0, 0, 0);
  }
  int right = (i == 1) != (api_widget_get_direction(v) == 2);
  return rect(right ? alloc_width(v) - 22 : 6, (alloc_height(v) - 16) / 2, 16, 16);
}

static double api_entry_get_icon_at_pos(Value v, double x, double y) {
  for (int i = 0; i < 2; i++) {
    if (inside(api_entry_get_icon_area(v, i), x, y, 0, 0)) {
      return i;
    }
  }
  return -1;
}

static Value api_entry_get_text_area(Value v) {
  double left = 6, right = 6;
  for (int i = 0; i < 2; i++) {
    Value r = api_entry_get_icon_area(v, i);
    if (!metric(r, zx("width"))) {
      continue;
    }
    if (metric(r, zx("x")) == 6) {
      left += 20;
    } else {
      right += 20;
    }
  }
  return rect(left, 1, larger(0, alloc_width(v) - left - right),
              larger(0, alloc_height(v) - 2));
}

static void api_entry_set_icon_drag_source(Value v, double i, Value targets,
                                           double actions) {
  Value icon = entry_icon(v, i);
  zx_set(icon, "targets", targets);
  zx_set(icon, "actions", actions);
}

static double api_entry_get_current_icon_drag_source(Value v) {
  return zx_number(control_get(v, zx("dragIcon"), zx(-1)));
}

static double api_entry_text_index_to_layout_index(Value v, double index) {
  double pos = metric(v, zx("preeditIndex"));
  return index > pos ? index + metric(v, zx("preeditBytes")) : index;
}

static double api_entry_layout_index_to_text_index(Value v, double index) {
  double pos = metric(v, zx("preeditIndex"));
  return index > pos ? larger(pos, index - metric(v, zx("preeditBytes"))) : index;
}

static void api_spin_button_update(Value v) {
  Value text = text_of(v);
  if (!zxv_is_string(text) || !zxv_length(text)) {
    return;
  }
  double x = zx_number(text);
  Value a = adjustment_for(v);
  if (x != x) {
    x = metric(v, zx("gtk_update_policy")) ? range_read(v) : 0;
  }
  if (zxv_truth(zx_get(v, "gtk_snap_to_ticks")) && get_step_increment(a) > 0) {
    double step = get_step_increment(a);
    x = get_lower(a) + step * (int)((x - get_lower(a)) / step + 0.5);
  }
  range_write(v, x);
  set_text(v, zxv_to_string(zx(range_read(v))));
}
