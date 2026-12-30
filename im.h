// GTK 3.24.49 GtkIMContextSimple and GtkIMMulticontext (LGPL-2.1+).
// Keep keysyms until commit. Preedit cursors count characters, surrounding
// cursors and Pango attribute ranges count UTF-8 bytes.
#include "im-compose.h"

static Value api_im_context_simple_new(void) {
  return zx_props("gtkClass", "GtkIMContextSimple", "keys", zx_array(), "usePreedit",
                  1);
}

static Value api_im_multicontext_new(void) {
  Value c = api_im_context_simple_new();
  zx_set(c, "gtkClass", "GtkIMMulticontext");
  zx_set(c, "requested", "gtk-im-context-simple");
  return c;
}

static void im_activate(Value c) {
  Value id = zx_get(c, "requested");
  if (zxv_truth(id)) {
    zx_set(c, "current", id);
  }
}

static Value api_im_multicontext_get_context_id(Value c) {
  if (!zxv_truth(zx_get(c, "current"))) {
    im_activate(c);
  }
  return zx_get(c, "current");
}

static void api_im_context_set_client_window(Value c, Value window) {
  im_activate(c);
  zx_set(c, "client", window);
}

static void api_im_context_set_cursor_location(Value c, Value r) {
  im_activate(c);
  zx_set(c, "cursorRect",
         rect(metric(r, zx("x")), metric(r, zx("y")), metric(r, zx("width")),
              metric(r, zx("height"))));
}

static void api_im_context_focus_in(Value c) {
  im_activate(c);
  zx_set(c, "focused", 1);
}

static void api_im_context_focus_out(Value c) {
  im_activate(c);
  zx_set(c, "focused", 0);
}

static void api_im_context_set_use_preedit(Value c, Value use) {
  im_activate(c);
  zx_set(c, "usePreedit", zx_bool(zxv_truth(use)));
}

// Both surrounding signals stop at the first handler returning TRUE.
static int im_handled(Value c, Value name, int deletion, double offset, double count) {
  Value list = zx_get(c, "handlers");
  if (!zxv_truth(list)) {
    return 0;
  }
  Value pending = zxv_range(list, 0, zxv_length(list));
  for (int after = 0; after < 2; after++) {
    for (int i = 0; i < zxv_length(pending); i++) {
      Value h = zx_get(pending, i), cb = zx_get(h, "callback"),
            data = zx_get(h, "data");
      if (!zxv_truth(cb) || zxv_truth(zx_get(h, "blocked")) ||
          metric(h, zx("after")) != after || !zx_equal(zx_get(h, "name"), name)) {
        continue;
      }
      Value handled =
          deletion ? zx_call(cb, c, offset, count, data) : zx_call(cb, c, data);
      if (zxv_truth(handled)) {
        return 1;
      }
    }
  }
  return 0;
}

static void api_im_context_set_surrounding(Value c, Value text, double len,
                                           double index) {
  im_activate(c);
  Value request = zx_get(c, "request");
  if (!zxv_truth(request)) {
    return;
  }
  Value t = zxv_units(text, 0, utf8_extent(text, len, 0));
  if (index < 0 || index > utf8_extent(t, -1, 1)) {
    return;
  }
  zx_set(request, "text", t);
  zx_set(request, "cursor_index", index);
}

static Value api_im_context_get_surrounding(Value c) {
  im_activate(c);
  Value old = zx_get(c, "request"), result = zx_props("text", "", "cursor_index", 0);
  zx_set(c, "request", result);
  int handled = im_handled(c, zx("retrieve-surrounding"), 0, 0, 0);
  zx_set(c, "request", old);
  return handled ? result : zx_null();
}

static Value api_im_context_delete_surrounding(Value c, double offset, double count) {
  im_activate(c);
  return zx_bool(im_handled(c, zx("delete-surrounding"), 1, offset, count));
}

static Value im_char(unsigned code) {
  if (!code || code > 0x10ffff || (code >= 0xd800 && code <= 0xdfff)) {
    return zx("");
  }
  char s[5];
  accel_character(s, code);
  return zxv_string(s);
}

static Value im_glyph(unsigned key) {
  for (unsigned i = 0; i < sizeof(im_marks) / sizeof(im_marks[0]); i++) {
    if (im_marks[i][0] == key) {
      Value mark = im_char(im_marks[i][1]);
      return im_marks[i][2] ? zx_join(zx(" "), mark) : mark;
    }
  }
  return im_char(to_unicode(key));
}

static Value api_im_context_get_preedit_string(Value c) {
  im_activate(c);
  Value keys = zx_get(c, "keys"), s = zxv_truth(zx_get(c, "hex")) ? zx("u") : zx(""),
        attrs = zx_array();
  for (int i = 0; i < zxv_length(keys); i++) {
    unsigned k = zx_number(zx_get(keys, i));
    if (k == 0xff20 && !i && zxv_length(keys) > 1) {
      continue;
    }
    s = zx_join(s, k == 0xff20 ? zx("·") : im_glyph(k));
  }
  if (zxv_truth(zx_get(c, "tentative"))) {
    s = zx_get(c, "tentative");
  }
  if (zxv_length(s)) {
    zxv_append(attrs, zx_props("underline", 1, "start_index", 0, "end_index",
                               utf8_extent(s, -1, 1)));
  }
  return zx_props("str", s, "attrs", attrs, "cursor_pos", a_offset(s, -1, 1));
}

static void api_im_context_reset(Value c) {
  im_activate(c);
  if (zxv_truth(zx_get(c, "composing")) || zxv_truth(zx_get(c, "hex"))) {
    zx_set(c, "composing", 0);
    zx_set(c, "keys", zx_array());
    zx_set(c, "hex", 0);
    zx_set(c, "tentative", zx_null());
    emit_signal(c, zx("preedit-changed"));
    emit_signal(c, zx("preedit-end"));
  }
}

static void api_im_multicontext_set_context_id(Value c, Value id) {
  api_im_context_reset(c);
  zx_set(c, "requested", zxv_is_string(id) ? id : zx("gtk-im-context-simple"));
  zx_set(c, "system", !zxv_is_string(id));
  emit_signal(c, zx("preedit-changed"));
}

static void im_choose(Value item, Value c) {
  if (zxv_truth(api_check_menu_item_get_active(item))) {
    Value group = api_radio_menu_item_get_group(item);
    for (int i = 0; i < zxv_length(group); i++) {
      Value peer = zx_get(group, i);
      if (!zx_equal(peer, item) && zxv_truth(api_check_menu_item_get_active(peer))) {
        control_set(peer, zx("active"), zx_bool(0));
        toggled(peer);
      }
    }
    api_im_multicontext_set_context_id(c, zx_get(item, "contextId"));
  }
}

static void api_im_multicontext_append_menuitems(Value c, Value menu) {
  Value group = zx_array();
  for (int i = 0; i < 3; i++) {
    Value id = i == 0   ? zx_null()
               : i == 2 ? zx("gtk-im-context-simple")
                        : zx("gtk-im-context-none");
    Value item =
        api_radio_menu_item_new_with_label(group, i == 0   ? zx("System (Simple)")
                                                  : i == 2 ? zx("Simple")
                                                           : zx("None"));
    zxv_append(group, item);
    zx_set(item, "contextId", id);
    int system = zxv_truth(control_get(c, zx("system"), zx(1)));
    api_check_menu_item_set_active(
        item, zx_bool(system ? i == 0 : zx_equal(id, zx_get(c, "requested"))));
    signal_connect(item, zx("activate"), zxv_callback(im_choose), c);
    show(item);
    api_menu_shell_append(menu, item);
  }
}

// GTK shares added compose tables across all simple contexts, newest first.
static Value im_tables(void) {
  return member_list(environment(), zx("composeTables"));
}

static void api_im_context_simple_add_table(Value c, Value data, double width,
                                            double rows) {
  if (width < 1 || width > 7 || rows < 1 || rows * (width + 2) > zxv_length(data)) {
    return;
  }
  Value table = zx_array();
  for (int i = 0; i < rows; i++) {
    int pos = i * (width + 2), n = 0;
    while (n < width && zx_number(zx_get(data, pos + n))) {
      n++;
    }
    unsigned code = zx_number(zx_get(data, pos + width)) * 65536 +
                    zx_number(zx_get(data, pos + width + 1));
    if (n) {
      zxv_append(table,
                 zx_props("seq", zxv_range(data, pos, pos + n), "out", im_char(code)));
    }
  }
  zxv_append(im_tables(), table);
}

static void api_im_context_simple_add_compose_file(Value c, Value path) {
  Value source = bx_file(path);
  if (!zxv_is_string(source)) {
    return;
  }
  char *storage = zxv_utf8(source), *line = storage;
  Value table = zx_array();
  while (line && *line) {
    char *next = strchr(line, '\n');
    if (next) {
      *next++ = 0;
    }
    Value seq = zx_array();
    char *p = line;
    while (*p == ' ' || *p == '\t') {
      p++;
    }
    while (*p == '<' && zxv_length(seq) < 7) {
      char *end = strchr(++p, '>');
      if (!end) {
        break;
      }
      *end = 0;
      unsigned k = key_from_name(zxv_string(p));
      if (!k || k == 0xffffff) {
        break;
      }
      zxv_append(seq, zx(k));
      p = end + 1;
      while (*p == ' ' || *p == '\t') {
        p++;
      }
    }
    if (*p == ':' && zxv_length(seq)) {
      char *s = strchr(p, '"');
      if (s) {
        char *out = ++s, *q = s;
        while (*s && *s != '"') {
          if (*s == '\\' && s[1]) {
            s++;
          }
          *q++ = *s++;
        }
        if (*s == '"' && q > out) {
          *q = 0;
          zxv_append(table, zx_props("seq", seq, "out", zxv_string(out)));
        }
      }
    }
    line = next;
  }
  free(storage);
  if (zxv_length(table)) {
    zxv_append(im_tables(), table);
  }
}

// The compact index has one initial keysym followed by offsets for each
// sequence length 2..5 and the end. Each row ends in a Unicode scalar.
static int im_builtin(Value keys, Value *out) {
  int n = zxv_length(keys), more = 0;
  unsigned first = zx_number(zx_get(keys, 0));
  for (int i = 0; i < 180; i += 6) {
    if (im_compact[i] != first) {
      continue;
    }
    if (n == 1) {
      return 1;
    }
    for (int width = n; width <= 5; width++) {
      int start = im_compact[i + width - 1], end = im_compact[i + width];
      while (start < end) {
        int pos = start + ((end - start) / width / 2) * width, cmp = 0;
        for (int j = 1; j < n && !cmp; j++) {
          cmp = (int)zx_number(zx_get(keys, j)) - im_compact[pos + j - 1];
        }
        if (cmp < 0) {
          end = pos;
        } else if (cmp > 0) {
          start = pos + width;
        } else {
          if (width == n) {
            *out = im_char(im_compact[pos + width - 1]);
          } else {
            more = 1;
          }
          break;
        }
      }
    }
    break;
  }
  if (more || zxv_truth(*out)) {
    return more;
  }
  if (first < 0xfe50 || first > 0xfe8c) {
    return 0;
  }
  unsigned code = to_unicode(zx_number(zx_get(keys, n - 1)));
  if (!code) {
    return n < 6 && zx_number(zx_get(keys, n - 1)) >= 0xfe50 &&
           zx_number(zx_get(keys, n - 1)) <= 0xfe8c;
  }
  for (int i = n - 2; i >= 0; i--) {
    unsigned mark = zx_number(zx_get(keys, i)), lo = 0,
             hi = sizeof(im_pairs) / sizeof(im_pairs[0]);
    while (lo < hi) {
      unsigned mid = (lo + hi) / 2;
      if (im_pairs[mid][0] < mark ||
          (im_pairs[mid][0] == mark && im_pairs[mid][1] < code)) {
        lo = mid + 1;
      } else {
        hi = mid;
      }
    }
    if (lo >= sizeof(im_pairs) / sizeof(im_pairs[0]) || im_pairs[lo][0] != mark ||
        im_pairs[lo][1] != code) {
      return 0;
    }
    code = im_pairs[lo][2];
  }
  *out = im_char(code);
  return 0;
}

static int im_match(Value keys, Value *out) {
  Value tables = im_tables();
  int n = zxv_length(keys);
  for (int i = zxv_length(tables) - 1; i >= 0; i--) {
    Value table = zx_get(tables, i);
    int more = 0;
    for (int j = 0; j < zxv_length(table); j++) {
      Value row = zx_get(table, j), seq = zx_get(row, "seq");
      if (zxv_length(seq) < n) {
        continue;
      }
      int p = 0;
      while (p < n && zx_equal(zx_get(seq, p), zx_get(keys, p))) {
        p++;
      }
      if (p == n) {
        if (zxv_length(seq) > n) {
          more = 1;
        } else {
          *out = zx_get(row, "out");
        }
      }
    }
    if (more || zxv_truth(*out)) {
      return more;
    }
  }
  return im_builtin(keys, out);
}

static void im_commit(Value c, Value text) {
  api_im_context_reset(c);
  if (zxv_length(text)) {
    dispatch(c, zx("commit"), 1, text, zx_null(), zx_null());
  }
}

static void im_hex_commit(Value c) {
  Value keys = zx_get(c, "keys");
  unsigned code = 0;
  for (int i = 0; i < zxv_length(keys) && code <= 0x10ffff; i++) {
    code = code * 16 + chooser_hex(zx_number(zx_get(keys, i)));
  }
  im_commit(c, im_char(code));
}

static int im_printable(unsigned code) {
  return code >= 32 && (code < 127 || code >= 160) && code <= 0x10ffff &&
         !(code >= 0xd800 && code <= 0xdfff);
}

static Value api_im_context_filter_keypress(Value c, Value event) {
  im_activate(c);
  Value keys = zx_get(c, "keys"), id = zx_get(c, "current");
  int n = zxv_length(keys), hex = zxv_truth(zx_get(c, "hex")),
      state = metric(event, zx("state"));
  unsigned key = metric(event, zx("keyval")), code = to_unicode(key);
  int release = metric(event, zx("type")) == 9;
  if (zx_equal(id, "gtk-im-context-none")) {
    if (release || (state & 12) || !im_printable(code)) {
      return zx_bool(0);
    }
    im_commit(c, im_char(code));
    return zx_bool(1);
  }
  if (zxv_truth(id) && !zx_equal(id, "gtk-im-context-simple")) {
    return zx_bool(0);
  }
  if (release) {
    if (hex && n && key >= 0xffe1 && key <= 0xffe4) {
      im_hex_commit(c);
    }
    return zx_bool(hex || n);
  }
  if ((key >= 0xffe1 && key <= 0xffee) || key == 0xfe03 || key == 0xff7e) {
    return zx_bool(hex || n);
  }
  if (key == 'U' && (state & 5) == 5 && !n) {
    zx_set(c, "hex", 1);
    emit_signal(c, zx("preedit-start"));
    emit_signal(c, zx("preedit-changed"));
    return zx_bool(1);
  }
  if (!hex && (state & 12)) {
    return zx_bool(n != 0);
  }
  if ((hex || n) && key == 0xff1b) {
    api_im_context_reset(c);
    return zx_bool(1);
  }
  if ((hex || n) && key == 0xff08) {
    if (hex && !n) {
      api_im_context_reset(c);
    } else {
      zxv_splice(keys, n - 1, 1, zxv_undefined());
      zx_set(c, "tentative", zx_null());
      emit_signal(c, zx("preedit-changed"));
      // GTK keeps in_compose_sequence set after deleting the final key.
      if (!hex && n == 1) {
        emit_signal(c, zx("preedit-end"));
      }
    }
    return zx_bool(1);
  }
  if (hex) {
    if (key == 32 || key == 0xff80 || key == 0xff0d || key == 0xfe34 || key == 0xff8d) {
      im_hex_commit(c);
    } else if (chooser_hex(key) >= 0 && n < 8) {
      zxv_append(keys, zx(key));
      emit_signal(c, zx("preedit-changed"));
    }
    return zx_bool(1);
  }
  zxv_append(keys, zx(key));
  Value out = zx_null();
  int more = im_match(keys, &out);
  if (more || zxv_truth(out)) {
    if (!zxv_truth(zx_get(c, "composing"))) {
      zx_set(c, "composing", 1);
      emit_signal(c, zx("preedit-start"));
    }
    if (more) {
      if (zxv_truth(out)) {
        zx_set(c, "tentative", out);
        zx_set(c, "matchLength", n + 1);
      }
      emit_signal(c, zx("preedit-changed"));
    } else {
      im_commit(c, out);
    }
    return zx_bool(1);
  }
  if (!n) {
    zx_set(c, "keys", zx_array());
    if (!im_printable(code)) {
      return zx_bool(0);
    }
    im_commit(c, im_char(code));
    return zx_bool(1);
  }
  Value tentative = zx_get(c, "tentative");
  if (zxv_truth(tentative)) {
    int start = metric(c, zx("matchLength"));
    im_commit(c, tentative);
    for (int j = start; j < n; j++) {
      api_im_context_filter_keypress(c, zx_props("keyval", zx_get(keys, j), "type", 8));
    }
    return api_im_context_filter_keypress(c, event);
  }
  Value literal = zx("");
  for (int j = 0; j < n; j++) {
    unsigned k = zx_number(zx_get(keys, j));
    if (k < 0xfe50 || k > 0xfe8c) {
      api_im_context_reset(c);
      return zx_bool(1);
    }
    literal = zx_join(literal, im_glyph(k));
  }
  if (im_printable(code) && code != 32) {
    literal = zx_join(literal, im_char(code));
  }
  im_commit(c, literal);
  return zx_bool(1);
}

static void im_entry_commit(Value c, Value text, Value e) {
  if (!zxv_truth(api_editable_get_editable(e))) {
    return;
  }
  api_editable_delete_selection(e);
  int end = api_editable_insert_text(e, text, -1, metric(e, zx("gtk_position")));
  api_editable_select_region(e, end, end);
}

static void im_view_commit(Value c, Value text, Value v) {
  Value b = api_text_view_get_buffer(v), editable = api_text_view_get_editable(v);
  api_text_buffer_begin_user_action(b);
  api_text_buffer_delete_selection(b, zx_bool(1), editable);
  api_text_buffer_insert_interactive_at_cursor(b, text, -1, editable);
  api_text_buffer_end_user_action(b);
}

static void im_widget_changed(Value c, Value w) {
  Value p = api_im_context_get_preedit_string(c);
  zx_set(w, "preedit", p);
  invalidate_paint(w);
  dispatch(w, zx("preedit-changed"), 1, zx_get(p, "str"), zx_null(), zx_null());
}

static Value im_widget(Value w, int view) {
  Value c = zx_get(w, "inputContext");
  if (!zxv_truth(c)) {
    c = api_im_multicontext_new();
    zx_set(w, "inputContext", c);
    signal_connect(c, zx("commit"),
                   view ? zxv_callback(im_view_commit) : zxv_callback(im_entry_commit),
                   w);
    signal_connect(c, zx("preedit-changed"), zxv_callback(im_widget_changed), w);
  }
  return c;
}

// The direct filter helpers bypass normal widget key handling. A focus
// transition arms the widget reset, as opposed to every filtered key.
static Value im_widget_filter(Value w, Value event, int view) {
  Value c = im_widget(w, view);
  int focused = zxv_truth(api_widget_is_focus(w));
  if (focused != zxv_truth(zx_get(c, "focused"))) {
    if (focused) {
      api_im_context_focus_in(c);
    } else {
      api_im_context_focus_out(c);
    }
    zx_set(w, "needIMReset", 1);
  }
  return api_im_context_filter_keypress(c, event);
}

static void im_widget_reset(Value w) {
  Value c = zx_get(w, "inputContext");
  if (zxv_truth(c) && zxv_truth(zx_get(w, "needIMReset"))) {
    zx_set(w, "needIMReset", 0);
    api_im_context_reset(c);
  }
}

static Value api_entry_im_context_filter_keypress(Value w, Value e) {
  return im_widget_filter(w, e, 0);
}

static void api_entry_reset_im_context(Value w) {
  im_widget_reset(w);
}

static Value api_text_view_im_context_filter_keypress(Value w, Value e) {
  return im_widget_filter(w, e, 1);
}

static void api_text_view_reset_im_context(Value w) {
  im_widget_reset(w);
}
