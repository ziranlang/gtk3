// EntryBuffer uses character offsets. GtkEditable insertion lengths are UTF-8 bytes.
static int utf8_extent(Value text, int bytes, int count) {
  int i = 0, used = 0;
  while (i < zxv_length(text)) {
    int c = zxv_char_code(text, i), units = 1, width = c < 128 ? 1 : c < 2048 ? 2 : 3;
    if (c >= 55296 && c <= 56319 && i + 1 < zxv_length(text)) {
      int low = zxv_char_code(text, i + 1);
      if (low >= 56320 && low <= 57343) {
        units = 2;
        width = 4;
      }
    }
    if (bytes >= 0 && used + width > bytes) {
      break;
    }
    used += width;
    i += units;
  }
  return count ? used : i;
}

static Value character_slice(Value text, int start, int end) {
  int a = a_offset(text, larger(0, start), 0), b = a_offset(text, end, 0);
  return zxv_units(text, a, larger(0, b - a));
}

static Value api_entry_buffer_get_text(Value b) {
  return control_get(b, zx("text"), zx(""));
}

static double api_entry_buffer_get_length(Value b) {
  return a_offset(api_entry_buffer_get_text(b), -1, 1);
}

static double api_entry_buffer_get_bytes(Value b) {
  return utf8_extent(api_entry_buffer_get_text(b), -1, 1);
}

static void buffer_update(Value b, Value text) {
  if (zx_equal(text, zx_get(b, "text"))) {
    return;
  }
  zx_set(b, "text", text);
  Value clients = member_copy(b, zx("entries"));
  for (int i = 0; i < zxv_length(clients); i++) {
    Value e = zx_get(clients, i);
    zx_set(e, "text", text);
    int n = a_offset(text, -1, 1);
    if (metric(e, zx("gtk_position")) > n) {
      zx_set(e, "gtk_position", n);
    }
    invalidate_paint(e);
    emit_signal(e, zx("changed"));
  }
}

static void api_entry_buffer_set_text(Value b, Value text, double length) {
  if (!zxv_is_string(text)) {
    return;
  }
  int limit = metric(b, zx("limit"));
  if (limit && (length < 0 || length > limit)) {
    length = limit;
  }
  buffer_update(b, character_slice(text, 0, length));
}

static void api_entry_buffer_set_max_length(Value b, double n) {
  n = clamp(n, 0, 65535);
  zx_set(b, "limit", n);
  if (n && api_entry_buffer_get_length(b) > n) {
    api_entry_buffer_set_text(b, api_entry_buffer_get_text(b), n);
  }
}

static double api_entry_buffer_insert_text(Value b, double pos, Value text, double n) {
  Value old = api_entry_buffer_get_text(b);
  int length = a_offset(old, -1, 1), limit = metric(b, zx("limit"));
  pos = clamp(pos, 0, length);
  if (limit && (n < 0 || n > limit - length)) {
    n = limit - length;
  }
  Value addition = character_slice(text, 0, n);
  int size = a_offset(addition, -1, 1);
  if (size) {
    buffer_update(b, zx_join(character_slice(old, 0, pos), addition,
                             character_slice(old, pos, -1)));
    dispatch(b, zx("inserted-text"), 3, zx(pos), addition, zx(size));
  }
  return size;
}

static double api_entry_buffer_delete_text(Value b, double pos, double n) {
  Value old = api_entry_buffer_get_text(b);
  int length = a_offset(old, -1, 1);
  pos = clamp(pos, 0, length);
  if (n < 0 || n > length - pos) {
    n = length - pos;
  }
  if (n) {
    buffer_update(
        b, zx_join(character_slice(old, 0, pos), character_slice(old, pos + n, -1)));
    dispatch(b, zx("deleted-text"), 2, zx(pos), zx(n), zx_null());
  }
  return n;
}

static void api_entry_set_buffer(Value e, Value b) {
  if (!zxv_truth(b)) {
    return;
  }
  Value old = zx_get(e, "gtk_buffer");
  if (zxv_truth(old)) {
    member_remove(old, zx("entries"), e);
  }
  member_add(b, zx("entries"), e);
  zx_set(e, "gtk_buffer", b);
  zx_set(e, "text", api_entry_buffer_get_text(b));
  zx_set(e, "gtk_position", 0);
  zx_set(e, "selectionAnchor", 0);
  invalidate_paint(e);
}

static Value api_entry_get_buffer(Value e) {
  Value b = zx_get(e, "gtk_buffer");
  if (!zxv_truth(b)) {
    b = zx_props("text", text_of(e), "limit", 0, "gtkClass", "GtkEntryBuffer");
    api_entry_set_buffer(e, b);
  }
  return b;
}

static double api_entry_get_text_length(Value e) {
  return a_offset(text_of(e), -1, 1);
}

static void api_entry_set_max_length(Value e, double n) {
  api_entry_buffer_set_max_length(api_entry_get_buffer(e), n);
}

static double api_entry_get_max_length(Value e) {
  return metric(api_entry_get_buffer(e), zx("limit"));
}

static Value api_editable_get_chars(Value e, double start, double end) {
  return character_slice(text_of(e), start, end);
}

static double api_editable_insert_text(Value e, Value text, double bytes,
                                       double position) {
  Value b = api_entry_get_buffer(e);
  int size = utf8_extent(text, bytes, 0);
  if (position < 0 || position > api_entry_buffer_get_length(b)) {
    position = api_entry_buffer_get_length(b);
  }
  return position +
         api_entry_buffer_insert_text(b, position, zxv_units(text, 0, size), -1);
}

static void api_editable_delete_text(Value e, double start, double end) {
  if (end < 0 || end > start) {
    api_entry_buffer_delete_text(api_entry_get_buffer(e), start,
                                 end < 0 ? -1 : end - start);
  }
}

static void api_editable_select_region(Value e, double start, double end) {
  int n = a_offset(text_of(e), -1, 1);
  zx_set(e, "selectionAnchor", clamp(start, 0, n));
  zx_set(e, "gtk_position", end < 0 ? n : clamp(end, 0, n));
  invalidate_paint(e);
}

static Value api_editable_get_selection_bounds(Value e) {
  int a = metric(e, zx("selectionAnchor")), b = metric(e, zx("gtk_position"));
  return a == b ? zx_null() : zx_props("start", a < b ? a : b, "end", a < b ? b : a);
}

static void api_editable_delete_selection(Value e) {
  Value a = api_editable_get_selection_bounds(e);
  if (zxv_truth(a)) {
    int start = metric(a, zx("start"));
    api_editable_delete_text(e, start, metric(a, zx("end")));
    api_editable_select_region(e, start, start);
  }
}

static void api_label_select_region(Value label, double start, double end) {
  if (zxv_truth(zx_get(label, "gtk_selectable"))) {
    api_editable_select_region(label, start, end);
  }
}

static Value api_label_get_selection_bounds(Value label) {
  return zxv_truth(zx_get(label, "gtk_selectable"))
             ? api_editable_get_selection_bounds(label)
             : zx_null();
}

static void api_entry_unset_invisible_char(Value e) {
  control_set(e, zx("gtk_invisible_char"), zx(8226));
}

static void api_entry_grab_focus_without_selecting(Value e) {
  api_widget_grab_focus(e);
}

static Value api_entry_new_with_buffer(Value b) {
  Value e = entry_new();
  api_entry_set_buffer(e, b);
  return e;
}

static Value api_text_buffer_new(Value table) {
  return zx_props("gtkClass", "GtkTextBuffer", "text", zx(""), "table",
                  zxv_truth(table) ? table : zx_props("gtkClass", "GtkTextTagTable"),
                  "marks", zx_array());
}

static Value api_text_view_get_buffer(Value v) {
  Value b = zx_get(v, "gtk_buffer");
  if (!zxv_truth(b)) {
    b = api_text_buffer_new(zx_null());
    zx_set(v, "gtk_buffer", b);
  }
  return b;
}

static Value api_text_buffer_get_tag_table(Value b) {
  return zx_get(b, "table");
}

static double api_text_buffer_get_char_count(Value b) {
  return a_offset(text_of(b), -1, 1);
}

static double api_text_buffer_get_line_count(Value b) {
  int n = 1;
  Value s = text_of(b);
  for (int i = 0; i < zxv_length(s); i++) {
    int c = zxv_char_code(s, i);
    if (c == 10 || c == 8233 ||
        (c == 13 && (i + 1 == zxv_length(s) || zxv_char_code(s, i + 1) != 10))) {
      n++;
    }
  }
  return n;
}

static Value api_text_buffer_get_iter_at_offset(Value b, double pos) {
  int n = api_text_buffer_get_char_count(b);
  return zx_props("buffer", b, "offset", pos < 0 || pos > n ? n : pos);
}

static Value api_text_buffer_get_start_iter(Value b) {
  return api_text_buffer_get_iter_at_offset(b, 0);
}

static Value api_text_buffer_get_end_iter(Value b) {
  return api_text_buffer_get_iter_at_offset(b, -1);
}

static Value api_text_buffer_get_bounds(Value b) {
  return zx_props("start", api_text_buffer_get_start_iter(b), "end",
                  api_text_buffer_get_end_iter(b));
}

static Value api_text_iter_get_buffer(Value it) {
  return zx_get(it, "buffer");
}

static double api_text_iter_get_offset(Value it) {
  return metric(it, zx("offset"));
}

static void api_text_iter_set_offset(Value it, double x) {
  int n = api_text_buffer_get_char_count(api_text_iter_get_buffer(it));
  zx_set(it, "offset", x < 0 || x > n ? n : x);
}

static Value api_text_iter_copy(Value it) {
  return api_text_buffer_get_iter_at_offset(api_text_iter_get_buffer(it),
                                            api_text_iter_get_offset(it));
}

static void api_text_iter_assign(Value it, Value src) {
  zx_set(it, "buffer", api_text_iter_get_buffer(src));
  zx_set(it, "offset", api_text_iter_get_offset(src));
}

static Value api_text_iter_is_start(Value it) {
  return zx_bool(api_text_iter_get_offset(it) == 0);
}

static Value api_text_iter_is_end(Value it) {
  return zx_bool(api_text_iter_get_offset(it) ==
                 api_text_buffer_get_char_count(api_text_iter_get_buffer(it)));
}

static double api_text_iter_compare(Value a, Value b) {
  double diff = api_text_iter_get_offset(a) - api_text_iter_get_offset(b);
  return diff < 0 ? -1 : diff > 0 ? 1 : 0;
}

static Value api_text_iter_equal(Value a, Value b) {
  return zx_bool(zx_equal(api_text_iter_get_buffer(a), api_text_iter_get_buffer(b)) &&
                 !api_text_iter_compare(a, b));
}

static void api_text_iter_order(Value a, Value b) {
  if (api_text_iter_compare(a, b) > 0) {
    int pos = api_text_iter_get_offset(a);
    api_text_iter_set_offset(a, api_text_iter_get_offset(b));
    api_text_iter_set_offset(b, pos);
  }
}

static Value api_text_iter_in_range(Value it, Value a, Value b) {
  return zx_bool(api_text_iter_compare(it, a) >= 0 && api_text_iter_compare(it, b) < 0);
}

static Value api_text_iter_forward_chars(Value it, double n) {
  int old = api_text_iter_get_offset(it);
  api_text_iter_set_offset(it, larger(0, old + n));
  return zx_bool(old != api_text_iter_get_offset(it) &&
                 !zxv_truth(api_text_iter_is_end(it)));
}

static Value api_text_iter_backward_chars(Value it, double n) {
  return api_text_iter_forward_chars(it, -n);
}

static Value api_text_iter_forward_char(Value it) {
  return api_text_iter_forward_chars(it, 1);
}

static Value api_text_iter_backward_char(Value it) {
  return api_text_iter_forward_chars(it, -1);
}

static void api_text_iter_forward_to_end(Value it) {
  api_text_iter_set_offset(it, -1);
}

static double api_text_iter_get_char(Value it) {
  if (zxv_truth(api_text_iter_is_end(it))) {
    return 0;
  }
  Value s = text_of(api_text_iter_get_buffer(it));
  int i = a_offset(s, api_text_iter_get_offset(it), 0), c = zxv_char_code(s, i);
  if (c >= 55296 && c <= 56319 && i + 1 < zxv_length(s)) {
    int d = zxv_char_code(s, i + 1);
    if (d >= 56320 && d <= 57343) {
      return 65536 + (c - 55296) * 1024 + d - 56320;
    }
  }
  return c;
}

static void tm_edit(Value b, int start, int removed, int added);
static Value tm_extract(Value b, int x, int y, int visible, int text_only);

static Value api_text_buffer_get_text(Value b, Value a, Value end, Value hidden) {
  int x = api_text_iter_get_offset(a), y = api_text_iter_get_offset(end);
  return tm_extract(b, x < y ? x : y, x < y ? y : x, !zxv_truth(hidden), 1);
}

static Value api_text_iter_get_text(Value a, Value b) {
  return api_text_buffer_get_text(api_text_iter_get_buffer(a), a, b, zx_bool(1));
}

static void buffer_publish(Value b, Value s) {
  zx_set(b, "text", s);
  control_set(b, zx("gtk_modified"), zx_bool(1));
  emit_signal(b, zx("changed"));
  invalidate_paint(b);
}

static void api_text_buffer_set_text(Value b, Value text, double len) {
  Value s = zxv_units(text, 0, utf8_extent(text, len, 0));
  tm_edit(b, 0, api_text_buffer_get_char_count(b), a_offset(s, -1, 1));
  buffer_publish(b, s);
}

static void api_text_buffer_insert(Value b, Value it, Value text, double len) {
  Value s = text_of(b), part = zxv_units(text, 0, utf8_extent(text, len, 0));
  int x = api_text_iter_get_offset(it);
  tm_edit(b, x, 0, a_offset(part, -1, 1));
  buffer_publish(b, zx_join(character_slice(s, 0, x), part, character_slice(s, x, -1)));
  api_text_iter_set_offset(it, x + a_offset(part, -1, 1));
}

static void api_text_buffer_delete(Value b, Value a, Value end) {
  api_text_iter_order(a, end);
  Value s = text_of(b);
  int x = api_text_iter_get_offset(a), y = api_text_iter_get_offset(end);
  if (x < y) {
    tm_edit(b, x, y - x, 0);
    buffer_publish(b, zx_join(character_slice(s, 0, x), character_slice(s, y, -1)));
    api_text_iter_set_offset(end, x);
  }
}
