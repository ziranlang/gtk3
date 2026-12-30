#ifndef GTK3_SORTABLE_H
#define GTK3_SORTABLE_H

static double sort_id(Value m) {
  return zx_number(zx_get(m, "sortId"));
}

static double sort_order(Value m) {
  return zx_number(zx_get(m, "sortOrder"));
}

static Value sort_info(Value m) {
  return zx_props("column", sort_id(m), "order", sort_order(m), "sorted",
                  zx_bool(sort_id(m) >= 0));
}

static Value has_default_sort(Value m) {
  return zx_bool(zxv_truth(zx_get(m, "defaultSort")));
}

static Value comparator(Value m, double id) {
  if (id == -1) {
    return zx_get(m, "defaultSort");
  }
  return zx_get(zx_get(m, "comparators"), id);
}

// Portable text ordering uses character codes. A custom comparator may supply
// collation.
static double compare_data(Value a, Value b) {
  if (zx_equal(a, b)) {
    return 0;
  }
  if (zxv_is_string(a) || zxv_is_string(b)) {
    if (!zxv_is_string(a)) {
      return -1;
    }
    if (!zxv_is_string(b)) {
      return 1;
    }
    int n = zxv_length(a), k = zxv_length(b);
    for (int i = 0; i < n && i < k; i++) {
      double d = zxv_char_code(a, i) - zxv_char_code(b, i);
      if (d) {
        return d;
      }
    }
    return n - k;
  }
  return zx_number(a) < zx_number(b) ? -1 : 1;
}

static double compare_rows(Value m, Value a, Value b) {
  double id = sort_id(m);
  Value cb = comparator(m, id);
  double d;
  if (zxv_truth(cb)) {
    d = zx_number(zx_call(zx_get(cb, "func"), m, iter_for(m, a), iter_for(m, b),
                          zx_get(cb, "data")));
  } else {
    d = compare_data(zx_get(zx_get(a, "data"), id), zx_get(zx_get(b, "data"), id));
  }
  return sort_order(m) ? -d : d;
}

// Merge siblings separately. Keep the original array intact during comparisons
// so iterator paths are valid even when a comparator asks for them.
static void sort_subtree(Value m, Value parent) {
  Value rows = zx_get(parent, "kids");
  int n = zxv_length(rows);
  for (int span = 1; span < n; span *= 2) {
    Value merged = zx_array();
    for (int start = 0; start < n; start += 2 * span) {
      int mid = start + span, end = mid + span;
      if (mid > n) {
        mid = n;
      }
      if (end > n) {
        end = n;
      }
      int a = start, b = mid;
      while (a < mid || b < end) {
        if (b >= end ||
            (a < mid && compare_rows(m, zx_get(rows, a), zx_get(rows, b)) <= 0)) {
          zxv_append(merged, zx_get(rows, a));
          a++;
        } else {
          zxv_append(merged, zx_get(rows, b));
          b++;
        }
      }
    }
    rows = merged;
  }
  if (n > 1) {
    zx_set(parent, "kids", rows);
    finish_reorder(m, parent);
  }
  if (model_flags(m) == 1) {
    for (int i = 0; i < n; i++) {
      sort_subtree(m, zx_get(rows, i));
    }
  }
}

static void resort(Value m) {
  if (sort_id(m) != -2) {
    sort_subtree(m, m);
    model_changed(m);
  }
}

static void set_sort(Value m, double id, double order) {
  if ((order != 0 && order != 1) || (id != -2 && id != -1 && !index_ok(id))) {
    return;
  }
  if (id != -2 && (id < 0 || id >= model_columns(m)) && !zxv_truth(comparator(m, id))) {
    return;
  }
  if (sort_id(m) == id && sort_order(m) == order) {
    return;
  }
  zx_set(m, "sortId", id);
  zx_set(m, "sortOrder", order);
  sort_changed(m);
  resort(m);
}

static void register_compare(Value m, double id, Value func, Value data) {
  if (id != -1 && !index_ok(id)) {
    return;
  }
  Value cb = zx_null();
  if (zxv_truth(func)) {
    cb = zx_props("func", func, "data", data);
  }
  if (id == -1) {
    zx_set(m, "defaultSort", cb);
  } else {
    zx_set(zx_get(m, "comparators"), id, cb);
  }
  if (sort_id(m) == id) {
    if (!zxv_truth(cb) && (id < 0 || id >= model_columns(m))) {
      set_sort(m, -2, 0);
    } else {
      resort(m);
    }
  }
}

static void default_compare(Value m, Value func, Value data) {
  register_compare(m, -1, func, data);
}

// A single insert or edit only needs to move that node in its sibling array.
static void reposition(Value m, Value node, int notify) {
  if (sort_id(m) == -2) {
    return;
  }
  Value rows = zx_get(zx_get(node, "up"), "kids");
  int from = zx_number(zx_get(node, "index")), to = from;
  while (to > 0 && compare_rows(m, zx_get(rows, to - 1), node) > 0) {
    to--;
  }
  while (to + 1 < zxv_length(rows) && compare_rows(m, zx_get(rows, to + 1), node) < 0) {
    to++;
  }
  if (from == to) {
    return;
  }
  zxv_splice(rows, from, 1, zxv_undefined());
  zxv_splice(rows, to, 0, zx_list(node));
  if (notify) {
    finish_reorder(m, zx_get(node, "up"));
  } else {
    reindex(rows, from < to ? from : to);
  }
}
#endif
