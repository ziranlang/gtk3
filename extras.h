#ifndef GTK3_EXTRAS_H
#define GTK3_EXTRAS_H

// ZX passes C varargs as a single vector. Keep each store mutation atomic.
static Value api_list_store_new(double n, Value types) {
  return list_new(n, types);
}

static Value api_tree_store_new(double n, Value types) {
  return tree_store_new(n, types);
}

static Value api_tree_path_new_from_indices(Value a) {
  int n = 0;
  while (n < zxv_length(a) && zx_number(zx_get(a, n)) != -1) {
    n++;
  }
  return path_indices(a, n);
}

static void api_tree_path_free(Value path) {
  zxv_splice(path, 0, zxv_length(path), zxv_undefined());
}

static void api_tree_row_reference_free(Value ref) {
  record_release(ref);
}

static Value api_tree_model_get_valist(Value m, Value it, Value columns) {
  return api_tree_model_get(m, it, columns);
}

static Value store_pairs(Value m, Value it, double pos, Value pairs, int insert) {
  Value cols = zx_array(), vals = zx_array();
  for (int i = 0; i + 1 < zxv_length(pairs); i += 2) {
    Value c = zx_get(pairs, i);
    if (zx_number(c) == -1) {
      break;
    }
    if (!index_ok(zx_number(c)) || zx_number(c) >= model_columns(m)) {
      return zx_null();
    }
    zxv_append(cols, c);
    zxv_append(vals, zx_get(pairs, i + 1));
  }
  if (insert) {
    return insert_node(m, it, pos, cols, vals, zxv_length(cols));
  }
  store_values(m, it, cols, vals, zxv_length(cols));
  return it;
}

static void api_list_store_set(Value m, Value it, Value pairs) {
  store_pairs(m, it, 0, pairs, 0);
}

static void api_tree_store_set(Value m, Value it, Value pairs) {
  store_pairs(m, it, 0, pairs, 0);
}

static void api_list_store_set_valist(Value m, Value it, Value pairs) {
  api_list_store_set(m, it, pairs);
}

static void api_tree_store_set_valist(Value m, Value it, Value pairs) {
  api_tree_store_set(m, it, pairs);
}

static Value api_list_store_insert_with_values(Value m, double pos, Value pairs) {
  return store_pairs(m, zx_null(), pos, pairs, 1);
}

static Value api_tree_store_insert_with_values(Value m, Value p, double pos,
                                               Value pairs) {
  return store_pairs(m, p, pos, pairs, 1);
}

// Row drags carry a model identity and an independent path snapshot.
static Value api_tree_set_row_drag_data(Value d, Value m, Value path) {
  if (!zx_equal(zx_get(d, "target"), zx("GTK_TREE_MODEL_ROW"))) {
    return zx_bool(0);
  }
  api_selection_data_set(d, zx("GTK_TREE_MODEL_ROW"), 8, zx_list(m, path_copy(path)),
                         2);
  return zx_bool(1);
}

static Value api_tree_get_row_drag_data(Value d) {
  Value a = zx_get(d, "data");
  if (!zx_equal(zx_get(d, "type"), zx("GTK_TREE_MODEL_ROW")) || !zxv_is_array(a) ||
      zxv_length(a) != 2 || !zxv_is_array(zx_get(a, 1))) {
    return zx_null();
  }
  return zx_props("model", zx_get(a, 0), "path", path_copy(zx_get(a, 1)));
}

static Value api_tree_drag_source_row_draggable(Value m, Value path) {
  return zx_bool(zxv_truth(model_iter(m, path)));
}

static Value api_tree_drag_source_drag_data_get(Value m, Value path, Value d) {
  return api_tree_set_row_drag_data(d, m, path);
}

static Value api_tree_drag_source_drag_data_delete(Value m, Value path) {
  Value it = model_iter(m, path);
  if (!zxv_truth(it)) {
    return zx_bool(0);
  }
  store_remove(m, it);
  return zx_bool(1);
}

static Value api_tree_drag_dest_row_drop_possible(Value m, Value path, Value d) {
  Value row = api_tree_get_row_drag_data(d);
  if (!zxv_truth(row) || !zx_equal(zx_get(row, "model"), m) || !path_depth(path)) {
    return zx_bool(0);
  }
  Value src = zx_get(row, "path");
  if (!zxv_truth(model_iter(m, src)) || zxv_truth(path_ancestor(src, path)) ||
      metric(m, zx("sortId")) != -2) {
    return zx_bool(0);
  }
  Value p = path_copy(path);
  path_up(p);
  return zx_bool(!path_depth(p) || zxv_truth(model_iter(m, p)));
}

static Value duplicate_row(Value m, Value it, Value p, double pos) {
  Value cols = zx_array(), vals = zx_array();
  for (int i = 0; i < model_columns(m); i++) {
    zxv_append(cols, zx(i));
    zxv_append(vals, model_value(m, it, i));
  }
  Value copy = insert_node(m, p, pos, cols, vals, zxv_length(cols));
  if (zxv_truth(copy)) {
    int n = iter_count(m, it);
    for (int i = 0; i < n; i++) {
      duplicate_row(m, iter_nth(m, it, i), copy, -1);
    }
  }
  return copy;
}

static Value api_tree_drag_dest_drag_data_received(Value m, Value path, Value d) {
  if (!zxv_truth(api_tree_drag_dest_row_drop_possible(m, path, d))) {
    return zx_bool(0);
  }
  Value p = path_copy(path);
  double pos = zx_number(zx_get(p, zxv_length(p) - 1));
  path_up(p);
  Value src = model_iter(m, zx_get(api_tree_get_row_drag_data(d), "path"));
  return zx_bool(zxv_truth(
      duplicate_row(m, src, path_depth(p) ? model_iter(m, p) : zx_null(), pos)));
}

// Sort before filtering. Header callbacks see only the previous visible row.
static void list_refresh(Value v) {
  if (!zxv_truth(v) || zxv_truth(zx_get(v, "refreshingRows"))) {
    return;
  }
  Value sort = zx_get(v, "sortRows"), filter = zx_get(v, "filterRows"),
        header = zx_get(v, "headerRows");
  if (!zxv_truth(sort) && !zxv_truth(filter) && !zxv_truth(header)) {
    return;
  }
  zx_set(v, "refreshingRows", 1);
  Value a = zx_get(v, "children");
  if (zxv_truth(sort) && zxv_truth(zx_get(sort, "fn"))) {
    for (int i = 1; i < zxv_length(a); i++) {
      int j = i;
      Value c = zx_get(a, i);
      while (j > 0 && zx_number(zx_call(zx_get(sort, "fn"), zx_get(a, j - 1), c,
                                        zx_get(sort, "data"))) > 0) {
        j--;
      }
      if (j < i) {
        zxv_splice(a, i, 1, zxv_undefined());
        zxv_splice(a, j, 0, zx_list(c));
      }
    }
  }
  Value before = zx_null();
  for (int i = 0; i < zxv_length(a); i++) {
    Value c = zx_get(a, i);
    if (zxv_truth(filter)) {
      api_widget_set_child_visible(
          c,
          zx_bool(!zxv_truth(zx_get(filter, "fn")) ||
                  zxv_truth(zx_call(zx_get(filter, "fn"), c, zx_get(filter, "data")))));
    }
    if (zxv_truth(header)) {
      if (zxv_truth(zx_get(header, "fn")) &&
          zxv_truth(api_widget_get_child_visible(c)) &&
          zxv_truth(zx_get(c, "visible"))) {
        zx_call(zx_get(header, "fn"), c, before, zx_get(header, "data"));
        before = c;
      } else {
        api_list_box_row_set_header(c, zx_null());
      }
    }
  }
  zx_set(v, "refreshingRows", 0);
  redraw(v);
}

static void api_list_box_set_filter_func(Value v, Value fn, Value data, Value destroy) {
  tree_callback(v, zx("filterRows"), fn, data, destroy);
  list_refresh(v);
}

static void api_list_box_set_sort_func(Value v, Value fn, Value data, Value destroy) {
  tree_callback(v, zx("sortRows"), fn, data, destroy);
  list_refresh(v);
}

static void api_list_box_set_header_func(Value v, Value fn, Value data, Value destroy) {
  tree_callback(v, zx("headerRows"), fn, data, destroy);
  list_refresh(v);
}

static void api_list_box_invalidate_filter(Value v) {
  list_refresh(v);
}

static void api_list_box_invalidate_headers(Value v) {
  list_refresh(v);
}

static void api_list_box_invalidate_sort(Value v) {
  list_refresh(v);
}

static void api_list_box_row_changed(Value c) {
  list_refresh(parent(c));
}

static void api_flow_box_child_changed(Value c) {
  list_refresh(parent(c));
}

static void api_flow_box_set_sort_func(Value v, Value fn, Value data, Value destroy) {
  api_list_box_set_sort_func(v, fn, data, destroy);
}

static void api_flow_box_set_filter_func(Value v, Value fn, Value data, Value destroy) {
  api_list_box_set_filter_func(v, fn, data, destroy);
}

static void api_flow_box_invalidate_filter(Value v) {
  list_refresh(v);
}

static void api_flow_box_invalidate_sort(Value v) {
  list_refresh(v);
}

static void api_flow_box_set_hadjustment(Value v, Value a) {
  control_set(v, zx("gtk_hadjustment"), a);
}

static void api_flow_box_set_vadjustment(Value v, Value a) {
  control_set(v, zx("gtk_vadjustment"), a);
}

static void api_list_box_drag_unhighlight_row(Value v) {
  Value c = zx_get(v, "highlightRow");
  if (zxv_truth(c)) {
    api_drag_unhighlight(c);
    zx_set(v, "highlightRow", zx_null());
  }
}

static void api_list_box_drag_highlight_row(Value v, Value c) {
  if (zx_equal(parent(c), v)) {
    api_list_box_drag_unhighlight_row(v);
    api_drag_highlight(c);
    zx_set(v, "highlightRow", c);
  }
}

static void bound_rows_changed(Value m, Value pos, Value removed, Value added,
                               Value v) {
  Value items = zxv_is_array(m) ? m : zx_get(m, "items"), cb = zx_get(v, "rowFactory");
  if (!zxv_is_array(items) || !zxv_truth(cb) || !zxv_truth(zx_get(cb, "fn"))) {
    return;
  }
  int first = zx_number(pos);
  if (first < 0 || first > child_count(v)) {
    return;
  }
  for (int i = 0; i < zx_number(removed) && first < child_count(v); i++) {
    remove_child(v, child_at(v, first));
  }
  for (int i = first; i < first + zx_number(added) && i < zxv_length(items); i++) {
    Value child = zx_call(zx_get(cb, "fn"), zx_get(items, i), zx_get(cb, "data"));
    if (zxv_truth(child)) {
      show(child);
      list_insert_child(v, child, i);
    }
  }
}

static void disconnect_bound_rows(Value v) {
  Value old = zx_get(v, "boundRows");
  double id = metric(v, zx("rowsHandler"));
  if (zxv_truth(old) && id) {
    disconnect_handler(old, id);
  }
  zx_set(v, "rowsHandler", 0);
  zx_set(v, "boundRows", zx_null());
}

static void list_dispose(Value v) {
  if (zxv_truth(zx_get(v, "boundRows"))) {
    disconnect_bound_rows(v);
  }
  Value keys = zx_list("sortRows", "filterRows", "headerRows", "rowFactory");
  for (int i = 0; i < zxv_length(keys); i++) {
    Value key = zx_get(keys, i), cb = zx_get(v, key);
    if (zxv_truth(cb)) {
      zx_set(v, key, zx_null());
      if (zxv_truth(zx_get(cb, "destroy"))) {
        zx_call(zx_get(cb, "destroy"), zx_get(cb, "data"));
      }
    }
  }
}

static void api_list_box_bind_model(Value v, Value m, Value fn, Value data,
                                    Value destroy) {
  disconnect_bound_rows(v);
  tree_callback(v, zx("rowFactory"), fn, data, destroy);
  while (child_count(v) > 0) {
    remove_child(v, child_at(v, 0));
  }
  if (!zxv_truth(m) || !zxv_truth(fn)) {
    return;
  }
  Value items = zxv_is_array(m) ? m : zx_get(m, "items");
  if (!zxv_is_array(items)) {
    return;
  }
  zx_set(v, "boundRows", m);
  if (!zxv_is_array(m)) {
    zx_set(v, "rowsHandler",
           signal_connect(m, zx("items-changed"), zxv_callback(bound_rows_changed), v));
  }
  bound_rows_changed(m, zx(0), zx(0), zx(zxv_length(items)), v);
}

static void api_flow_box_bind_model(Value v, Value m, Value fn, Value data,
                                    Value destroy) {
  api_list_box_bind_model(v, m, fn, data, destroy);
}

// Container properties share the same storage as box and grid allocation.
static Value packing_grid_key(Value name) {
  if (zx_equal(name, "left-attach")) {
    return zx("x");
  }
  if (zx_equal(name, "top-attach")) {
    return zx("y");
  }
  if (zx_equal(name, "width") || zx_equal(name, "height")) {
    return name;
  }
  return zx_null();
}

static Value api_container_child_get_property(Value v, Value c, Value name) {
  if (!zx_equal(parent(c), v)) {
    return zx_null();
  }
  if (zx_equal(name, "position")) {
    return zx(child_number(v, c));
  }
  if (zx_equal(name, "pack-type")) {
    return zx_get(c, "end");
  }
  if (zx_equal(name, "expand") || zx_equal(name, "fill") || zx_equal(name, "padding")) {
    return zx_get(packing(v, c), name);
  }
  Value key = packing_grid_key(name);
  if (zxv_truth(key)) {
    return zx_get(control_get(c, zx("gridArea"), rect(0, 0, 1, 1)), key);
  }
  return control_get(record_field(c, zx("childProperties")), name, zx_null());
}

static void api_container_child_notify(Value v, Value c, Value name) {
  if (zx_equal(parent(c), v)) {
    api_widget_child_notify(c, name);
  }
}

static void api_container_child_notify_by_pspec(Value v, Value c, Value spec) {
  api_container_child_notify(v, c, zx_get(spec, "name"));
}

static void api_container_child_set_property(Value v, Value c, Value name, Value x) {
  if (!zx_equal(parent(c), v)) {
    return;
  }
  if (zx_equal(name, "position")) {
    reorder_child(v, c, zx_number(x));
  } else if (zx_equal(name, "expand")) {
    zx_set(c, "packExpand", zx_bool(zxv_truth(x)));
  } else if (zx_equal(name, "fill")) {
    zx_set(c, "noFill", zx_bool(!zxv_truth(x)));
  } else if (zx_equal(name, "padding")) {
    zx_set(c, "packPad", larger(0, zx_number(x)));
  } else if (zx_equal(name, "pack-type")) {
    zx_set(c, "end", zx_number(x) == 1 ? 1 : 0);
  } else {
    Value key = packing_grid_key(name);
    if (zxv_truth(key)) {
      Value a = control_get(c, zx("gridArea"), rect(0, 0, 1, 1));
      zx_set(a, key, x);
      zx_set(c, "gridArea", a);
    } else {
      zx_set(record_field(c, zx("childProperties")), name, x);
    }
  }
  api_container_child_notify(v, c, name);
  redraw(v);
}

static void api_container_child_set(Value v, Value c, Value props) {
  Value keys = zxv_property_keys(props);
  api_widget_freeze_child_notify(c);
  for (int i = 0; i < zxv_length(keys); i++) {
    Value k = zx_get(keys, i);
    api_container_child_set_property(v, c, k, zx_get(props, k));
  }
  api_widget_thaw_child_notify(c);
}

static Value api_container_child_get(Value v, Value c, Value keys) {
  Value out = zx_object();
  for (int i = 0; i < zxv_length(keys); i++) {
    Value k = zx_get(keys, i);
    zx_set(out, k, api_container_child_get_property(v, c, k));
  }
  return out;
}

static void api_container_child_set_valist(Value v, Value c, Value props) {
  api_container_child_set(v, c, props);
}

static Value api_container_child_get_valist(Value v, Value c, Value keys) {
  return api_container_child_get(v, c, keys);
}

static void api_container_add_with_properties(Value v, Value c, Value props) {
  add_child(v, c);
  api_container_child_set(v, c, props);
}

static void api_container_forall(Value v, Value fn, Value data) {
  api_container_foreach(v, fn, data);
}

static void api_container_resize_children(Value v) {
  allocate(v, bounds(v));
  if (zxv_truth(zx_get(v, "reallocateRedraws"))) {
    redraw(v);
  }
}

static void api_container_check_resize(Value v) {
  emit_signal(v, zx("check-resize"));
  api_container_resize_children(v);
}

static void api_container_set_reallocate_redraws(Value v, Value enabled) {
  zx_set(v, "reallocateRedraws", enabled);
}

static Value api_container_child_type(Value v) {
  if (child_count(v) &&
      (zxv_truth(zx_get(v, "window")) || zxv_truth(zx_get(v, "button")) ||
       zx_equal(zx_get(v, "gtkClass"), "GtkFrame"))) {
    return zx_null();
  }
  return zx("GtkWidget");
}

static void api_popover_bind_model(Value v, Value model, Value prefix) {
  Value old = zx_get(v, "contentMenu");
  if (zxv_truth(old)) {
    api_menu_shell_bind_model(old, zx_null(), zx_null(), zx_bool(0));
    remove_child(v, old);
  }
  zx_set(v, "contentMenu", zx_null());
  if (zxv_truth(model)) {
    Value menu = api_menu_new();
    api_menu_shell_bind_model(menu, model, prefix, zx_bool(1));
    add_child(v, menu);
    zx_set(v, "contentMenu", menu);
    show_all(menu);
  }
}

static Value api_popover_new_from_model(Value anchor, Value model) {
  Value v = api_popover_new(anchor);
  api_popover_bind_model(v, model, zx_null());
  return v;
}

static void api_popover_set_pointing_to(Value v, Value area) {
  control_set(v, zx("pointingTo"), zxv_truth(area) ? record_copy(area) : zx_null());
}

static Value api_popover_get_pointing_to(Value v) {
  Value r = zx_get(v, "pointingTo");
  return zxv_truth(r) ? record_copy(r) : zx_null();
}

static void api_popover_popup(Value v) {
  show(v);
}

static void api_popover_popdown(Value v) {
  if (zxv_truth(visible(v))) {
    hide(v);
    emit_signal(v, zx("closed"));
  }
}

static void api_frame_set_label_align(Value v, double x, double y) {
  control_set(v, zx("labelX"), zx(x < 0 ? 0 : x > 1 ? 1 : x));
  control_set(v, zx("labelY"), zx(y < 0 ? 0 : y > 1 ? 1 : y));
}

static Value api_frame_get_label_align(Value v) {
  return zx_props("xalign", metric(v, zx("labelX")), "yalign",
                  control_get(v, zx("labelY"), zx(0.5)));
}

static Value scrolled_bar(Value v, int vert) {
  Value key = vert ? zx("vBar") : zx("hBar"),
        a = vert ? zx("gtk_vadjustment") : zx("gtk_hadjustment"), adjust = zx_get(v, a),
        bar = zx_get(v, key);
  if (!zxv_truth(adjust)) {
    adjust = adjustment_new(0, 0, 0, 0, 0, 0);
    zx_set(v, a, adjust);
  }
  if (!zxv_truth(bar)) {
    bar = api_scrollbar_new(zx(vert), adjust);
    zx_set(v, key, bar);
  } else {
    zx_set(bar, "gtk_adjustment", adjust);
  }
  return bar;
}

static Value api_scrolled_window_get_hscrollbar(Value v) {
  return scrolled_bar(v, 0);
}

static Value api_scrolled_window_get_vscrollbar(Value v) {
  return scrolled_bar(v, 1);
}

static void api_scrolled_window_add_with_viewport(Value v, Value child) {
  if (child_count(v) || zxv_truth(parent(child))) {
    return;
  }
  scrolled_bar(v, 0);
  scrolled_bar(v, 1);
  Value viewport =
      api_viewport_new(zx_get(v, "gtk_hadjustment"), zx_get(v, "gtk_vadjustment"));
  add_child(v, viewport);
  add_child(viewport, child);
  show(viewport);
}

static Value api_text_attributes_new(void) {
  return zx_props("refs", 1, "font_scale", 1, "editable", zx_bool(1), "invisible",
                  zx_bool(0), "justification", 0, "direction", 0, "wrap_mode", 0,
                  "appearance", zx_object());
}

static void api_text_attributes_copy_values(Value src, Value dest) {
  Value keys = zxv_property_keys(src);
  for (int i = 0; i < zxv_length(keys); i++) {
    Value k = zx_get(keys, i), x = zx_get(src, k);
    if (!zx_equal(k, "refs")) {
      zx_set(dest, k, zx_equal(k, "appearance") && zxv_truth(x) ? record_copy(x) : x);
    }
  }
}

static Value api_text_attributes_copy(Value src) {
  Value dest = api_text_attributes_new();
  api_text_attributes_copy_values(src, dest);
  return dest;
}

static Value api_text_attributes_ref(Value v) {
  return record_ref(v);
}

static void api_text_attributes_unref(Value v) {
  record_release(v);
}

static void api_paper_size_free(Value v) {
  record_release(v);
}

static Value api_recent_info_ref(Value v) {
  return record_ref(v);
}

static void api_recent_info_unref(Value v) {
  record_release(v);
}

// Preserve the outer event when handlers synchronously dispatch another one.
static Value api_get_event_widget(Value e) {
  Value w = zx_get(e, "widget"), win = zx_get(e, "window");
  if (zxv_truth(w)) {
    return w;
  }
  return zxv_truth(win) ? control_get(win, zx("widget"), zx_null()) : zx_null();
}

static Value api_get_current_event(void) {
  Value e = zx_get(environment(), "currentEvent");
  return zxv_truth(e) ? record_copy(e) : zx_null();
}

static double api_get_current_event_time(void) {
  Value e = zx_get(environment(), "currentEvent");
  return zxv_truth(e) ? metric(e, zx("time")) : 0;
}

static Value api_get_current_event_device(void) {
  Value e = zx_get(environment(), "currentEvent");
  return zxv_truth(e) ? control_get(e, zx("device"), zx_null()) : zx_null();
}

static Value api_get_current_event_state(void) {
  Value e = zx_get(environment(), "currentEvent");
  return zxv_truth(e) ? control_get(e, zx("state"), zx_null()) : zx_null();
}

static Value event_signal_name(Value e) {
  int type = metric(e, zx("type"));
  switch (type) {
  case 0:
    return zx("delete-event");
  case 1:
    return zx("destroy-event");
  case 3:
    return zx("motion-notify-event");
  case 4:
  case 5:
  case 6:
    return zx("button-press-event");
  case 7:
    return zx("button-release-event");
  case 8:
    return zx("key-press-event");
  case 9:
    return zx("key-release-event");
  case 10:
    return zx("enter-notify-event");
  case 11:
    return zx("leave-notify-event");
  case 12:
    return zxv_truth(zx_get(e, "in")) ? zx("focus-in-event") : zx("focus-out-event");
  case 13:
    return zx("configure-event");
  case 14:
    return zx("map-event");
  case 15:
    return zx("unmap-event");
  case 31:
    return zx("scroll-event");
  case 37:
  case 38:
  case 39:
  case 40:
    return zx("touch-event");
  default:
    return zx_null();
  }
}

static int event_handlers(Value v, Value name, Value e) {
  if (!zxv_truth(name)) {
    return 0;
  }
  Value a = member_copy(v, zx("handlers"));
  for (int after = 0; after < 2; after++) {
    for (int i = 0; i < zxv_length(a); i++) {
      Value h = zx_get(a, i), fn = zx_get(h, "callback");
      if (zxv_truth(fn) && !zxv_truth(zx_get(h, "blocked")) &&
          zx_equal(zx_get(h, "name"), name) && metric(h, zx("after")) == after &&
          zxv_truth(zx_call(fn, v, e, zx_get(h, "data")))) {
        return 1;
      }
    }
  }
  return 0;
}

static int event_phase(Value v, Value e, int phase) {
  Value a = member_copy(v, zx("controllers"));
  for (int i = zxv_length(a) - 1; i >= 0; i--) {
    Value c = zx_get(a, i);
    if (api_event_controller_get_propagation_phase(c) == phase &&
        api_event_controller_handle_event(c, e)) {
      return 1;
    }
  }
  return 0;
}

static int deliver_event(Value v, Value e, int target) {
  if (zxv_is_number(zx_get(e, "x")) && zxv_is_number(zx_get(e, "y"))) {
    zx_set(v, "pointer", zx_props("x", zx_get(e, "x"), "y", zx_get(e, "y")));
  }
  int handled = (target && event_phase(v, e, 3)) || event_handlers(v, zx("event"), e) ||
                event_handlers(v, event_signal_name(e), e) || event_phase(v, e, 2);
  dispatch(v, zx("event-after"), 1, e, zx_null(), zx_null());
  return handled;
}

static Value api_widget_get_pointer(Value v) {
  Value p = zx_get(v, "pointer");
  return zxv_truth(p) ? record_copy(p) : zx_props("x", -1, "y", -1);
}

static Value api_widget_event(Value v, Value e) {
  Value env = environment(), prev = zx_get(env, "currentEvent");
  zx_set(env, "currentEvent", e);
  int handled = deliver_event(v, e, 1);
  zx_set(env, "currentEvent", prev);
  return zx_bool(handled);
}

static Value api_window_mnemonic_activate(Value v, double key, double mods) {
  if (((int)mods & (int)api_accelerator_get_default_mod_mask()) !=
      api_window_get_mnemonic_modifier(v)) {
    return zx_bool(0);
  }
  Value targets = member_list(record_field(v, zx("mnemonics")), zxv_to_string(zx(key)));
  for (int i = 0; i < zxv_length(targets); i++) {
    Value t = zx_get(targets, i);
    if (zxv_truth(is_visible(t)) && zxv_truth(is_sensitive(t))) {
      if (zxv_length(targets) > 1) {
        zxv_splice(targets, i, 1, zxv_undefined());
        zxv_append(targets, t);
      }
      return api_widget_mnemonic_activate(t, zx_bool(zxv_length(targets) > 1));
    }
  }
  return zx_bool(0);
}

static Value api_window_activate_key(Value v, Value e) {
  double key = metric(e, zx("keyval")), mods = metric(e, zx("state"));
  return zx_bool(zxv_truth(api_window_mnemonic_activate(v, key, mods)) ||
                 zxv_truth(api_accel_groups_activate(v, key, mods)));
}

static int route_event(Value v, Value e, Value stop) {
  Value env = environment(), prev = zx_get(env, "currentEvent"), path = zx_array();
  zx_set(env, "currentEvent", e);
  for (Value p = v; zxv_truth(p) && !zx_equal(p, stop); p = parent(p)) {
    zxv_append(path, p);
  }
  int handled = 0;
  for (int i = zxv_length(path) - 1; i >= 0 && !handled; i--) {
    handled = event_phase(zx_get(path, i), e, 1);
  }
  for (int i = 0; i < zxv_length(path) && !handled; i++) {
    Value w = zx_get(path, i);
    if (!zxv_truth(is_sensitive(w))) {
      continue;
    }
    handled = deliver_event(w, e, i == 0);
    if (!handled && zxv_truth(zx_get(w, "window")) && metric(e, zx("type")) == 8) {
      handled = zxv_truth(api_window_activate_key(w, e));
    }
  }
  zx_set(env, "currentEvent", prev);
  return handled;
}

static Value api_window_propagate_key_event(Value v, Value e) {
  return zx_bool(route_event(api_window_get_focus(v), e, v));
}

static void api_propagate_event(Value v, Value e) {
  route_event(v, e, zx_null());
}

static void api_main_do_event(Value e) {
  Value v = api_get_event_widget(e);
  if (!zxv_truth(v)) {
    return;
  }
  double type = metric(e, zx("type"));
  if ((type == 8 || type == 9) && zxv_truth(zx_get(v, "window")) &&
      zxv_truth(api_window_get_focus(v))) {
    v = api_window_get_focus(v);
  }
  api_propagate_event(v, e);
}
#endif
