// GTK 3.24.49 (LGPL-2.1+) uses GMarkup, which requires GLib. Parse the GTK
// subset here for portable ZX, sharing controls, signals and action groups.
#include <string.h>
#include <stdlib.h>
#include <stdio.h>

static Value bx_node(Value tag) {
  return zx_props("tag", tag, "attrs", zx_object(), "nodes", zx_array(), "text", "");
}

static Value bx_attr(Value n, Value key) {
  return control_get(zx_get(n, "attrs"), zx_join("@", key), zx_null());
}

static Value bx_part(char *s, int a, int b) {
  char end = s[b];
  s[b] = 0;
  Value result = zxv_string(s + a);
  s[b] = end;
  return result;
}

static int bx_space(int c) {
  return c == ' ' || c == '\t' || c == '\n' || c == '\r';
}

static int bx_name(int c) {
  return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') ||
         c == '_' || c == '-' || c == ':' || c == '.';
}

// Decode in place only within the consumed token. Never expand external entities.
static Value bx_decode(char *s, int a, int b) {
  int j = a;
  for (int i = a; i < b; i++) {
    if (s[i] != '&') {
      s[j++] = s[i];
      continue;
    }
    int k = ++i;
    while (i < b && s[i] != ';') {
      i++;
    }
    if (i == b) {
      return zx_null();
    }
    Value e = bx_part(s, k, i);
    int u = 0;
    if (zx_equal(e, "amp")) {
      u = '&';
    } else if (zx_equal(e, "lt")) {
      u = '<';
    } else if (zx_equal(e, "gt")) {
      u = '>';
    } else if (zx_equal(e, "quot")) {
      u = '"';
    } else if (zx_equal(e, "apos")) {
      u = '\'';
    } else if (s[k] == '#') {
      k++;
      int base = s[k] == 'x' ? 16 : 10;
      if (base == 16) {
        k++;
      }
      for (; k < i; k++) {
        int c = s[k], d = c >= '0' && c <= '9'   ? c - '0'
                          : c >= 'a' && c <= 'f' ? c - 'a' + 10
                          : c >= 'A' && c <= 'F' ? c - 'A' + 10
                                                 : 16;
        if (d >= base) {
          return zx_null();
        }
        u = u * base + d;
        if (u > 1114111) {
          return zx_null();
        }
      }
    }
    if (!u || (u >= 55296 && u <= 57343)) {
      return zx_null();
    }
    if (u < 128) {
      s[j++] = u;
    } else {
      if (u >= 65536) {
        s[j++] = 240 + (u >> 18);
        s[j++] = 128 + ((u >> 12) & 63);
      } else if (u >= 2048) {
        s[j++] = 224 + (u >> 12);
      }
      if (u >= 2048) {
        s[j++] = 128 + ((u >> 6) & 63);
      } else {
        s[j++] = 192 + (u >> 6);
      }
      s[j++] = 128 + (u & 63);
    }
  }
  return bx_part(s, a, j);
}

static Value bx_parse(char *s) {
  Value doc = bx_node(zx("")), stack = zx_list(doc), node = doc;
  int depth = 0, i = 0;
  while (s[i]) {
    if (s[i] != '<') {
      int start = i;
      while (s[i] && s[i] != '<') {
        if (!depth && !bx_space(s[i])) {
          return zx_null();
        }
        i++;
      }
      Value t = bx_decode(s, start, i);
      if (!zxv_is_string(t)) {
        return zx_null();
      }
      zx_set(node, "text", zx_join(zx_get(node, "text"), t));
      continue;
    }
    i++;
    int comment = !strncmp(s + i, "!--", 3), data = !strncmp(s + i, "![CDATA[", 8);
    if (comment || data || s[i] == '?') {
      i += comment ? 3 : data ? 8 : 1;
      int start = i;
      while (s[i] && (comment ? strncmp(s + i, "-->", 3)
                      : data  ? strncmp(s + i, "]]>", 3)
                              : strncmp(s + i, "?>", 2))) {
        i++;
      }
      if (!s[i]) {
        return zx_null();
      }
      if (data) {
        zx_set(node, "text", zx_join(zx_get(node, "text"), bx_part(s, start, i)));
      }
      i += comment || data ? 3 : 2;
      continue;
    }
    int closing = s[i] == '/';
    if (closing) {
      i++;
    }
    int start = i;
    while (bx_name(s[i])) {
      i++;
    }
    if (start == i) {
      return zx_null();
    }
    Value tag = bx_part(s, start, i);
    if (closing) {
      while (bx_space(s[i])) {
        i++;
      }
      if (!depth || s[i++] != '>' || !zx_equal(tag, zx_get(node, "tag"))) {
        return zx_null();
      }
      node = zx_get(stack, --depth);
      continue;
    }
    Value child = bx_node(tag), attrs = zx_get(child, "attrs");
    zxv_append(zx_get(node, "nodes"), child);
    while (1) {
      while (bx_space(s[i])) {
        i++;
      }
      if (s[i] == '>' || s[i] == '/') {
        break;
      }
      start = i;
      while (bx_name(s[i])) {
        i++;
      }
      if (i == start) {
        return zx_null();
      }
      Value name = zx_join("@", bx_part(s, start, i));
      while (bx_space(s[i])) {
        i++;
      }
      if (s[i++] != '=') {
        return zx_null();
      }
      while (bx_space(s[i])) {
        i++;
      }
      int q = s[i++];
      if (q != '"' && q != '\'') {
        return zx_null();
      }
      start = i;
      while (s[i] && s[i] != q && s[i] != '<') {
        i++;
      }
      if (s[i] != q) {
        return zx_null();
      }
      Value t = bx_decode(s, start, i++);
      if (!zxv_is_string(t) || zxv_is_string(zx_get(attrs, name))) {
        return zx_null();
      }
      zx_set(attrs, name, t);
    }
    if (s[i] == '/') {
      i++;
    } else {
      if (depth >= 128) {
        return zx_null();
      }
      node = child;
      zx_set(stack, ++depth, node);
    }
    if (s[i++] != '>') {
      return zx_null();
    }
  }
  return depth ? zx_null() : zx_get(doc, "nodes");
}

static Value bx_xml(Value source, double length) {
  if (!zxv_is_string(source)) {
    return zx_null();
  }
  char *s = zxv_utf8(source);
  if (!s) {
    return zx_null();
  }
  if (length >= 0 && length < strlen(s)) {
    s[(int)length] = 0;
  }
  Value nodes = bx_parse(s);
  free(s);
  return nodes;
}

static Value api_builder_new(void) {
  return zx_props("gtkClass", "GtkBuilder", "objects", zx_object(), "symbols",
                  zx_object(), "signals", zx_array(), "domain", zx_null());
}

static Value api_builder_get_object(Value b, Value name) {
  return control_get(zx_get(b, "objects"), zx_join("@", name), zx_null());
}

static Value api_builder_get_objects(Value b) {
  Value keys = zxv_property_keys(zx_get(b, "objects")), list = zx_array();
  for (int i = 0; i < zxv_length(keys); i++) {
    zxv_append(list, zx_get(zx_get(b, "objects"), zx_get(keys, i)));
  }
  return list;
}

static void api_builder_expose_object(Value b, Value name, Value obj) {
  if (!zxv_truth(api_builder_get_object(b, name))) {
    zx_set(zx_get(b, "objects"), zx_join("@", name), obj);
    api_buildable_set_name(obj, name);
  }
}

static Value api_builder_get_translation_domain(Value b) {
  return zx_get(b, "domain");
}

static void api_builder_set_translation_domain(Value b, Value domain) {
  zx_set(b, "domain", domain);
}

static void api_builder_add_callback_symbol(Value b, Value name, Value cb) {
  zx_set(zx_get(b, "symbols"), zx_join("@", name), cb);
}

static Value api_builder_lookup_callback_symbol(Value b, Value name) {
  return control_get(zx_get(b, "symbols"), zx_join("@", name), zx_null());
}

static int bx_true(Value t) {
  return zx_equal(t, "yes") || zx_equal(t, "true") || zx_equal(t, "1") ||
         zx_equal(t, "True") || zx_equal(t, "TRUE") || zx_equal(t, "YES") ||
         zx_equal(t, "y") || zx_equal(t, "t");
}

static void api_builder_connect_signals_full(Value b, Value func, Value data) {
  Value list = zx_get(b, "signals");
  zx_set(b, "signals", zx_array());
  for (int i = 0; i < zxv_length(list); i++) {
    Value n = zx_get(list, i), obj = zx_get(n, "owner"),
          signal = bx_attr(n, zx("name")), key = bx_attr(n, zx("handler")),
          target = bx_attr(n, zx("object")), swap = bx_attr(n, zx("swapped"));
    int after = bx_true(bx_attr(n, zx("after")));
    Value other = zxv_truth(target) ? api_builder_get_object(b, target) : zx_null();
    if (zxv_truth(func)) {
      zx_call(func, b, obj, signal, key, other,
              after + 2 * (zxv_truth(swap) ? bx_true(swap) : zxv_truth(target)), data);
    } else {
      connect_handler(obj, signal, api_builder_lookup_callback_symbol(b, key),
                      zxv_truth(other) ? other : data, after);
    }
  }
}

static void api_builder_connect_signals(Value b, Value data) {
  api_builder_connect_signals_full(b, zx_null(), data);
}

static Value bx_create(Value cls, int check) {
  if (zx_equal(cls, "GtkAboutDialog")) {
    return check ? cls : api_about_dialog_new();
  }
  if (zx_equal(cls, "GtkAction")) {
    return check ? cls : api_action_new(zx_null(), zx_null(), zx_null(), zx_null());
  }
  if (zx_equal(cls, "GtkActionBar")) {
    return check ? cls : api_action_bar_new();
  }
  if (zx_equal(cls, "GtkActionGroup")) {
    return check ? cls : api_action_group_new(zx_null());
  }
  if (zx_equal(cls, "GtkAdjustment")) {
    return check ? cls : adjustment_new(0, 0, 0, 0, 0, 0);
  }
  if (zx_equal(cls, "GtkAssistant")) {
    return check ? cls : api_assistant_new();
  }
  if (zx_equal(cls, "GtkBorder")) {
    return check ? cls : api_border_new();
  }
  if (zx_equal(cls, "GtkBox")) {
    return check ? cls : box_new(0, 0);
  }
  if (zx_equal(cls, "GtkButton")) {
    return check ? cls : button_new();
  }
  if (zx_equal(cls, "GtkButtonBox")) {
    return check ? cls : api_button_box_new(zx_null());
  }
  if (zx_equal(cls, "GtkCalendar")) {
    return check ? cls : api_calendar_new();
  }
  if (zx_equal(cls, "GtkCellAreaBox")) {
    return check ? cls : api_cell_area_box_new();
  }
  if (zx_equal(cls, "GtkCellRendererAccel")) {
    return check ? cls : api_cell_renderer_accel_new();
  }
  if (zx_equal(cls, "GtkCellRendererCombo")) {
    return check ? cls : api_cell_renderer_combo_new();
  }
  if (zx_equal(cls, "GtkCellRendererPixbuf")) {
    return check ? cls : image_cell();
  }
  if (zx_equal(cls, "GtkCellRendererProgress")) {
    return check ? cls : api_cell_renderer_progress_new();
  }
  if (zx_equal(cls, "GtkCellRendererSpin")) {
    return check ? cls : api_cell_renderer_spin_new();
  }
  if (zx_equal(cls, "GtkCellRendererSpinner")) {
    return check ? cls : api_cell_renderer_spinner_new();
  }
  if (zx_equal(cls, "GtkCellRendererText")) {
    return check ? cls : text_cell();
  }
  if (zx_equal(cls, "GtkCellRendererToggle")) {
    return check ? cls : toggle_cell();
  }
  if (zx_equal(cls, "GtkCellView")) {
    return check ? cls : api_cell_view_new();
  }
  if (zx_equal(cls, "GtkCheckButton")) {
    return check ? cls : api_check_button_new();
  }
  if (zx_equal(cls, "GtkCheckMenuItem")) {
    return check ? cls : api_check_menu_item_new();
  }
  if (zx_equal(cls, "GtkColorButton")) {
    return check ? cls : api_color_button_new();
  }
  if (zx_equal(cls, "GtkColorChooserWidget")) {
    return check ? cls : api_color_chooser_widget_new();
  }
  if (zx_equal(cls, "GtkColorSelection")) {
    return check ? cls : api_color_selection_new();
  }
  if (zx_equal(cls, "GtkComboBox")) {
    return check ? cls : api_combo_box_new();
  }
  if (zx_equal(cls, "GtkComboBoxText")) {
    return check ? cls : api_combo_box_text_new();
  }
  if (zx_equal(cls, "GtkDialog")) {
    return check ? cls : api_dialog_new();
  }
  if (zx_equal(cls, "GtkDrawingArea")) {
    return check ? cls : drawing_area();
  }
  if (zx_equal(cls, "GtkEntry")) {
    return check ? cls : entry_new();
  }
  if (zx_equal(cls, "GtkEntryCompletion")) {
    return check ? cls : api_entry_completion_new();
  }
  if (zx_equal(cls, "GtkEventBox")) {
    return check ? cls : api_event_box_new();
  }
  if (zx_equal(cls, "GtkFileFilter")) {
    return check ? cls : api_file_filter_new();
  }
  if (zx_equal(cls, "GtkFixed")) {
    return check ? cls : api_fixed_new();
  }
  if (zx_equal(cls, "GtkFlowBox")) {
    return check ? cls : api_flow_box_new();
  }
  if (zx_equal(cls, "GtkFlowBoxChild")) {
    return check ? cls : api_flow_box_child_new();
  }
  if (zx_equal(cls, "GtkFontButton")) {
    return check ? cls : api_font_button_new();
  }
  if (zx_equal(cls, "GtkFontChooserWidget")) {
    return check ? cls : api_font_chooser_widget_new();
  }
  if (zx_equal(cls, "GtkFontSelection")) {
    return check ? cls : api_font_selection_new();
  }
  if (zx_equal(cls, "GtkGrid")) {
    return check ? cls : api_grid_new();
  }
  if (zx_equal(cls, "GtkHButtonBox")) {
    return check ? cls : api_hbutton_box_new();
  }
  if (zx_equal(cls, "GtkHPaned")) {
    return check ? cls : api_hpaned_new();
  }
  if (zx_equal(cls, "GtkHSeparator")) {
    return check ? cls : api_hseparator_new();
  }
  if (zx_equal(cls, "GtkHandleBox")) {
    return check ? cls : api_handle_box_new();
  }
  if (zx_equal(cls, "GtkHeaderBar")) {
    return check ? cls : api_header_bar_new();
  }
  if (zx_equal(cls, "GtkIconView")) {
    return check ? cls : icon_new();
  }
  if (zx_equal(cls, "GtkImage")) {
    return check ? cls : api_image_new();
  }
  if (zx_equal(cls, "GtkImageMenuItem")) {
    return check ? cls : api_image_menu_item_new();
  }
  if (zx_equal(cls, "GtkInfoBar")) {
    return check ? cls : api_info_bar_new();
  }
  if (zx_equal(cls, "GtkLabel")) {
    return check ? cls : label_new(zx(""));
  }
  if (zx_equal(cls, "GtkLevelBar")) {
    return check ? cls : api_level_bar_new();
  }
  if (zx_equal(cls, "GtkListBox")) {
    return check ? cls : api_list_box_new();
  }
  if (zx_equal(cls, "GtkListBoxRow")) {
    return check ? cls : api_list_box_row_new();
  }
  if (zx_equal(cls, "GtkMenu")) {
    return check ? cls : api_menu_new();
  }
  if (zx_equal(cls, "GtkMenuBar")) {
    return check ? cls : api_menu_bar_new();
  }
  if (zx_equal(cls, "GtkMenuButton")) {
    return check ? cls : api_menu_button_new();
  }
  if (zx_equal(cls, "GtkMenuItem")) {
    return check ? cls : api_menu_item_new();
  }
  if (zx_equal(cls, "GtkNotebook")) {
    return check ? cls : api_notebook_new();
  }
  if (zx_equal(cls, "GtkOffscreenWindow")) {
    return check ? cls : api_offscreen_window_new();
  }
  if (zx_equal(cls, "GtkOverlay")) {
    return check ? cls : api_overlay_new();
  }
  if (zx_equal(cls, "GtkPaned")) {
    return check ? cls : api_paned_new(zx_null());
  }
  if (zx_equal(cls, "GtkPlacesSidebar")) {
    return check ? cls : api_places_sidebar_new();
  }
  if (zx_equal(cls, "GtkPopoverMenu")) {
    return check ? cls : api_popover_menu_new();
  }
  if (zx_equal(cls, "GtkPrintOperation")) {
    return check ? cls : api_print_operation_new();
  }
  if (zx_equal(cls, "GtkProgressBar")) {
    return check ? cls : api_progress_bar_new();
  }
  if (zx_equal(cls, "GtkRadioButton")) {
    return check ? cls : api_radio_button_new(zx_null());
  }
  if (zx_equal(cls, "GtkRadioMenuItem")) {
    return check ? cls : api_radio_menu_item_new(zx_null());
  }
  if (zx_equal(cls, "GtkRecentChooserMenu")) {
    return check ? cls : api_recent_chooser_menu_new();
  }
  if (zx_equal(cls, "GtkRecentChooserWidget")) {
    return check ? cls : api_recent_chooser_widget_new();
  }
  if (zx_equal(cls, "GtkRecentFilter")) {
    return check ? cls : api_recent_filter_new();
  }
  if (zx_equal(cls, "GtkRequisition")) {
    return check ? cls : api_requisition_new();
  }
  if (zx_equal(cls, "GtkRevealer")) {
    return check ? cls : api_revealer_new();
  }
  if (zx_equal(cls, "GtkScale")) {
    return check ? cls : api_scale_new(zx_null(), zx_null());
  }
  if (zx_equal(cls, "GtkScrollbar")) {
    return check ? cls : api_scrollbar_new(zx_null(), zx_null());
  }
  if (zx_equal(cls, "GtkScrolledWindow")) {
    return check ? cls : api_scrolled_window_new(zx_null(), zx_null());
  }
  if (zx_equal(cls, "GtkSearchBar")) {
    return check ? cls : api_search_bar_new();
  }
  if (zx_equal(cls, "GtkSearchEntry")) {
    return check ? cls : api_search_entry_new();
  }
  if (zx_equal(cls, "GtkSeparator")) {
    return check ? cls : api_separator_new(zx_null());
  }
  if (zx_equal(cls, "GtkSeparatorMenuItem")) {
    return check ? cls : api_separator_menu_item_new();
  }
  if (zx_equal(cls, "GtkSeparatorToolItem")) {
    return check ? cls : api_separator_tool_item_new();
  }
  if (zx_equal(cls, "GtkSpinButton")) {
    return check ? cls : api_spin_button_new(zx_null(), zx_null(), zx_null());
  }
  if (zx_equal(cls, "GtkSpinner")) {
    return check ? cls : api_spinner_new();
  }
  if (zx_equal(cls, "GtkStack")) {
    return check ? cls : api_stack_new();
  }
  if (zx_equal(cls, "GtkStackSidebar")) {
    return check ? cls : api_stack_sidebar_new();
  }
  if (zx_equal(cls, "GtkStackSwitcher")) {
    return check ? cls : api_stack_switcher_new();
  }
  if (zx_equal(cls, "GtkStatusIcon")) {
    return check ? cls : api_status_icon_new();
  }
  if (zx_equal(cls, "GtkStatusbar")) {
    return check ? cls : api_statusbar_new();
  }
  if (zx_equal(cls, "GtkStyleContext")) {
    return check ? cls : api_style_context_new();
  }
  if (zx_equal(cls, "GtkSwitch")) {
    return check ? cls : api_switch_new();
  }
  if (zx_equal(cls, "GtkTextTagTable")) {
    return check ? cls : api_text_tag_table_new();
  }
  if (zx_equal(cls, "GtkTextView")) {
    return check ? cls : api_text_view_new();
  }
  if (zx_equal(cls, "GtkToggleButton")) {
    return check ? cls : toggle_new();
  }
  if (zx_equal(cls, "GtkToggleToolButton")) {
    return check ? cls : api_toggle_tool_button_new();
  }
  if (zx_equal(cls, "GtkToolButton")) {
    return check ? cls : api_tool_button_new(zx_null(), zx_null());
  }
  if (zx_equal(cls, "GtkToolItem")) {
    return check ? cls : api_tool_item_new();
  }
  if (zx_equal(cls, "GtkToolPalette")) {
    return check ? cls : api_tool_palette_new();
  }
  if (zx_equal(cls, "GtkToolbar")) {
    return check ? cls : api_toolbar_new();
  }
  if (zx_equal(cls, "GtkTreeView")) {
    return check ? cls : tree_new();
  }
  if (zx_equal(cls, "GtkTreeViewColumn")) {
    return check ? cls : column_new();
  }
  if (zx_equal(cls, "GtkVButtonBox")) {
    return check ? cls : api_vbutton_box_new();
  }
  if (zx_equal(cls, "GtkVPaned")) {
    return check ? cls : api_vpaned_new();
  }
  if (zx_equal(cls, "GtkVSeparator")) {
    return check ? cls : api_vseparator_new();
  }
  if (zx_equal(cls, "GtkVolumeButton")) {
    return check ? cls : api_volume_button_new();
  }
  if (zx_equal(cls, "GtkWindow")) {
    return check ? cls : window_new(0);
  }
  if (zx_equal(cls, "GtkWindowGroup")) {
    return check ? cls : api_window_group_new();
  }
  return zx_null();
}

static Value api_builder_get_type_from_name(Value b, Value cls) {
  (void)b;
  if (zx_equal(cls, "GtkUIManager") || zx_equal(cls, "GtkListStore") ||
      zx_equal(cls, "GtkTreeStore") || zx_equal(cls, "GtkBuilder")) {
    return cls;
  }
  return bx_create(cls, 1);
}

static Value bx_key(Value name) {
  char *s = zxv_utf8(name);
  for (int i = 0; s[i]; i++) {
    if (s[i] == '-') {
      s[i] = '_';
    }
  }
  Value k = zxv_string(s);
  free(s);
  return k;
}

static int bx_in(Value key, Value set) {
  Value token = zx_join(" ", key, " ");
  char *s = zxv_utf8(set), *k = zxv_utf8(token);
  int match = strstr(s, k) != NULL;
  free(s);
  free(k);
  return match;
}

static Value bx_value(Value b, Value k, Value t) {
  if (bx_in(k, zx(" visible sensitive homogeneous active hexpand vexpand expand fill "
                  "editable can_focus has_focus use_underline use_markup wrap "
                  "resizable modal decorated no_show_all inverted draw_value show_tabs "
                  "show_border scrollable accepts_tab selectable has_tooltip "
                  "row_homogeneous column_homogeneous "))) {
    return zx_bool(bx_true(t));
  }
  if (bx_in(k, zx(" spacing width_request height_request default_width default_height "
                  "border_width margin margin_top margin_bottom margin_left "
                  "margin_right margin_start margin_end padding left_attach top_attach "
                  "width height position value lower upper step_increment "
                  "page_increment page_size digits fraction opacity xalign yalign "
                  "row_spacing column_spacing max_length width_chars "))) {
    return zx(zx_number(t));
  }
  if (bx_in(k, zx(" adjustment hadjustment vadjustment model buffer image "
                  "mnemonic_widget transient_for group submenu relative_to "))) {
    return api_builder_get_object(b, t);
  }
  if (zx_equal(k, "orientation")) {
    return zx(zx_equal(t, "vertical") || zx_equal(t, "GTK_ORIENTATION_VERTICAL") ||
              zx_equal(t, "1"));
  }
  if (zx_equal(k, "pack_type")) {
    return zx(zx_equal(t, "end") || zx_equal(t, "1"));
  }
  if (zx_equal(k, "halign") || zx_equal(k, "valign")) {
    return zx(zx_equal(t, "start")      ? 1
              : zx_equal(t, "end")      ? 2
              : zx_equal(t, "center")   ? 3
              : zx_equal(t, "baseline") ? 4
                                        : 0);
  }
  return t;
}

static void api_buildable_set_buildable_property(Value v, Value b, Value name,
                                                 Value x) {
  (void)b;
  Value k = bx_key(name), cls = zx_get(v, "gtkClass");
  if (zx_equal(k, "mnemonic_widget")) {
    set_mnemonic_widget(v, x);
  } else if (zx_equal(k, "model") &&
             (zx_equal(cls, "GtkTreeView") || zx_equal(cls, "GtkIconView"))) {
    bind_model(v, x);
  } else if (zx_equal(k, "text")) {
    set_text(v, x);
  } else if (zx_equal(k, "name") && !zx_equal(cls, "GtkAction") &&
             !zx_equal(cls, "GtkActionGroup")) {
    zx_set(v, "widget_name", x);
  } else if (zx_equal(k, "title") && zxv_truth(zx_get(v, "window"))) {
    window_title(v, x);
  } else if (zx_equal(k, "hexpand")) {
    set_hexpand(v, x);
  } else if (zx_equal(k, "vexpand")) {
    set_vexpand(v, x);
  } else if (zx_equal(k, "margin")) {
    set_margin_top(v, zx_number(x));
    set_margin_bottom(v, zx_number(x));
    set_margin_start(v, zx_number(x));
    set_margin_end(v, zx_number(x));
  } else if (zx_equal(k, "margin_top")) {
    set_margin_top(v, zx_number(x));
  } else if (zx_equal(k, "margin_bottom")) {
    set_margin_bottom(v, zx_number(x));
  } else if (zx_equal(k, "margin_start") || zx_equal(k, "margin_left")) {
    set_margin_start(v, zx_number(x));
  } else if (zx_equal(k, "margin_end") || zx_equal(k, "margin_right")) {
    set_margin_end(v, zx_number(x));
  } else if (zx_equal(k, "width_request")) {
    zx_set(v, "width", x);
  } else if (zx_equal(k, "height_request")) {
    zx_set(v, "height", x);
  } else if (zx_equal(k, "default_width")) {
    zx_set(v, "defaultWidth", x);
  } else if (zx_equal(k, "default_height")) {
    zx_set(v, "defaultHeight", x);
  } else if (zx_equal(k, "border_width")) {
    set_border(v, zx_number(x));
  } else if (zx_equal(k, "no_show_all")) {
    zx_set(v, "noShow", x);
  } else if (zx_equal(cls, "GtkAdjustment") ||
             bx_in(k, zx(" visible sensitive spacing homogeneous orientation active "
                         "model opacity halign valign "))) {
    control_set(v, k, x);
  } else {
    control_set(v, zx_join("gtk_", k), x);
  }
}

static Value api_dialog_get_content_area(Value v);
static Value api_dialog_get_action_area(Value v);

static Value api_buildable_get_internal_child(Value v, Value b, Value name) {
  (void)b;
  if (zx_equal(name, "accessible")) {
    return accessible(v);
  }
  if (zx_equal(zx_get(v, "gtkClass"), "GtkDialog") &&
      (zx_equal(name, "vbox") || zx_equal(name, "action_area"))) {
    return zx_equal(name, "vbox") ? api_dialog_get_content_area(v)
                                  : api_dialog_get_action_area(v);
  }
  return zx_null();
}

static void api_buildable_add_child(Value v, Value b, Value child, Value type) {
  (void)b;
  Value cls = zx_get(v, "gtkClass");
  if (zx_equal(cls, "GtkActionGroup")) {
    api_action_group_add_action(v, child);
  } else if (zx_equal(cls, "GtkNotebook")) {
    api_notebook_append_page(v, child, zx_null());
  } else if (zx_equal(type, "submenu")) {
    api_menu_item_set_submenu(v, child);
  } else if (zx_equal(type, "titlebar")) {
    api_window_set_titlebar(v, child);
  } else {
    add_child(v, child);
  }
}

static Value bx_child(Value n, Value tag) {
  Value a = zx_get(n, "nodes");
  for (int i = 0; i < zxv_length(a); i++) {
    Value c = zx_get(a, i);
    if (zx_equal(zx_get(c, "tag"), tag)) {
      return c;
    }
  }
  return zx_null();
}

static Value bx_props(Value b, Value n, Value obj) {
  Value a = zx_get(n, "nodes"), props = zx_object();
  for (int i = 0; i < zxv_length(a); i++) {
    Value c = zx_get(a, i);
    if (!zx_equal(zx_get(c, "tag"), "property")) {
      continue;
    }
    Value key = bx_key(bx_attr(c, zx("name"))), x = bx_value(b, key, zx_get(c, "text"));
    zx_set(props, key, x);
    if (zxv_truth(obj)) {
      api_buildable_set_buildable_property(obj, b, key, x);
    }
  }
  return props;
}

static void bx_pack(Value b, Value obj, Value c, Value child) {
  Value p = bx_child(c, zx("packing")),
        props = zxv_truth(p) ? bx_props(b, p, zx_null()) : zx_object();
  if (zx_equal(zx_get(obj, "gtkClass"), "GtkGrid")) {
    api_grid_attach(
        obj, child, metric(props, zx("left_attach")), metric(props, zx("top_attach")),
        larger(1, metric(props, zx("width"))), larger(1, metric(props, zx("height"))));
  } else {
    api_buildable_add_child(obj, b, child, bx_attr(c, zx("type")));
  }
  if (zxv_truth(p) && zxv_truth(zx_get(obj, "box"))) {
    set_packing(obj, child, zx_get(props, "expand"),
                control_get(props, zx("fill"), zx_bool(1)),
                metric(props, zx("padding")), metric(props, zx("pack_type")));
    if (zxv_is_number(zx_get(props, "position"))) {
      reorder_child(obj, child, metric(props, zx("position")));
    }
  }
}

static Value bx_file(Value path) {
  char *s = zxv_utf8(path);
  FILE *f = fopen(s, "r");
  free(s);
  if (!f) {
    return zx_null();
  }
  int cap = 4096, n = 0;
  char *buf = malloc(cap);
  while (buf) {
    int c = fgetc(f);
    if (c == EOF) {
      break;
    }
    if (n + 1 == cap) {
      char *p = cap < 1073741824 ? realloc(buf, cap * 2) : NULL;
      if (!p) {
        free(buf);
        buf = NULL;
        break;
      }
      buf = p;
      cap *= 2;
    }
    buf[n++] = c;
  }
  fclose(f);
  if (!buf) {
    return zx_null();
  }
  buf[n] = 0;
  Value result = zxv_string(buf);
  free(buf);
  return result;
}

static Value api_ui_manager_new(void) {
  return zx_props("gtkClass", "GtkUIManager", "root", bx_node(zx("ui")), "groups",
                  zx_array(), "accel", api_accel_group_new(), "merge", 1, "tearoffs",
                  zx_bool(0));
}

static double api_ui_manager_new_merge_id(Value u) {
  double id = metric(u, zx("merge")) + 1;
  zx_set(u, "merge", id);
  return id;
}

static Value api_ui_manager_get_action_groups(Value u) {
  return zx_get(u, "groups");
}

static Value api_ui_manager_get_accel_group(Value u) {
  return zx_get(u, "accel");
}

static Value api_ui_manager_get_add_tearoffs(Value u) {
  return zx_get(u, "tearoffs");
}

static void api_ui_manager_set_add_tearoffs(Value u, Value on) {
  zx_set(u, "tearoffs", zx_bool(zxv_truth(on)));
  zx_set(u, "dirty", 1);
}

static void api_ui_manager_insert_action_group(Value u, Value g, double pos) {
  Value groups = zx_get(u, "groups");
  if (zxv_index(groups, g, 0) >= 0) {
    return;
  }
  if (pos < 0 || pos > zxv_length(groups)) {
    pos = zxv_length(groups);
  }
  zxv_splice(groups, pos, 0, zx_list(g));
  zx_set(u, "dirty", 1);
}

static void api_ui_manager_remove_action_group(Value u, Value g) {
  member_remove(u, zx("groups"), g);
  zx_set(u, "dirty", 1);
}

static Value bx_action(Value u, Value key) {
  Value groups = zx_get(u, "groups");
  for (int i = 0; i < zxv_length(groups); i++) {
    Value a = api_action_group_get_action(zx_get(groups, i), key);
    if (zxv_truth(a)) {
      return a;
    }
  }
  return zx_null();
}

static Value bx_tag(int kind) {
  return zx_get(zx_list("menubar", "menu", "toolbar", "placeholder", "popup",
                        "menuitem", "toolitem", "separator", "accelerator"),
                kind);
}

static int bx_kind(Value tag) {
  for (int i = 0; i < 9; i++) {
    if (zx_equal(tag, bx_tag(i))) {
      return 1 << i;
    }
  }
  return 0;
}

static Value bx_named(Value parentNode, Value name) {
  Value list = zx_get(parentNode, "nodes");
  for (int i = 0; i < zxv_length(list); i++) {
    Value n = zx_get(list, i);
    if (zx_equal(zx_get(n, "name"), name)) {
      return n;
    }
  }
  return zx_null();
}

static Value bx_path(Value u, Value path) {
  Value root = zx_get(u, "root"), n = root;
  char *s = zxv_utf8(path);
  int i = 0;
  while (s[i] && zxv_truth(n)) {
    if (s[i] == '/') {
      i++;
      continue;
    }
    int start = i;
    while (s[i] && s[i] != '/') {
      i++;
    }
    Value part = bx_part(s, start, i);
    if (zx_equal(n, root) && zx_equal(part, "ui")) {
      continue;
    }
    n = bx_named(n, part);
  }
  free(s);
  return n;
}

static Value bx_merge(Value parentNode, double id, Value tag, Value name, Value action,
                      int top) {
  if (!zxv_truth(name)) {
    name = zxv_truth(action) ? action : tag;
  }
  Value node = zx_equal(name, "separator") ? zx_null() : bx_named(parentNode, name);
  if (!zxv_truth(node)) {
    node = bx_node(tag);
    zx_set(node, "name", name);
    Value list = zx_get(parentNode, "nodes");
    if (top) {
      zxv_splice(list, 0, 0, zx_list(node));
    } else {
      zxv_append(list, node);
    }
  }
  Value refs = member_list(node, zx("refs"));
  zxv_append(refs, zx_props("id", id, "action", action));
  zx_set(node, "action", action);
  return node;
}

static int bx_ui_valid(Value list, int parentKind) {
  for (int i = 0; i < zxv_length(list); i++) {
    Value n = zx_get(list, i);
    int kind = bx_kind(zx_get(n, "tag"));
    int allowed = parentKind == 0                                          ? 277
                  : parentKind == 4                                        ? 200
                  : parentKind == 64                                       ? 2
                  : parentKind == 1 || parentKind == 2 || parentKind == 16 ? 170
                                                                           : 0;
    if (!(kind & allowed) ||
        !bx_ui_valid(zx_get(n, "nodes"), kind == 8 ? parentKind : kind)) {
      return 0;
    }
  }
  return 1;
}

static void bx_ui_import(Value parentNode, double id, Value list) {
  for (int i = 0; i < zxv_length(list); i++) {
    Value c = zx_get(list, i);
    Value n =
        bx_merge(parentNode, id, zx_get(c, "tag"), bx_attr(c, zx("name")),
                 bx_attr(c, zx("action")), zx_equal(bx_attr(c, zx("position")), "top"));
    bx_ui_import(n, id, zx_get(c, "nodes"));
  }
}

static double bx_ui_load(Value u, Value nodes) {
  double id = api_ui_manager_new_merge_id(u);
  if (!zxv_is_array(nodes) || !bx_ui_valid(nodes, 0)) {
    return 0;
  }
  bx_ui_import(zx_get(u, "root"), id, nodes);
  zx_set(u, "dirty", 1);
  return id;
}

static double api_ui_manager_add_ui_from_string(Value u, Value source, double length) {
  Value list = bx_xml(source, length);
  if (zxv_is_array(list) && zxv_length(list) == 1 &&
      zx_equal(zx_get(zx_get(list, 0), "tag"), "ui")) {
    list = zx_get(zx_get(list, 0), "nodes");
  }
  return bx_ui_load(u, list);
}

static double api_ui_manager_add_ui_from_file(Value u, Value path) {
  Value s = bx_file(path);
  return zxv_is_string(s) ? api_ui_manager_add_ui_from_string(u, s, -1) : 0;
}

static void api_ui_manager_add_ui(Value u, double id, Value path, Value name,
                                  Value action, double kind, Value top) {
  Value parentNode = bx_path(u, path);
  if (!zxv_truth(parentNode)) {
    return;
  }
  if (kind == 512) {
    kind = 16;
  }
  if (!kind) {
    kind = !zxv_truth(action)                               ? 128
           : zx_equal(zx_get(parentNode, "tag"), "toolbar") ? 64
                                                            : 32;
  }
  for (int i = 0; i < 9; i++) {
    if (kind == (1 << i)) {
      bx_merge(parentNode, id, bx_tag(i), name, action, zxv_truth(top));
      zx_set(u, "dirty", 1);
    }
  }
}

static void bx_ui_remove(Value list, double id) {
  for (int i = zxv_length(list) - 1; i >= 0; i--) {
    Value node = zx_get(list, i), refs = zx_get(node, "refs"),
          children = zx_get(node, "nodes");
    bx_ui_remove(children, id);
    for (int j = zxv_length(refs) - 1; j >= 0; j--) {
      if (metric(zx_get(refs, j), zx("id")) == id) {
        zxv_splice(refs, j, 1, zxv_undefined());
      }
    }
    if (zxv_length(refs)) {
      zx_set(node, "action", zx_get(zx_get(refs, zxv_length(refs) - 1), "action"));
    } else if (!zxv_length(children)) {
      Value w = zx_get(node, "proxy");
      if (zxv_truth(w) && zxv_truth(zx_get(w, "gtk_related_action"))) {
        api_activatable_set_related_action(w, zx_null());
      }
      if (zxv_truth(w) && zxv_truth(parent(w))) {
        remove_child(parent(w), w);
      }
      zxv_splice(list, i, 1, zxv_undefined());
    }
  }
}

static void api_ui_manager_remove_ui(Value u, double id) {
  bx_ui_remove(zx_get(zx_get(u, "root"), "nodes"), id);
  zx_set(u, "dirty", 1);
}

static void bx_update(Value u, Value node, Value container) {
  Value tag = zx_get(node, "tag"), proxy = zx_get(node, "proxy"),
        action = bx_action(u, zx_get(node, "action"));
  int kind = bx_kind(tag);
  if ((kind & 354) && !zxv_truth(action)) {
    if (zxv_truth(proxy)) {
      api_activatable_set_related_action(proxy, zx_null());
    }
    if (zxv_truth(proxy) && zxv_truth(parent(proxy))) {
      remove_child(parent(proxy), proxy);
    }
    zx_set(node, "proxy", zx_null());
    return;
  }
  if (!zxv_truth(proxy)) {
    if (kind == 1) {
      proxy = api_menu_bar_new();
    } else if (kind == 4) {
      proxy = api_toolbar_new();
    } else if (kind == 16) {
      proxy = api_menu_new();
    } else if (kind == 2 || kind == 32) {
      proxy = api_action_create_menu_item(action);
    } else if (kind == 64) {
      proxy = api_action_create_tool_item(action);
    } else if (kind == 128) {
      proxy = zx_equal(zx_get(container, "gtkClass"), "GtkToolbar")
                  ? api_separator_tool_item_new()
                  : api_separator_menu_item_new();
    }
    if (zxv_truth(proxy)) {
      zx_set(node, "proxy", proxy);
      zx_set(proxy, "widget_name", zx_get(node, "name"));
      if (kind == 2) {
        api_menu_item_set_submenu(proxy, api_menu_new());
      }
      if (zxv_truth(container)) {
        add_child(container, proxy);
      } else {
        dispatch(u, zx("add-widget"), 1, proxy, zx_null(), zx_null());
      }
    }
  }
  if (zxv_truth(proxy)) {
    if (zxv_truth(action)) {
      api_activatable_set_related_action(proxy, action);
    }
    container = kind == 2 ? api_menu_item_get_submenu(proxy) : proxy;
    if (kind == 2) {
      zx_set(container, "gtk_tearoff_state", zx_get(u, "tearoffs"));
    }
  }
  Value children = zx_get(node, "nodes");
  for (int i = 0; i < zxv_length(children); i++) {
    bx_update(u, zx_get(children, i), container);
  }
}

static void api_ui_manager_ensure_update(Value u) {
  if (zxv_truth(zx_get(u, "dirty"))) {
    zx_set(u, "dirty", 0);
    bx_update(u, zx_get(u, "root"), zx_null());
  }
}

static Value api_ui_manager_get_widget(Value u, Value path) {
  api_ui_manager_ensure_update(u);
  Value n = bx_path(u, path);
  return zxv_truth(n) ? control_get(n, zx("proxy"), zx_null()) : zx_null();
}

static Value api_ui_manager_get_action(Value u, Value path) {
  api_ui_manager_ensure_update(u);
  Value n = bx_path(u, path);
  return zxv_truth(n) ? bx_action(u, zx_get(n, "action")) : zx_null();
}

static Value api_ui_manager_get_toplevels(Value u, double kinds) {
  Value nodes = zx_get(zx_get(u, "root"), "nodes"), out = zx_array();
  for (int i = 0; i < zxv_length(nodes); i++) {
    Value n = zx_get(nodes, i), w = zx_get(n, "proxy");
    if (zxv_truth(w) && ((int)kinds & bx_kind(zx_get(n, "tag")))) {
      zxv_splice(out, 0, 0, zx_list(w));
    }
  }
  return out;
}

static Value bx_ui_text(Value n, Value indent) {
  Value tag = zx_get(n, "tag"), name = zx_get(n, "name"), action = zx_get(n, "action"),
        list = zx_get(n, "nodes");
  Value s = zx_join(indent, "<", tag);
  if (zxv_truth(name) && !zx_equal(name, tag)) {
    s = zx_join(s, " name=\"", name, "\"");
  }
  if (zxv_truth(action)) {
    s = zx_join(s, " action=\"", action, "\"");
  }
  if (bx_kind(tag) & 480) {
    return zx_join(s, "/>\n");
  }
  s = zx_join(s, ">\n");
  for (int i = 0; i < zxv_length(list); i++) {
    s = zx_join(s, bx_ui_text(zx_get(list, i), zx_join(indent, "  ")));
  }
  return zx_join(s, indent, "</", tag, ">\n");
}

static Value api_ui_manager_get_ui(Value u) {
  return bx_ui_text(zx_get(u, "root"), zx(""));
}

static Value api_buildable_construct_child(Value v, Value b, Value name) {
  (void)b;
  return zx_equal(zx_get(v, "gtkClass"), "GtkUIManager")
             ? api_ui_manager_get_widget(v, name)
             : zx_null();
}

static Value bx_store(Value n, int tree) {
  Value columns = bx_child(n, zx("columns"));
  if (!zxv_truth(columns)) {
    return zx_null();
  }
  Value defs = zx_get(columns, "nodes"), types = zx_array();
  for (int i = 0; i < zxv_length(defs); i++) {
    Value type = bx_attr(zx_get(defs, i), zx("type"));
    if (!zxv_truth(type)) {
      return zx_null();
    }
    zxv_append(types, type);
  }
  Value m = new_store(zxv_length(types), types, tree);
  if (!zxv_truth(m)) {
    return zx_null();
  }
  zx_set(m, "gtkClass", bx_attr(n, zx("class")));
  Value data = bx_child(n, zx("data"));
  if (!zxv_truth(data)) {
    return m;
  }
  Value rows = zx_get(data, "nodes");
  for (int i = 0; i < zxv_length(rows); i++) {
    Value rowNode = zx_get(rows, i), cells = zx_get(rowNode, "nodes"),
          it = list_append(m);
    for (int j = 0; j < zxv_length(cells); j++) {
      Value col = zx_get(cells, j), text = zx_get(col, "text");
      double idx = zx_number(bx_attr(col, zx("id")));
      Value type = column_type(m, idx);
      if (!zxv_truth(type)) {
        return zx_null();
      }
      if (zx_equal(type, "gboolean")) {
        text = zx_bool(bx_true(text));
      } else if (bx_in(type,
                       zx(" gint guint glong gulong gint64 guint64 gfloat gdouble "))) {
        text = zx(zx_number(text));
      }
      store_set(m, it, idx, text);
    }
  }
  return m;
}

// Index selected subtrees before setting properties so forward references work.
static int bx_index(Value b, Value n, Value ids, Value pending, Value parentObj,
                    Value internal) {
  Value id = bx_attr(n, zx("id")), cls = bx_attr(n, zx("class")),
        list = zx_get(n, "nodes"), obj = zx_null();
  int selected = !zxv_is_array(ids) || zxv_index(ids, id, 0) >= 0;
  if (selected) {
    if (!zxv_truth(id)) {
      id = zx_join("___object_", zxv_to_string(zx(zxv_length(pending) + 1)), "___");
    }
    if (zxv_truth(api_builder_get_object(b, id))) {
      return 0;
    }
    Value ctor = bx_attr(n, zx("constructor"));
    if (zx_equal(zx_get(n, "tag"), "template")) {
      obj = parentObj;
    } else if (zxv_truth(ctor)) {
      Value owner = api_builder_get_object(b, ctor);
      if (!zxv_truth(owner)) {
        return 0;
      }
      obj = api_buildable_construct_child(owner, b, id);
    } else if (zxv_truth(internal) && zxv_truth(parentObj)) {
      obj = api_buildable_get_internal_child(parentObj, b, internal);
    } else if (zx_equal(cls, "GtkListStore") || zx_equal(cls, "GtkTreeStore")) {
      obj = bx_store(n, zx_equal(cls, "GtkTreeStore"));
    } else if (zx_equal(cls, "GtkUIManager")) {
      obj = api_ui_manager_new();
    } else {
      obj = bx_create(cls, 0);
    }
    if (!zxv_truth(obj)) {
      return 0;
    }
    api_builder_expose_object(b, id, obj);
    zx_set(n, "instance", obj);
    zxv_append(pending, n);
  }
  for (int i = 0; i < zxv_length(list); i++) {
    Value c = zx_get(list, i), tag = zx_get(c, "tag");
    if (zx_equal(tag, "child")) {
      Value child = bx_child(c, zx("object"));
      if (zxv_truth(child) && !bx_index(b, child, selected ? zx_null() : ids, pending,
                                        obj, bx_attr(c, zx("internal-child")))) {
        return 0;
      }
    } else if (zx_equal(tag, "property") && !zxv_truth(bx_attr(c, zx("name")))) {
      return 0;
    } else if (zx_equal(tag, "ui") && zx_equal(cls, "GtkUIManager")) {
      if (selected && !bx_ui_load(obj, zx_get(c, "nodes"))) {
        return 0;
      }
    } else if (!bx_in(tag,
                      zx(" property signal style accelerator accessibility attributes "
                         "items columns data action-widgets packing "))) {
      return 0;
    }
  }
  return 1;
}

static void bx_finish(Value b, Value n) {
  Value v = zx_get(n, "instance"), list = zx_get(n, "nodes");
  for (int j = 0; j < zxv_length(list); j++) {
    Value c = zx_get(list, j), tag = zx_get(c, "tag");
    if (zx_equal(tag, "signal")) {
      zx_set(c, "owner", v);
      zxv_append(zx_get(b, "signals"), c);
    }
    if (zx_equal(tag, "items")) {
      Value items = zx_get(c, "nodes");
      for (int i = 0; i < zxv_length(items); i++) {
        Value item = zx_get(items, i);
        api_combo_box_text_append(v, bx_attr(item, zx("id")), zx_get(item, "text"));
      }
    }
    if (zx_equal(tag, "style")) {
      Value styles = zx_get(c, "nodes");
      for (int i = 0; i < zxv_length(styles); i++) {
        api_style_context_add_class(api_widget_get_style_context(v),
                                    bx_attr(zx_get(styles, i), zx("name")));
      }
    }
    if (zx_equal(tag, "child") && !zxv_truth(bx_attr(c, zx("internal-child")))) {
      Value child = bx_child(c, zx("object"));
      if (!zxv_truth(child)) {
        continue;
      }
      Value obj = zx_get(child, "instance");
      if (zx_equal(zx_get(v, "gtkClass"), "GtkUIManager")) {
        api_ui_manager_insert_action_group(v, obj, -1);
      } else {
        bx_pack(b, v, c, obj);
      }
    }
  }
}

static double bx_load(Value b, Value source, double length, Value ids, Value instance,
                      Value type) {
  Value doc = bx_xml(source, length);
  if (!zxv_is_array(doc) || zxv_length(doc) != 1) {
    return 0;
  }
  Value root = zx_get(doc, 0);
  if (!zx_equal(zx_get(root, "tag"), "interface")) {
    return 0;
  }
  Value list = zx_get(root, "nodes"), pending = zx_array();
  for (int i = 0; i < zxv_length(list); i++) {
    Value c = zx_get(list, i), tag = zx_get(c, "tag");
    if (zx_equal(tag, "requires")) {
      Value version = bx_attr(c, zx("version"));
      if (!zxv_is_string(version)) {
        return 0;
      }
      char *s = zxv_utf8(version);
      int major = atoi(s), minor = 0;
      char *dot = strchr(s, '.');
      if (dot) {
        minor = atoi(dot + 1);
      }
      free(s);
      if (zx_equal(bx_attr(c, zx("lib")), "gtk+") &&
          (major > 3 || (major == 3 && minor > 24))) {
        return 0;
      }
    } else if (zx_equal(tag, "template") && zxv_truth(instance)) {
      if (!zx_equal(bx_attr(c, zx("class")), type)) {
        return 0;
      }
      zx_set(zx_get(c, "attrs"), "@id", type);
      if (!bx_index(b, c, ids, pending, instance, zx_null())) {
        return 0;
      }
    } else if (!zx_equal(tag, "object") ||
               !bx_index(b, c, ids, pending, zx_null(), zx_null())) {
      return 0;
    }
  }
  for (int i = 0; i < zxv_length(pending); i++) {
    Value n = zx_get(pending, i);
    bx_props(b, n, zx_get(n, "instance"));
  }
  for (int i = zxv_length(pending) - 1; i >= 0; i--) {
    bx_finish(b, zx_get(pending, i));
  }
  return 1;
}

static double api_builder_extend_with_template(Value b, Value widgetInstance,
                                               Value type, Value source,
                                               double length) {
  return bx_load(b, source, length, zx_null(), widgetInstance, type);
}

static double api_builder_add_objects_from_string(Value b, Value source, double length,
                                                  Value ids) {
  return bx_load(b, source, length, ids, zx_null(), zx_null());
}

static double api_builder_add_from_string(Value b, Value source, double length) {
  return api_builder_add_objects_from_string(b, source, length, zx_null());
}

static Value api_builder_new_from_string(Value source, double length) {
  Value b = api_builder_new();
  return api_builder_add_from_string(b, source, length) ? b : zx_null();
}

static double api_builder_add_objects_from_file(Value b, Value path, Value ids) {
  return api_builder_add_objects_from_string(b, bx_file(path), -1, ids);
}

static double api_builder_add_from_file(Value b, Value path) {
  return api_builder_add_objects_from_file(b, path, zx_null());
}

static Value api_builder_new_from_file(Value path) {
  Value b = api_builder_new();
  return api_builder_add_from_file(b, path) ? b : zx_null();
}

static void api_builder_set_application(Value b, Value app) {
  zx_set(b, "application", app);
}

static Value api_builder_get_application(Value b) {
  return control_get(b, zx("application"), zx_null());
}

// GTK varargs are supplied as alternating names and callbacks, as for dialog buttons.
static void api_builder_add_callback_symbols(Value b, Value pairs) {
  for (int i = 0; i + 1 < zxv_length(pairs); i += 2) {
    api_builder_add_callback_symbol(b, zx_get(pairs, i), zx_get(pairs, i + 1));
  }
}

// Return the converted GValue directly. Null denotes conversion failure.
static Value api_builder_value_from_string_type(Value b, Value type, Value text) {
  if (!zxv_is_string(type) || !zxv_is_string(text)) {
    return zx_null();
  }
  if (bx_in(type, zx(" gchararray string "))) {
    return text;
  }
  if (bx_in(type, zx(" gboolean boolean "))) {
    if (bx_true(text)) {
      return zx_bool(1);
    }
    if (bx_in(text, zx(" false False FALSE no NO n f 0 "))) {
      return zx_bool(0);
    }
    return zx_null();
  }
  if (bx_in(type, zx(" gint guint glong gulong gint64 guint64 int uint "))) {
    char *s = zxv_utf8(text), *end = s;
    long n = strtol(s, &end, 0);
    int valid = end != s;
    free(s);
    return valid ? zx(n) : zx_null();
  }
  if (bx_in(type, zx(" gfloat gdouble float double "))) {
    double x = zx_number(text);
    return x == x && zxv_length(text) ? zx(x) : zx_null();
  }
  if (zx_equal(type, "GtkOrientation")) {
    if (!bx_in(text, zx(" GTK_ORIENTATION_VERTICAL GTK_ORIENTATION_HORIZONTAL "
                        "horizontal vertical 0 1 "))) {
      return zx_null();
    }
    return bx_value(b, zx("orientation"), text);
  }
  if (zx_equal(type, "GtkAlign")) {
    return bx_value(b, zx("halign"), text);
  }
  if (zx_equal(type, "GtkPackType")) {
    return bx_value(b, zx("pack_type"), text);
  }
  Value obj = api_builder_get_object(b, text);
  if (zxv_truth(obj) && (zx_equal(type, "GObject") || zx_equal(type, "GtkWidget") ||
                         zx_equal(type, zx_get(obj, "gtkClass")))) {
    return obj;
  }
  return zx_null();
}

static Value api_builder_value_from_string(Value b, Value spec, Value text) {
  if (zxv_is_string(spec)) {
    return bx_value(b, bx_key(spec), text);
  }
  return api_builder_value_from_string_type(b, zx_get(spec, "value_type"), text);
}
