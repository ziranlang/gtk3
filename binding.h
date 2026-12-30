#ifndef GTK3_BINDING_H
#define GTK3_BINDING_H

// Keep geometry and selection local to each view, keyed by stable model IDs.
// Rebuild only when the model order or expansion state has changed.
static Value view_model(Value v) {
  return zx_get(v, "model");
}

static void flatten(Value v, Value parent_node_value, Value previous, Value states,
                    Value rows, Value anchor) {
  Value kids = zx_get(parent_node_value, "kids");
  for (int i = 0; i < zxv_length(kids); i++) {
    Value node = zx_get(kids, i);
    double id = zx_number(zx_get(node, "id"));
    Value state = zx_get(previous, id);
    if (!zxv_truth(state)) {
      state = zx_props("cells", zx_array(), "selected", 0, "node", node);
    }
    zx_set(states, id, state);
    int pos = zxv_length(rows);
    zx_set(state, "pos", pos);
    zxv_append(rows, state);
    if (zx_equal(anchor, state)) {
      zx_set(v, "anchor", pos);
    }
    if (zxv_truth(zx_get(v, "tree")) && zxv_truth(zx_get(v, "expanded")) &&
        zxv_truth(zx_get(zx_get(v, "expanded"), id))) {
      flatten(v, node, previous, states, rows, anchor);
    }
  }
}

static void refresh(Value v) {
  Value model = view_model(v);
  if (!zxv_truth(model) || zx_equal(zx_get(v, "revision"), zx_get(model, "revision"))) {
    return;
  }
  int i = zx_number(zx_get(v, "anchor"));
  Value anchor = zx_null();
  if (i >= 0) {
    anchor = zx_get(zx_get(v, "rows"), i);
  }
  Value rows = zx_array(), states = zx_object();
  zx_set(v, "anchor", -1);
  flatten(v, model, zx_get(v, "states"), states, rows, anchor);
  zx_set(v, "rows", rows);
  zx_set(v, "states", states);
  zx_set(v, "revision", zx_get(model, "revision"));
}

static void bind_model(Value v, Value m) {
  if (zx_equal(view_model(v), m)) {
    return;
  }
  cancel_view_edit(v);
  watch_deletions(v, 0);
  zx_set(v, "focusRow", zx_null());
  zx_set(v, "focusColumn", zx_null());
  zx_set(v, "focusCell", zx_null());
  zx_set(v, "model", m);
  if (zxv_truth(zx_get(v, "tree"))) {
    zx_set(v, "gtk_search_column", zxv_truth(m) && model_columns(m) > 0 ? 0 : -1);
  }
  watch_deletions(v, 1);
  zx_set(v, "revision", -1);
  invalidate_paint(v);
  zx_set(v, "states", zx_object());
  zx_set(v, "expanded", zx_object());
  zx_set(v, "anchor", -1);
  zx_set(v, "rows", zx_array());
  zx_set(v, "drag", zx_bool(0));
}

static Value tree_with_model(Value m) {
  Value v = tree_new();
  bind_model(v, m);
  return v;
}

static Value icon_with_model(Value m) {
  Value v = icon_new();
  bind_model(v, m);
  return v;
}

static double position_of(Value v, Value path) {
  refresh(v);
  Value m = view_model(v);
  if (!zxv_truth(m)) {
    if (zxv_is_number(path)) {
      return zx_number(path);
    }
    if (zxv_is_array(path) && zxv_length(path) == 1) {
      return zx_number(zx_get(path, 0));
    }
    return -1;
  }
  Value node = lookup_node(m, path);
  if (!zxv_truth(node)) {
    return -1;
  }
  Value state = zx_get(zx_get(v, "states"), zx_number(zx_get(node, "id")));
  if (!zxv_truth(state)) {
    return -1;
  }
  return zx_number(zx_get(state, "pos"));
}

static Value visible_path(Value v, int index) {
  Value m = view_model(v);
  if (!zxv_truth(m)) {
    return zx(index);
  }
  return node_path(m, zx_get(zx_get(zx_get(v, "rows"), index), "node"));
}

static void expand_nodes(Value v, Value node, int deep, int expanded) {
  if (!zxv_length(zx_get(node, "kids"))) {
    return;
  }
  zx_set(zx_get(v, "expanded"), zx_number(zx_get(node, "id")), expanded);
  if (deep) {
    Value kids = zx_get(node, "kids");
    for (int i = 0; i < zxv_length(kids); i++) {
      expand_nodes(v, zx_get(kids, i), 1, expanded);
    }
  }
}

static Value expand_row(Value v, Value path, Value deep) {
  if (!zxv_truth(view_model(v)) || position_of(v, path) < 0) {
    return zx_bool(0);
  }
  Value n = lookup_node(view_model(v), path);
  if (!zxv_length(zx_get(n, "kids"))) {
    return zx_bool(0);
  }
  int old = zxv_truth(zx_get(zx_get(v, "expanded"), zx_number(zx_get(n, "id"))));
  expand_nodes(v, n, zxv_truth(deep), 1);
  zx_set(v, "revision", -1);
  invalidate_paint(v);
  if (!old) {
    dispatch(v, zx("row-expanded"), 2, iter_for(view_model(v), n), path, zx_null());
  }
  return zx_bool(!old);
}

static Value expanded_row(Value v, Value path) {
  if (!zxv_truth(view_model(v)) || position_of(v, path) < 0) {
    return zx_bool(0);
  }
  Value n = lookup_node(view_model(v), path);
  return zx_bool(zxv_length(zx_get(n, "kids")) &&
                 zxv_truth(zx_get(zx_get(v, "expanded"), zx_number(zx_get(n, "id")))));
}

static Value collapse_row(Value v, Value path) {
  if (!zxv_truth(expanded_row(v, path))) {
    return zx_bool(0);
  }
  Value n = lookup_node(view_model(v), path);
  expand_nodes(v, n, 1, 0);
  zx_set(v, "revision", -1);
  invalidate_paint(v);
  refresh(v);
  dispatch(v, zx("row-collapsed"), 2, iter_for(view_model(v), n), path, zx_null());
  return zx_bool(1);
}

static void expand_all(Value v) {
  Value m = view_model(v);
  if (!zxv_truth(m)) {
    return;
  }
  Value kids = zx_get(m, "kids");
  for (int i = 0; i < zxv_length(kids); i++) {
    expand_nodes(v, zx_get(kids, i), 1, 1);
  }
  zx_set(v, "revision", -1);
  invalidate_paint(v);
}

static void collapse_all(Value v) {
  zx_set(v, "expanded", zx_object());
  zx_set(v, "revision", -1);
  invalidate_paint(v);
  refresh(v);
}

static void expand_to(Value v, Value path) {
  Value m = view_model(v);
  if (!zxv_truth(m)) {
    return;
  }
  Value n = lookup_node(m, path);
  while (zxv_truth(n) && !zx_equal(n, m)) {
    expand_nodes(v, n, 0, 1);
    n = zx_get(n, "up");
  }
  zx_set(v, "revision", -1);
  invalidate_paint(v);
}
#endif
