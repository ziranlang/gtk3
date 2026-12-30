#ifndef GTK3_MODELMORE_H
#define GTK3_MODELMORE_H

// Keep model_flags' internal store classification for tree traversal. GTK
// proxies forward LIST_ONLY but do not promise persistent iterators.
static double api_tree_model_get_flags(Value m) {
  return model_flags(m) - (zxv_truth(zx_get(m, "childModel")) ? 1 : 0);
}

static Value api_tree_model_get(Value m, Value it, Value columns) {
  Value values = zx_array();
  for (int i = 0; i < zxv_length(columns); i++) {
    double col = zx_number(zx_get(columns, i));
    if (col == -1) {
      break;
    }
    zxv_append(values, model_value(m, it, col));
  }
  return values;
}

static void api_tree_model_rows_reordered_with_length(Value m, Value path, Value it,
                                                      Value order, double length) {
  if (length == iter_count(m, it) && length <= zxv_length(order)) {
    rows_reordered(m, path, it, zxv_range(order, 0, length));
  }
}

static Value proxy_child(Value m) {
  return zx_get(m, "childModel");
}

static Value proxy_to_child(Value m, Value it) {
  Value node = model_node(m, it);
  return zxv_truth(node) ? iter_for(proxy_child(m), zx_get(node, "source")) : zx_null();
}

// The optional reverse lookup cache can be discarded independently of the
// rows held by a view. Child serials are unique even after a store is cleared.
static Value proxy_from_child(Value m, Value it) {
  Value source = model_node(proxy_child(m), it);
  if (!zxv_truth(source)) {
    return zx_null();
  }
  Value cache = zx_get(m, "reverse"), id = zx_get(source, "id");
  Value hit = zx_get(cache, id);
  if (zxv_truth(hit) && zxv_truth(valid_iter(m, hit))) {
    return iter_copy(hit);
  }
  Value up = zx_get(source, "up"), parent = m;
  if (!zx_equal(up, zx_get(m, "rootNode"))) {
    Value ancestor = proxy_from_child(m, iter_for(proxy_child(m), up));
    if (!zxv_truth(ancestor)) {
      return zx_null();
    }
    parent = zx_get(ancestor, "node");
  }
  Value kids = zx_get(parent, "kids");
  for (int i = 0; i < zxv_length(kids); i++) {
    Value node = zx_get(kids, i);
    if (zx_equal(zx_get(node, "source"), source)) {
      Value result = iter_for(m, node);
      zx_set(cache, id, iter_copy(result));
      return result;
    }
  }
  return zx_null();
}

static void proxy_reference(Value m, Value it, int delta) {
  Value n = model_node(m, it);
  if (!zxv_truth(n)) {
    return;
  }
  double refs = zxv_truth(zx_get(n, "refs")) ? zx_number(zx_get(n, "refs")) : 0;
  if (refs + delta < 0) {
    return;
  }
  zx_set(n, "refs", refs + delta);
  if (zxv_truth(proxy_child(m))) {
    proxy_reference(proxy_child(m), proxy_to_child(m, it), delta);
  }
}

static void api_tree_model_ref_node(Value m, Value it) {
  proxy_reference(m, it, 1);
}

static void api_tree_model_unref_node(Value m, Value it) {
  proxy_reference(m, it, -1);
}

static void proxy_clear(Value m, Value parent) {
  Value kids = zx_get(parent, "kids");
  for (int i = 0; i < zxv_length(kids); i++) {
    Value n = zx_get(kids, i);
    if (!zxv_truth(zx_get(n, "refs"))) {
      zx_set(zx_get(m, "reverse"), zx_get(zx_get(n, "source"), "id"), zx_null());
    }
    proxy_clear(m, n);
  }
}

static int proxy_visible(Value m, Value source) {
  Value fn = zx_get(m, "visibleFn"), col = zx_get(m, "visibleColumn");
  if (zxv_truth(fn)) {
    Value child = proxy_child(m);
    return zxv_truth(
        zx_call(fn, child, iter_for(child, source), zx_get(m, "visibleData")));
  }
  return !zxv_is_number(col) || zxv_truth(zx_get(zx_get(source, "data"), col));
}

static void proxy_data(Value m, Value node) {
  Value fn = zx_get(m, "modifyFn");
  if (!zxv_truth(fn)) {
    zx_set(node, "data", zx_get(zx_get(node, "source"), "data"));
    return;
  }
  Value data = zx_array();
  for (int i = 0; i < model_columns(m); i++) {
    zxv_append(data, zx_call(fn, m, iter_for(m, node), i, zx_get(m, "modifyData")));
  }
  zx_set(node, "data", data);
}

// Reconcile siblings by identity, preserving row references and selection
// across edits, moves and refiltering. Reuse the store's notification paths.
static void proxy_level(Value m, Value parent, Value source, Value edited, int full) {
  Value old = zx_get(parent, "kids"), incoming = zx_get(source, "kids");
  Value by_id = zx_object(), keep = zx_object(), visible = zx_array();
  for (int i = 0; i < zxv_length(old); i++) {
    Value node = zx_get(old, i);
    zx_set(by_id, zx_get(node, "id"), node);
  }
  for (int i = 0; i < zxv_length(incoming); i++) {
    Value row = zx_get(incoming, i), id = zx_get(row, "id");
    int evaluate = full || zx_equal(row, edited);
    if (evaluate ? proxy_visible(m, row) : zxv_truth(zx_get(by_id, id))) {
      zxv_append(visible, row);
      zx_set(keep, id, 1);
    }
  }
  for (int i = zxv_length(old) - 1; i >= 0; i--) {
    Value node = zx_get(old, i), id = zx_get(node, "id");
    if (!zxv_truth(zx_get(keep, id))) {
      zx_set(m, "reverse", zx_object());
      store_remove(m, iter_for(m, node));
    }
  }
  int sorted = zxv_truth(zx_get(m, "sortProxy")) && sort_id(m) != -2;
  for (int i = 0; i < zxv_length(visible); i++) {
    Value row = zx_get(visible, i), id = zx_get(row, "id"), node = zx_get(by_id, id);
    int fresh = !zxv_truth(node);
    if (fresh) {
      node = zx_props("up", parent, "id", id, "source", row, "kids", zx_array());
      if (i == zxv_length(old)) {
        zxv_append(old, node);
      } else {
        zxv_splice(old, i, 0, zx_list(node));
      }
      reindex(old, i);
      proxy_data(m, node);
      if (sorted) {
        reposition(m, node, 0);
      }
      model_changed(m);
      row_inserted(m, node_path(m, node), iter_for(m, node));
      if (zxv_length(old) == 1 && !zx_equal(parent, m)) {
        child_toggled(m, node_path(m, parent), iter_for(m, parent));
      }
    } else if (full || zx_equal(row, edited)) {
      proxy_data(m, node);
      if (sorted) {
        reposition(m, node, 1);
      }
      invalidate_paint(m);
      // GtkTreeModelFilter suppresses change notifications for unreferenced rows.
      if (zxv_truth(zx_get(m, "sortProxy")) || zxv_truth(zx_get(node, "refs"))) {
        row_changed(m, node_path(m, node), iter_for(m, node));
      }
    }
    if (fresh || full) {
      proxy_level(m, node, row, zx_null(), 1);
    }
  }
}

static void proxy_update(Value child, Value path, Value it, Value m) {
  Value row = model_node(child, it), up = zx_get(row, "up");
  Value parent = zx_equal(up, zx_get(m, "rootNode"))
                     ? m
                     : model_node(m, proxy_from_child(m, iter_for(child, up)));
  if (zxv_truth(parent)) {
    proxy_level(m, parent, up, row, 0);
  }
}

static void proxy_delete(Value child, Value path, Value m) {
  Value root = zx_get(m, "rootNode");
  if (!zx_equal(root, child) && !zxv_truth(node_path(child, root))) {
    store_clear(m);
    return;
  }
  Value p = path_copy(path);
  path_up(p);
  Value up = path_depth(p) ? lookup_node(child, p) : child;
  Value parent =
      zx_equal(up, root) ? m : model_node(m, proxy_from_child(m, iter_for(child, up)));
  if (zxv_truth(parent)) {
    proxy_level(m, parent, up, zx_null(), 0);
  }
}

static double proxy_compare(Value m, Value a, Value b, Value data) {
  Value x = zx_get(model_node(m, a), "source"), y = zx_get(model_node(m, b), "source");
  return zx_number(zx_get(x, "index")) - zx_number(zx_get(y, "index"));
}

static void proxy_reorder(Value child, Value path, Value it, Value order, Value m) {
  Value up = parent_node(child, it);
  Value parent =
      zx_equal(up, zx_get(m, "rootNode")) ? m : model_node(m, proxy_from_child(m, it));
  if (!zxv_truth(parent)) {
    return;
  }
  if (zxv_truth(zx_get(m, "sortProxy"))) {
    if (sort_id(m) == -1) {
      sort_subtree(m, parent);
    }
    return;
  }
  Value kids = zx_get(up, "kids"), next = zx_array();
  for (int i = 0; i < zxv_length(kids); i++) {
    Value mapped = proxy_from_child(m, iter_for(child, zx_get(kids, i)));
    if (zxv_truth(mapped)) {
      zxv_append(next, zx_get(mapped, "node"));
    }
  }
  zx_set(parent, "kids", next);
  finish_reorder(m, parent);
}

static Value proxy_new(Value child, Value path, int sort) {
  Value root = zxv_truth(path) ? lookup_node(child, path) : child;
  if (!zxv_truth(root)) {
    return zx_null();
  }
  Value m =
      new_store(model_columns(child), zx_get(child, "types"), model_flags(child) == 1);
  zx_set(m, "childModel", child);
  zx_set(m, "rootNode", root);
  zx_set(m, "reverse", zx_object());
  if (sort) {
    zx_set(m, "sortProxy", 1);
    zx_set(m, "sortId", -1);
    zx_set(m, "defaultSort",
           zx_props("func", zxv_callback(proxy_compare), "builtin", 1));
  }
  proxy_level(m, m, root, zx_null(), 1);
  signal_connect(child, zx("row-inserted"), zxv_callback(proxy_update), m);
  signal_connect(child, zx("row-changed"), zxv_callback(proxy_update), m);
  signal_connect(child, zx("row-deleted"), zxv_callback(proxy_delete), m);
  signal_connect(child, zx("rows-reordered"), zxv_callback(proxy_reorder), m);
  return m;
}

static Value api_tree_model_filter_new(Value child, Value root) {
  return proxy_new(child, root, 0);
}

static Value api_tree_model_sort_new_with_model(Value child) {
  return proxy_new(child, zx_null(), 1);
}

static Value api_tree_sortable_has_default_sort_func(Value m) {
  Value cb = zx_get(m, "defaultSort");
  return zx_bool(zxv_truth(cb) && !zxv_truth(zx_get(cb, "builtin")));
}

static void api_tree_model_sort_reset_default_sort_func(Value m) {
  zx_set(m, "defaultSort", zx_props("func", zxv_callback(proxy_compare), "builtin", 1));
  if (sort_id(m) == -1) {
    resort(m);
  }
}

static Value api_tree_model_sort_iter_is_valid(Value m, Value it) {
  return valid_iter(m, it);
}

static void api_tree_model_filter_refilter(Value m) {
  Value root = zx_get(m, "rootNode");
  if (zxv_truth(node_path(proxy_child(m), root))) {
    proxy_level(m, m, root, zx_null(), 1);
  }
}

static void api_tree_model_filter_set_visible_column(Value m, double col) {
  if (index_ok(col) && col < model_columns(proxy_child(m)) &&
      !zxv_truth(zx_get(m, "visibleFn")) &&
      !zxv_is_number(zx_get(m, "visibleColumn"))) {
    zx_set(m, "visibleColumn", col);
    api_tree_model_filter_refilter(m);
  }
}

static void api_tree_model_filter_set_visible_func(Value m, Value fn, Value data,
                                                   Value destroy) {
  if (zxv_truth(fn) && !zxv_truth(zx_get(m, "visibleFn")) &&
      !zxv_is_number(zx_get(m, "visibleColumn"))) {
    zx_set(m, "visibleFn", fn);
    zx_set(m, "visibleData", data);
    zx_set(m, "visibleDestroy", destroy);
    api_tree_model_filter_refilter(m);
  }
}

static void api_tree_model_filter_set_modify_func(Value m, double n, Value types,
                                                  Value fn, Value data, Value destroy) {
  if (n > 0 && n == zxv_length(types) && zxv_truth(fn) &&
      !zxv_truth(zx_get(m, "modifyFn"))) {
    zx_set(m, "types", path_copy(types));
    zx_set(m, "modifyFn", fn);
    zx_set(m, "modifyData", data);
    zx_set(m, "modifyDestroy", destroy);
    api_tree_model_filter_refilter(m);
  }
}

static Value api_tree_model_filter_get_model(Value m) {
  return proxy_child(m);
}

static Value api_tree_model_filter_convert_child_iter_to_iter(Value m, Value it) {
  return proxy_from_child(m, it);
}

static Value api_tree_model_filter_convert_iter_to_child_iter(Value m, Value it) {
  return proxy_to_child(m, it);
}

static Value api_tree_model_filter_convert_child_path_to_path(Value m, Value path) {
  return model_path(m, proxy_from_child(m, model_iter(proxy_child(m), path)));
}

static Value api_tree_model_filter_convert_path_to_child_path(Value m, Value path) {
  return model_path(proxy_child(m), proxy_to_child(m, model_iter(m, path)));
}

static void api_tree_model_filter_clear_cache(Value m) {
  proxy_clear(m, m);
}

static Value api_tree_model_sort_get_model(Value m) {
  return proxy_child(m);
}

static Value api_tree_model_sort_convert_child_iter_to_iter(Value m, Value it) {
  return proxy_from_child(m, it);
}

static Value api_tree_model_sort_convert_iter_to_child_iter(Value m, Value it) {
  return proxy_to_child(m, it);
}

static Value api_tree_model_sort_convert_child_path_to_path(Value m, Value path) {
  return model_path(m, proxy_from_child(m, model_iter(proxy_child(m), path)));
}

static Value api_tree_model_sort_convert_path_to_child_path(Value m, Value path) {
  return model_path(proxy_child(m), proxy_to_child(m, model_iter(m, path)));
}

static void api_tree_model_sort_clear_cache(Value m) {
  proxy_clear(m, m);
}
#endif
