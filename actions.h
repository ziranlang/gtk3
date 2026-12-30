// GTK 3.24.49 (LGPL-2.1+) is the behavioral reference. Use the portable
// widget, signal and accelerator stores instead of linking GObject into ZX.
static int action_radio(Value a) {
  return zx_equal(zx_get(a, "gtkClass"), "GtkRadioAction");
}

static int action_toggle(Value a) {
  return action_radio(a) || zx_equal(zx_get(a, "gtkClass"), "GtkToggleAction");
}

static Value api_action_get_proxies(Value a) {
  return member_copy(a, zx("proxies"));
}

static Value action_accel(Value a, Value args) {
  (void)args;
  if (!zxv_truth(api_action_is_sensitive(a))) {
    return zx_bool(0);
  }
  api_action_activate(a);
  return zx_bool(1);
}

static Value api_action_get_accel_closure(Value a) {
  Value cb = zx_get(a, "actionClosure");
  if (!zxv_truth(cb)) {
    cb = zxv_bind(action_accel, a);
    zx_set(a, "actionClosure", cb);
  }
  return cb;
}

static void api_action_connect_accelerator(Value a) {
  Value g = zx_get(a, "gtk_accel_group"), path = api_action_get_accel_path(a);
  if (!zxv_truth(g) || !zxv_truth(path)) {
    return;
  }
  double count = metric(a, zx("accelRefs"));
  if (!count) {
    Value shortcut = zx_get(a, "accelerator");
    if (zxv_truth(shortcut)) {
      Value k = api_accelerator_parse(shortcut);
      api_accel_map_add_entry(path, metric(k, zx("key")), metric(k, zx("mods")));
    }
    api_accel_group_connect_by_path(g, path, api_action_get_accel_closure(a));
  }
  zx_set(a, "accelRefs", count + 1);
}

static void api_action_disconnect_accelerator(Value a) {
  double count = metric(a, zx("accelRefs"));
  if (count > 0) {
    zx_set(a, "accelRefs", count - 1);
    if (count == 1) {
      api_accel_group_disconnect(zx_get(a, "gtk_accel_group"),
                                 api_action_get_accel_closure(a));
    }
  }
}

static Value api_action_create_icon(Value a, double size) {
  Value stock = api_action_get_stock_id(a), icon = api_action_get_gicon(a),
        name = api_action_get_icon_name(a);
  if (zxv_truth(stock) && zxv_truth(api_icon_factory_lookup_default(stock))) {
    return api_image_new_from_stock(stock, zx(size));
  }
  if (zxv_truth(icon)) {
    return api_image_new_from_gicon(icon, zx(size));
  }
  if (zxv_truth(name)) {
    return api_image_new_from_icon_name(name, zx(size));
  }
  return zx_null();
}

static int action_tool(Value w) {
  Value cls = zx_get(w, "gtkClass");
  return zx_equal(cls, "GtkToolButton") || zx_equal(cls, "GtkToggleToolButton") ||
         zx_equal(cls, "GtkMenuToolButton") || zx_equal(cls, "GtkRadioToolButton");
}

static int action_menu(Value w) {
  Value cls = zx_get(w, "gtkClass");
  return zx_equal(cls, "GtkMenuItem") || zx_equal(cls, "GtkImageMenuItem") ||
         zx_equal(cls, "GtkCheckMenuItem") || zx_equal(cls, "GtkRadioMenuItem");
}

static void api_activatable_sync_action_properties(Value w, Value a) {
  if (!zxv_truth(a)) {
    return;
  }
  set_sensitive(w, api_action_is_sensitive(a));
  if (zxv_truth(api_action_is_visible(a))) {
    show(w);
  } else {
    hide(w);
  }
  if (action_toggle(a)) {
    control_set(w, zx("active"), api_toggle_action_get_active(a));
  }
  if (!zxv_truth(api_activatable_get_use_action_appearance(w))) {
    return;
  }
  Value label =
      action_menu(w) ? api_action_get_label(a) : api_action_get_short_label(a);
  control_set(w, zx("gtk_label"), label);
  zx_set(w, "gtk_use_underline", zx_bool(1));
  if (!action_menu(w)) {
    control_set(w, zx("gtk_tooltip_text"), api_action_get_tooltip(a));
  }
  if (action_tool(w)) {
    zx_set(w, "gtk_icon_name", api_action_get_icon_name(a));
    zx_set(w, "gtk_stock_id", api_action_get_stock_id(a));
    zx_set(w, "gtk_is_important", api_action_get_is_important(a));
    zx_set(w, "gtk_visible_horizontal", api_action_get_visible_horizontal(a));
    zx_set(w, "gtk_visible_vertical", api_action_get_visible_vertical(a));
  }
  if (action_toggle(a)) {
    zx_set(w, "gtk_draw_as_radio", api_toggle_action_get_draw_as_radio(a));
  }
  zx_set(w, "gtk_always_show_image", api_action_get_always_show_image(a));
}

static void action_update(Value a) {
  Value list = api_action_get_proxies(a);
  for (int i = 0; i < zxv_length(list); i++) {
    api_activatable_sync_action_properties(zx_get(list, i), a);
  }
}

static void action_group_update(Value g) {
  Value list = api_action_group_list_actions(g);
  for (int i = 0; i < zxv_length(list); i++) {
    action_update(zx_get(list, i));
  }
}

// Shared callback data lives until the last action and its proxies release it.
static void action_release_batch(Value a) {
  Value batch = zx_get(a, "entryBatch");
  if (!zxv_truth(batch) || zxv_truth(zx_get(a, "actionGroup")) ||
      zxv_length(member_list(a, zx("proxies")))) {
    return;
  }
  zx_set(a, "entryBatch", zx_null());
  double count = metric(batch, zx("count")) - 1;
  zx_set(batch, "count", count);
  if (!count) {
    zx_call(zx_get(batch, "destroy"), zx_get(batch, "data"));
  }
}

static void action_removed(Value a) {
  action_update(a);
  action_release_batch(a);
}

static void action_clicked(Value w, Value a) {
  (void)w;
  api_action_activate(a);
}

static void action_proxy_destroy(Value w, Value a);

static void api_activatable_do_set_related_action(Value w, Value a) {
  Value old = api_activatable_get_related_action(w);
  if (zx_equal(old, a)) {
    return;
  }
  if (zxv_truth(old)) {
    disconnect_handler(w, metric(w, zx("proxyDestroy")));
    member_remove(old, zx("proxies"), w);
    action_release_batch(old);
    if (action_menu(w)) {
      api_action_disconnect_accelerator(old);
    } else {
      disconnect_handler(w, metric(w, zx("actionClick")));
    }
    Value g = zx_get(old, "actionGroup");
    if (zxv_truth(g)) {
      dispatch(g, zx("disconnect-proxy"), 2, old, w, zx_null());
    }
  }
  zx_set(w, "gtk_related_action", a);
  api_activatable_sync_action_properties(w, a);
  if (zxv_truth(a)) {
    zx_set(w, "proxyDestroy",
           signal_connect(w, zx("destroy"), zxv_callback(action_proxy_destroy), a));
    zxv_splice(member_list(a, zx("proxies")), 0, 0, zx_list(w));
    if (action_menu(w)) {
      api_action_connect_accelerator(a);
    } else {
      zx_set(w, "actionClick",
             signal_connect(w, zx("clicked"), zxv_callback(action_clicked), a));
    }
    Value g = zx_get(a, "actionGroup");
    if (zxv_truth(g)) {
      dispatch(g, zx("connect-proxy"), 2, a, w, zx_null());
    }
  }
}

static void action_proxy_destroy(Value w, Value a) {
  if (zx_equal(a, api_activatable_get_related_action(w))) {
    api_activatable_do_set_related_action(w, zx_null());
  }
}

static void api_activatable_set_related_action(Value w, Value a) {
  api_activatable_do_set_related_action(w, a);
}

static void api_activatable_set_use_action_appearance(Value w, Value use) {
  zx_set(w, "gtk_use_action_appearance", zx_bool(zxv_truth(use)));
  api_activatable_sync_action_properties(w, api_activatable_get_related_action(w));
}

static Value api_action_create_menu_item(Value a) {
  Value w = action_toggle(a) ? api_check_menu_item_new() : api_image_menu_item_new();
  api_activatable_set_related_action(w, a);
  return w;
}

static Value api_action_create_tool_item(Value a) {
  Value w = action_toggle(a) ? api_toggle_tool_button_new()
                             : api_tool_button_new(zx_null(), zx_null());
  api_activatable_set_related_action(w, a);
  return w;
}

static Value api_action_create_menu(Value a) {
  return zx_equal(zx_get(a, "gtkClass"), "GtkRecentAction")
             ? api_recent_chooser_menu_new_for_manager(zx_get(a, "gtk_manager"))
             : zx_null();
}

static void api_action_set_sensitive(Value a, Value x) {
  control_set(a, zx("property_sensitive"), zx_bool(zxv_truth(x)));
  action_update(a);
}

static void api_action_set_visible(Value a, Value x) {
  control_set(a, zx("property_visible"), zx_bool(zxv_truth(x)));
  action_update(a);
}

static void api_action_set_label(Value a, Value x) {
  control_set(a, zx("gtk_label"), x);
  action_update(a);
}

static void api_action_set_short_label(Value a, Value x) {
  control_set(a, zx("gtk_short_label"), zxv_is_string(x) ? x : zxv_undefined());
  action_update(a);
}

static void api_action_set_tooltip(Value a, Value x) {
  control_set(a, zx("gtk_tooltip"), x);
  action_update(a);
}

static void api_action_set_icon_name(Value a, Value x) {
  control_set(a, zx("gtk_icon_name"), x);
  action_update(a);
}

static void api_action_set_stock_id(Value a, Value x) {
  control_set(a, zx("gtk_stock_id"), x);
  action_update(a);
}

static void api_action_set_is_important(Value a, Value x) {
  control_set(a, zx("gtk_is_important"), zx_bool(zxv_truth(x)));
  action_update(a);
}

static void api_action_set_visible_horizontal(Value a, Value x) {
  control_set(a, zx("gtk_visible_horizontal"), zx_bool(zxv_truth(x)));
  action_update(a);
}

static void api_action_set_visible_vertical(Value a, Value x) {
  control_set(a, zx("gtk_visible_vertical"), zx_bool(zxv_truth(x)));
  action_update(a);
}

static void api_action_set_always_show_image(Value a, Value x) {
  control_set(a, zx("gtk_always_show_image"), zx_bool(zxv_truth(x)));
  action_update(a);
}

static void api_action_group_set_sensitive(Value a, Value x) {
  control_set(a, zx("property_sensitive"), zx_bool(zxv_truth(x)));
  action_group_update(a);
}

static void api_action_group_set_visible(Value a, Value x) {
  control_set(a, zx("property_visible"), zx_bool(zxv_truth(x)));
  action_group_update(a);
}

static void api_toggle_action_set_draw_as_radio(Value a, Value x) {
  control_set(a, zx("gtk_draw_as_radio"), zx_bool(zxv_truth(x)));
  action_update(a);
}

static void api_toggle_action_toggled(Value a) {
  emit_signal(a, zx("toggled"));
}

static void api_check_menu_item_toggled(Value w) {
  emit_signal(w, zx("toggled"));
}

static void api_radio_action_join_group(Value a, Value other) {
  if (!zxv_truth(other) ||
      !zx_equal(zx_get(a, "gtk_group"), zx_get(other, "gtk_group"))) {
    group_join(a, zxv_truth(other) ? zx_get(other, "gtk_group") : zx_null());
  }
}

static void api_radio_menu_item_join_group(Value a, Value other) {
  api_radio_action_join_group(a, other);
}

static double api_radio_action_get_current_value(Value a) {
  Value list = zx_get(a, "gtk_group");
  for (int i = 0; i < zxv_length(list); i++) {
    Value b = zx_get(list, i);
    if (zxv_truth(zx_get(b, "active"))) {
      return metric(b, zx("gtk_value"));
    }
  }
  return metric(a, zx("gtk_value"));
}

static void action_dispatch(Value a) {
  if (metric(a, zx("blockCount")) || !zxv_truth(api_action_is_sensitive(a)) ||
      zxv_truth(zx_get(a, "dispatching"))) {
    return;
  }
  zx_set(a, "dispatching", 1);
  Value g = zx_get(a, "actionGroup");
  if (zxv_truth(g)) {
    dispatch(g, zx("pre-activate"), 1, a, zx_null(), zx_null());
  }
  if (action_toggle(a)) {
    int active = zxv_truth(zx_get(a, "active"));
    if (!action_radio(a) || !active) {
      control_set(a, zx("active"), zx_bool(!active));
      if (action_radio(a)) {
        Value list = member_copy(a, zx("gtk_group"));
        for (int i = 0; i < zxv_length(list); i++) {
          Value b = zx_get(list, i);
          action_update(b);
          dispatch(b, zx("changed"), 1, a, zx_null(), zx_null());
        }
      } else {
        action_update(a);
      }
    }
  }
  emit_signal(a, zx("activate"));
  if (zxv_truth(g)) {
    dispatch(g, zx("post-activate"), 1, a, zx_null(), zx_null());
  }
  zx_set(a, "dispatching", 0);
}

static void api_toggle_action_set_active(Value a, Value active) {
  if (zxv_truth(active) != zxv_truth(zx_get(a, "active"))) {
    action_dispatch(a);
  }
}

static void api_radio_action_set_current_value(Value a, double value) {
  Value list = zx_get(a, "gtk_group");
  for (int i = 0; i < zxv_length(list); i++) {
    Value b = zx_get(list, i);
    if (metric(b, zx("gtk_value")) == value) {
      api_toggle_action_set_active(b, zx_bool(1));
      return;
    }
  }
}

static Value menu_resolve_action(Value w, Value name) {
  if (!zxv_is_string(name)) {
    return zx_null();
  }
  int n = zxv_length(name);
  for (int i = 1; i < n; i++) {
    if (!zx_equal(zxv_units(name, i, 1), ".")) {
      continue;
    }
    Value group = api_widget_get_action_group(w, zxv_units(name, 0, i));
    if (zxv_truth(group)) {
      return api_action_group_get_action(group, zxv_units(name, i + 1, n - i - 1));
    }
  }
  return zx_null();
}

static void menu_dispatch(Value item) {
  Value cls = zx_get(item, "gtkClass"), a = api_activatable_get_related_action(item);
  if (zx_equal(cls, "GtkCheckMenuItem") || zx_equal(cls, "GtkRadioMenuItem")) {
    control_set(item, zx("active"),
                zx_bool(zx_equal(cls, "GtkRadioMenuItem") ||
                        !zxv_truth(zx_get(item, "active"))));
  }
  if (!zxv_truth(a)) {
    a = menu_resolve_action(item, control_get(item, zx("modelAction"),
                                              api_actionable_get_action_name(item)));
  }
  if (zxv_truth(a)) {
    api_action_activate(a);
  }
  emit_signal(item, zx("activate"));
}

static void api_check_menu_item_set_active(Value w, Value active) {
  if (zxv_truth(active) != zxv_truth(zx_get(w, "active"))) {
    menu_dispatch(w);
  }
}

static void api_action_group_set_translate_func(Value g, Value fn, Value data,
                                                Value destroy) {
  Value old = zx_get(g, "translateDestroy");
  if (zxv_truth(old)) {
    zx_call(old, zx_get(g, "translateData"));
  }
  zx_set(g, "translate", fn);
  zx_set(g, "translateData", data);
  zx_set(g, "translateDestroy", destroy);
  zx_set(g, "translationDomain", zx_null());
}

static void api_action_group_set_translation_domain(Value g, Value domain) {
  api_action_group_set_translate_func(g, zx_null(), zx_null(), zx_null());
  zx_set(g, "translationDomain", domain);
}

static Value api_action_group_translate_string(Value g, Value s) {
  Value fn = zx_get(g, "translate");
  if (!zxv_is_string(s)) {
    return zx_null();
  }
  if (zxv_truth(fn)) {
    return zx_call(fn, s, zx_get(g, "translateData"));
  }
  Value domain = zx_get(g, "translationDomain"),
        catalogs = zx_get(environment(), "translations");
  if (zxv_truth(catalogs) && zxv_truth(domain)) {
    Value messages = zx_get(catalogs, domain);
    if (zxv_truth(messages)) {
      return control_get(messages, s, s);
    }
  }
  return s;
}

// Entry arrays are ZX records with the field names of Gtk*ActionEntry.
static void action_entries(Value g, Value entries, double count, int kind,
                           double selected, Value changed, Value data, Value destroy) {
  Value first = zx_null(),
        batch = zx_props("data", data, "destroy", destroy, "count", 0);
  for (int i = 0; i < count && i < zxv_length(entries); i++) {
    Value e = zx_get(entries, i), name = zx_get(e, "name");
    if (zxv_truth(api_action_group_get_action(g, name))) {
      continue;
    }
    Value label = api_action_group_translate_string(g, zx_get(e, "label")),
          tip = api_action_group_translate_string(g, zx_get(e, "tooltip")),
          stock = control_get(e, zx("stock_id"), zx_null()), cb = zx_get(e, "callback");
    Value stockItem = zxv_truth(stock) ? api_stock_lookup(stock) : zx_null();
    if (zxv_truth(stockItem) && !zxv_is_string(label)) {
      label = zx_get(stockItem, "label");
    }
    Value a = kind == 2
                  ? api_radio_action_new(name, label, tip, stock, zx_get(e, "value"))
              : kind == 1 ? api_toggle_action_new(name, label, tip, stock)
                          : api_action_new(name, label, tip, stock);
    if (kind == 2) {
      if (zxv_truth(first)) {
        api_radio_action_join_group(a, first);
      } else {
        first = a;
      }
      zx_set(a, "active", zx_bool(metric(e, zx("value")) == selected));
    } else {
      if (kind == 1) {
        zx_set(a, "active", zx_bool(zxv_truth(zx_get(e, "is_active"))));
      }
      if (zxv_truth(cb)) {
        signal_connect(a, zx("activate"), cb, data);
      }
    }
    if (zxv_truth(destroy)) {
      zx_set(a, "entryBatch", batch);
      zx_set(batch, "count", metric(batch, zx("count")) + 1);
    }
    Value accelerator = control_get(e, zx("accelerator"), zx_null());
    api_action_group_add_action_with_accel(g, a, accelerator);
    // The map is observable as soon as the entry is added, before any proxy exists.
    Value path = api_action_get_accel_path(a);
    if (zxv_is_string(accelerator)) {
      Value parsed = api_accelerator_parse(accelerator);
      if (metric(parsed, zx("key"))) {
        api_accel_map_add_entry(path, metric(parsed, zx("key")),
                                metric(parsed, zx("mods")));
      }
    } else if (zxv_truth(stockItem) && metric(stockItem, zx("keyval"))) {
      api_accel_map_add_entry(path, metric(stockItem, zx("keyval")),
                              metric(stockItem, zx("modifier")));
    }
  }
  if (zxv_truth(first) && zxv_truth(changed)) {
    signal_connect(first, zx("changed"), changed, data);
  }
  if (zxv_truth(destroy) && !metric(batch, zx("count"))) {
    zx_call(destroy, data);
  }
}

static void api_action_group_add_actions_full(Value g, Value e, double n, Value data,
                                              Value destroy) {
  action_entries(g, e, n, 0, 0, zx_null(), data, destroy);
}

static void api_action_group_add_actions(Value g, Value e, double n, Value data) {
  api_action_group_add_actions_full(g, e, n, data, zx_null());
}

static void api_action_group_add_toggle_actions_full(Value g, Value e, double n,
                                                     Value data, Value destroy) {
  action_entries(g, e, n, 1, 0, zx_null(), data, destroy);
}

static void api_action_group_add_toggle_actions(Value g, Value e, double n,
                                                Value data) {
  api_action_group_add_toggle_actions_full(g, e, n, data, zx_null());
}

static void api_action_group_add_radio_actions_full(Value g, Value e, double n,
                                                    double value, Value changed,
                                                    Value data, Value destroy) {
  action_entries(g, e, n, 2, value, changed, data, destroy);
}

static void api_action_group_add_radio_actions(Value g, Value e, double n, double value,
                                               Value changed, Value data) {
  api_action_group_add_radio_actions_full(g, e, n, value, changed, data, zx_null());
}

static void api_actionable_set_action_target(Value w, Value format, Value value) {
  api_actionable_set_action_target_value(w, zxv_truth(format) ? value : zx_null());
}

static void api_actionable_set_detailed_action_name(Value w, Value detail) {
  Value name = detail, target = zx_null();
  int n = zxv_is_string(detail) ? zxv_length(detail) : 0;
  for (int i = 0; i < n; i++) {
    if (zx_equal(zxv_units(detail, i, 2), "::")) {
      name = zxv_units(detail, 0, i);
      target = zxv_units(detail, i + 2, n - i - 2);
      break;
    }
    if (zx_equal(zxv_units(detail, i, 1), "(")) {
      if (!zx_equal(zxv_units(detail, n - 1, 1), ")")) {
        return;
      }
      name = zxv_units(detail, 0, i);
      target = zxv_units(detail, i + 1, n - i - 2);
      Value q = zxv_units(target, 0, 1);
      if (zx_equal(q, "'") || zx_equal(q, "\"")) {
        if (n - i < 4) {
          return;
        }
        target = zxv_units(target, 1, n - i - 4);
      } else if (zx_equal(target, "true") || zx_equal(target, "false")) {
        target = zx_bool(zx_equal(target, "true"));
      } else {
        target = zx(zx_number(target));
      }
      break;
    }
  }
  api_actionable_set_action_target_value(w, target);
  api_actionable_set_action_name(w, name);
}

static Value api_menu_get_attach_widget(Value m) {
  return control_get(m, zx("attachWidget"), zx_null());
}

static Value api_menu_get_for_attach_widget(Value w) {
  return member_copy(w, zx("attachedMenus"));
}

static void api_menu_attach_to_widget(Value m, Value w, Value fn) {
  if (zxv_truth(api_menu_get_attach_widget(m))) {
    return;
  }
  zx_set(m, "attachWidget", w);
  zx_set(m, "detachFunc", fn);
  zxv_splice(member_list(w, zx("attachedMenus")), 0, 0, zx_list(m));
}

static void api_menu_detach(Value m) {
  Value w = api_menu_get_attach_widget(m), fn = zx_get(m, "detachFunc");
  if (!zxv_truth(w)) {
    return;
  }
  zx_set(m, "attachWidget", zx_null());
  zx_set(m, "detachFunc", zx_null());
  if (zxv_truth(fn)) {
    zx_call(fn, w, m);
  }
  member_remove(w, zx("attachedMenus"), m);
}

static void api_menu_item_set_submenu(Value item, Value menu) {
  Value old = api_menu_item_get_submenu(item);
  if (zx_equal(old, menu)) {
    return;
  }
  if (zxv_truth(old)) {
    api_menu_detach(old);
  }
  control_set(item, zx("gtk_submenu"), menu);
  if (zxv_truth(menu)) {
    api_menu_attach_to_widget(menu, item, zx_null());
  }
}

static void api_menu_attach(Value m, Value w, double left, double right, double top,
                            double bottom) {
  if (left >= right || top >= bottom) {
    return;
  }
  if (!zxv_truth(parent(w))) {
    api_menu_shell_append(m, w);
  }
  if (zx_equal(parent(w), m)) {
    zx_set(w, "left-attach", left);
    zx_set(w, "right-attach", right);
    zx_set(w, "top-attach", top);
    zx_set(w, "bottom-attach", bottom);
    invalidate_paint(m);
  }
}

static void api_menu_item_select(Value w) {
  zx_set(w, "selected", zx_bool(1));
  emit_signal(w, zx("select"));
  invalidate_paint(w);
}

static void api_menu_item_deselect(Value w) {
  zx_set(w, "selected", zx_bool(0));
  emit_signal(w, zx("deselect"));
  invalidate_paint(w);
}

static double api_menu_item_toggle_size_request(Value w) {
  Value req = zx_props("size", 0);
  dispatch(w, zx("toggle-size-request"), 1, req, zx_null(), zx_null());
  return metric(req, zx("size"));
}

static void api_menu_item_toggle_size_allocate(Value w, double n) {
  zx_set(w, "toggleSize", n);
  dispatch(w, zx("toggle-size-allocate"), 1, zx(n), zx_null(), zx_null());
  invalidate_paint(w);
}

static void api_image_menu_item_set_accel_group(Value item, Value g) {
  zx_set(item, "gtk_accel_group", g);
  Value a = api_activatable_get_related_action(item);
  if (zxv_truth(a)) {
    api_action_set_accel_group(a, g);
    api_action_connect_accelerator(a);
  }
}

static void api_menu_tool_button_set_arrow_tooltip_text(Value w, Value text) {
  control_set(w, zx("arrowTooltipText"), text);
  zx_set(w, "arrowTooltipMarkup", zx_null());
}

static void api_menu_tool_button_set_arrow_tooltip_markup(Value w, Value markup) {
  control_set(w, zx("arrowTooltipMarkup"), markup);
  zx_set(w, "arrowTooltipText", zx_null());
}

static Value api_menu_shell_get_parent_shell(Value m) {
  return control_get(m, zx("parentShell"), zx_null());
}

static void api_menu_set_screen(Value m, Value screen) {
  api_window_set_screen(m, screen);
  api_menu_set_monitor(m, -1);
}

// GMenuModel links use nested records, with one list of items per section.
static void menu_model_items(Value m, Value model, Value prefix, int separators) {
  Value items = zxv_is_array(model) ? model : zx_get(model, "items");
  if (!zxv_is_array(items)) {
    return;
  }
  for (int i = 0; i < zxv_length(items); i++) {
    Value e = zx_get(items, i), section = zx_get(e, "section"),
          sub = zx_get(e, "submenu"), name = zx_get(e, "action"),
          label = control_get(e, zx("label"), zx(""));
    if (zxv_truth(section)) {
      int start = child_count(m);
      menu_model_items(m, section, prefix, separators);
      if (separators && child_count(m) > start && (start || zxv_truth(label))) {
        Value sep = zxv_truth(label) ? api_menu_item_new_with_label(label)
                                     : api_separator_menu_item_new();
        set_sensitive(sep, zx_bool(0));
        api_menu_shell_insert(m, sep, start);
        show(sep);
      }
      continue;
    }
    Value w = api_menu_item_new_with_mnemonic(label);
    if (zxv_truth(name)) {
      // GtkModelMenuItem binds the model privately, separate from GtkActionable.
      Value full = zxv_truth(prefix) ? zx_join(prefix, ".", name) : name;
      zx_set(w, "modelAction", full);
      zx_set(w, "modelTarget", control_get(e, zx("target"), zx_null()));
      Value action = menu_resolve_action(m, full);
      set_sensitive(w,
                    zxv_truth(action) ? api_action_is_sensitive(action) : zx_bool(0));
    }
    if (zxv_truth(sub)) {
      Value menu = api_menu_new();
      menu_model_items(menu, sub, prefix, 1);
      api_menu_item_set_submenu(w, menu);
    }
    api_menu_shell_append(m, w);
    show(w);
  }
}

static void menu_model_changed(Value model, Value position, Value removed, Value added,
                               Value m) {
  (void)position;
  (void)removed;
  (void)added;
  while (child_count(m)) {
    remove_child(m, child_at(m, 0));
  }
  menu_model_items(m, model, zx_get(m, "namespace"),
                   zxv_truth(zx_get(m, "separators")));
}

static void api_menu_shell_bind_model(Value m, Value model, Value prefix,
                                      Value separators) {
  Value old = zx_get(m, "menuModel");
  if (zxv_truth(old) && metric(m, zx("modelHandler"))) {
    disconnect_handler(old, metric(m, zx("modelHandler")));
  }
  zx_set(m, "menuModel", model);
  zx_set(m, "namespace", prefix);
  zx_set(m, "separators", separators);
  while (child_count(m)) {
    remove_child(m, child_at(m, 0));
  }
  if (zxv_truth(model)) {
    menu_model_items(m, model, prefix, zxv_truth(separators));
    if (!zxv_is_array(model)) {
      zx_set(m, "modelHandler",
             signal_connect(model, zx("items-changed"),
                            zxv_callback(menu_model_changed), m));
    }
  }
}

static Value api_menu_new_from_model(Value model) {
  Value m = api_menu_new();
  api_menu_shell_bind_model(m, model, zx_null(), zx_bool(1));
  return m;
}

static Value api_menu_bar_new_from_model(Value model) {
  Value m = api_menu_bar_new();
  api_menu_shell_bind_model(m, model, zx_null(), zx_bool(0));
  return m;
}

static void api_menu_button_set_popup(Value w, Value menu) {
  Value old = api_menu_button_get_popup(w);
  if (zxv_truth(old)) {
    api_menu_detach(old);
  }
  zx_set(w, "gtk_menu_model", zx_null());
  zx_set(w, "gtk_popup", menu);
  if (zxv_truth(menu)) {
    zx_set(w, "gtk_popover", zx_null());
    api_menu_attach_to_widget(menu, w, zx_null());
  }
  set_sensitive(w,
                zx_bool(zxv_truth(menu) || zxv_truth(api_menu_button_get_popover(w))));
}

static void api_menu_button_set_popover(Value w, Value pop) {
  if (zxv_truth(pop)) {
    api_menu_button_set_popup(w, zx_null());
  }
  zx_set(w, "gtk_menu_model", zx_null());
  zx_set(w, "gtk_popover", pop);
  set_sensitive(w, zx_bool(zxv_truth(pop) || zxv_truth(api_menu_button_get_popup(w))));
}

static void api_menu_button_set_menu_model(Value w, Value model) {
  if (!zxv_truth(model)) {
    api_menu_button_set_popup(w, zx_null());
    api_menu_button_set_popover(w, zx_null());
  } else if (zxv_truth(api_menu_button_get_use_popover(w))) {
    Value pop = api_popover_new(w);
    Value box = box_new(1, 0);
    add_child(pop, box);
    api_menu_shell_bind_model(box, model, zx_null(), zx_bool(1));
    api_menu_button_set_popover(w, pop);
  } else {
    api_menu_button_set_popup(w, api_menu_new_from_model(model));
  }
  zx_set(w, "gtk_menu_model", model);
}

static void api_menu_button_set_use_popover(Value w, Value use) {
  Value model = api_menu_button_get_menu_model(w);
  zx_set(w, "gtk_use_popover", zx_bool(zxv_truth(use)));
  if (zxv_truth(model)) {
    api_menu_button_set_menu_model(w, model);
  }
}

static void api_menu_popdown(Value m) {
  Value popup = zx_get(m, "popupState");
  if (zxv_truth(popup)) {
    Value destroy = zx_get(popup, "destroy");
    zx_set(m, "popupState", zx_null());
    zx_set(m, "parentShell", zx_null());
    if (zxv_truth(destroy)) {
      zx_call(destroy, zx_get(popup, "data"));
    }
  }
  Value selected = api_menu_shell_get_selected_item(m);
  if (zxv_truth(selected)) {
    zx_set(m, "activeItem", selected);
  }
  api_menu_shell_deselect(m);
  hide(m);
}

static double menu_gravity(double gravity, int horizontal) {
  int index = (int)gravity - 1;
  if (index < 0 || index > 8) {
    return 0;
  }
  return (horizontal ? index % 3 : index / 3) * 0.5;
}

static void api_menu_reposition(Value m) {
  Value state = zx_get(m, "popupState");
  if (!zxv_truth(state)) {
    return;
  }
  Value area = bounds(m), widget = zx_get(state, "widget"),
        anchor = zxv_truth(widget) ? bounds(widget) : zx_get(state, "rect"),
        fn = zx_get(state, "position");
  if (zxv_truth(anchor)) {
    double from = metric(state, zx("from")), to = metric(state, zx("to"));
    zx_set(area, "x",
           metric(anchor, zx("x")) +
               metric(anchor, zx("width")) * menu_gravity(from, 1) -
               metric(area, zx("width")) * menu_gravity(to, 1));
    zx_set(area, "y",
           metric(anchor, zx("y")) +
               metric(anchor, zx("height")) * menu_gravity(from, 0) -
               metric(area, zx("height")) * menu_gravity(to, 0));
  }
  if (zxv_truth(fn)) {
    Value pos = zx_call(fn, m, zx_get(state, "data"));
    if (zxv_truth(pos)) {
      zx_set(area, "x", metric(pos, zx("x")));
      zx_set(area, "y", metric(pos, zx("y")));
    }
  }
  allocate(m, area);
}

static void menu_present(Value m, Value state) {
  if (zxv_truth(zx_get(m, "popupState"))) {
    api_menu_popdown(m);
  }
  zx_set(m, "popupState", state);
  zx_set(m, "parentShell", control_get(state, zx("shell"), zx_null()));
  show(m);
  api_menu_reposition(m);
}

static void api_menu_popup_for_device(Value m, Value device, Value shell, Value item,
                                      Value fn, Value data, Value destroy,
                                      double button, double time) {
  menu_present(m, zx_props("device", device, "shell", shell, "item", item, "position",
                           fn, "data", data, "destroy", destroy, "button", button,
                           "time", time));
}

static void api_menu_popup(Value m, Value shell, Value item, Value fn, Value data,
                           double button, double time) {
  api_menu_popup_for_device(m, zx_null(), shell, item, fn, data, zx_null(), button,
                            time);
}

static void api_menu_popup_at_widget(Value m, Value w, double from, double to,
                                     Value event) {
  menu_present(m, zx_props("widget", w, "from", from, "to", to, "event", event));
}

static void api_menu_popup_at_rect(Value m, Value window, Value area, double from,
                                   double to, Value event) {
  menu_present(m, zx_props("window", window, "rect", area, "from", from, "to", to,
                           "event", event));
}

static void api_menu_popup_at_pointer(Value m, Value event) {
  Value area = zxv_truth(event)
                   ? rect(metric(event, zx("x")), metric(event, zx("y")), 1, 1)
                   : rect(0, 0, 1, 1);
  api_menu_popup_at_rect(m, zx_null(), area, 7, 1, event);
}
