#ifndef GTK3_TRANSFER_H
#define GTK3_TRANSFER_H

// GTK 3.24.49 transfer semantics, expressed in ZX values. Atoms are names.
// Lists retain duplicate entries. Table conversions own independent records.
static Value api_target_entry_new(Value target, double flags, double info) {
  return zx_props("target", target, "flags", flags, "info", info);
}

static Value api_target_entry_copy(Value e) {
  return api_target_entry_new(zx_get(e, "target"), zx_number(zx_get(e, "flags")),
                              zx_number(zx_get(e, "info")));
}

static void api_target_entry_free(Value e) {
  zx_set(e, "target", zx_null());
}

static void api_target_table_free(Value a, double n) {
  for (int i = 0; i < n && i < zxv_length(a); i++) {
    api_target_entry_free(zx_get(a, i));
  }
  zxv_splice(a, 0, zxv_length(a), zxv_undefined());
}

static void api_target_list_add_table(Value l, Value a, double n) {
  for (int i = 0; i < n && i < zxv_length(a); i++) {
    zxv_append(zx_get(l, "entries"), api_target_entry_copy(zx_get(a, i)));
  }
}

static Value api_target_list_new(Value a, double n) {
  Value l = zx_props("entries", zx_array(), "refs", 1);
  api_target_list_add_table(l, a, n);
  return l;
}

static Value api_target_table_new_from_list(Value l) {
  Value a = zx_get(l, "entries");
  return zx_get(api_target_list_new(a, zxv_length(a)), "entries");
}

static Value api_target_list_ref(Value l) {
  zx_set(l, "refs", zx_number(zx_get(l, "refs")) + 1);
  return l;
}

static void api_target_list_unref(Value l) {
  int refs = zx_number(zx_get(l, "refs")) - 1;
  zx_set(l, "refs", refs);
  if (!refs) {
    zx_set(l, "entries", zx_null());
  }
}

static void api_target_list_add(Value l, Value atom, double flags, double info) {
  zxv_append(zx_get(l, "entries"), api_target_entry_new(atom, flags, info));
}

static int transfer_index(Value l, Value atom) {
  Value a = zx_get(l, "entries");
  for (int i = 0; i < zxv_length(a); i++) {
    if (zx_equal(zx_get(zx_get(a, i), "target"), atom)) {
      return i;
    }
  }
  return -1;
}

static Value api_target_list_find(Value l, Value atom) {
  int i = transfer_index(l, atom);
  return i < 0 ? zx_null() : zx_get(zx_get(zx_get(l, "entries"), i), "info");
}

static void api_target_list_remove(Value l, Value atom) {
  int i = transfer_index(l, atom);
  if (i >= 0) {
    zxv_splice(zx_get(l, "entries"), i, 1, zxv_undefined());
  }
}

static Value transfer_text(void) {
  return zx_list(zx("UTF8_STRING"), zx("COMPOUND_TEXT"), zx("TEXT"), zx("STRING"),
                 zx("text/plain;charset=utf-8"), zx("text/plain"));
}

static Value transfer_uri(void) {
  return zx_list(zx("text/uri-list"), zx("application/vnd.portal.filetransfer"),
                 zx("application/vnd.portal.files"));
}

// GdkPixbuf loader MIME order on the reference system, PNG first.
static Value transfer_image(int writable) {
  Value a = zx_list(zx("image/png"), zx("image/jpeg"));
  if (!writable) {
    zxv_append(a, zx("application/x-navi-animation"));
  }
  zxv_append(a, zx("image/bmp"));
  zxv_append(a, zx("image/x-bmp"));
  zxv_append(a, zx("image/x-MS-bmp"));
  if (!writable) {
    zxv_append(a, zx("image/gif"));
    zxv_append(a, zx("image/x-icns"));
  }
  zxv_append(a, zx("image/x-icon"));
  zxv_append(a, zx("image/x-ico"));
  zxv_append(a, zx("image/x-win-bitmap"));
  zxv_append(a, zx("image/vnd.microsoft.icon"));
  zxv_append(a, zx("application/ico"));
  zxv_append(a, zx("image/ico"));
  zxv_append(a, zx("image/icon"));
  zxv_append(a, zx("text/ico"));
  if (!writable) {
    zxv_append(a, zx("image/x-portable-anymap"));
    zxv_append(a, zx("image/x-portable-bitmap"));
    zxv_append(a, zx("image/x-portable-graymap"));
    zxv_append(a, zx("image/x-portable-pixmap"));
    zxv_append(a, zx("image/x-quicktime"));
    zxv_append(a, zx("image/qtif"));
    zxv_append(a, zx("image/x-tga"));
  }
  zxv_append(a, zx("image/tiff"));
  zxv_append(a, zx("image/webp"));
  zxv_append(a, zx("audio/x-riff"));
  if (!writable) {
    zxv_append(a, zx("image/x-xbitmap"));
    zxv_append(a, zx("image/x-xpixmap"));
    zxv_append(a, zx("image/svg+xml"));
    zxv_append(a, zx("image/svg"));
    zxv_append(a, zx("image/svg-xml"));
    zxv_append(a, zx("image/vnd.adobe.svg+xml"));
    zxv_append(a, zx("text/xml-svg"));
    zxv_append(a, zx("image/svg+xml-compressed"));
  }
  return a;
}

static void transfer_add(Value l, Value atoms, double info) {
  for (int i = 0; i < zxv_length(atoms); i++) {
    api_target_list_add(l, zx_get(atoms, i), 0, info);
  }
}

static void api_target_list_add_text_targets(Value l, double info) {
  transfer_add(l, transfer_text(), info);
}

static void api_target_list_add_image_targets(Value l, double info, double writable) {
  transfer_add(l, transfer_image(writable), info);
}

static void api_target_list_add_uri_targets(Value l, double info) {
  transfer_add(l, transfer_uri(), info);
}

static void api_target_list_add_rich_text_targets(Value l, double info,
                                                  double deserialize, Value b) {
  transfer_add(l,
               deserialize ? api_text_buffer_get_deserialize_formats(b)
                           : api_text_buffer_get_serialize_formats(b),
               info);
}

static int transfer_has(Value a, int n, Value atoms) {
  for (int i = 0; i < n && i < zxv_length(a); i++) {
    if (zxv_index(atoms, zx_get(a, i), 0) >= 0) {
      return 1;
    }
  }
  return 0;
}

static double api_targets_include_text(Value a, double n) {
  return transfer_has(a, n, transfer_text());
}

static double api_targets_include_uri(Value a, double n) {
  return transfer_has(a, n, transfer_uri());
}

static double api_targets_include_image(Value a, double n, double writable) {
  return transfer_has(a, n, transfer_image(writable));
}

static double api_targets_include_rich_text(Value a, double n, Value b) {
  return transfer_has(a, n, api_text_buffer_get_deserialize_formats(b));
}

static Value transfer_data(Value display, Value selection, Value target) {
  return zx_props("display", display, "selection", selection, "target", target, "type",
                  zx_null(), "format", 0, "data", zx_null(), "length", -1, "pixbuf",
                  zx_null());
}

static Value transfer_copy(Value a) {
  return zxv_is_array(a) ? zxv_range(a, 0, zxv_length(a)) : a;
}

static Value api_selection_data_copy(Value d) {
  Value v =
      transfer_data(zx_get(d, "display"), zx_get(d, "selection"), zx_get(d, "target"));
  zx_set(v, "type", zx_get(d, "type"));
  zx_set(v, "format", zx_get(d, "format"));
  zx_set(v, "data", transfer_copy(zx_get(d, "data")));
  zx_set(v, "length", zx_get(d, "length"));
  zx_set(v, "pixbuf", zx_get(d, "pixbuf"));
  return v;
}

static void api_selection_data_free(Value d) {
  zx_set(d, "data", zx_null());
  zx_set(d, "pixbuf", zx_null());
  zx_set(d, "length", -1);
}

static Value api_selection_data_get_selection(Value d) {
  return zx_get(d, "selection");
}

static Value api_selection_data_get_display(Value d) {
  return zx_get(d, "display");
}

static Value api_selection_data_get_target(Value d) {
  return zx_get(d, "target");
}

static Value api_selection_data_get_data_type(Value d) {
  return zx_get(d, "type");
}

static double api_selection_data_get_format(Value d) {
  return zx_number(zx_get(d, "format"));
}

static double api_selection_data_get_length(Value d) {
  return zx_number(zx_get(d, "length"));
}

static Value api_selection_data_get_data(Value d) {
  return zx_get(d, "data");
}

static Value api_selection_data_get_data_with_length(Value d) {
  return zx_props("data", zx_get(d, "data"), "length", zx_get(d, "length"));
}

static Value api_selection_data_get_targets(Value d) {
  return zx_equal(zx_get(d, "type"), zx("ATOM")) &&
                 api_selection_data_get_format(d) == 32
             ? transfer_copy(zx_get(d, "data"))
             : zx_null();
}

static void api_selection_data_set(Value d, Value type, double format, Value data,
                                   double length) {
  zx_set(d, "type", type);
  zx_set(d, "format", format);
  zx_set(d, "length", length);
  zx_set(d, "pixbuf", zx_null());
  if (length < 0) {
    data = zx_null();
  } else if (zxv_is_string(data)) {
    data = zxv_units(data, 0, utf8_extent(data, length, 0));
  } else if (zxv_is_array(data)) {
    data = zxv_range(data, 0, length < zxv_length(data) ? length : zxv_length(data));
  }
  zx_set(d, "data", data);
}

static Value transfer_lines(Value s, int encode, int ascii) {
  Value out = zx("");
  int start = 0;
  for (int i = 0; i < zxv_length(s); i++) {
    int c = zxv_char_code(s, i);
    if (c == 13 || c == 10 || (ascii && c > 127)) {
      out = zx_join(out, zxv_units(s, start, i - start));
      if (c == 13 || c == 10) {
        if (c == 13 && zxv_char_code(s, i + 1) == 10) {
          i++;
        }
        out = zx_join(out, encode ? zx("\r\n") : zx("\n"));
      } else {
        Value hex = zx("0123456789abcdef");
        out = zx_join(out, "\\u", zxv_units(hex, c >> 12, 1),
                      zxv_units(hex, (c >> 8) & 15, 1),
                      zxv_units(hex, (c >> 4) & 15, 1), zxv_units(hex, c & 15, 1));
      }
      start = i + 1;
    }
  }
  return zx_join(out, zxv_units(s, start, zxv_length(s) - start));
}

static double api_selection_data_set_text(Value d, Value text, double n) {
  Value t = zx_get(d, "target");
  int i = zxv_index(transfer_text(), t, 0);
  if (i < 0) {
    return 0;
  }
  text = zxv_units(text, 0, utf8_extent(text, n, 0));
  if (i == 2) {
    t = zx("COMPOUND_TEXT");
  }
  if (i >= 4) {
    text = transfer_lines(text, 1, i == 5);
  }
  api_selection_data_set(d, t, 8, text, utf8_extent(text, -1, 1));
  if (i > 0 && i < 4) {
    zx_set(d, "length", zxv_length(text));
  }
  return 1;
}

static Value api_selection_data_get_text(Value d) {
  Value s = zx_get(d, "data");
  int i = zxv_index(transfer_text(), zx_get(d, "type"), 0);
  if (i < 0 || !zxv_is_string(s)) {
    return zx_null();
  }
  return i >= 4 ? transfer_lines(s, 0, 0) : s;
}

static double api_selection_data_set_uris(Value d, Value uris) {
  if (!zx_equal(zx_get(d, "target"), zx("text/uri-list"))) {
    return 0;
  }
  Value s = zx("");
  for (int i = 0; i < zxv_length(uris); i++) {
    s = zx_join(s, zx_get(uris, i), "\r\n");
  }
  api_selection_data_set(d, zx("text/uri-list"), 8, s, utf8_extent(s, -1, 1));
  return 1;
}

static Value api_selection_data_get_uris(Value d) {
  Value s = zx_get(d, "data");
  if (!zx_equal(zx_get(d, "type"), zx("text/uri-list")) || !zxv_is_string(s)) {
    return zx_null();
  }
  Value a = zx_array();
  int start = 0;
  for (int i = 0; i <= zxv_length(s); i++) {
    if (i == zxv_length(s) || zxv_char_code(s, i) == 10) {
      int end = i;
      if (zxv_char_code(s, start) != 35) {
        while (start < end && zxv_char_code(s, start) <= 32) {
          start++;
        }
        while (end > start && zxv_char_code(s, end - 1) <= 32) {
          end--;
        }
        if (end > start) {
          zxv_append(a, zxv_units(s, start, end - start));
        }
      }
      start = i + 1;
    }
  }
  return a;
}

// ZX pixbufs carry an image resource and optionally its encoded bytes.
static double api_selection_data_set_pixbuf(Value d, Value p) {
  Value t = zx_get(d, "target");
  if (zxv_index(transfer_image(1), t, 0) < 0) {
    return 0;
  }
  Value bytes = zx_get(p, "bytes");
  if (!zxv_truth(bytes)) {
    bytes = zx_get(p, "src");
  }
  api_selection_data_set(d, t, 8, bytes, zxv_truth(bytes) ? zxv_length(bytes) : 0);
  zx_set(d, "pixbuf", p);
  return 1;
}

static Value api_selection_data_get_pixbuf(Value d) {
  return zx_get(d, "pixbuf");
}

static Value transfer_clipboards, transfer_display;

static Value api_clipboard_get_for_display(Value display, Value selection) {
  if (!zxv_truth(transfer_clipboards)) {
    transfer_clipboards = zx_array();
    transfer_display = zx_object();
  }
  if (!zxv_truth(display)) {
    display = transfer_display;
  }
  if (!zxv_truth(selection)) {
    selection = zx("CLIPBOARD");
  }
  for (int i = 0; i < zxv_length(transfer_clipboards); i++) {
    Value c = zx_get(transfer_clipboards, i);
    if (zx_equal(display, zx_get(c, "display")) &&
        zx_equal(selection, zx_get(c, "selection"))) {
      return c;
    }
  }
  Value c = zx_props("display", display, "selection", selection, "provider", zx_null());
  zxv_append(transfer_clipboards, c);
  return c;
}

static Value api_clipboard_get(Value selection) {
  return api_clipboard_get_for_display(zx_null(), selection);
}

static Value api_clipboard_get_default(Value display) {
  return api_clipboard_get_for_display(display, zx("CLIPBOARD"));
}

static Value api_clipboard_get_display(Value c) {
  return zx_get(c, "display");
}

static Value api_clipboard_get_selection(Value c) {
  return zx_get(c, "selection");
}

static Value api_clipboard_get_owner(Value c) {
  Value p = zx_get(c, "provider");
  return zxv_truth(p) ? zx_get(p, "owner") : zx_null();
}

static void api_clipboard_clear(Value c) {
  Value p = zx_get(c, "provider");
  if (!zxv_truth(p)) {
    return;
  }
  zx_set(c, "provider", zx_null());
  Value cb = zx_get(p, "clear");
  if (zxv_truth(cb)) {
    zx_call(cb, c, zx_get(p, "data"));
  }
}

static Value transfer_offer(Value c, Value l, Value owner) {
  if (!zxv_truth(owner) || !zx_equal(owner, api_clipboard_get_owner(c))) {
    api_clipboard_clear(c);
  }
  Value p = zx_props("list", l, "owner", owner, "clear", zx_null(), "get", zx_null());
  zx_set(c, "provider", p);
  return p;
}

static double transfer_provider(Value c, Value a, double n, Value get, Value clear,
                                Value data, int owned) {
  if (!zxv_truth(get) || n <= 0) {
    return 0;
  }
  Value p = transfer_offer(c, api_target_list_new(a, n), owned ? data : zx_null());
  zx_set(p, "get", get);
  zx_set(p, "clear", clear);
  zx_set(p, "data", data);
  return 1;
}

static double api_clipboard_set_with_data(Value c, Value a, double n, Value get,
                                          Value clear, Value data) {
  return transfer_provider(c, a, n, get, clear, data, 0);
}

static double api_clipboard_set_with_owner(Value c, Value a, double n, Value get,
                                           Value clear, Value owner) {
  return transfer_provider(c, a, n, get, clear, owner, 1);
}

static void api_clipboard_set_can_store(Value c, Value a, double n) {
  Value p = zx_get(c, "provider");
  if (zxv_truth(p) && zx_equal(zx_get(c, "selection"), zx("CLIPBOARD"))) {
    zx_set(p, "store", n > 0 ? api_target_list_new(a, n) : zx_get(p, "list"));
  }
}

static void api_clipboard_set_text(Value c, Value s, double n) {
  Value l = api_target_list_new(zx_null(), 0);
  api_target_list_add_text_targets(l, 0);
  Value p = transfer_offer(c, l, zx_null());
  zx_set(p, "text", zxv_units(s, 0, utf8_extent(s, n, 0)));
  api_clipboard_set_can_store(c, zx_null(), 0);
}

static void api_clipboard_set_image(Value c, Value image) {
  Value l = api_target_list_new(zx_null(), 0);
  api_target_list_add_image_targets(l, 0, 1);
  Value p = transfer_offer(c, l, zx_null());
  zx_set(p, "image", image);
  api_clipboard_set_can_store(c, zx_null(), 0);
}

static Value api_clipboard_wait_for_targets(Value c) {
  Value p = zx_get(c, "provider");
  if (!zxv_truth(p)) {
    return zx_null();
  }
  Value a = zx_list(zx("TIMESTAMP"), zx("TARGETS"), zx("MULTIPLE"));
  if (zxv_truth(zx_get(p, "store"))) {
    zxv_append(a, zx("SAVE_TARGETS"));
  }
  Value entries = zx_get(zx_get(p, "list"), "entries");
  for (int i = 0; i < zxv_length(entries); i++) {
    zxv_append(a, zx_get(zx_get(entries, i), "target"));
  }
  return a;
}

static double api_clipboard_wait_is_target_available(Value c, Value t) {
  Value a = api_clipboard_wait_for_targets(c);
  return zxv_truth(a) && zxv_index(a, t, 0) >= 0;
}

static Value transfer_request(Value c, Value t) {
  Value d = transfer_data(zx_get(c, "display"), zx_get(c, "selection"), t),
        p = zx_get(c, "provider");
  if (!zxv_truth(p)) {
    return d;
  }
  if (zx_equal(t, zx("TARGETS"))) {
    Value a = api_clipboard_wait_for_targets(c);
    api_selection_data_set(d, zx("ATOM"), 32, a, 8 * zxv_length(a));
    return d;
  }
  Value info = api_target_list_find(zx_get(p, "list"), t);
  if (!zxv_is_number(info)) {
    return d;
  }
  Value get = zx_get(p, "get");
  if (zxv_truth(get)) {
    zx_call(get, c, d, info, zx_get(p, "data"));
  } else if (zxv_is_string(zx_get(p, "text"))) {
    api_selection_data_set_text(d, zx_get(p, "text"), -1);
  } else {
    api_selection_data_set_pixbuf(d, zx_get(p, "image"));
  }
  return d;
}

static Value api_clipboard_wait_for_contents(Value c, Value t) {
  Value d = transfer_request(c, t);
  return api_selection_data_get_length(d) < 0 ? zx_null() : d;
}

static void api_clipboard_store(Value c) {
  Value p = zx_get(c, "provider");
  if (!zxv_truth(p) || !zxv_truth(zx_get(p, "store"))) {
    return;
  }
  Value entries = zx_get(zx_get(p, "store"), "entries"), saved = zx_array();
  for (int i = 0; i < zxv_length(entries); i++) {
    Value d = api_clipboard_wait_for_contents(c, zx_get(zx_get(entries, i), "target"));
    if (zxv_truth(d)) {
      zxv_append(saved, d);
    }
    if (!zx_equal(p, zx_get(c, "provider"))) {
      return;
    }
  }
  zx_set(c, "stored", saved);
}

static Value api_clipboard_wait_for_text(Value c) {
  Value a = zx_list(zx("UTF8_STRING"), zx("COMPOUND_TEXT"), zx("STRING"));
  for (int i = 0; i < 3; i++) {
    Value s = api_selection_data_get_text(transfer_request(c, zx_get(a, i)));
    if (zxv_is_string(s)) {
      return s;
    }
  }
  return zx_null();
}

static Value api_clipboard_wait_for_uris(Value c) {
  return api_selection_data_get_uris(transfer_request(c, zx("text/uri-list")));
}

static Value api_clipboard_wait_for_image(Value c) {
  Value a =
      zx_list(zx("image/png"), zx("image/jpeg"), zx("image/gif"), zx("image/bmp"));
  for (int i = 0; i < 4; i++) {
    Value p = api_selection_data_get_pixbuf(transfer_request(c, zx_get(a, i)));
    if (zxv_truth(p)) {
      return p;
    }
  }
  return zx_null();
}

static Value api_clipboard_wait_for_rich_text(Value c, Value b) {
  Value a = api_text_buffer_get_deserialize_formats(b);
  for (int i = 0; i < zxv_length(a); i++) {
    Value d = api_clipboard_wait_for_contents(c, zx_get(a, i));
    if (zxv_truth(d)) {
      Value r = api_selection_data_get_data_with_length(d);
      zx_set(r, "format", zx_get(a, i));
      return r;
    }
  }
  return zx_null();
}

static void api_clipboard_request_contents(Value c, Value t, Value cb, Value data) {
  zx_call(cb, c, transfer_request(c, t), data);
}

static void api_clipboard_request_targets(Value c, Value cb, Value data) {
  Value a = api_clipboard_wait_for_targets(c);
  zx_call(cb, c, a, zxv_truth(a) ? zxv_length(a) : 0, data);
}

static void api_clipboard_request_rich_text(Value c, Value b, Value cb, Value data) {
  Value r = api_clipboard_wait_for_rich_text(c, b);
  if (zxv_truth(r)) {
    zx_call(cb, c, zx_get(r, "format"), zx_get(r, "data"), zx_get(r, "length"), data);
  } else {
    zx_call(cb, c, zx_null(), zx_null(), 0, data);
  }
}

static double api_clipboard_wait_is_text_available(Value c) {
  Value a = api_clipboard_wait_for_targets(c);
  return zxv_truth(a) && api_targets_include_text(a, zxv_length(a));
}

static double api_selection_data_targets_include_text(Value d) {
  Value a = api_selection_data_get_targets(d);
  return zxv_truth(a) && api_targets_include_text(a, zxv_length(a));
}

static void api_clipboard_request_text(Value c, Value cb, Value data) {
  zx_call(cb, c, api_clipboard_wait_for_text(c), data);
}

static double api_clipboard_wait_is_image_available(Value c) {
  Value a = api_clipboard_wait_for_targets(c);
  return zxv_truth(a) && api_targets_include_image(a, zxv_length(a), 0);
}

static double api_selection_data_targets_include_image(Value d, double writable) {
  Value a = api_selection_data_get_targets(d);
  return zxv_truth(a) && api_targets_include_image(a, zxv_length(a), writable);
}

static void api_clipboard_request_image(Value c, Value cb, Value data) {
  zx_call(cb, c, api_clipboard_wait_for_image(c), data);
}

static double api_clipboard_wait_is_uris_available(Value c) {
  Value a = api_clipboard_wait_for_targets(c);
  return zxv_truth(a) && api_targets_include_uri(a, zxv_length(a));
}

static double api_selection_data_targets_include_uri(Value d) {
  Value a = api_selection_data_get_targets(d);
  return zxv_truth(a) && api_targets_include_uri(a, zxv_length(a));
}

static void api_clipboard_request_uris(Value c, Value cb, Value data) {
  zx_call(cb, c, api_clipboard_wait_for_uris(c), data);
}

static double api_clipboard_wait_is_rich_text_available(Value c, Value b) {
  Value a = api_clipboard_wait_for_targets(c);
  return zxv_truth(a) && api_targets_include_rich_text(a, zxv_length(a), b);
}

static double api_selection_data_targets_include_rich_text(Value d, Value b) {
  Value a = api_selection_data_get_targets(d);
  return zxv_truth(a) && api_targets_include_rich_text(a, zxv_length(a), b);
}

static double api_drag_check_threshold(Value w, double x, double y, double u,
                                       double v) {
  double n = zx_number(control_get(w, zx("gtk_dnd_drag_threshold"), zx(8)));
  return u - x > n || x - u > n || v - y > n || y - v > n;
}

static void transfer_list(Value w, Value key, Value l) {
  Value old = zx_get(w, key);
  if (zxv_truth(l)) {
    api_target_list_ref(l);
  }
  if (zxv_truth(old)) {
    api_target_list_unref(old);
  }
  zx_set(w, key, l);
}

static void transfer_site(Value w, Value key, Value a, double n) {
  Value l = zxv_truth(a) ? api_target_list_new(a, n) : zx_null();
  transfer_list(w, key, l);
  if (zxv_truth(l)) {
    api_target_list_unref(l);
  }
}

static void api_drag_dest_set(Value w, double flags, Value a, double n,
                              double actions) {
  transfer_site(w, zx("destList"), a, n);
  zx_set(w, "destFlags", flags);
  zx_set(w, "destActions", actions);
  zx_set(w, "destProxy", zx_null());
}

static void api_drag_dest_set_proxy(Value w, Value window, double protocol,
                                    double coords) {
  api_drag_dest_set(w, 0, zx_null(), 0, 0);
  zx_set(w, "destProxy",
         zx_props("window", window, "protocol", protocol, "coords", coords));
}

static void api_drag_dest_set_track_motion(Value w, double enabled) {
  zx_set(w, "destTrack", enabled != 0);
}

static double api_drag_dest_get_track_motion(Value w) {
  return zxv_truth(zx_get(w, "destTrack"));
}

static void api_drag_dest_unset(Value w) {
  transfer_list(w, zx("destList"), zx_null());
  zx_set(w, "destTrack", 0);
  zx_set(w, "destProxy", zx_null());
  zx_set(w, "destFlags", 0);
  zx_set(w, "destActions", 0);
}

static void api_drag_source_set(Value w, double buttons, Value a, double n,
                                double actions) {
  transfer_site(w, zx("sourceList"), a, n);
  zx_set(w, "sourceButtons", buttons);
  zx_set(w, "sourceActions", actions);
}

static void api_drag_source_unset(Value w) {
  transfer_list(w, zx("sourceList"), zx_null());
  zx_set(w, "sourceButtons", 0);
  zx_set(w, "sourceActions", 0);
  zx_set(w, "sourceIcon", zx_null());
}

static Value transfer_ensure(Value w, Value key) {
  Value l = zx_get(w, key);
  if (!zxv_truth(l)) {
    l = api_target_list_new(zx_null(), 0);
    zx_set(w, key, l);
  }
  return l;
}

static Value api_drag_source_get_target_list(Value w) {
  return control_get(w, zx("sourceList"), zx_null());
}

static void api_drag_source_set_target_list(Value w, Value l) {
  transfer_list(w, zx("sourceList"), l);
}

static void api_drag_source_add_text_targets(Value w) {
  api_target_list_add_text_targets(transfer_ensure(w, zx("sourceList")), 0);
}

static void api_drag_source_add_uri_targets(Value w) {
  api_target_list_add_uri_targets(transfer_ensure(w, zx("sourceList")), 0);
}

static void api_drag_source_add_image_targets(Value w) {
  api_target_list_add_image_targets(transfer_ensure(w, zx("sourceList")), 0, 1);
}

static Value api_drag_dest_get_target_list(Value w) {
  return control_get(w, zx("destList"), zx_null());
}

static void api_drag_dest_set_target_list(Value w, Value l) {
  transfer_list(w, zx("destList"), l);
}

static void api_drag_dest_add_text_targets(Value w) {
  api_target_list_add_text_targets(transfer_ensure(w, zx("destList")), 0);
}

static void api_drag_dest_add_uri_targets(Value w) {
  api_target_list_add_uri_targets(transfer_ensure(w, zx("destList")), 0);
}

static void api_drag_dest_add_image_targets(Value w) {
  api_target_list_add_image_targets(transfer_ensure(w, zx("destList")), 0, 0);
}

static void api_drag_source_set_icon_name(Value w, Value icon) {
  zx_set(w, "sourceIcon", zx_props("kind", "name", "icon", icon));
}

static void api_drag_set_icon_name(Value c, Value icon, double x, double y) {
  zx_set(c, "dragIcon", zx_props("kind", "name", "icon", icon, "x", x, "y", y));
}

static void api_drag_source_set_icon_stock(Value w, Value icon) {
  zx_set(w, "sourceIcon", zx_props("kind", "stock", "icon", icon));
}

static void api_drag_set_icon_stock(Value c, Value icon, double x, double y) {
  zx_set(c, "dragIcon", zx_props("kind", "stock", "icon", icon, "x", x, "y", y));
}

static void api_drag_source_set_icon_pixbuf(Value w, Value icon) {
  zx_set(w, "sourceIcon", zx_props("kind", "pixbuf", "icon", icon));
}

static void api_drag_set_icon_pixbuf(Value c, Value icon, double x, double y) {
  zx_set(c, "dragIcon", zx_props("kind", "pixbuf", "icon", icon, "x", x, "y", y));
}

static void api_drag_source_set_icon_gicon(Value w, Value icon) {
  zx_set(w, "sourceIcon", zx_props("kind", "gicon", "icon", icon));
}

static void api_drag_set_icon_gicon(Value c, Value icon, double x, double y) {
  zx_set(c, "dragIcon", zx_props("kind", "gicon", "icon", icon, "x", x, "y", y));
}

static void api_drag_set_icon_widget(Value c, Value icon, double x, double y) {
  zx_set(c, "dragIcon", zx_props("kind", "widget", "icon", icon, "x", x, "y", y));
}

static void api_drag_set_icon_surface(Value c, Value icon) {
  zx_set(c, "dragIcon", zx_props("kind", "surface", "icon", icon));
}

static void api_drag_set_icon_default(Value c) {
  zx_set(c, "dragIcon", zx_null());
}

static void api_drag_highlight(Value w) {
  zx_set(w, "dragHighlight", 1);
  invalidate_paint(w);
}

static void api_drag_unhighlight(Value w) {
  zx_set(w, "dragHighlight", 0);
  invalidate_paint(w);
}

static Value api_drag_begin_with_coordinates(Value w, Value l, double actions,
                                             double button, Value event, double x,
                                             double y) {
  if (!zxv_truth(l)) {
    return zx_null();
  }
  Value c = zx_props("source", w, "targets", api_target_table_new_from_list(l),
                     "actions", actions, "button", button, "event", event, "x", x, "y",
                     y, "dragIcon", zx_get(w, "sourceIcon"));
  dispatch(w, zx("drag-begin"), 1, c, zx_null(), zx_null());
  return c;
}

static Value api_drag_begin(Value w, Value l, double actions, double button,
                            Value event) {
  return api_drag_begin_with_coordinates(w, l, actions, button, event, -1, -1);
}

static Value api_drag_get_source_widget(Value c) {
  return zx_get(c, "source");
}

static Value api_drag_dest_find_target(Value w, Value c, Value l) {
  if (!zxv_truth(l)) {
    l = api_drag_dest_get_target_list(w);
  }
  if (!zxv_truth(l)) {
    return zx_null();
  }
  Value a = zx_get(l, "entries"), src = api_drag_get_source_widget(c),
        targets = zx_get(c, "targets");
  for (int i = 0; i < zxv_length(a); i++) {
    Value e = zx_get(a, i), t = zx_get(e, "target");
    int f = zx_number(zx_get(e, "flags"));
    if (((f & 1) && !zxv_truth(src)) || ((f & 2) && !zx_equal(src, w)) ||
        ((f & 4) && zxv_truth(src)) || ((f & 8) && zx_equal(src, w))) {
      continue;
    }
    for (int j = 0; j < zxv_length(targets); j++) {
      if (zx_equal(t, zx_get(zx_get(targets, j), "target"))) {
        return t;
      }
    }
  }
  return zx_null();
}

static void api_drag_finish(Value c, double success, double remove, double time) {
  Value w = api_drag_get_source_widget(c);
  if (!zxv_truth(w) || zxv_truth(zx_get(c, "finished"))) {
    return;
  }
  zx_set(c, "finished", 1);
  zx_set(c, "success", success);
  zx_set(c, "time", time);
  if (success && remove) {
    dispatch(w, zx("drag-data-delete"), 1, c, zx_null(), zx_null());
  }
  if (!success) {
    dispatch(w, zx("drag-failed"), 2, c, control_get(c, zx("failure"), zx(1)),
             zx_null());
  }
  dispatch(w, zx("drag-end"), 1, c, zx_null(), zx_null());
  zx_set(c, "source", zx_null());
}

static void api_drag_cancel(Value c) {
  zx_set(c, "failure", 2);
  api_drag_finish(c, 0, 0, 0);
}

// Data signals have more parameters than the common widget signal dispatcher.
static void transfer_signal(Value w, int receive, Value c, Value d, Value info,
                            double time) {
  Value handlers = zx_get(w, "handlers");
  if (!zxv_truth(handlers)) {
    return;
  }
  Value a = transfer_copy(handlers),
        name = receive ? zx("drag-data-received") : zx("drag-data-get");
  for (int after = 0; after < 2; after++) {
    for (int i = 0; i < zxv_length(a); i++) {
      Value h = zx_get(a, i), cb = zx_get(h, "callback");
      if (!zxv_truth(cb) || zxv_truth(zx_get(h, "blocked")) ||
          zx_number(zx_get(h, "after")) != after ||
          !zx_equal(zx_get(h, "name"), name)) {
        continue;
      }
      if (receive) {
        zx_call(cb, w, c, zx_get(c, "x"), zx_get(c, "y"), d, info, time,
                zx_get(h, "data"));
      } else {
        zx_call(cb, w, c, d, info, time, zx_get(h, "data"));
      }
    }
  }
}

static void api_drag_get_data(Value w, Value c, Value t, double time) {
  Value src = api_drag_get_source_widget(c);
  if (!zxv_truth(src)) {
    return;
  }
  Value d = transfer_data(api_clipboard_get_display(api_clipboard_get(zx_null())),
                          zx("XdndSelection"), t);
  Value a = zx_get(c, "targets"),
        info = api_target_list_find(zx_props("entries", a), t);
  if (zxv_is_number(info)) {
    transfer_signal(src, 0, c, d, info, time);
  }
  Value l = api_drag_dest_get_target_list(w);
  info = zxv_truth(l) ? api_target_list_find(l, t) : zx(0);
  if (zxv_is_number(info)) {
    transfer_signal(w, 1, c, d, info, time);
  }
}
#endif
