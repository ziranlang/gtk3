#ifndef GTK3_CELLS_H
#define GTK3_CELLS_H

static Value new_cell(Value kind) {
  return zx_props("kind", kind, "visible", zx_bool(1), "sensitive", zx_bool(1),
                  "fixedW", -1, "fixedH", -1, "attributes", zx_object(), "names",
                  zx_array(), "xpad", 0, "ypad", 0);
}

static Value text_cell(void) {
  Value c = new_cell(zx("text"));
  zx_set(c, "xpad", 2);
  zx_set(c, "ypad", 2);
  return c;
}

static Value image_cell(void) {
  return new_cell(zx("pixbuf"));
}

static Value toggle_cell(void) {
  Value c = new_cell(zx("active"));
  zx_set(c, "active", zx_bool(0));
  zx_set(c, "activatable", zx_bool(1));
  return c;
}

static void fixed_cell(Value c, double w, double h) {
  if (w >= -1 && h >= -1) {
    zx_set(c, "fixedW", w);
    zx_set(c, "fixedH", h);
  }
}

static Value fixed_size(Value c) {
  return zx_props("width", zx_get(c, "fixedW"), "height", zx_get(c, "fixedH"));
}

static void cell_pad(Value c, double x, double y) {
  if (x >= 0 && y >= 0) {
    zx_set(c, "xpad", x);
    zx_set(c, "ypad", y);
  }
}

static Value cell_padding(Value c) {
  return zx_props("xpad", zx_get(c, "xpad"), "ypad", zx_get(c, "ypad"));
}

static Value renderers(Value layout) {
  Value cells = zx_get(layout, "renderers");
  if (!zxv_truth(cells)) {
    cells = zx_array();
    zx_set(layout, "renderers", cells);
  }
  return cells;
}

static Value list_cells(Value l) {
  return path_copy(renderers(l));
}

static void pack_cell(Value l, Value c, Value expand, int end) {
  Value a = renderers(l);
  if (zxv_truth(zx_get(c, "layout"))) {
    return;
  }
  int i = 0;
  while (i < zxv_length(a) && !zxv_truth(zx_get(zx_get(a, i), "end"))) {
    i++;
  }
  zxv_splice(a, i, 0, zx_list(c));
  zx_set(c, "layout", l);
  zx_set(c, "expand", expand);
  zx_set(c, "end", end);
}

static void cell_start(Value l, Value c, Value expand) {
  pack_cell(l, c, expand, 0);
}

static void cell_end(Value l, Value c, Value expand) {
  pack_cell(l, c, expand, 1);
}

static void cell_reorder(Value l, Value c, double pos) {
  Value a = renderers(l);
  int i = zxv_index(a, c, 0);
  if (i < 0 || !index_ok(pos) || pos >= zxv_length(a)) {
    return;
  }
  zxv_splice(a, i, 1, zxv_undefined());
  zxv_splice(a, pos, 0, zx_list(c));
}

static void clear_attrs(Value l, Value c) {
  if (!zx_equal(zx_get(c, "layout"), l)) {
    return;
  }
  zx_set(c, "attributes", zx_object());
  zx_set(c, "names", zx_array());
}

static void drop_cell(Value l, Value c) {
  Value a = renderers(l);
  int i = zxv_index(a, c, 0);
  if (i < 0) {
    return;
  }
  clear_attrs(l, c);
  zx_set(c, "layout", zx_null());
  zx_set(c, "func", zx_null());
  zx_set(c, "data", zx_null());
  zxv_splice(a, i, 1, zxv_undefined());
}

static void clear_cells(Value l) {
  Value a = renderers(l);
  while (zxv_length(a)) {
    drop_cell(l, zx_get(a, 0));
  }
  zx_set(l, "textColumn", -1);
  zx_set(l, "pixbufColumn", -1);
}

static void add_attr(Value l, Value c, Value name, double col) {
  if (!zx_equal(zx_get(c, "layout"), l) || !index_ok(col)) {
    return;
  }
  Value names = zx_get(c, "names");
  if (zxv_index(names, name, 0) < 0) {
    zxv_append(names, name);
  }
  zx_set(zx_get(c, "attributes"), name, col);
}

static void data_func(Value l, Value c, Value func, Value data) {
  if (zx_equal(zx_get(c, "layout"), l)) {
    zx_set(c, "func", func);
    zx_set(c, "data", data);
  }
}

static void apply_cells(Value l, Value m, Value it, Value expander, Value expanded) {
  Value a = list_cells(l);
  for (int i = 0; i < zxv_length(a); i++) {
    Value c = zx_get(a, i), names = zx_get(c, "names");
    for (int j = 0; j < zxv_length(names); j++) {
      Value name = zx_get(names, j);
      zx_set(c, name, model_value(m, it, metric(zx_get(c, "attributes"), name)));
    }
    zx_set(c, "is-expander", expander);
    zx_set(c, "is-expanded", expanded);
    Value cb = zx_get(c, "func");
    if (zxv_truth(cb)) {
      zx_call(cb, l, c, m, iter_copy(it), zx_get(c, "data"));
    }
  }
}

static Value with_attr(Value title, Value c, Value name, double col) {
  Value column = column_new();
  col_set_title(column, title);
  cell_start(column, c, zx_bool(1));
  add_attr(column, c, name, col);
  return column;
}

static void icon_attr(Value v, double col, int image) {
  if (col < -1) {
    return;
  }
  Value key = image ? zx("pixbufColumn") : zx("textColumn"),
        kind = image ? zx("pixbuf") : zx("text"), c = zx_get(v, kind);
  zx_set(v, key, col);
  if (col < 0) {
    if (zxv_truth(c)) {
      drop_cell(v, c);
    }
    zx_set(v, kind, zx_null());
    return;
  }
  if (!zxv_truth(c) || !zx_equal(zx_get(c, "layout"), v)) {
    c = image ? image_cell() : text_cell();
    cell_start(v, c, zx_bool(!image));
    if (image) {
      cell_reorder(v, c, 0);
    }
    zx_set(v, kind, c);
  }
  add_attr(v, c, kind, col);
}

static void icon_text(Value v, double col) {
  icon_attr(v, col, 0);
}

static void icon_image(Value v, double col) {
  icon_attr(v, col, 1);
}

static double item_row(Value v, Value p) {
  int i = position_of(v, p);
  return i < 0 ? -1 : (int)(i / larger(1, metric(v, zx("across"))));
}

static double item_col(Value v, Value p) {
  int i = position_of(v, p);
  return i < 0 ? -1 : i % (int)larger(1, metric(v, zx("across")));
}

static Value visible_range(Value v) {
  int first = metric(v, zx("firstVisible")), last = metric(v, zx("lastVisible"));
  if (!zxv_truth(zx_get(v, "painted")) || first < 0 || !valid(v, last)) {
    return zx_null();
  }
  return zx_props("start", visible_path(v, first), "end", visible_path(v, last));
}

static double icon_get_text_column(Value v) {
  return metric(v, zx("textColumn"));
}

static double icon_get_pixbuf_column(Value v) {
  return metric(v, zx("pixbufColumn"));
}

static double icon_get_columns(Value v) {
  return metric(v, zx("iconColumns"));
}

static void icon_set_columns(Value v, double x) {
  if (x >= -1) {
    zx_set(v, "iconColumns", x);
  }
}

static double icon_get_item_width(Value v) {
  return metric(v, zx("itemWidth"));
}

static void icon_set_item_width(Value v, double x) {
  if (x >= -1) {
    zx_set(v, "itemWidth", x);
  }
}

static double icon_get_margin(Value v) {
  return metric(v, zx("iconMargin"));
}

static void icon_set_margin(Value v, double x) {
  if (x >= 0) {
    zx_set(v, "iconMargin", x);
  }
}

static double icon_get_row_spacing(Value v) {
  return metric(v, zx("rowGap"));
}

static void icon_set_row_spacing(Value v, double x) {
  if (x >= 0) {
    zx_set(v, "rowGap", x);
  }
}

static double icon_get_column_spacing(Value v) {
  return metric(v, zx("columnGap"));
}

static void icon_set_column_spacing(Value v, double x) {
  if (x >= 0) {
    zx_set(v, "columnGap", x);
  }
}

static double icon_get_spacing(Value v) {
  return metric(v, zx("cellGap"));
}

static void icon_set_spacing(Value v, double x) {
  if (x >= 0) {
    zx_set(v, "cellGap", x);
  }
}

static Value renderer_get_singleClick(Value v) {
  return zx_bool(zxv_truth(zx_get(v, "singleClick")));
}

static void renderer_set_singleClick(Value v, Value x) {
  zx_set(v, "singleClick", zx_bool(zxv_truth(x)));
}

static Value renderer_get_visible(Value v) {
  return zx_bool(zxv_truth(zx_get(v, "visible")));
}

static void renderer_set_visible(Value v, Value x) {
  zx_set(v, "visible", zx_bool(zxv_truth(x)));
}

static Value renderer_get_sensitive(Value v) {
  return zx_bool(zxv_truth(zx_get(v, "sensitive")));
}

static void renderer_set_sensitive(Value v, Value x) {
  zx_set(v, "sensitive", zx_bool(zxv_truth(x)));
}

static Value renderer_get_active(Value v) {
  return zx_bool(zxv_truth(zx_get(v, "active")));
}

static void renderer_set_active(Value v, Value x) {
  zx_set(v, "active", zx_bool(zxv_truth(x)));
}

static Value renderer_get_activatable(Value v) {
  return zx_bool(zxv_truth(zx_get(v, "activatable")));
}

static void renderer_set_activatable(Value v, Value x) {
  zx_set(v, "activatable", zx_bool(zxv_truth(x)));
}

// An edit owns the draft. GtkCellRendererText reports it to the application's
// edited handler, which decides whether and how to update the store.
static Value active_editor(Value v) {
  Value e = zx_get(v, "editor");
  return zxv_truth(e) ? e : zx_null();
}

static Value can_activate_cell(Value c) {
  return zx_bool(
      zxv_truth(zx_get(c, "visible")) && zxv_truth(zx_get(c, "sensitive")) &&
      (zxv_truth(zx_get(c, "editable")) || zxv_truth(zx_get(c, "activatable"))));
}

static void set_cell_editable(Value c, Value enabled) {
  if (zx_equal(zx_get(c, "kind"), "text")) {
    zx_set(c, "editable", zx_bool(zxv_truth(enabled)));
  }
}

static int editor_live(Value e) {
  return zxv_truth(e) && !zxv_truth(zx_get(e, "removed")) &&
         zxv_truth(zx_get(e, "owner")) &&
         zx_equal(active_editor(zx_get(e, "owner")), e);
}

static int editor_valid(Value e) {
  Value v = zx_get(e, "owner"), state = zx_get(e, "state"),
        cell = zx_get(e, "renderer"), layout = zx_get(e, "layout");
  refresh(v);
  int i = metric(state, zx("pos"));
  return valid(v, i) && zx_equal(row(v, i), state) &&
         zx_equal(zx_get(cell, "layout"), layout) &&
         (zx_equal(v, layout) || (zx_equal(col_get_tree_view(layout), v) &&
                                  zxv_truth(col_get_visible(layout))));
}

static void remove_editor(Value e) {
  if (!editor_live(e)) {
    return;
  }
  Value v = zx_get(e, "owner"), cell = zx_get(e, "renderer");
  zx_set(e, "removed", 1);
  zx_set(v, "editor", zx_null());
  zx_set(cell, "editor", zx_null());
  zx_set(cell, "editing", zx_bool(0));
  zx_set(e, "visible", zx_bool(0));
  invalidate_paint(v);
  emit_signal(e, zx("remove-widget"));
}

static void stop_cell(Value cell, Value cancel) {
  Value e = active_editor(cell);
  if (!editor_live(e) || !zxv_truth(zx_get(cell, "editing"))) {
    return;
  }
  zx_set(cell, "editing", zx_bool(0));
  if (zxv_truth(cancel)) {
    zx_set(e, "editing-canceled", zx_bool(1));
    emit_signal(cell, zx("editing-canceled"));
  }
}

static void editor_done(Value e) {
  if (!editor_live(e) || zxv_truth(zx_get(e, "done"))) {
    return;
  }
  zx_set(e, "done", 1);
  Value cell = zx_get(e, "renderer"), v = zx_get(e, "owner");
  int canceled = zxv_truth(zx_get(e, "editing-canceled")) || !editor_valid(e);
  if (zxv_truth(zx_get(cell, "editing"))) {
    stop_cell(cell, zx_bool(canceled));
    if (!canceled) {
      Value path = visible_path(v, metric(zx_get(e, "state"), zx("pos")));
      dispatch(cell, zx("edited"), 2, path_string(path), text_of(e), zx_null());
    }
  }
  emit_signal(e, zx("editing-done"));
}

static void finish_editor(Value e, int cancel) {
  if (!editor_live(e) || zxv_truth(zx_get(e, "done"))) {
    return;
  }
  if (cancel) {
    zx_set(e, "editing-canceled", zx_bool(1));
  }
  editor_done(e);
  remove_editor(e);
}

static void cancel_view_edit(Value v) {
  Value e = active_editor(v);
  if (zxv_truth(e)) {
    if (zxv_truth(zx_get(e, "done"))) {
      remove_editor(e);
    } else {
      finish_editor(e, 1);
    }
  }
}

static void start_entry(Value e, Value event) {
  (void)event;
  if (editor_live(e)) {
    zx_set(e, "focusPending", 1);
    invalidate_paint(zx_get(e, "owner"));
  }
}

static Value start_text_edit(Value cell, Value event, Value v, Value path,
                             Value background, Value area, double flags) {
  (void)background;
  (void)area;
  (void)flags;
  if (!zxv_truth(view_model(v)) || !zxv_truth(is_sensitive(v)) ||
      !zx_equal(zx_get(cell, "kind"), "text") || !zxv_truth(can_activate_cell(cell))) {
    return zx_null();
  }
  Value layout = zx_get(cell, "layout");
  if (!zxv_truth(layout) ||
      (!zx_equal(layout, v) && !zx_equal(col_get_tree_view(layout), v))) {
    return zx_null();
  }
  int i = position_of(v, path_parse(path));
  if (!valid(v, i)) {
    return zx_null();
  }
  Value state = row(v, i);
  cancel_view_edit(v);
  if (zxv_truth(active_editor(v)) || zxv_truth(active_editor(cell)) || !valid(v, i) ||
      !zx_equal(row(v, i), state)) {
    return zx_null();
  }
  Value e = entry_new();
  set_text(e, text_of(cell));
  zx_set(e, "owner", v);
  zx_set(e, "state", state);
  zx_set(e, "renderer", cell);
  zx_set(e, "layout", layout);
  zx_set(e, "visible", zx_bool(1));
  zx_set(e, "editing-canceled", zx_bool(0));
  zx_set(cell, "editing", zx_bool(1));
  zx_set(cell, "editor", e);
  zx_set(v, "editor", e);
  zx_set(v, "focusCell", cell);
  dispatch(cell, zx("editing-started"), 2, e, path, zx_null());
  start_entry(e, event);
  return editor_live(e) ? e : zx_null();
}

static int edit_cursor(Value v) {
  Value focus = cursor(v), model = view_model(v);
  if (!zxv_truth(focus) || !zxv_truth(model)) {
    return 0;
  }
  Value path = zx_get(focus, "path"), layout = zx_get(focus, "column"),
        wanted = zx_get(focus, "cell");
  if (!zxv_truth(zx_get(v, "tree"))) {
    layout = v;
  } else if (!zxv_truth(layout)) {
    layout = display_column(v, 0);
  }
  if (!zxv_truth(layout) || zxv_is_number(layout)) {
    return 0;
  }
  Value it = model_iter(model, path);
  if (!zxv_truth(it)) {
    return 0;
  }
  apply_cells(layout, model, it, zx_bool(0), zx_bool(0));
  if (!zxv_truth(valid_iter(model, it)) || !zx_equal(model, view_model(v))) {
    return 0;
  }
  path = model_path(model, it);
  Value list = renderers(layout);
  for (int j = 0; j < zxv_length(list); j++) {
    Value cell = zx_get(list, j);
    if (zxv_truth(wanted) && !zx_equal(wanted, cell)) {
      continue;
    }
    if (zx_equal(zx_get(cell, "kind"), "text") && zxv_truth(can_activate_cell(cell))) {
      return zxv_truth(start_text_edit(cell, zx_null(), v, path_string(path), zx_null(),
                                       zx_null(), 0));
    }
  }
  return 0;
}

static void edit_submit(Value e) {
  if (editor_live(e)) {
    emit_signal(e, zx("activate"));
    finish_editor(e, 0);
  }
}

static Value edit_key(Value v, Value event) {
  Value key = zx_get(event, "key"), e = active_editor(v);
  if (zxv_truth(e)) {
    if (zx_equal(key, "Escape") || zx_equal(key, "Enter")) {
      if (zx_equal(key, "Escape")) {
        finish_editor(e, 1);
      } else {
        edit_submit(e);
      }
      if (!zxv_truth(active_editor(v)) && zxv_truth(zx_get(v, "viewId")) &&
          zxv_truth(zx_get(top_level(v), "redraw"))) {
        zxv_focus(zx_get(v, "viewId"));
      }
      return zx_bool(1);
    }
    return zx_bool(0);
  }
  if (zx_equal(key, "F2")) {
    Value cell = zx_get(v, "focusCell");
    if (zxv_truth(cell) && !zx_equal(zx_get(cell, "kind"), "text")) {
      zx_set(v, "focusCell", zx_null());
    }
    return zx_bool(edit_cursor(v));
  }
  return zx_bool(0);
}

static void edit_input(Value e, Value input) {
  if (editor_live(e)) {
    set_text(e, zxv_is_string(input) ? input : zx_get(input, "value"));
  }
}

static void edit_blur(Value e) {
  finish_editor(e, 1);
}
#endif
