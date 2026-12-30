#ifndef GTK3_SIGNALS_H
#define GTK3_SIGNALS_H

// Bound views observe model data and selection independently of user handlers.
static void observe_paint(Value v) {
  Value signal = zx_get(v, "paintSignal");
  if (!zxv_truth(signal)) {
    signal = zx_signal(0);
    zx_set(v, "paintSignal", signal);
  }
  zx_set(v, "paintVersion", zx_get(signal, "value"));
}

static void invalidate_paint(Value v) {
  Value signal = zx_get(v, "paintSignal");
  if (zxv_truth(signal)) {
    zx_set(signal, "value", zx_number(zx_get(signal, "value")) + 1);
  }
}

// Only views with live callbacks need immediate deletion notifications.
static void watch_deletions(Value v, int attach) {
  Value owner = zx_get(v, "widget");
  if (zxv_truth(owner) && zx_equal(zx_get(owner, "accessible"), v)) {
    v = owner;
  }
  if (!zxv_truth(zx_get(v, "rows"))) {
    return;
  }
  Value model = zx_get(v, "model"), handlers = zx_get(v, "handlers");
  Value a = zx_get(v, "accessible");
  Value listeners = zxv_truth(a) ? zx_get(a, "handlers") : zx_null();
  if (!zxv_truth(model) || (!zxv_truth(handlers) && !zxv_truth(listeners))) {
    return;
  }
  Value views = zx_get(model, "observers");
  if (!zxv_truth(views)) {
    views = zx_array();
    zx_set(model, "observers", views);
  }
  int i = zxv_index(views, v, 0);
  if (attach && ((zxv_truth(handlers) && zxv_length(handlers)) ||
                 (zxv_truth(listeners) && zxv_length(listeners)))) {
    if (i < 0) {
      zxv_append(views, v);
    }
  } else if (i >= 0) {
    zxv_splice(views, i, 1, zxv_undefined());
  }
}

// Handler IDs are scoped to their instance. Disconnect invalidates snapshots too.
static double connect_handler(Value object, Value name, Value callback, Value data,
                              int after) {
  if (!zxv_is_string(name) || !zxv_truth(callback)) {
    return 0;
  }
  Value list = zx_get(object, "handlers");
  if (!zxv_truth(list)) {
    list = zx_array();
    zx_set(object, "handlers", list);
    zx_set(object, "lastHandler", 0);
  }
  double id = zx_number(zx_get(object, "lastHandler")) + 1;
  zx_set(object, "lastHandler", id);
  zxv_append(list, zx_props("id", id, "name", name, "callback", callback, "data", data,
                            "after", after, "blocked", 0));
  watch_deletions(object, 1);
  return id;
}

static double signal_connect(Value object, Value name, Value callback, Value data) {
  return connect_handler(object, name, callback, data, 0);
}

static double signal_after(Value object, Value name, Value callback, Value data) {
  return connect_handler(object, name, callback, data, 1);
}

static int handler_index(Value object, double id) {
  Value list = zx_get(object, "handlers");
  if (zxv_truth(list)) {
    for (int i = 0; i < zxv_length(list); i++) {
      if (zx_number(zx_get(zx_get(list, i), "id")) == id) {
        return i;
      }
    }
  }
  return -1;
}

static Value connected(Value object, double id) {
  return zx_bool(handler_index(object, id) >= 0);
}

static void disconnect_handler(Value object, double id) {
  int i = handler_index(object, id);
  if (i < 0) {
    return;
  }
  Value list = zx_get(object, "handlers");
  zx_set(zx_get(list, i), "callback", zx_null());
  zxv_splice(list, i, 1, zxv_undefined());
  watch_deletions(object, 1);
}

static void block_handler(Value object, double id, int change) {
  int i = handler_index(object, id);
  if (i < 0) {
    return;
  }
  Value handler = zx_get(zx_get(object, "handlers"), i);
  double n = zx_number(zx_get(handler, "blocked")) + change;
  if (n >= 0) {
    zx_set(handler, "blocked", n);
  }
}

static void signal_block(Value object, double id) {
  block_handler(object, id, 1);
}

static void signal_unblock(Value object, double id) {
  block_handler(object, id, -1);
}

static void dispatch(Value object, Value name, int argc, Value a, Value b, Value c) {
  Value list = zx_get(object, "handlers");
  if (!zxv_truth(list)) {
    return;
  }
  Value pending = zxv_range(list, 0, zxv_length(list));
  for (int after = 0; after < 2; after++) {
    for (int i = 0; i < zxv_length(pending); i++) {
      Value h = zx_get(pending, i), cb = zx_get(h, "callback"),
            data = zx_get(h, "data");
      if (!zxv_truth(cb) || zxv_truth(zx_get(h, "blocked")) ||
          zx_number(zx_get(h, "after")) != after ||
          !zx_equal(zx_get(h, "name"), name)) {
        continue;
      }
      if (argc == 0) {
        zx_call(cb, object, data);
      } else if (argc == 1) {
        zx_call(cb, object, a, data);
      } else if (argc == 2) {
        zx_call(cb, object, a, b, data);
      } else {
        zx_call(cb, object, a, b, c, data);
      }
    }
  }
}

static void emit_signal(Value instance, Value name) {
  dispatch(instance, name, 0, zx_null(), zx_null(), zx_null());
}

static void selection_changed(Value v) {
  Value a = zx_get(v, "accessible");
  if (zxv_truth(a)) {
    emit_signal(a, zx("selection-changed"));
  }
  invalidate_paint(v);
  emit_signal(v,
              zxv_truth(zx_get(v, "tree")) ? zx("changed") : zx("selection-changed"));
}

static void adjustment_changed(Value a) {
  invalidate_paint(a);
  emit_signal(a, zx("changed"));
}

static void value_changed(Value a) {
  invalidate_paint(a);
  emit_signal(a, zx("value-changed"));
}

static void toggled(Value v) {
  emit_signal(v, zx("toggled"));
}

static void sort_changed(Value m) {
  emit_signal(m, zx("sort-column-changed"));
}

static void item_activated(Value v, Value path) {
  dispatch(v, zx("item-activated"), 1, path, zx_null(), zx_null());
}

static void row_activated(Value v, Value path, Value column) {
  dispatch(v, zx("row-activated"), 2, path, column, zx_null());
}

static void row_changed(Value m, Value p, Value it) {
  dispatch(m, zx("row-changed"), 2, p, it, zx_null());
}

static void row_inserted(Value m, Value p, Value it) {
  dispatch(m, zx("row-inserted"), 2, p, it, zx_null());
}

static void row_deleted(Value m, Value p) {
  dispatch(m, zx("row-deleted"), 1, p, zx_null(), zx_null());
}

static void child_toggled(Value m, Value p, Value it) {
  dispatch(m, zx("row-has-child-toggled"), 2, p, it, zx_null());
}

static void rows_reordered(Value m, Value p, Value it, Value order) {
  dispatch(m, zx("rows-reordered"), 3, p, it, order);
}
#endif
