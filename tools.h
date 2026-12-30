#ifndef GTK3_TOOLS_H
#define GTK3_TOOLS_H

// GtkToolItem queries its current shell each time, including after reparenting.
static int tool_class(Value v, Value name) {
  return zxv_truth(v) && zx_equal(zx_get(v, "gtkClass"), name);
}

static Value tool_palette_for(Value shell) {
  if (tool_class(shell, zx("GtkToolItemGroup")) &&
      tool_class(parent(shell), zx("GtkToolPalette"))) {
    return parent(shell);
  }
  return zx_null();
}

static double api_tool_shell_get_icon_size(Value shell) {
  Value p = tool_palette_for(shell);
  if (zxv_truth(p)) {
    return api_tool_palette_get_icon_size(p);
  }
  return tool_class(shell, zx("GtkToolItemGroup")) ? 2
                                                   : api_toolbar_get_icon_size(shell);
}

static double api_tool_shell_get_orientation(Value shell) {
  if (tool_class(shell, zx("GtkToolItemGroup"))) {
    Value p = tool_palette_for(shell);
    return zxv_truth(p) ? zx_number(control_get(p, zx("orientation"), zx(1))) : 1;
  }
  return get_orientation(shell);
}

static double api_tool_shell_get_style(Value shell) {
  Value p = tool_palette_for(shell);
  if (zxv_truth(p)) {
    return api_tool_palette_get_style(p);
  }
  return tool_class(shell, zx("GtkToolItemGroup")) ? 0 : api_toolbar_get_style(shell);
}

static double api_toolbar_get_relief_style(Value bar) {
  return zx_number(control_get(bar, zx("buttonRelief"), zx(2)));
}

static double api_tool_shell_get_relief_style(Value shell) {
  return tool_class(shell, zx("GtkToolbar")) ? api_toolbar_get_relief_style(shell) : 2;
}

static double api_tool_shell_get_text_alignment(Value shell) {
  double style = api_tool_shell_get_style(shell);
  return tool_class(shell, zx("GtkToolItemGroup")) && (style == 1 || style == 3) ? 0
                                                                                 : 0.5;
}

static double api_tool_shell_get_text_orientation(Value shell) {
  // Both GTK shells keep labels horizontal even in vertical toolbars.
  return 0;
}

static double api_tool_shell_get_ellipsize_mode(Value shell) {
  return tool_class(shell, zx("GtkToolItemGroup"))
             ? api_tool_item_group_get_ellipsize(shell)
             : 0;
}

static Value api_tool_shell_get_text_size_group(Value shell) {
  Value p = tool_palette_for(shell);
  if (!zxv_truth(p)) {
    return zx_null();
  }
  if (!zxv_truth(zx_get(p, "toolSizeGroup"))) {
    zx_set(p, "toolSizeGroup", api_size_group_new(zx(3)));
  }
  return zx_get(p, "toolSizeGroup");
}

static double api_tool_item_get_icon_size(Value item) {
  Value s = parent(item);
  return (tool_class(s, zx("GtkToolbar")) || tool_class(s, zx("GtkToolItemGroup")))
             ? api_tool_shell_get_icon_size(s)
             : 3;
}

static double api_tool_item_get_orientation(Value item) {
  Value s = parent(item);
  return (tool_class(s, zx("GtkToolbar")) || tool_class(s, zx("GtkToolItemGroup")))
             ? api_tool_shell_get_orientation(s)
             : 0;
}

static double api_tool_item_get_toolbar_style(Value item) {
  Value s = parent(item);
  return (tool_class(s, zx("GtkToolbar")) || tool_class(s, zx("GtkToolItemGroup")))
             ? api_tool_shell_get_style(s)
             : 0;
}

static double api_tool_item_get_relief_style(Value item) {
  Value s = parent(item);
  return (tool_class(s, zx("GtkToolbar")) || tool_class(s, zx("GtkToolItemGroup")))
             ? api_tool_shell_get_relief_style(s)
             : 2;
}

static double api_tool_item_get_text_alignment(Value item) {
  Value s = parent(item);
  return (tool_class(s, zx("GtkToolbar")) || tool_class(s, zx("GtkToolItemGroup")))
             ? api_tool_shell_get_text_alignment(s)
             : 0.5;
}

static double api_tool_item_get_text_orientation(Value item) {
  Value s = parent(item);
  return (tool_class(s, zx("GtkToolbar")) || tool_class(s, zx("GtkToolItemGroup")))
             ? api_tool_shell_get_text_orientation(s)
             : 0;
}

static double api_tool_item_get_ellipsize_mode(Value item) {
  Value s = parent(item);
  return (tool_class(s, zx("GtkToolbar")) || tool_class(s, zx("GtkToolItemGroup")))
             ? api_tool_shell_get_ellipsize_mode(s)
             : 0;
}

static Value api_tool_item_get_text_size_group(Value item) {
  Value s = parent(item);
  return (tool_class(s, zx("GtkToolbar")) || tool_class(s, zx("GtkToolItemGroup")))
             ? api_tool_shell_get_text_size_group(s)
             : zx_null();
}

static void api_tool_item_set_tooltip_text(Value item, Value text) {
  Value c = bin_child(item);
  if (zxv_truth(c)) {
    api_widget_set_tooltip_text(c, text);
  }
}

static void api_tool_item_set_tooltip_markup(Value item, Value markup) {
  Value c = bin_child(item);
  if (zxv_truth(c)) {
    api_widget_set_tooltip_markup(c, markup);
  }
}

static void api_tool_item_set_proxy_menu_item(Value item, Value id, Value proxy) {
  zx_set(item, "toolProxyId", id);
  zx_set(item, "toolProxy", proxy);
  if (zxv_truth(proxy)) {
    set_sensitive(proxy, sensitive(item));
  }
}

static Value api_tool_item_get_proxy_menu_item(Value item, Value id) {
  return zx_equal(id, zx_get(item, "toolProxyId")) ? zx_get(item, "toolProxy")
                                                   : zx_null();
}

static Value api_tool_item_retrieve_proxy_menu_item(Value item) {
  emit_signal(item, zx("create-menu-proxy"));
  if (tool_class(item, zx("GtkSeparatorToolItem"))) {
    api_tool_item_set_proxy_menu_item(item, zx("gtk-separator-tool-item-menu-id"),
                                      api_separator_menu_item_new());
  } else if (tool_class(item, zx("GtkToolButton")) ||
             tool_class(item, zx("GtkMenuToolButton")) ||
             tool_class(item, zx("GtkToggleToolButton")) ||
             tool_class(item, zx("GtkRadioToolButton"))) {
    Value label = api_tool_button_get_label(item);
    if (!zxv_is_string(label)) {
      label = zx("");
    }
    int toggle = tool_class(item, zx("GtkToggleToolButton")) ||
                 tool_class(item, zx("GtkRadioToolButton"));
    Value menu = toggle ? api_check_menu_item_new_with_label(label)
                        : api_image_menu_item_new_with_label(label);
    if (toggle) {
      api_check_menu_item_set_active(menu, api_toggle_tool_button_get_active(item));
    }
    api_tool_item_set_proxy_menu_item(item,
                                      toggle ? zx("gtk-toggle-tool-button-menu-id")
                                             : zx("gtk-tool-button-menu-id"),
                                      menu);
  }
  return control_get(item, zx("toolProxy"), zx_null());
}

static void api_tool_shell_rebuild_menu(Value shell) {
  if (tool_class(shell, zx("GtkToolbar"))) {
    zx_set(shell, "overflowMenu", zx_null());
    invalidate_paint(shell);
  }
}

static void api_tool_item_rebuild_menu(Value item) {
  if (zxv_truth(parent(item))) {
    api_tool_shell_rebuild_menu(parent(item));
  }
}

static void api_tool_item_toolbar_reconfigured(Value item) {
  emit_signal(item, zx("toolbar-reconfigured"));
  invalidate_paint(item);
}

static void api_tool_palette_unset_icon_size(Value p) {
  api_tool_palette_set_icon_size(p, 2);
}

static void api_tool_palette_unset_style(Value p) {
  api_tool_palette_set_style(p, 0);
}

static Value tool_adjustment(Value p, Value key) {
  if (!zxv_truth(zx_get(p, key))) {
    zx_set(p, key, adjustment_new(0, 0, 0, 0, 0, 0));
  }
  return zx_get(p, key);
}

static Value api_tool_palette_get_hadjustment(Value p) {
  return tool_adjustment(p, zx("gtk_hadjustment"));
}

static Value api_tool_palette_get_vadjustment(Value p) {
  return tool_adjustment(p, zx("gtk_vadjustment"));
}

static double api_tool_palette_get_group_position(Value p, Value group) {
  return child_number(p, group);
}

static void api_tool_palette_set_group_position(Value p, Value group, double pos) {
  int old = child_number(p, group), n = child_count(p);
  if (pos == -1) {
    pos = n - 1;
  }
  if (old < 0 || pos < 0 || pos >= n || pos == old) {
    return;
  }
  // GTK 3.24.49 refreshes both original sort keys without exchanging them.
  zx_set(group, "palettePosition", old);
  zx_set(child_at(p, pos), "palettePosition", pos);
  for (int i = 1; i < n; i++) {
    Value g = child_at(p, i);
    int j = i;
    while (j > 0 && zx_number(control_get(child_at(p, j - 1), zx("palettePosition"),
                                          zx(j - 1))) >
                        zx_number(control_get(g, zx("palettePosition"), zx(i)))) {
      j--;
    }
    if (j != i) {
      reorder_child(p, g, j);
    }
  }
  invalidate_paint(p);
}

static Value api_tool_palette_get_expand(Value p, Value g) {
  return zx_bool(zx_equal(parent(g), p) && zxv_truth(zx_get(g, "paletteExpand")));
}

static void api_tool_palette_set_expand(Value p, Value g, Value value) {
  if (zx_equal(parent(g), p) &&
      zxv_truth(api_tool_palette_get_expand(p, g)) != zxv_truth(value)) {
    zx_set(g, "paletteExpand", zx_bool(zxv_truth(value)));
    invalidate_paint(p);
    api_widget_child_notify(g, zx("expand"));
  }
}

static Value api_tool_palette_get_exclusive(Value p, Value g) {
  return zx_bool(zx_equal(parent(g), p) && zxv_truth(zx_get(g, "paletteExclusive")));
}

static void tool_collapse_others(Value p, Value g) {
  if (zxv_truth(api_tool_item_group_get_collapsed(g))) {
    return;
  }
  for (int i = 0; i < child_count(p); i++) {
    Value other = child_at(p, i);
    if (!zx_equal(other, g)) {
      api_tool_item_group_set_collapsed(other, zx_bool(1));
    }
  }
}

static void api_tool_palette_set_exclusive(Value p, Value g, Value value) {
  if (zx_equal(parent(g), p) &&
      zxv_truth(api_tool_palette_get_exclusive(p, g)) != zxv_truth(value)) {
    zx_set(g, "paletteExclusive", zx_bool(zxv_truth(value)));
    tool_collapse_others(p, g);
    api_widget_child_notify(g, zx("exclusive"));
  }
}

static Value tool_drop_child(Value v, double x, double y) {
  if (x < 0 || y < 0 || x >= alloc_width(v) || y >= alloc_height(v)) {
    return zx_null();
  }
  for (int i = 0; i < child_count(v); i++) {
    Value c = child_at(v, i);
    if (inside(bounds(c), x, y, 0, 0)) {
      return c;
    }
  }
  return zx_null();
}

static Value api_tool_item_group_get_drop_item(Value g, double x, double y) {
  return tool_drop_child(g, x, y);
}

static Value api_tool_palette_get_drop_group(Value p, double x, double y) {
  return tool_drop_child(p, x, y);
}

static Value api_tool_palette_get_drop_item(Value p, double x, double y) {
  Value g = api_tool_palette_get_drop_group(p, x, y);
  if (!zxv_truth(g)) {
    return zx_null();
  }
  Value a = bounds(g);
  return api_tool_item_group_get_drop_item(g, x - metric(a, zx("x")),
                                           y - metric(a, zx("y")));
}

static double api_toolbar_get_drop_index(Value bar, double x, double y) {
  int vertical = get_orientation(bar),
      rtl = !vertical && api_widget_get_direction(bar) == 2;
  double cursor = vertical ? y : x, best = -1;
  int index = 0;
  for (int i = 0; i < child_count(bar); i++) {
    Value c = child_at(bar, i);
    if (!zxv_truth(visible(c)) || !zxv_truth(zx_get(c, "allocation")) ||
        !zxv_truth(vertical ? api_tool_item_get_visible_vertical(c)
                            : api_tool_item_get_visible_horizontal(c))) {
      continue;
    }
    Value a = bounds(c);
    double start = metric(a, vertical ? zx("y") : zx("x")),
           end = start + metric(a, vertical ? zx("height") : zx("width"));
    double d = (rtl ? end : start) - cursor;
    if (best < 0) {
      best = d * d;
    }
    d = (rtl ? start : end) - cursor;
    if (d * d < best) {
      best = d * d;
      index = i + 1;
    }
  }
  return index;
}

static void api_toolbar_set_drop_highlight_item(Value bar, Value item, double index) {
  Value old = zx_get(bar, "dropHighlight");
  if (zxv_truth(item) && zxv_truth(parent(item)) && !zx_equal(old, item)) {
    return;
  }
  if (zxv_truth(old)) {
    zx_set(old, "parent", zx_null());
  }
  if (zxv_truth(item)) {
    zx_set(item, "parent", bar);
  }
  zx_set(bar, "dropHighlight", item);
  zx_set(bar, "dropPosition",
         index < 0 || index > child_count(bar) ? child_count(bar) : index);
  invalidate_paint(bar);
}

static Value api_tool_palette_get_drag_target_item(void) {
  return api_target_entry_new(zx("application/x-gtk-tool-palette-item"), 1, 0);
}

static Value api_tool_palette_get_drag_target_group(void) {
  return api_target_entry_new(zx("application/x-gtk-tool-palette-group"), 1, 0);
}

// The native payload is two process-local pointers. Preserve identity inside ZX.
static void tool_supply(Value source, Value context, Value data, Value info, Value time,
                        Value child) {
  Value g = tool_class(child, zx("GtkToolItemGroup")) ? child : parent(child);
  Value p = tool_palette_for(g);
  if (zxv_truth(p)) {
    zx_set(data, "toolPalette", p);
    zx_set(data, "toolChild", child);
  }
}

static Value api_tool_palette_get_drag_item(Value p, Value data) {
  return zx_equal(zx_get(data, "toolPalette"), p) ? zx_get(data, "toolChild")
                                                  : zx_null();
}

static void tool_source(Value child, Value entry) {
  Value source = bin_child(child);
  if (!zxv_truth(source) || tool_class(child, zx("GtkToolItemGroup"))) {
    source = child;
  }
  if (zx_equal(zx_get(source, "toolDragChild"), child)) {
    return;
  }
  zx_set(source, "toolDragChild", child);
  api_drag_source_set(source, 1280, zx_list(entry), 1, 6);
  signal_connect(source, zx("drag-data-get"), zxv_callback(tool_supply), child);
}

static void api_tool_palette_set_drag_source(Value p, double targets) {
  int mask = (int)metric(p, zx("toolDrag")) | (int)targets;
  zx_set(p, "toolDrag", mask);
  for (int i = 0; i < child_count(p); i++) {
    Value g = child_at(p, i);
    if (mask & 2) {
      tool_source(g, api_tool_palette_get_drag_target_group());
    }
    if (mask & 1) {
      for (int j = 0; j < child_count(g); j++) {
        tool_source(child_at(g, j), api_tool_palette_get_drag_target_item());
      }
    }
  }
}

static void tools_changed(Value v) {
  Value p = tool_class(v, zx("GtkToolPalette")) ? v : tool_palette_for(v);
  if (!zxv_truth(p)) {
    return;
  }
  if (!zx_equal(v, p) && zxv_truth(api_tool_palette_get_exclusive(p, v))) {
    tool_collapse_others(p, v);
  }
  if (metric(p, zx("toolDrag"))) {
    api_tool_palette_set_drag_source(p, 0);
  }
}

static void api_tool_palette_add_drag_dest(Value p, Value dest, double flags,
                                           double targets, double actions) {
  api_tool_palette_set_drag_source(p, targets);
  Value a = zx_array();
  if ((int)targets & 1) {
    zxv_append(a, api_tool_palette_get_drag_target_item());
  }
  if ((int)targets & 2) {
    zxv_append(a, api_tool_palette_get_drag_target_group());
  }
  api_drag_dest_set(dest, flags, a, zxv_length(a), actions);
}
#endif
