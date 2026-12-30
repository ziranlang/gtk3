// Widget paths own their node lists. Sibling paths are shared as GTK snapshots.
static Value api_widget_path_new(void) {
  return zx_props("nodes", zx_array(), "refs", 1);
}

static double api_widget_path_length(Value path) {
  return zxv_length(zx_get(path, "nodes"));
}

static Value path_node(Value path, double index) {
  int n = api_widget_path_length(path);
  if (index < 0 || index >= n) {
    index = n - 1;
  }
  return n ? zx_get(zx_get(path, "nodes"), index) : zx_object();
}

static Value clone_node(Value node) {
  Value n = record_copy(node);
  zx_set(n, "classes", member_copy(node, zx("classes")));
  zx_set(n, "regions", member_copy(node, zx("regions")));
  zx_set(n, "regionFlags", record_copy(record_field(node, zx("regionFlags"))));
  return n;
}

static Value api_widget_path_copy(Value path) {
  Value out = api_widget_path_new();
  for (int i = 0; i < api_widget_path_length(path); i++) {
    zxv_append(zx_get(out, "nodes"), clone_node(path_node(path, i)));
  }
  return out;
}

static double api_widget_path_append_type(Value path, Value type) {
  double n = api_widget_path_length(path);
  zxv_append(zx_get(path, "nodes"), zx_props("type", type));
  return n;
}

static void api_widget_path_prepend_type(Value path, Value type) {
  zxv_splice(zx_get(path, "nodes"), 0, 0, zx_list(zx_props("type", type)));
}

static double api_widget_path_append_with_siblings(Value path, Value siblings,
                                                   double pos) {
  double n = api_widget_path_length(path);
  if (pos < 0 || pos >= api_widget_path_length(siblings)) {
    return -1;
  }
  Value item = clone_node(path_node(siblings, pos));
  zx_set(item, "siblings", siblings);
  zx_set(item, "index", pos);
  zxv_append(zx_get(path, "nodes"), item);
  return n;
}

static double api_widget_path_append_for_widget(Value path, Value widget) {
  Value type = control_get(widget, zx("gtkClass"), zx("GtkWidget"));
  double i = api_widget_path_append_type(path, type);
  Value node = path_node(path, i);
  zx_set(node, "name", zx_get(widget, "widget_name"));
  zx_set(node, "state", api_widget_get_state_flags(widget));
  zx_set(node, "classes",
         member_copy(api_widget_get_style_context(widget), zx("classes")));
  return i;
}

static Value api_widget_get_path(Value v) {
  Value path =
      zxv_truth(parent(v)) ? api_widget_get_path(parent(v)) : api_widget_path_new();
  api_widget_path_append_for_widget(path, v);
  return path;
}

static Value api_widget_path_has_parent(Value path, Value type) {
  for (int i = 0; i < api_widget_path_length(path) - 1; i++) {
    if (zx_equal(zx_get(path_node(path, i), "type"), type) ||
        zx_equal(type, "GtkWidget")) {
      return zx_bool(1);
    }
  }
  return zx_bool(0);
}

static Value api_widget_path_to_string(Value path) {
  Value out = zx("");
  for (int i = 0; i < api_widget_path_length(path); i++) {
    Value item = path_node(path, i),
          type = control_get(item, zx("objectName"), zx_get(item, "type")),
          name = zx_get(item, "name"), classes = member_list(item, zx("classes")),
          regions = member_list(item, zx("regions"));
    out = zx_join(out, i ? zx(" ") : zx(""), zxv_to_string(type));
    if (zxv_truth(name)) {
      out = zx_join(out, "(", name, ")");
    }
    int state = metric(item, zx("state"));
    Value names = zx_list("active", "hover", "selected", "disabled", "indeterminate",
                          "focus", "backdrop", "dir(ltr)", "dir(rtl)", "link",
                          "visited", "checked", "drop(active)");
    for (int j = 0; j < zxv_length(names); j++) {
      if (state & (1 << j)) {
        out = zx_join(out, ":", zx_get(names, j));
      }
    }
    if (zxv_truth(zx_get(item, "siblings"))) {
      out = zx_join(out, "[", zxv_to_string(zx(metric(item, zx("index")) + 1)), "/",
                    zxv_to_string(zx(api_widget_path_length(zx_get(item, "siblings")))),
                    "]");
    }
    for (int j = 0; j < zxv_length(classes); j++) {
      out = zx_join(out, ".", zx_get(classes, j));
    }
    for (int j = 0; j < zxv_length(regions); j++) {
      out = zx_join(out, " ", zx_get(regions, j));
    }
  }
  return out;
}

static void region_add(Value v, Value key, double flags) {
  member_add(v, zx("regions"), key);
  zx_set(record_field(v, zx("regionFlags")), key, flags);
}

static void region_remove(Value v, Value key) {
  member_remove(v, zx("regions"), key);
  zx_set(record_field(v, zx("regionFlags")), key, zxv_undefined());
}

static Value widget_names(Value v, int classes) {
  Value path = zx("");
  while (zxv_truth(v)) {
    Value name = classes ? control_get(v, zx("gtkClass"), zx("GtkWidget"))
                         : api_widget_get_name(v);
    path = zxv_length(path) ? zx_join(name, ".", path) : name;
    v = parent(v);
  }
  Value reverse = zx("");
  for (int i = zxv_length(path) - 1; i >= 0; i--) {
    reverse = zx_join(reverse, zxv_units(path, i, i + 1));
  }
  return zx_props("length", zxv_length(path), "path", path, "reversed", reverse);
}

static Value api_style_context_get_path(Value ctx) {
  Value w = zx_get(ctx, "widget");
  if (zxv_truth(w)) {
    return api_widget_get_path(w);
  }
  return control_get(ctx, zx("gtk_path"), zx_null());
}

static void api_style_context_set_path(Value ctx, Value path) {
  zx_set(ctx, "gtk_path", api_widget_path_copy(path));
  invalidate_paint(ctx);
}

static Value record_ref(Value v) {
  zx_set(v, "refs", zx_number(control_get(v, zx("refs"), zx(1))) + 1);
  return v;
}

static void record_release(Value v) {
  double n = zx_number(control_get(v, zx("refs"), zx(1)));
  if (n > 1) {
    zx_set(v, "refs", n - 1);
    return;
  }
  Value keys = zxv_property_keys(v);
  for (int i = 0; i < zxv_length(keys); i++) {
    zx_set(v, zx_get(keys, i), zxv_undefined());
  }
  zx_set(v, "refs", 0);
}
