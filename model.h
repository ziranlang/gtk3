#ifndef GTK3_MODEL_H
#define GTK3_MODEL_H

// A GtkTreePath is an owned, mutable vector of zero-based sibling indices.
static Value path_new(void) {
  return zx_array();
}

static Value path_first(void) {
  return zx_list(0);
}

static double path_depth(Value path) {
  return zxv_length(path);
}

static Value path_copy(Value path) {
  return zxv_range(path, 0, zxv_length(path));
}

static int index_ok(double n) {
  return n >= 0 && n <= 2147483647 && n == (int)n;
}

static Value path_indices(Value indices, double length) {
  if (!index_ok(length) || length > zxv_length(indices)) {
    return zx_null();
  }
  for (int i = 0; i < length; i++) {
    if (!index_ok(zx_number(zx_get(indices, i)))) {
      return zx_null();
    }
  }
  return zxv_range(indices, 0, length);
}

static Value path_parse(Value text) {
  if (!zxv_is_string(text)) {
    return zx_null();
  }
  text = zxv_to_string(text);
  int n = zxv_length(text);
  if (!n) {
    return zx_null();
  }
  Value path = path_new();
  int i = 0;
  while (i < n) {
    int c = zxv_char_code(text, i);
    while (c == 32 || (c >= 9 && c <= 13)) {
      i++;
      if (i == n) {
        return zx_null();
      }
      c = zxv_char_code(text, i);
    }
    if (c == 43) {
      i++;
    }
    int start = i;
    double part = 0;
    while (i < n) {
      c = zxv_char_code(text, i);
      if (c < 48 || c > 57) {
        break;
      }
      part = 10 * part + c - 48;
      if (part > 2147483647) {
        return zx_null();
      }
      i++;
    }
    if (i == start) {
      return zx_null();
    }
    zxv_append(path, zx(part));
    if (i == n) {
      break;
    }
    if (zxv_char_code(text, i++) != 58) {
      return zx_null();
    }
    if (i == n) {
      zxv_append(path, zx(0));
    }
  }
  return path;
}

static Value path_string(Value path) {
  if (!zxv_truth(path) || !zxv_length(path)) {
    return zx_null();
  }
  Value result = zxv_to_string(zx_get(path, 0));
  for (int i = 1; i < zxv_length(path); i++) {
    result = zx_join(result, ":", zxv_to_string(zx_get(path, i)));
  }
  return result;
}

static void path_append(Value path, double index) {
  if (index_ok(index)) {
    zxv_append(path, zx(index));
  }
}

static void path_prepend(Value path, double index) {
  if (index_ok(index)) {
    zxv_splice(path, 0, 0, zx_list(index));
  }
}

static void path_next(Value path) {
  int i = zxv_length(path) - 1;
  if (i >= 0) {
    zx_set(path, i, zx_number(zx_get(path, i)) + 1);
  }
}

static Value path_prev(Value path) {
  int i = zxv_length(path) - 1;
  if (i < 0 || !zx_number(zx_get(path, i))) {
    return zx_bool(0);
  }
  zx_set(path, i, zx_number(zx_get(path, i)) - 1);
  return zx_bool(1);
}

static Value path_up(Value path) {
  int i = zxv_length(path) - 1;
  if (i < 0) {
    return zx_bool(0);
  }
  zxv_splice(path, i, 1, zxv_undefined());
  return zx_bool(1);
}

static void path_down(Value path) {
  path_append(path, 0);
}

static double path_compare(Value a, Value b) {
  int n = zxv_length(a), m = zxv_length(b);
  for (int i = 0; i < n && i < m; i++) {
    double x = zx_number(zx_get(a, i)), y = zx_number(zx_get(b, i));
    if (x != y) {
      return x < y ? -1 : 1;
    }
  }
  return (n > m) - (n < m);
}

static Value path_ancestor(Value a, Value b) {
  if (zxv_length(a) >= zxv_length(b)) {
    return zx_bool(0);
  }
  for (int i = 0; i < zxv_length(a); i++) {
    if (!zx_equal(zx_get(a, i), zx_get(b, i))) {
      return zx_bool(0);
    }
  }
  return zx_bool(1);
}

static Value path_descendant(Value a, Value b) {
  return path_ancestor(b, a);
}

// Iterators and row references point to stable nodes, not mutable positions.
// The store is the invisible root. Detached subtrees lose their root link.
static Value new_store(double n, Value types, int tree) {
  if (!index_ok(n) || !n || n != zxv_length(types)) {
    return zx_null();
  }
  return zx_props("types", path_copy(types), "tree", tree, "kids", zx_array(),
                  "revision", 0, "serial", 0, "sortId", -2, "sortOrder", 0,
                  "comparators", zx_object());
}

static Value list_new(double n, Value types) {
  return new_store(n, types, 0);
}

static Value tree_store_new(double n, Value types) {
  return new_store(n, types, 1);
}

static double model_flags(Value m) {
  return zxv_truth(zx_get(m, "tree")) ? 1 : 3;
}

static double model_columns(Value m) {
  return zxv_length(zx_get(m, "types"));
}

static Value column_type(Value m, double col) {
  if (!index_ok(col) || col >= model_columns(m)) {
    return zx_null();
  }
  return zx_get(zx_get(m, "types"), col);
}

static Value model_node(Value m, Value iter) {
  if (!zxv_truth(iter) || !zx_equal(zx_get(iter, "model"), m)) {
    return zx_null();
  }
  Value node = zx_get(iter, "node"), p = node;
  while (zxv_truth(p) && !zx_equal(p, m)) {
    p = zx_get(p, "up");
  }
  if (!zxv_truth(p)) {
    return zx_null();
  }
  return node;
}

static Value valid_iter(Value m, Value iter) {
  return zx_bool(zxv_truth(model_node(m, iter)));
}

static Value iter_for(Value m, Value node) {
  if (!zxv_truth(node) || zx_equal(m, node)) {
    return zx_null();
  }
  return zx_props("model", m, "node", node);
}

static Value iter_copy(Value iter) {
  return iter_for(zx_get(iter, "model"), zx_get(iter, "node"));
}

static Value parent_node(Value m, Value iter) {
  if (!zxv_truth(iter)) {
    return m;
  }
  return model_node(m, iter);
}

static Value nth_node(Value p, double i) {
  if (!zxv_truth(p) || !index_ok(i) || i >= zxv_length(zx_get(p, "kids"))) {
    return zx_null();
  }
  return zx_get(zx_get(p, "kids"), i);
}

static Value iter_nth(Value m, Value parent_iter, double i) {
  return iter_for(m, nth_node(parent_node(m, parent_iter), i));
}

static Value iter_first(Value m) {
  return iter_nth(m, zx_null(), 0);
}

static Value iter_children(Value m, Value it) {
  return iter_nth(m, it, 0);
}

static double iter_count(Value m, Value it) {
  Value p = parent_node(m, it);
  return zxv_truth(p) ? zxv_length(zx_get(p, "kids")) : 0;
}

static Value iter_has(Value m, Value it) {
  return zx_bool(iter_count(m, it) > 0);
}

static Value iter_parent(Value m, Value it) {
  Value n = model_node(m, it);
  if (!zxv_truth(n)) {
    return zx_null();
  }
  return iter_for(m, zx_get(n, "up"));
}

static Value iter_step(Value m, Value it, int delta) {
  Value n = model_node(m, it);
  if (!zxv_truth(n)) {
    return zx_bool(0);
  }
  Value p = zx_get(n, "up");
  Value other = nth_node(p, zx_number(zx_get(n, "index")) + delta);
  zx_set(it, "node", other);
  return zx_bool(zxv_truth(other));
}

static Value iter_next(Value m, Value it) {
  return iter_step(m, it, 1);
}

static Value iter_previous(Value m, Value it) {
  return iter_step(m, it, -1);
}

static Value lookup_node(Value m, Value path) {
  if (zxv_is_number(path)) {
    return nth_node(m, zx_number(path));
  }
  if (!zxv_is_array(path) || !zxv_length(path)) {
    return zx_null();
  }
  Value n = m;
  for (int i = 0; i < zxv_length(path); i++) {
    n = nth_node(n, zx_number(zx_get(path, i)));
    if (!zxv_truth(n)) {
      break;
    }
  }
  return n;
}

static Value model_iter(Value m, Value path) {
  return iter_for(m, lookup_node(m, path));
}

static Value iter_from_string(Value m, Value text) {
  return model_iter(m, path_parse(text));
}

static Value node_path(Value m, Value n) {
  if (!zxv_truth(n)) {
    return zx_null();
  }
  Value path = path_new();
  while (!zx_equal(m, n)) {
    if (!zxv_truth(n)) {
      return zx_null();
    }
    path_prepend(path, zx_number(zx_get(n, "index")));
    n = zx_get(n, "up");
  }
  return path;
}

static Value model_path(Value m, Value it) {
  return node_path(m, model_node(m, it));
}

static Value iter_string(Value m, Value it) {
  return path_string(model_path(m, it));
}

static Value reference_model(Value ref) {
  return zx_get(ref, "model");
}

static Value reference_path(Value ref) {
  return model_path(reference_model(ref), ref);
}

static Value reference_valid(Value ref) {
  return valid_iter(reference_model(ref), ref);
}

static double iter_depth(Value m, Value it) {
  Value p = model_path(m, it);
  return zxv_truth(p) ? zxv_length(p) - 1 : -1;
}

static Value store_ancestor(Value m, Value it, Value child) {
  Value a = model_node(m, it), b = model_node(m, child);
  if (!zxv_truth(a) || !zxv_truth(b)) {
    return zx_bool(0);
  }
  while (!zx_equal(b, m)) {
    b = zx_get(b, "up");
    if (zx_equal(a, b)) {
      return zx_bool(1);
    }
  }
  return zx_bool(0);
}

static void model_changed(Value m) {
  invalidate_paint(m);
  zx_set(m, "revision", zx_number(zx_get(m, "revision")) + 1);
}

static void reindex(Value kids, int start) {
  for (int i = start; i < zxv_length(kids); i++) {
    zx_set(zx_get(kids, i), "index", i);
  }
}

// Capture the new-to-old permutation before updating sibling indices.
static void finish_reorder(Value m, Value p) {
  Value kids = zx_get(p, "kids"), order = zx_array();
  int watched = zxv_truth(zx_get(m, "handlers"));
  if (watched) {
    for (int i = 0; i < zxv_length(kids); i++) {
      zxv_append(order, zx_get(zx_get(kids, i), "index"));
    }
  }
  reindex(kids, 0);
  model_changed(m);
  if (watched) {
    rows_reordered(m, node_path(m, p), iter_for(m, p), order);
  }
}

#include "sortable.h"

static Value insert_node(Value m, Value parent_iter, double pos, Value cols,
                         Value values, int count) {
  Value p = parent_node(m, parent_iter);
  if (!zxv_truth(p) || (!zx_equal(p, m) && model_flags(m) == 3)) {
    return zx_null();
  }
  Value kids = zx_get(p, "kids");
  if (pos == -1 || pos > zxv_length(kids)) {
    pos = zxv_length(kids);
  }
  if (!index_ok(pos)) {
    return zx_null();
  }
  double serial = zx_number(zx_get(m, "serial")) + 1;
  zx_set(m, "serial", serial);
  Value data = zx_array();
  for (int j = 0; j < model_columns(m); j++) {
    Value type = column_type(m, j);
    Value value = zx_null();
    if (zx_equal(type, "int") || zx_equal(type, "double") || zx_equal(type, "uint")) {
      value = zx(0);
    }
    if (zx_equal(type, "boolean")) {
      value = zx_bool(0);
    }
    zx_set(data, j, value);
  }
  for (int i = 0; i < count; i++) {
    double col = zx_number(zx_get(cols, i));
    if (index_ok(col) && col < model_columns(m)) {
      zx_set(data, col, zx_get(values, i));
    }
  }
  Value n = zx_props("up", p, "id", serial, "data", data, "kids", zx_array());
  if (pos == zxv_length(kids)) {
    zxv_append(kids, n);
  } else {
    zxv_splice(kids, pos, 0, zx_list(n));
  }
  reindex(kids, pos);
  model_changed(m);
  reposition(m, n, 0);
  Value it = iter_for(m, n);
  if (zxv_truth(zx_get(m, "handlers"))) {
    row_inserted(m, node_path(m, n), iter_copy(it));
    if (!zx_equal(p, m) && zxv_length(kids) == 1 && zxv_truth(zx_get(p, "up"))) {
      child_toggled(m, node_path(m, p), iter_for(m, p));
    }
  }
  return it;
}

static Value store_insert(Value m, Value parent_iter, double pos) {
  return insert_node(m, parent_iter, pos, zx_null(), zx_null(), 0);
}

static Value list_insert(Value m, double pos) {
  return store_insert(m, zx_null(), pos);
}

static Value list_append(Value m) {
  return list_insert(m, -1);
}

static Value list_prepend(Value m) {
  return list_insert(m, 0);
}

static Value tree_append(Value m, Value it) {
  return store_insert(m, it, -1);
}

static Value tree_prepend(Value m, Value it) {
  return store_insert(m, it, 0);
}

static Value model_value(Value m, Value it, double col) {
  Value n = model_node(m, it);
  if (!zxv_truth(n) || !index_ok(col) || col >= model_columns(m)) {
    return zx_null();
  }
  return zx_get(zx_get(n, "data"), col);
}

static void store_set(Value m, Value it, double col, Value value) {
  Value n = model_node(m, it);
  if (zxv_truth(n) && index_ok(col) && col < model_columns(m)) {
    zx_set(zx_get(n, "data"), col, value);
    reposition(m, n, 1);
    invalidate_paint(m);
    if (zxv_truth(zx_get(m, "handlers")) && zxv_truth(valid_iter(m, it))) {
      row_changed(m, model_path(m, it), iter_copy(it));
    }
  }
}

static void store_values(Value m, Value it, Value cols, Value values, double n) {
  if (!index_ok(n) || n > zxv_length(cols) || n > zxv_length(values)) {
    return;
  }
  Value node = model_node(m, it);
  if (!zxv_truth(node)) {
    return;
  }
  for (int i = 0; i < n; i++) {
    double col = zx_number(zx_get(cols, i));
    if (index_ok(col) && col < model_columns(m)) {
      zx_set(zx_get(node, "data"), col, zx_get(values, i));
    }
  }
  reposition(m, node, 1);
  invalidate_paint(m);
  if (zxv_truth(zx_get(m, "handlers")) && zxv_truth(valid_iter(m, it))) {
    row_changed(m, model_path(m, it), iter_copy(it));
  }
}

static Value removed_selections(Value m, Value node) {
  Value changed = zx_array();
  Value views = zx_get(m, "observers");
  if (!zxv_truth(views)) {
    return changed;
  }
  Value pending = zxv_range(views, 0, zxv_length(views));
  for (int i = 0; i < zxv_length(pending); i++) {
    Value v = zx_get(pending, i);
    if (!zx_equal(zx_get(v, "model"), m)) {
      continue;
    }
    Value rows = zx_get(v, "rows");
    for (int j = 0; j < zxv_length(rows); j++) {
      Value state = zx_get(rows, j);
      if (!zxv_truth(zx_get(state, "selected"))) {
        continue;
      }
      Value n = zx_get(state, "node");
      while (zxv_truth(n) && !zx_equal(n, m) && !zx_equal(n, node)) {
        n = zx_get(n, "up");
      }
      if (zx_equal(n, node)) {
        zxv_append(changed, v);
        break;
      }
    }
  }
  return changed;
}

static Value store_remove(Value m, Value it) {
  Value n = model_node(m, it);
  if (!zxv_truth(n)) {
    return zx_bool(0);
  }
  Value p = zx_get(n, "up"), kids = zx_get(p, "kids");
  Value old_path = node_path(m, n);
  int index = zx_number(zx_get(n, "index"));
  zxv_splice(kids, index, 1, zxv_undefined());
  zx_set(n, "up", zx_null());
  reindex(kids, index);
  Value next = nth_node(p, index);
  zx_set(it, "node", next);
  model_changed(m);
  Value changed = removed_selections(m, n);
  row_deleted(m, old_path);
  for (int i = 0; i < zxv_length(changed); i++) {
    Value v = zx_get(changed, i);
    if (zx_equal(zx_get(v, "model"), m)) {
      selection_changed(v);
    }
  }
  if (!zx_equal(p, m) && !zxv_length(kids) && zxv_truth(zx_get(p, "up"))) {
    child_toggled(m, node_path(m, p), iter_for(m, p));
  }
  return zx_bool(zxv_truth(next));
}

static void store_clear(Value m) {
  Value kids = zx_get(m, "kids");
  Value observers = zx_get(m, "observers"), handlers = zx_get(m, "handlers");
  if ((!zxv_truth(observers) || !zxv_length(observers)) &&
      (!zxv_truth(handlers) || !zxv_length(handlers))) {
    for (int i = 0; i < zxv_length(kids); i++) {
      zx_set(zx_get(kids, i), "up", zx_null());
    }
    zx_set(m, "kids", zx_array());
    model_changed(m);
    return;
  }
  while (zxv_length(kids)) {
    Value node = zx_get(kids, 0);
    if (model_flags(m) == 1) {
      while (zxv_length(zx_get(node, "kids"))) {
        node = nth_node(node, 0);
      }
    }
    store_remove(m, iter_for(m, node));
  }
}

static void store_swap(Value m, Value a, Value b) {
  if (sort_id(m) != -2) {
    return;
  }
  Value n = model_node(m, a), o = model_node(m, b);
  if (!zxv_truth(n) || !zxv_truth(o) || !zx_equal(zx_get(n, "up"), zx_get(o, "up"))) {
    return;
  }
  Value kids = zx_get(zx_get(n, "up"), "kids");
  int i = zx_number(zx_get(n, "index")), j = zx_number(zx_get(o, "index"));
  zx_set(kids, i, o);
  zx_set(kids, j, n);
  finish_reorder(m, zx_get(n, "up"));
}

static void tree_reorder(Value m, Value it, Value order) {
  if (sort_id(m) != -2) {
    return;
  }
  Value p = parent_node(m, it);
  if (!zxv_truth(p)) {
    return;
  }
  Value kids = zx_get(p, "kids"), next = zx_array(), seen = zx_object();
  int n = zxv_length(kids);
  if (zxv_length(order) != n) {
    return;
  }
  for (int i = 0; i < n; i++) {
    double j = zx_number(zx_get(order, i));
    if (!index_ok(j) || j >= n || zxv_truth(zx_get(seen, j))) {
      return;
    }
    zx_set(seen, j, 1);
    zx_set(next, i, zx_get(kids, j));
  }
  zx_set(p, "kids", next);
  finish_reorder(m, p);
}

static void list_reorder(Value m, Value order) {
  tree_reorder(m, zx_null(), order);
}

static Value path_with_depth(Value path) {
  return zx_props("indices", path_copy(path), "depth", path_depth(path));
}

static void column_types(Value m, double count, Value types) {
  if (index_ok(count) && count > 0 && count == zxv_length(types) &&
      !zx_number(zx_get(m, "serial"))) {
    zx_set(m, "types", path_copy(types));
  }
}

static Value insert_relative(Value m, Value parent_it, Value sibling, int after) {
  if (!zxv_truth(sibling)) {
    return store_insert(m, parent_it, after ? 0 : -1);
  }
  Value node = model_node(m, sibling);
  if (!zxv_truth(node)) {
    return zx_null();
  }
  Value p = zx_get(node, "up");
  if (zxv_truth(parent_it) && !zx_equal(p, model_node(m, parent_it))) {
    return zx_null();
  }
  return store_insert(m, iter_for(m, p), zx_number(zx_get(node, "index")) + after);
}

static Value tree_before(Value m, Value p, Value sibling) {
  return insert_relative(m, p, sibling, 0);
}

static Value tree_after(Value m, Value p, Value sibling) {
  return insert_relative(m, p, sibling, 1);
}

static Value list_before(Value m, Value sibling) {
  return insert_relative(m, zx_null(), sibling, 0);
}

static Value list_after(Value m, Value sibling) {
  return insert_relative(m, zx_null(), sibling, 1);
}

static Value tree_insert_values(Value m, Value p, double position, Value cols,
                                Value values, double n) {
  if (!index_ok(n) || n > zxv_length(cols) || n > zxv_length(values)) {
    return zx_null();
  }
  return insert_node(m, p, position, cols, values, n);
}

static Value list_insert_values(Value m, double position, Value cols, Value values,
                                double n) {
  return tree_insert_values(m, zx_null(), position, cols, values, n);
}

static void move_relative(Value m, Value it, Value sibling, int after) {
  if (sort_id(m) != -2) {
    return;
  }
  Value node = model_node(m, it);
  if (!zxv_truth(node)) {
    return;
  }
  Value p = zx_get(node, "up"), kids = zx_get(p, "kids");
  int from = zx_number(zx_get(node, "index"));
  int to = after ? 0 : zxv_length(kids);
  if (zxv_truth(sibling)) {
    Value other = model_node(m, sibling);
    if (!zxv_truth(other) || zx_equal(other, node) ||
        !zx_equal(zx_get(other, "up"), p)) {
      return;
    }
    to = zx_number(zx_get(other, "index")) + after;
  }
  if (to > from) {
    to--;
  }
  if (to == from) {
    return;
  }
  zxv_splice(kids, from, 1, zxv_undefined());
  zxv_splice(kids, to, 0, zx_list(node));
  finish_reorder(m, p);
}

static void move_before(Value m, Value it, Value sibling) {
  move_relative(m, it, sibling, 0);
}

static void move_after(Value m, Value it, Value sibling) {
  move_relative(m, it, sibling, 1);
}

// Walk in depth-first model order. GTK stops on a true callback result.
static void model_foreach(Value m, Value callback, Value data) {
  Value n = nth_node(m, 0), version = zx_get(m, "revision");
  while (zxv_truth(n)) {
    Value stop = zx_call(callback, m, node_path(m, n), iter_for(m, n), data);
    if (zxv_truth(stop) || !zx_equal(version, zx_get(m, "revision"))) {
      return;
    }
    Value next = nth_node(n, 0);
    while (!zxv_truth(next) && !zx_equal(n, m)) {
      Value p = zx_get(n, "up");
      next = nth_node(p, zx_number(zx_get(n, "index")) + 1);
      n = p;
    }
    n = next;
  }
}
#endif
