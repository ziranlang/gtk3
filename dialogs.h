// Vararg button sequences become a flat [label, response, ...] array.
static void dialog_areas(Value v) {
  if (zxv_truth(zx_get(v, "contentArea"))) {
    return;
  }
  Value root = box_new(1, 0), content = box_new(1, 0), actions = box_new(0, 6);
  add_child(v, root);
  add_child(root, content);
  add_child(root, actions);
  show_all(root);
  zx_set(v, "contentArea", content);
  zx_set(v, "actionArea", actions);
}

static Value api_dialog_get_action_area(Value v) {
  dialog_areas(v);
  return zx_get(v, "actionArea");
}

static Value api_dialog_get_content_area(Value v) {
  dialog_areas(v);
  return zx_get(v, "contentArea");
}

static Value api_dialog_get_header_bar(Value v) {
  return control_get(v, zx("headerBar"), zx_null());
}

static void api_dialog_response(Value v, double id) {
  zx_set(v, "response", id);
  dispatch(v, zx("response"), 1, zx(id), zx_null(), zx_null());
}

static double api_dialog_get_response_for_widget(Value v, Value child) {
  return zx_equal(zx_get(child, "dialog"), v) ? metric(child, zx("responseId")) : -1;
}

static void dialog_clicked(Value child, Value v) {
  if (zxv_truth(is_sensitive(child))) {
    api_dialog_response(v, api_dialog_get_response_for_widget(v, child));
  }
}

static void api_dialog_add_action_widget(Value v, Value child, double response) {
  Value area = api_dialog_get_header_bar(v);
  if (!zxv_truth(area)) {
    area = api_dialog_get_action_area(v);
  }
  add_child(area, child);
  member_add(v, zx("responses"), child);
  zx_set(child, "responseId", response);
  zx_set(child, "dialog", v);
  zx_set(child, "gtk_can_default", zx_bool(1));
  signal_connect(child, zx("clicked"), zxv_callback(dialog_clicked), v);
}

static Value api_dialog_add_button(Value v, Value text, double response) {
  Value button = button_label(text);
  api_dialog_add_action_widget(v, button, response);
  show(button);
  return button;
}

static void api_dialog_add_buttons(Value v, Value buttons) {
  if (!zxv_is_array(buttons)) {
    return;
  }
  for (int i = 0; i + 1 < zxv_length(buttons); i += 2) {
    api_dialog_add_button(v, zx_get(buttons, i), zx_number(zx_get(buttons, i + 1)));
  }
}

static Value api_dialog_new_with_buttons(Value title, Value parentWindow, double flags,
                                         Value buttons) {
  Value v = api_dialog_new();
  window_title(v, title);
  zx_set(v, "gtk_transient_for", parentWindow);
  zx_set(v, "gtk_modal", zx_bool((int)flags & 1));
  zx_set(v, "gtk_destroy_with_parent", zx_bool((int)flags & 2));
  if ((int)flags & 4) {
    Value header = api_header_bar_new();
    zx_set(v, "headerBar", header);
    zx_set(v, "gtk_titlebar", header);
  }
  dialog_areas(v);
  api_dialog_add_buttons(v, buttons);
  return v;
}

static Value api_dialog_get_widget_for_response(Value v, double response) {
  Value children = member_list(v, zx("responses"));
  for (int i = 0; i < zxv_length(children); i++) {
    Value c = zx_get(children, i);
    if (api_dialog_get_response_for_widget(v, c) == response) {
      return c;
    }
  }
  return zx_null();
}

static void api_dialog_set_response_sensitive(Value v, double id, Value state) {
  Value children = member_list(v, zx("responses"));
  for (int i = 0; i < zxv_length(children); i++) {
    Value c = zx_get(children, i);
    if (api_dialog_get_response_for_widget(v, c) == id) {
      set_sensitive(c, state);
    }
  }
}

static void api_dialog_set_default_response(Value v, double id) {
  Value c = api_dialog_get_widget_for_response(v, id);
  zx_set(v, "defaultResponse", id);
  if (zxv_truth(c)) {
    api_window_set_default(top_level(v), c);
  }
}

static void api_dialog_set_alternative_button_order_from_array(Value v, double count,
                                                               Value ids) {
  if (!zxv_truth(zx_get(api_widget_get_settings(v), "gtk-alternative-button-order"))) {
    return;
  }
  for (int i = 0; i < count && i < zxv_length(ids); i++) {
    Value c = api_dialog_get_widget_for_response(v, zx_number(zx_get(ids, i)));
    if (zxv_truth(c)) {
      reorder_child(parent(c), c, i);
    }
  }
}

static Value api_info_bar_new_with_buttons(Value buttons) {
  Value v = api_info_bar_new();
  api_dialog_add_buttons(v, buttons);
  return v;
}

static Value markup_text(Value markup) {
  Value b = api_text_buffer_new(zx_null());
  api_text_buffer_insert_markup(b, api_text_buffer_get_start_iter(b), markup, -1);
  return text_of(b);
}

static void label_content(Value v, Value text, int markup, int mnemonic) {
  Value s = markup ? markup_text(text) : text;
  int key = 16777215;
  if (mnemonic) {
    Value out = zx("");
    for (int i = 0; i < zxv_length(s); i++) {
      if (zxv_char_code(s, i) == 95) {
        i++;
        if (i >= zxv_length(s)) {
          break;
        }
        if (zxv_char_code(s, i) != 95 && key == 16777215) {
          key = zxv_char_code(s, i);
          if (key >= 65 && key <= 90) {
            key += 32;
          }
        }
      }
      out = zx_join(out, zxv_units(s, i, 1));
    }
    s = out;
  }
  set_text(v, s);
  zx_set(v, "gtk_label", text);
  zx_set(v, "gtk_use_markup", zx_bool(markup));
  zx_set(v, "gtk_use_underline", zx_bool(mnemonic));
  zx_set(v, "mnemonic", key);
  invalidate_paint(v);
}

static void api_label_set_markup(Value v, Value text) {
  label_content(v, text, 1, 0);
}

static void api_label_set_text_with_mnemonic(Value v, Value text) {
  label_content(v, text, 0, 1);
}

static void api_label_set_markup_with_mnemonic(Value v, Value text) {
  label_content(v, text, 1, 1);
}

static double api_label_get_mnemonic_keyval(Value v) {
  return zx_number(control_get(v, zx("mnemonic"), zx(16777215)));
}

static Value message_label(Value v, Value key) {
  Value label = zx_get(v, key);
  if (!zxv_truth(label)) {
    label = label_new(zx(""));
    add_child(api_dialog_get_content_area(v), label);
    zx_set(v, key, label);
    show(label);
  }
  return label;
}

static void api_message_dialog_set_markup(Value v, Value markup) {
  api_label_set_markup(message_label(v, zx("primary")), markup);
}

static void api_message_dialog_format_secondary_markup(Value v, Value markup) {
  api_label_set_markup(message_label(v, zx("secondary")), markup);
}

static void api_message_dialog_format_secondary_text(Value v, Value text) {
  set_text(message_label(v, zx("secondary")), text);
}

static Value api_message_dialog_new(Value owner, double flags, double type,
                                    double buttons, Value text) {
  Value a = zx_array();
  if (buttons == 1) {
    a = zx_list("OK", -5);
  }
  if (buttons == 2) {
    a = zx_list("Close", -7);
  }
  if (buttons == 3) {
    a = zx_list("Cancel", -6);
  }
  if (buttons == 4) {
    a = zx_list("No", -9, "Yes", -8);
  }
  if (buttons == 5) {
    a = zx_list("Cancel", -6, "OK", -5);
  }
  Value v = api_dialog_new_with_buttons(zx_null(), owner, flags, a);
  zx_set(v, "gtkClass", "GtkMessageDialog");
  zx_set(v, "gtk_message_type", type);
  set_text(message_label(v, zx("primary")), text);
  return v;
}

static Value api_message_dialog_new_with_markup(Value owner, double flags, double type,
                                                double buttons, Value text) {
  Value v = api_message_dialog_new(owner, flags, type, buttons, zx(""));
  api_message_dialog_set_markup(v, text);
  return v;
}

static Value api_file_chooser_dialog_new(Value title, Value owner, double action,
                                         Value buttons) {
  Value v = api_dialog_new_with_buttons(title, owner, 0, buttons);
  zx_set(v, "gtkClass", "GtkFileChooserDialog");
  zx_set(v, "gtk_action", action);
  add_child(api_dialog_get_content_area(v), api_file_chooser_widget_new(zx(action)));
  return v;
}

static Value api_recent_chooser_dialog_new_for_manager(Value title, Value owner,
                                                       Value manager, Value buttons) {
  Value v = api_dialog_new_with_buttons(title, owner, 0, buttons);
  zx_set(v, "gtkClass", "GtkRecentChooserDialog");
  zx_set(v, "gtk_manager", manager);
  add_child(api_dialog_get_content_area(v),
            api_recent_chooser_widget_new_for_manager(manager));
  return v;
}

static Value api_recent_chooser_dialog_new(Value title, Value owner, Value buttons) {
  return api_recent_chooser_dialog_new_for_manager(
      title, owner, api_recent_manager_get_default(), buttons);
}

static Value api_app_chooser_dialog_new_for_content_type(Value owner, double flags,
                                                         Value type) {
  Value v = api_dialog_new_with_buttons(zx_null(), owner, flags,
                                        zx_list("Cancel", -6, "Select", -5)),
        w = api_app_chooser_widget_new(type);
  zx_set(v, "gtkClass", "GtkAppChooserDialog");
  zx_set(v, "gtk_content_type", type);
  zx_set(v, "chooserWidget", w);
  add_child(api_dialog_get_content_area(v), w);
  return v;
}

static Value api_app_chooser_dialog_new(Value owner, double flags, Value file) {
  Value v = api_app_chooser_dialog_new_for_content_type(
      owner, flags,
      control_get(file, zx("contentType"), zx("application/octet-stream")));
  zx_set(v, "file", file);
  return v;
}

static Value selection_child(Value v, int color) {
  Value child = zx_get(v, "selectionChild");
  if (!zxv_truth(child)) {
    child = color ? api_color_selection_new() : api_font_selection_new();
    zx_set(v, "selectionChild", child);
    add_child(api_dialog_get_content_area(v), child);
    api_dialog_add_buttons(v, zx_list("Cancel", -6, "OK", -5));
  }
  return child;
}

static Value api_statusbar_get_message_area(Value v) {
  Value area = zx_get(v, "messagesArea");
  if (!zxv_truth(area)) {
    area = box_new(0, 0);
    add_child(v, area);
    Value label = label_new(zx(""));
    add_child(area, label);
    zx_set(v, "messagesArea", area);
    zx_set(v, "messagesLabel", label);
    show_all(area);
  }
  return area;
}

static double api_statusbar_get_context_id(Value v, Value name) {
  member_add(v, zx("contexts"), name);
  return 1 + zxv_index(zx_get(v, "contexts"), name, 0);
}

static double api_statusbar_push(Value v, double context, Value text) {
  api_statusbar_get_message_area(v);
  double id = metric(v, zx("nextId")) + 1;
  zx_set(v, "nextId", id);
  zxv_append(member_list(v, zx("messages")),
             zx_props("id", id, "context", context, "text", text));
  set_text(zx_get(v, "messagesLabel"), text);
  dispatch(v, zx("text-pushed"), 2, zx(context), text, zx_null());
  return id;
}

static void status_remove(Value v, double context, double id, int all) {
  Value a = member_list(v, zx("messages"));
  int top = zxv_length(a) - 1, changed = 0;
  for (int i = top; i >= 0; i--) {
    Value m = zx_get(a, i);
    if (metric(m, zx("context")) == context && (!id || metric(m, zx("id")) == id)) {
      zxv_splice(a, i, 1, zxv_undefined());
      if (i == top) {
        changed = 1;
      }
      if (!all) {
        break;
      }
    }
  }
  if (changed || (!id && !all)) {
    api_statusbar_get_message_area(v);
    Value m = zxv_length(a) ? zx_get(a, zxv_length(a) - 1) : zx_object(),
          text = control_get(m, zx("text"), zx_null());
    set_text(zx_get(v, "messagesLabel"), zxv_truth(text) ? text : zx(""));
    dispatch(v, zx("text-popped"), 2, zx(metric(m, zx("context"))), text, zx_null());
  }
}

static void api_statusbar_remove(Value v, double context, double id) {
  status_remove(v, context, id, 0);
}

static void api_statusbar_remove_all(Value v, double context) {
  status_remove(v, context, 0, 1);
}

static void api_statusbar_pop(Value v, double context) {
  status_remove(v, context, 0, 0);
}

static void api_calendar_select_month(Value v, double month, double year) {
  if (month < 0 || month > 11 || year < 0) {
    return;
  }
  zx_set(v, "month", month);
  zx_set(v, "year", year);
  emit_signal(v, zx("month-changed"));
  invalidate_paint(v);
}

static void api_calendar_select_day(Value v, double day) {
  if (day >= 0 && day <= 31) {
    zx_set(v, "day", day);
    emit_signal(v, zx("day-selected"));
    invalidate_paint(v);
  }
}

static Value api_calendar_get_date(Value v) {
  return zx_props("year", metric(v, zx("year")), "month", metric(v, zx("month")), "day",
                  metric(v, zx("day")));
}

static Value api_calendar_get_day_is_marked(Value v, double day) {
  return zx_bool(zxv_index(member_list(v, zx("days")), zx(day), 0) >= 0);
}

static Value api_info_bar_get_action_area(Value v) {
  return api_dialog_get_action_area(v);
}

static Value api_info_bar_get_content_area(Value v) {
  return api_dialog_get_content_area(v);
}

static void api_info_bar_add_action_widget(Value v, Value w, double id) {
  api_dialog_add_action_widget(v, w, id);
}

static Value api_info_bar_add_button(Value v, Value text, double id) {
  return api_dialog_add_button(v, text, id);
}

static void api_info_bar_add_buttons(Value v, Value a) {
  api_dialog_add_buttons(v, a);
}

static void api_info_bar_response(Value v, double id) {
  api_dialog_response(v, id);
}

static void api_info_bar_set_default_response(Value v, double id) {
  api_dialog_set_default_response(v, id);
}

static void api_info_bar_set_response_sensitive(Value v, double id, Value state) {
  api_dialog_set_response_sensitive(v, id, state);
}

static Value api_message_dialog_get_message_area(Value v) {
  return api_dialog_get_content_area(v);
}

static void api_dialog_set_alternative_button_order(Value v, Value ids) {
  api_dialog_set_alternative_button_order_from_array(v, zxv_length(ids), ids);
}

static Value api_font_selection_dialog_get_font_selection(Value v) {
  return selection_child(v, 0);
}

static Value api_font_selection_dialog_get_cancel_button(Value v) {
  selection_child(v, 0);
  return api_dialog_get_widget_for_response(v, -6);
}

static Value api_font_selection_dialog_get_ok_button(Value v) {
  selection_child(v, 0);
  return api_dialog_get_widget_for_response(v, -5);
}

static Value api_color_selection_dialog_get_color_selection(Value v) {
  return selection_child(v, 1);
}

static void api_app_chooser_button_append_custom_item(Value v, Value name, Value label,
                                                      Value icon) {
  zxv_append(member_list(v, zx("custom")),
             zx_props("name", name, "label", label, "icon", icon));
}

static void api_app_chooser_button_append_separator(Value v) {
  zxv_append(member_list(v, zx("custom")), zx_props("separator", 1));
}

static void api_app_chooser_button_set_active_custom_item(Value v, Value name) {
  Value list = member_list(v, zx("custom"));
  for (int i = 0; i < zxv_length(list); i++) {
    Value c = zx_get(list, i);
    if (zx_equal(zx_get(c, "name"), name)) {
      zx_set(v, "activeCustom", c);
      set_text(v, zx_get(c, "label"));
      dispatch(v, zx("custom-item-activated"), 1, name, zx_null(), zx_null());
      return;
    }
  }
}

static void api_about_dialog_add_credit_section(Value v, Value name, Value people) {
  Value section = box_new(1, 2);
  add_child(section, label_new(name));
  for (int i = 0; i < zxv_length(people); i++) {
    add_child(section, label_new(zx_get(people, i)));
  }
  add_child(api_dialog_get_content_area(v), section);
  show_all(section);
}
