// GTK 3.24.49 file and recent filters share rule evaluation but use different
// field masks. ZX holds the records and callbacks, without GTK/GIO dependencies.
#include <stdlib.h>
#include <stdio.h>
#include <string.h>

static int chooser_next(Value s, int i) {
  int c = zxv_char_code(s, i);
  return i + ((c >= 55296 && c <= 56319 && i + 1 < zxv_length(s)) ? 2 : 1);
}

// Retry the most recent star iteratively, including bracket ranges and escapes.
static int chooser_glob(Value pattern, Value text) {
  int p = 0, t = 0, star = -1, retry = 0, n = zxv_length(pattern), m = zxv_length(text);
  while (t < m) {
    int c = p < n ? zxv_char_code(pattern, p) : -1, ch = zxv_char_code(text, t),
        match = 0;
    if (c == '*') {
      star = ++p;
      retry = t;
      continue;
    }
    if (c == '?') {
      p++;
      match = 1;
    } else if (c == '[') {
      int j = p + 1, neg = j < n && (zxv_char_code(pattern, j) == '!' ||
                                     zxv_char_code(pattern, j) == '^');
      j += neg;
      while (j < n && zxv_char_code(pattern, j) != ']') {
        int lo = zxv_char_code(pattern, j++), hi = lo;
        if (j + 1 < n && zxv_char_code(pattern, j) == '-' &&
            zxv_char_code(pattern, j + 1) != ']') {
          hi = zxv_char_code(pattern, j + 1);
          j += 2;
        }
        if (ch >= lo && ch <= hi) {
          match = 1;
        }
      }
      if (j < n) {
        p = j + 1;
        match = match != neg;
      } else {
        match = 0;
      }
    } else if (p < n) {
      if (c == '\\' && p + 1 < n) {
        p++;
      }
      int end = chooser_next(pattern, p);
      match = zx_equal(zxv_units(pattern, p, end - p),
                       zxv_units(text, t, chooser_next(text, t) - t));
      p = end;
    }
    if (match) {
      t = chooser_next(text, t);
    } else if (star >= 0) {
      retry = chooser_next(text, retry);
      t = retry;
      p = star;
    } else {
      return 0;
    }
  }
  while (p < n && zxv_char_code(pattern, p) == '*') {
    p++;
  }
  return p == n;
}

static void chooser_rule(Value f, int mask, int type, Value arg, Value data,
                         Value destroy) {
  zxv_append(member_list(f, zx("rules")),
             zx_props("mask", mask, "type", type, "arg", arg, "data", data, "destroy",
                      destroy));
  zx_set(f, "needed", (int)metric(f, zx("needed")) | mask);
}

static Value chooser_pixbuf_types(void) {
  return zx_list(
      "image/png", "image/jpeg", "application/x-navi-animation", "image/bmp",
      "image/x-bmp", "image/x-MS-bmp", "image/gif", "image/x-icns", "image/x-icon",
      "image/x-ico", "image/x-win-bitmap", "image/vnd.microsoft.icon",
      "application/ico", "image/ico", "image/icon", "text/ico",
      "image/x-portable-anymap", "image/x-portable-bitmap", "image/x-portable-graymap",
      "image/x-portable-pixmap", "image/x-quicktime", "image/qtif", "image/x-tga",
      "image/tiff", "image/webp", "audio/x-riff", "image/x-xbitmap", "image/x-xpixmap",
      "image/svg+xml", "image/svg", "image/svg-xml", "image/vnd.adobe.svg+xml",
      "text/xml-svg", "image/svg+xml-compressed");
}

static int chooser_mime(Value mime, Value arg) {
  if (zx_equal(mime, arg)) {
    return 1;
  }
  int n = zxv_length(arg);
  if (n >= 2 && zx_equal(zxv_units(arg, n - 2, 2), zx("/*"))) {
    return zx_equal(zxv_units(mime, 0, n - 1), zxv_units(arg, 0, n - 1));
  }
  if (zx_equal(arg, zx("text/plain"))) {
    return zx_equal(zxv_units(mime, 0, 5), zx("text/"));
  }
  return zx_equal(arg, zx("application/octet-stream"));
}

static double chooser_matches(Value f, Value info) {
  Value rules = member_list(f, zx("rules"));
  int flags = metric(info, zx("contains"));
  for (int i = 0; i < zxv_length(rules); i++) {
    Value r = zx_get(rules, i), a = zx_get(r, "arg"), mime = zx_get(info, "mime_type"),
          display = zx_get(info, "display_name");
    int mask = metric(r, zx("mask")), kind = metric(r, zx("type"));
    if ((flags & mask) != mask) {
      continue;
    }
    if (kind == 0 && zxv_is_string(display) && chooser_glob(a, display)) {
      return 1;
    }
    if (kind == 1 && zxv_is_string(mime) && chooser_mime(mime, a)) {
      return 1;
    }
    if (kind == 2 && zxv_index(chooser_pixbuf_types(), mime, 0) >= 0) {
      return 1;
    }
    if (kind == 3 && zxv_truth(zx_call(a, info, zx_get(r, "data")))) {
      return 1;
    }
    if (kind == 4 || kind == 5) {
      Value list = zx_get(info, kind == 4 ? zx("applications") : zx("groups"));
      if (zxv_is_array(list) && zxv_index(list, a, 0) >= 0) {
        return 1;
      }
    }
    if (kind == 6 && metric(info, zx("age")) >= 0 &&
        metric(info, zx("age")) < zx_number(a)) {
      return 1;
    }
  }
  return 0;
}

static double api_file_filter_get_needed(Value f) {
  return metric(f, zx("needed"));
}

static double api_file_filter_filter(Value f, Value info) {
  return chooser_matches(f, info);
}

static void api_file_filter_add_custom(Value f, double needed, Value fn, Value data,
                                       Value destroy) {
  chooser_rule(f, needed, 3, fn, data, destroy);
}

static void api_file_filter_add_pattern(Value f, Value arg) {
  chooser_rule(f, 4, 0, arg, zx_null(), zx_null());
}

static void api_file_filter_add_mime_type(Value f, Value arg) {
  chooser_rule(f, 8, 1, arg, zx_null(), zx_null());
}

static void api_file_filter_add_pixbuf_formats(Value f) {
  chooser_rule(f, 8, 2, zx_null(), zx_null(), zx_null());
}

static double api_recent_filter_get_needed(Value f) {
  return metric(f, zx("needed"));
}

static double api_recent_filter_filter(Value f, Value info) {
  return chooser_matches(f, info);
}

static void api_recent_filter_add_custom(Value f, double needed, Value fn, Value data,
                                         Value destroy) {
  chooser_rule(f, needed, 3, fn, data, destroy);
}

static void api_recent_filter_add_pattern(Value f, Value arg) {
  chooser_rule(f, 2, 0, arg, zx_null(), zx_null());
}

static void api_recent_filter_add_mime_type(Value f, Value arg) {
  chooser_rule(f, 4, 1, arg, zx_null(), zx_null());
}

static void api_recent_filter_add_pixbuf_formats(Value f) {
  chooser_rule(f, 4, 2, zx_null(), zx_null(), zx_null());
}

static void api_recent_filter_add_application(Value f, Value arg) {
  chooser_rule(f, 8, 4, arg, zx_null(), zx_null());
}

static void api_recent_filter_add_group(Value f, Value arg) {
  chooser_rule(f, 16, 5, arg, zx_null(), zx_null());
}

static void api_recent_filter_add_age(Value f, double n) {
  chooser_rule(f, 32, 6, zx(n), zx_null(), zx_null());
}

static Value api_file_filter_to_gvariant(Value f) {
  Value rules = member_list(f, zx("rules")), out = zx_array();
  for (int i = 0; i < zxv_length(rules); i++) {
    Value r = zx_get(rules, i);
    int k = metric(r, zx("type"));
    if (k < 2) {
      zxv_append(out, zx_list(k, zx_get(r, "arg")));
    } else if (k == 2) {
      Value types = chooser_pixbuf_types();
      for (int j = 0; j < zxv_length(types); j++) {
        zxv_append(out, zx_list(1, zx_get(types, j)));
      }
    }
  }
  return zx_list(api_file_filter_get_name(f), out);
}

static Value api_file_filter_new_from_gvariant(Value d) {
  Value f = api_file_filter_new(), rules = zx_get(d, 1);
  api_file_filter_set_name(f, zx_get(d, 0));
  for (int i = 0; i < zxv_length(rules); i++) {
    Value pair = zx_get(rules, i);
    if (zx_equal(zx_get(pair, 0), zx(0))) {
      api_file_filter_add_pattern(f, zx_get(pair, 1));
    } else if (zx_equal(zx_get(pair, 0), zx(1))) {
      api_file_filter_add_mime_type(f, zx_get(pair, 1));
    }
  }
  return f;
}

static Value chooser_choice(Value v, Value id) {
  Value a = member_list(v, zx("choices"));
  for (int i = 0; i < zxv_length(a); i++) {
    Value item = zx_get(a, i);
    if (zx_equal(zx_get(item, "id"), id)) {
      return item;
    }
  }
  return zx_null();
}

static void api_file_chooser_add_choice(Value v, Value id, Value label, Value options,
                                        Value labels) {
  if (zxv_truth(chooser_choice(v, id))) {
    return;
  }
  zxv_append(member_list(v, zx("choices")),
             zx_props("id", id, "label", label, "options", options, "labels", labels,
                      "value", zxv_is_array(options) ? zx_null() : zx("false")));
}

static void api_file_chooser_remove_choice(Value v, Value id) {
  member_remove(v, zx("choices"), chooser_choice(v, id));
}

static void api_file_chooser_set_choice(Value v, Value id, Value value) {
  Value item = chooser_choice(v, id);
  if (!zxv_truth(item)) {
    return;
  }
  Value opts = zx_get(item, "options");
  if (!zxv_is_array(opts)) {
    opts = zx_list("true", "false");
  }
  if (zxv_index(opts, value, 0) >= 0) {
    zx_set(item, "value", value);
  }
}

static Value api_file_chooser_get_choice(Value v, Value id) {
  Value item = chooser_choice(v, id);
  return zxv_truth(item) ? zx_get(item, "value") : zx_null();
}

// File records carry their URI. Encode UTF-8 bytes without treating '+' as a space.
static Value chooser_uri(Value path) {
  if (!zxv_is_string(path) || !zxv_length(path) || zxv_char_code(path, 0) != '/') {
    return zx_null();
  }
  char *s = zxv_utf8(path);
  size_t n = strlen(s);
  if (n > 715827879) {
    free(s);
    return zx_null();
  }
  char *out = malloc(n * 3 + 8);
  if (!out) {
    free(s);
    return zx_null();
  }
  strcpy(out, "file://");
  int j = 7;
  const char *hex = "0123456789ABCDEF";
  for (int i = 0; s[i]; i++) {
    int c = (unsigned char)s[i];
    if ((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') ||
        strchr("-._~!$&'()*+,=:@/", c)) {
      out[j++] = c;
    } else {
      out[j++] = '%';
      out[j++] = hex[c >> 4];
      out[j++] = hex[c & 15];
    }
  }
  out[j] = 0;
  Value result = zxv_string(out);
  free(out);
  free(s);
  return result;
}

static int chooser_hex(int c) {
  if (c >= '0' && c <= '9') {
    return c - '0';
  }
  c |= 32;
  return c >= 'a' && c <= 'f' ? c - 'a' + 10 : -1;
}

static Value chooser_path(Value uri) {
  if (!zxv_is_string(uri)) {
    return zx_null();
  }
  char *s = zxv_utf8(uri);
  int i = strncmp(s, "file:///", 8) == 0                ? 7
          : strncmp(s, "file://localhost/", 17) == 0    ? 16
          : strncmp(s, "file:/", 6) == 0 && s[6] != '/' ? 5
                                                        : 0;
  if (!i) {
    free(s);
    return zx_null();
  }
  int j = 0;
  while (s[i]) {
    int c = s[i++];
    if (c == '%') {
      int a = chooser_hex(s[i]), b = a < 0 ? -1 : chooser_hex(s[i + 1]);
      if (a < 0 || b < 0 || !(a || b) || a * 16 + b == '/') {
        free(s);
        return zx_null();
      }
      c = a * 16 + b;
      i += 2;
    }
    s[j++] = c;
  }
  s[j] = 0;
  Value result = zxv_string(s);
  free(s);
  return result;
}

static Value chooser_file(Value uri) {
  return zxv_is_string(uri) ? zx_props("uri", uri, "path", chooser_path(uri))
                            : zx_null();
}

static Value chooser_file_uri(Value file) {
  if (!zxv_truth(file)) {
    return zx_null();
  }
  Value u = zx_get(file, "uri");
  return zxv_is_string(u) ? u : chooser_uri(zx_get(file, "path"));
}

static int chooser_valid_uri(Value uri) {
  return zxv_is_string(uri) && zx_number(zx_method(uri, "indexOf", ":")) > 0;
}

static Value chooser_map(Value uris, int files) {
  Value out = zx_array();
  for (int i = 0; i < zxv_length(uris); i++) {
    Value uri = zx_get(uris, i), item = files ? chooser_file(uri) : chooser_path(uri);
    if (zxv_truth(item)) {
      zxv_append(out, item);
    }
  }
  return out;
}

static double api_file_chooser_set_current_folder_uri(Value v, Value uri) {
  if (!chooser_valid_uri(uri) || (zxv_truth(api_file_chooser_get_local_only(v)) &&
                                  !zxv_truth(chooser_path(uri)))) {
    return 0;
  }
  if (!zx_equal(zx_get(v, "folderUri"), uri)) {
    zx_set(v, "folderUri", uri);
    zx_set(v, "selectedUris", zx_array());
    zx_set(v, "knownUris", zx_array());
    emit_signal(v, zx("current-folder-changed"));
  }
  return 1;
}

static Value api_file_chooser_get_current_folder_uri(Value v) {
  return control_get(v, zx("folderUri"), zx_null());
}

static double api_file_chooser_set_current_folder(Value v, Value path) {
  return api_file_chooser_set_current_folder_uri(v, chooser_uri(path));
}

static double api_file_chooser_set_current_folder_file(Value v, Value file) {
  return api_file_chooser_set_current_folder_uri(v, chooser_file_uri(file));
}

static Value api_file_chooser_get_current_folder(Value v) {
  return chooser_path(api_file_chooser_get_current_folder_uri(v));
}

static Value api_file_chooser_get_current_folder_file(Value v) {
  return chooser_file(api_file_chooser_get_current_folder_uri(v));
}

static void api_file_chooser_unselect_all(Value v) {
  if (zxv_length(member_list(v, zx("selectedUris")))) {
    zx_set(v, "selectedUris", zx_array());
    emit_signal(v, zx("selection-changed"));
  }
}

static void api_file_chooser_select_all(Value v) {
  if (zxv_truth(api_file_chooser_get_select_multiple(v))) {
    zx_set(v, "selectedUris", member_copy(v, zx("knownUris")));
    emit_signal(v, zx("selection-changed"));
  }
}

static double api_file_chooser_select_uri(Value v, Value uri) {
  if (!chooser_valid_uri(uri)) {
    return 0;
  }
  int slash = zx_number(zx_method(uri, "lastIndexOf", "/"));
  if (slash >= 0) {
    Value dir = zxv_units(
        uri, 0,
        slash == 7 && zx_equal(zxv_units(uri, 0, 8), zx("file:///")) ? 8 : slash);
    if (!api_file_chooser_set_current_folder_uri(v, dir)) {
      return 0;
    }
  } else if (zxv_truth(api_file_chooser_get_local_only(v))) {
    return 0;
  }
  if (!zxv_truth(api_file_chooser_get_select_multiple(v))) {
    zx_set(v, "selectedUris", zx_array());
  }
  member_add(v, zx("knownUris"), uri);
  member_add(v, zx("selectedUris"), uri);
  emit_signal(v, zx("selection-changed"));
  return 1;
}

static double api_file_chooser_set_uri(Value v, Value uri) {
  api_file_chooser_unselect_all(v);
  return api_file_chooser_select_uri(v, uri);
}

static void api_file_chooser_unselect_uri(Value v, Value uri) {
  if (zxv_index(member_list(v, zx("selectedUris")), uri, 0) >= 0) {
    member_remove(v, zx("selectedUris"), uri);
    emit_signal(v, zx("selection-changed"));
  }
}

static Value api_file_chooser_get_uris(Value v) {
  Value a = member_copy(v, zx("selectedUris"));
  if (!zxv_length(a)) {
    Value dir = api_file_chooser_get_current_folder_uri(v),
          name = api_file_chooser_get_current_name(v);
    int action = api_file_chooser_get_action(v);
    if (zxv_truth(dir)) {
      if (action == 2) {
        zxv_append(a, dir);
      } else if ((action == 1 || action == 3) && zxv_truth(name)) {
        Value part = chooser_uri(zx_join("/", name));
        int n = zxv_length(dir), offset = zxv_char_code(dir, n - 1) == '/' ? 8 : 7;
        zxv_append(a, zx_join(dir, zxv_units(part, offset, zxv_length(part) - offset)));
      }
    }
  }
  return a;
}

static Value api_file_chooser_get_uri(Value v) {
  Value a = api_file_chooser_get_uris(v);
  return zxv_length(a) ? zx_get(a, 0) : zx_null();
}

static Value api_file_chooser_get_preview_uri(Value v) {
  Value a = member_list(v, zx("selectedUris"));
  return zxv_length(a) ? zx_get(a, zxv_length(a) - 1) : zx_null();
}

static double api_file_chooser_add_shortcut_folder_uri(Value v, Value uri) {
  if (!chooser_valid_uri(uri) ||
      zxv_index(member_list(v, zx("shortcuts")), uri, 0) >= 0) {
    return 0;
  }
  member_add(v, zx("shortcuts"), uri);
  return 1;
}

static double api_file_chooser_remove_shortcut_folder_uri(Value v, Value uri) {
  if (zxv_index(member_list(v, zx("shortcuts")), uri, 0) < 0) {
    return 0;
  }
  member_remove(v, zx("shortcuts"), uri);
  return 1;
}

static Value api_file_chooser_list_shortcut_folder_uris(Value v) {
  return member_copy(v, zx("shortcuts"));
}

static Value api_file_chooser_list_shortcut_folders(Value v) {
  return chooser_map(api_file_chooser_list_shortcut_folder_uris(v), 0);
}

static double api_file_chooser_set_file(Value v, Value x) {
  return api_file_chooser_set_uri(v, chooser_file_uri(x));
}

static double api_file_chooser_select_file(Value v, Value x) {
  return api_file_chooser_select_uri(v, chooser_file_uri(x));
}

static void api_file_chooser_unselect_file(Value v, Value x) {
  api_file_chooser_unselect_uri(v, chooser_file_uri(x));
}

static Value api_file_chooser_get_file(Value v) {
  return chooser_file(api_file_chooser_get_uri(v));
}

static Value api_file_chooser_get_preview_file(Value v) {
  return chooser_file(api_file_chooser_get_preview_uri(v));
}

static Value api_file_chooser_get_files(Value v) {
  return chooser_map(api_file_chooser_get_uris(v), 1);
}

static double api_file_chooser_set_filename(Value v, Value x) {
  return api_file_chooser_set_uri(v, chooser_uri(x));
}

static double api_file_chooser_select_filename(Value v, Value x) {
  return api_file_chooser_select_uri(v, chooser_uri(x));
}

static void api_file_chooser_unselect_filename(Value v, Value x) {
  api_file_chooser_unselect_uri(v, chooser_uri(x));
}

static Value api_file_chooser_get_filename(Value v) {
  return chooser_path(api_file_chooser_get_uri(v));
}

static Value api_file_chooser_get_preview_filename(Value v) {
  return chooser_path(api_file_chooser_get_preview_uri(v));
}

static Value api_file_chooser_get_filenames(Value v) {
  return chooser_map(api_file_chooser_get_uris(v), 0);
}

static double api_file_chooser_add_shortcut_folder(Value v, Value path) {
  return api_file_chooser_add_shortcut_folder_uri(v, chooser_uri(path));
}

static double api_file_chooser_remove_shortcut_folder(Value v, Value path) {
  return api_file_chooser_remove_shortcut_folder_uri(v, chooser_uri(path));
}

// Recent entries are local to the running image. Keep returned snapshots valid
// after the manager changes, as GtkRecentInfo does.
static Value chooser_default_recent;

static Value api_recent_manager_new(void) {
  return zx_props("gtkClass", "GtkRecentManager", "entries", zx_array());
}

static Value api_recent_manager_get_default(void) {
  if (!zxv_truth(chooser_default_recent)) {
    chooser_default_recent = api_recent_manager_new();
  }
  return chooser_default_recent;
}

static Value chooser_recent_manager(Value v) {
  Value m = zx_get(v, "gtk_manager");
  return zxv_truth(m) ? m : api_recent_manager_get_default();
}

static Value chooser_entry(Value m, Value uri) {
  Value entries = zx_get(m, "entries");
  for (int i = 0; i < zxv_length(entries); i++) {
    Value e = zx_get(entries, i);
    if (zx_equal(zx_get(e, "uri"), uri)) {
      return e;
    }
  }
  return zx_null();
}

static double api_recent_manager_has_item(Value m, Value uri) {
  return zxv_truth(chooser_entry(m, uri));
}

static Value api_recent_info_get_uri(Value e) {
  return zx_get(e, "uri");
}

static Value api_recent_info_get_uri_display(Value e) {
  Value u = api_recent_info_get_uri(e), p = chooser_path(u);
  return zxv_truth(p) ? p : u;
}

static Value api_recent_info_get_short_name(Value e) {
  Value p = api_recent_info_get_uri_display(e);
  int n = zx_number(zx_method(p, "lastIndexOf", "/")) + 1;
  return zxv_units(p, n, zxv_length(p) - n);
}

static Value api_recent_info_get_display_name(Value e) {
  Value name = zx_get(e, "display_name");
  return zxv_truth(name) ? name : api_recent_info_get_short_name(e);
}

static double api_recent_info_is_local(Value e) {
  return zxv_truth(chooser_path(api_recent_info_get_uri(e)));
}

static double api_recent_info_exists(Value e) {
  Value path = chooser_path(api_recent_info_get_uri(e));
  if (!zxv_truth(path)) {
    return 0;
  }
  char *s = zxv_utf8(path);
  FILE *f = fopen(s, "r");
  free(s);
  if (!f) {
    return 0;
  }
  fclose(f);
  return 1;
}

static double api_recent_info_match(Value a, Value b) {
  return zx_equal(api_recent_info_get_uri(a), api_recent_info_get_uri(b));
}

static double chooser_time(void) {
  return (int)(zxv_now() / 1000);
}

static double api_recent_info_get_age(Value e) {
  return (int)((chooser_time() - metric(e, zx("modified"))) / 86400);
}

static Value api_recent_info_get_groups(Value e) {
  return member_copy(e, zx("groups"));
}

static Value api_recent_info_get_applications(Value e) {
  return member_copy(e, zx("applications"));
}

static double api_recent_info_has_application(Value e, Value name) {
  return zxv_index(zx_get(e, "applications"), name, 0) >= 0;
}

static double api_recent_info_has_group(Value e, Value name) {
  return zxv_index(zx_get(e, "groups"), name, 0) >= 0;
}

static Value api_recent_info_last_application(Value e) {
  return zx_get(e, "lastApp");
}

static Value api_recent_info_get_application_info(Value e, Value name) {
  Value info = zx_get(zx_get(e, "apps"), name);
  if (!api_recent_info_has_application(e, name)) {
    return zx_null();
  }
  Value cmd = zx_get(info, "exec"), path = chooser_path(zx_get(e, "uri"));
  cmd = zx_method(cmd, "replace", "%u", zx_get(e, "uri"));
  if (zxv_truth(path)) {
    cmd = zx_method(cmd, "replace", "%f", path);
  }
  return zx_props("app_exec", cmd, "count", zx_get(info, "count"), "time",
                  zx_get(info, "time"));
}

static Value chooser_snapshot(Value e) {
  if (!zxv_truth(e)) {
    return zx_null();
  }
  Value copy = zx_object(), keys = zxv_property_keys(e);
  for (int i = 0; i < zxv_length(keys); i++) {
    Value k = zx_get(keys, i), v = zx_get(e, k);
    zx_set(copy, k, zxv_is_array(v) ? zxv_range(v, 0, zxv_length(v)) : v);
  }
  return copy;
}

static Value api_recent_manager_lookup_item(Value m, Value uri) {
  return chooser_snapshot(chooser_entry(m, uri));
}

static Value api_recent_manager_get_items(Value m) {
  Value result = zx_array(), entries = zx_get(m, "entries");
  for (int i = 0; i < zxv_length(entries); i++) {
    zxv_append(result, chooser_snapshot(zx_get(entries, i)));
  }
  return result;
}

static double api_recent_manager_add_full(Value m, Value uri, Value data) {
  Value name = zx_get(data, "app_name"), exec = zx_get(data, "app_exec"),
        mime = zx_get(data, "mime_type");
  if (!chooser_valid_uri(uri) || !zxv_is_string(name) || !zxv_is_string(exec) ||
      !zxv_is_string(mime)) {
    return 0;
  }
  Value e = chooser_entry(m, uri);
  double now = chooser_time();
  if (!zxv_truth(e)) {
    e = zx_props("uri", uri, "added", now, "applications", zx_array(), "groups",
                 zx_array(), "apps", zx_object());
    zxv_append(zx_get(m, "entries"), e);
  }
  zx_set(e, "modified", now);
  zx_set(e, "visited", now);
  zx_set(e, "mime_type", mime);
  zx_set(e, "is_private", zxv_truth(zx_get(data, "is_private")));
  zx_set(e, "display_name", control_get(data, zx("display_name"), zx_null()));
  zx_set(e, "description", control_get(data, zx("description"), zx_null()));
  Value groups = zx_get(data, "groups");
  if (zxv_is_array(groups)) {
    for (int i = 0; i < zxv_length(groups); i++) {
      member_add(e, zx("groups"), zx_get(groups, i));
    }
  }
  member_add(e, zx("applications"), name);
  Value apps = chooser_snapshot(zx_get(e, "apps")), old = zx_get(apps, name);
  int count = zxv_truth(old) ? metric(old, zx("count")) : 0;
  zx_set(apps, name, zx_props("count", count + 1, "exec", exec, "time", now));
  zx_set(e, "apps", apps);
  zx_set(e, "lastApp", name);
  emit_signal(m, zx("changed"));
  return 1;
}

static double api_recent_manager_remove_item(Value m, Value uri) {
  Value e = chooser_entry(m, uri);
  if (!zxv_truth(e)) {
    return 0;
  }
  member_remove(m, zx("entries"), e);
  emit_signal(m, zx("changed"));
  return 1;
}

static double api_recent_manager_move_item(Value m, Value uri, Value dest) {
  if (!zxv_truth(dest)) {
    return api_recent_manager_remove_item(m, uri);
  }
  Value e = chooser_entry(m, uri);
  if (!zxv_truth(e) || !chooser_valid_uri(dest)) {
    return 0;
  }
  Value other = chooser_entry(m, dest);
  if (zxv_truth(other) && !zx_equal(other, e)) {
    member_remove(m, zx("entries"), other);
  }
  zx_set(e, "uri", dest);
  emit_signal(m, zx("changed"));
  return 1;
}

static double api_recent_manager_purge_items(Value m) {
  int n = zxv_length(zx_get(m, "entries"));
  zx_set(m, "entries", zx_array());
  if (n) {
    emit_signal(m, zx("changed"));
  }
  return n;
}

static double api_recent_info_get_added(Value e) {
  return metric(e, zx("added"));
}

static double api_recent_info_get_modified(Value e) {
  return metric(e, zx("modified"));
}

static double api_recent_info_get_visited(Value e) {
  return metric(e, zx("visited"));
}

static double api_recent_info_get_private_hint(Value e) {
  return metric(e, zx("is_private"));
}

static Value api_recent_info_get_description(Value e) {
  return zx_get(e, zx("description"));
}

static Value api_recent_info_get_mime_type(Value e) {
  return zx_get(e, zx("mime_type"));
}

static void api_recent_chooser_set_sort_func(Value v, Value fn, Value data,
                                             Value destroy) {
  Value old = zx_get(v, "sortDestroy");
  if (zxv_truth(old)) {
    zx_call(old, zx_get(v, "sortData"));
  }
  zx_set(v, "sortFunc", fn);
  zx_set(v, "sortData", data);
  zx_set(v, "sortDestroy", destroy);
}

static int chooser_before(Value v, Value a, Value b, int order) {
  if (order == 3 && zxv_truth(zx_get(v, "sortFunc"))) {
    return zx_number(zx_call(zx_get(v, "sortFunc"), a, b, zx_get(v, "sortData"))) < 0;
  }
  double delta = api_recent_info_get_modified(a) - api_recent_info_get_modified(b);
  return order == 1 ? delta > 0 : order == 2 && delta < 0;
}

static Value api_recent_chooser_get_items(Value v) {
  Value all = api_recent_manager_get_items(chooser_recent_manager(v)), out = zx_array(),
        filter = api_recent_chooser_get_filter(v);
  int limit = api_recent_chooser_get_limit(v),
      order = api_recent_chooser_get_sort_type(v);
  for (int i = 0; i < zxv_length(all); i++) {
    Value e = zx_get(all, i);
    if (zxv_truth(api_recent_chooser_get_local_only(v)) &&
        !api_recent_info_is_local(e)) {
      continue;
    }
    if (!zxv_truth(api_recent_chooser_get_show_private(v)) &&
        api_recent_info_get_private_hint(e)) {
      continue;
    }
    if (!zxv_truth(api_recent_chooser_get_show_not_found(v)) &&
        !api_recent_info_exists(e)) {
      continue;
    }
    if (zxv_truth(filter)) {
      zx_set(e, "contains", 63);
      zx_set(e, "age", api_recent_info_get_age(e));
      zx_set(e, "display_name", api_recent_info_get_display_name(e));
      if (!api_recent_filter_filter(filter, e)) {
        continue;
      }
    }
    int j = zxv_length(out);
    while (j > 0 && order && chooser_before(v, e, zx_get(out, j - 1), order)) {
      j--;
    }
    zxv_splice(out, j, 0, zx_list(e));
  }
  return limit >= 0 && limit < zxv_length(out) ? zxv_range(out, 0, limit) : out;
}

static Value api_recent_chooser_get_uris(Value v) {
  Value items = api_recent_chooser_get_items(v), out = zx_array();
  for (int i = 0; i < zxv_length(items); i++) {
    zxv_append(out, api_recent_info_get_uri(zx_get(items, i)));
  }
  return out;
}

static Value api_recent_chooser_get_current_uri(Value v) {
  Value a = member_list(v, zx("selectedUris"));
  if (zxv_length(a) != 1 || zxv_truth(api_recent_chooser_get_select_multiple(v))) {
    return zx_null();
  }
  Value u = zx_get(a, 0);
  return api_recent_manager_has_item(chooser_recent_manager(v), u) ? u : zx_null();
}

static Value api_recent_chooser_get_current_item(Value v) {
  return api_recent_manager_lookup_item(chooser_recent_manager(v),
                                        api_recent_chooser_get_current_uri(v));
}

static double api_recent_chooser_select_uri(Value v, Value uri) {
  if (zxv_index(api_recent_chooser_get_uris(v), uri, 0) < 0) {
    return 0;
  }
  if (!zxv_truth(api_recent_chooser_get_select_multiple(v))) {
    zx_set(v, "selectedUris", zx_array());
  }
  member_add(v, zx("selectedUris"), uri);
  emit_signal(v, zx("selection-changed"));
  return 1;
}

static double api_recent_chooser_set_current_uri(Value v, Value uri) {
  if (!api_recent_chooser_select_uri(v, uri)) {
    return 0;
  }
  emit_signal(v, zx("item-activated"));
  return 1;
}

static void api_recent_chooser_unselect_uri(Value v, Value uri) {
  api_file_chooser_unselect_uri(v, uri);
}

static void api_recent_chooser_unselect_all(Value v) {
  api_file_chooser_unselect_all(v);
}

static void api_recent_chooser_select_all(Value v) {
  if (zxv_truth(api_recent_chooser_get_select_multiple(v))) {
    zx_set(v, "selectedUris", api_recent_chooser_get_uris(v));
    emit_signal(v, zx("selection-changed"));
  }
}
