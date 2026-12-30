// GTK 3.24.49 gtkfontsel, gtkfontchooserwidget, gtkfontbutton and
// gtknumerableicon (LGPL-2.1+), independently implemented with ZX records.
// Reuse GTK list models, entries, signals and Unicode folding. Native Pango
// depends on the host font backend. A portable map supplies families with a
// name and an array of named faces. Description sizes use Pango units.
static Value font_catalog(Value v) {
  Value map = zx_get(v, "gtk_font_map");
  if (zxv_truth(map)) {
    return zx_get(map, "families");
  }
  Value env = environment(), families = zx_get(env, "genericFonts");
  if (!zxv_truth(families)) {
    families = zx_array();
    Value names = zx_list("Monospace", "Sans", "Serif", "System-ui"),
          styles = zx_list("Regular", "Italic", "Bold", "Bold Italic");
    for (int i = 0; i < zxv_length(names); i++) {
      Value faces = zx_array();
      for (int j = 0; j < zxv_length(styles); j++) {
        zxv_append(faces, zx_props("name", zx_get(styles, j), "weight",
                                   j >= 2 ? 700 : 400, "style", j % 2 ? 2 : 0));
      }
      zxv_append(families, zx_props("name", zx_get(names, i), "monospace",
                                    zx_bool(i == 0), "faces", faces));
    }
    zx_set(env, "genericFonts", families);
  }
  return families;
}

static Value font_find(Value items, Value name) {
  Value key = tm_fold(name);
  for (int i = 0; i < zxv_length(items); i++) {
    Value item = zx_get(items, i);
    if (zx_equal(tm_fold(zx_get(item, "name")), key)) {
      return item;
    }
  }
  return zx_null();
}

static Value font_parse(Value name, double size) {
  int end = zxv_length(name), bold = 0, italic = 0, absolute = 0, has_size = 0;
  while (end > 0) {
    while (end && zxv_char_code(name, end - 1) <= 32) {
      end--;
    }
    int start = end;
    while (start && zxv_char_code(name, start - 1) > 32) {
      start--;
    }
    Value word = tm_fold(zxv_units(name, start, end - start));
    int n = zxv_length(word);
    if (!has_size && n && zxv_char_code(word, 0) >= '0' &&
        zxv_char_code(word, 0) <= '9') {
      absolute = n > 2 && zx_equal(zxv_units(word, n - 2, 2), "px");
      double points = zx_number(zxv_units(word, 0, n - (absolute ? 2 : 0)));
      if (!(points >= 0 && points < 2097152)) {
        break;
      }
      size = floor(points * 1024 + .5);
      has_size = 1;
    } else if (zx_equal(word, "bold")) {
      bold = 1;
    } else if (zx_equal(word, "italic")) {
      italic = 2;
    } else if (zx_equal(word, "oblique")) {
      italic = 1;
    } else if (!zx_equal(word, "regular") && !zx_equal(word, "normal")) {
      break;
    }
    end = start;
  }
  return zx_props("family", zxv_units(name, 0, end), "weight", bold ? 700 : 400,
                  "style", italic, "size", size, "absolute", zx_bool(absolute));
}

static Value font_style(Value d) {
  int bold = metric(d, zx("weight")) >= 600, style = metric(d, zx("style"));
  if (style == 1) {
    return bold ? zx("Bold Oblique") : zx("Oblique");
  }
  if (style == 2) {
    return bold ? zx("Bold Italic") : zx("Italic");
  }
  return bold ? zx("Bold") : zx("Regular");
}

static Value font_name(Value d) {
  Value style = font_style(d);
  return zx_join(zx_get(d, "family"),
                 zx_equal(style, "Regular") ? zx("") : zx_join(" ", style), " ",
                 zxv_to_string(zx(metric(d, zx("size")) / 1024)),
                 zxv_truth(zx_get(d, "absolute")) ? zx("px") : zx(""));
}

static int font_button(Value v) {
  return zx_equal(zx_get(v, "gtkClass"), "GtkFontButton");
}

// GTK refilters the face model when the callback or map changes. A filtered
// selection retains its family and face but has no visible description.
static void font_refilter(Value v) {
  Value fn = zx_get(v, "fontFilter"), visible = zx_null();
  if (zxv_truth(fn) && !font_button(v)) {
    Value families = font_catalog(v);
    visible = zx_array();
    for (int i = 0; i < zxv_length(families); i++) {
      Value family = zx_get(families, i), faces = zx_get(family, "faces");
      for (int j = 0; j < zxv_length(faces); j++) {
        Value face = zx_get(faces, j);
        if (zxv_truth(zx_call(fn, family, face, zx_get(v, "fontData")))) {
          zxv_append(visible, face);
        }
      }
    }
  }
  zx_set(v, "visibleFaces", visible);
}

static void font_resolve(Value v, Value d) {
  Value family = font_find(font_catalog(v), zx_get(d, "family"));
  Value face =
      zxv_truth(family) ? font_find(zx_get(family, "faces"), font_style(d)) : zx_null();
  zx_set(v, "fontFamily", zxv_truth(face) ? family : zx_null());
  zx_set(v, "fontFace", face);
  zx_set(v, "gtk_font_desc", d);
  Value faces = zx_get(v, "visibleFaces");
  int visible =
      font_button(v) ||
      (zxv_truth(face) && (!zxv_is_array(faces) || zxv_index(faces, face, 0) >= 0));
  zx_set(v, "gtk_font", visible ? font_name(d) : zx_null());
  if (font_button(v)) {
    zx_set(v, "gtk_font_name", font_name(d));
  }
}

static Value font_current(Value v) {
  Value d = zx_get(v, "gtk_font_desc");
  if (!zxv_truth(d) ||
      (font_button(v) && !zx_equal(api_font_button_get_font_name(v), font_name(d)))) {
    d = font_parse(font_button(v) ? api_font_button_get_font_name(v) : zx("Sans 10"),
                   0);
    font_resolve(v, d);
  }
  return d;
}

static Value api_font_chooser_get_font(Value v) {
  font_current(v);
  return zx_get(v, "gtk_font");
}

static Value api_font_chooser_get_font_desc(Value v) {
  return zxv_truth(api_font_chooser_get_font(v)) ? record_copy(font_current(v))
                                                 : zx_null();
}

static void api_font_chooser_set_font_desc(Value v, Value d) {
  if (zxv_is_string(d)) {
    d = font_parse(d, metric(font_current(v), zx("size")));
  }
  Value merged = record_copy(font_current(v));
  Value keys = zx_list("family", "weight", "style", "size", "absolute");
  for (int i = 0; i < zxv_length(keys); i++) {
    Value key = zx_get(keys, i), value = zx_get(d, key);
    if (!zx_equal(value, zxv_undefined())) {
      zx_set(merged, key, value);
    }
  }
  font_resolve(v, merged);
}

static void api_font_chooser_set_font(Value v, Value name) {
  if (zxv_is_string(name)) {
    api_font_chooser_set_font_desc(v, name);
  }
}

static void api_font_chooser_set_font_map(Value v, Value map) {
  Value d = font_current(v);
  zx_set(v, "gtk_font_map", map);
  font_refilter(v);
  font_resolve(v, d);
}

static Value api_font_chooser_get_font_family(Value v) {
  font_current(v);
  return zx_get(v, "fontFamily");
}

static Value api_font_chooser_get_font_face(Value v) {
  font_current(v);
  return zx_get(v, "fontFace");
}

static double api_font_chooser_get_font_size(Value v) {
  if (!zxv_truth(api_font_chooser_get_font(v))) {
    return -1;
  }
  double n = metric(font_current(v), zx("size"));
  return font_button(v) ? floor(n / 1024) : n;
}

static Value api_font_chooser_get_font_features(Value v) {
  return control_get(v, zx("gtk_font_features"), font_button(v) ? zx_null() : zx(""));
}

static void font_release(Value v, Value data) {
  Value destroy = zx_get(v, "fontDestroy");
  zx_set(v, "fontDestroy", zx_null());
  if (zxv_truth(destroy)) {
    zx_call(destroy, zx_get(v, "fontData"));
  }
}

static void api_font_chooser_set_filter_func(Value v, Value fn, Value data,
                                             Value destroy) {
  Value d = font_current(v);
  if (!zxv_truth(zx_get(v, "fontCleanup"))) {
    zx_set(v, "fontCleanup",
           signal_connect(v, zx("destroy"), zxv_callback(font_release), zx_null()));
  }
  font_release(v, zx_null());
  zx_set(v, "fontFilter", fn);
  zx_set(v, "fontData", data);
  zx_set(v, "fontDestroy", destroy);
  font_refilter(v);
  font_resolve(v, d);
}

static Value font_child(Value v, Value key, Value child) {
  zx_set(v, key, child);
  add_child(v, child);
  return child;
}

static void font_rows(Value list, Value items, Value selected_item) {
  Value m = view_model(list);
  if (!zx_equal(zx_get(list, "fontItems"), items)) {
    zx_set(list, "fontItems", items);
    store_clear(m);
    for (int i = 0; i < zxv_length(items); i++) {
      Value item = zx_get(items, i);
      list_insert_values(m, -1, zx_list(0, 1), zx_list(item, zx_get(item, "name")), 2);
    }
  }
  select_bound(list, zx_list(zxv_index(items, selected_item, 0)));
}

static void font_select(Value v, Value name) {
  Value d = font_parse(name, 0), families = font_catalog(v),
        family = font_find(families, zx_get(d, "family"));
  if (!zxv_truth(family)) {
    return;
  }
  Value faces = zx_get(family, "faces"), face = font_find(faces, font_style(d));
  if (!zxv_truth(face)) {
    face = zx_get(faces, 0);
    zx_set(d, "weight", 400);
    zx_set(d, "style", 0);
  }
  zx_set(v, "updatingFont", 1);
  zx_set(d, "family", zx_get(family, "name"));
  zx_set(d, "absolute", zx_bool(0));
  zx_set(v, "fontFamily", family);
  zx_set(v, "fontFace", face);
  zx_set(v, "gtk_font_name", font_name(d));
  double size = metric(d, zx("size"));
  zx_set(v, "fontSize", size);
  set_text(zx_get(v, "fontSizeEntry"), zxv_to_string(zx(size / 1024)));
  font_rows(zx_get(v, "fontFamilies"), families, family);
  font_rows(zx_get(v, "fontFaces"), faces, face);
  Value list = zx_get(v, "fontSizes"), m = view_model(list);
  Value sizes = zx_list(6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16, 17, 18, 20, 22, 24, 26,
                        28, 32, 36, 40, 48, 56, 64, 72);
  if (!zxv_truth(zx_get(list, "fontItems"))) {
    zx_set(list, "fontItems", sizes);
    for (int i = 0; i < zxv_length(sizes); i++) {
      list_insert_values(m, -1, zx_list(0), zx_list(zx_get(sizes, i)), 1);
    }
  }
  int index = zxv_index(sizes, zx(size / 1024), 0);
  if (index >= 0) {
    select_bound(list, zx_list(index));
  } else {
    unselect_all(list);
  }
  zx_set(v, "updatingFont", 0);
}

static void font_list_changed(Value list, Value v) {
  if (zxv_truth(zx_get(v, "updatingFont"))) {
    return;
  }
  Value it = get_selected(list);
  if (!zxv_truth(it)) {
    return;
  }
  Value item = model_value(view_model(list), it, 0),
        d = font_parse(api_font_selection_get_font_name(v), 0);
  if (zx_equal(list, zx_get(v, "fontSizes"))) {
    zx_set(d, "size", zx_number(item) * 1024);
  } else if (zx_equal(list, zx_get(v, "fontFaces"))) {
    zx_set(d, "weight", zx_get(item, "weight"));
    zx_set(d, "style", zx_get(item, "style"));
  } else {
    zx_set(d, "family", zx_get(item, "name"));
  }
  font_select(v, font_name(d));
}

static void font_list(Value v, Value key, int size) {
  Value list = tree_with_model(size ? list_new(1, zx_list("int"))
                                    : list_new(2, zx_list("object", "string")));
  font_child(v, key, list);
  api_tree_view_insert_column_with_attributes(list, -1, zx(""), text_cell(), zx("text"),
                                              size ? 0 : 1);
  signal_connect(list, zx("changed"), zxv_callback(font_list_changed), v);
}

static void font_children(Value v) {
  if (!zxv_truth(zx_get(v, "fontSizes"))) {
    font_list(v, zx("fontFamilies"), 0);
    font_list(v, zx("fontFaces"), 0);
    font_list(v, zx("fontSizes"), 1);
    font_child(v, zx("fontSizeEntry"), entry_new());
    Value entry = font_child(v, zx("fontPreview"), entry_new());
    set_text(entry, zx("abcdefghijk ABCDEFGHIJK"));
  }
  if (!zxv_truth(zx_get(v, "fontFamily")) &&
      zxv_truth(api_widget_is_toplevel(top_level(v)))) {
    font_select(v, zx("Sans 10"));
  }
}

static Value api_font_selection_get_family_list(Value v) {
  font_children(v);
  return zx_get(v, "fontFamilies");
}

static Value api_font_selection_get_face_list(Value v) {
  font_children(v);
  return zx_get(v, "fontFaces");
}

static Value api_font_selection_get_size_list(Value v) {
  font_children(v);
  return zx_get(v, "fontSizes");
}

static Value api_font_selection_get_size_entry(Value v) {
  font_children(v);
  return zx_get(v, "fontSizeEntry");
}

static Value api_font_selection_get_preview_entry(Value v) {
  font_children(v);
  return zx_get(v, "fontPreview");
}

static Value api_font_selection_get_family(Value v) {
  font_children(v);
  return control_get(v, zx("fontFamily"), zx_null());
}

static Value api_font_selection_get_face(Value v) {
  font_children(v);
  return control_get(v, zx("fontFace"), zx_null());
}

static double api_font_selection_get_size(Value v) {
  font_children(v);
  return zx_number(control_get(v, zx("fontSize"), zx(12288)));
}

static Value api_font_selection_set_font_name(Value v, Value name) {
  if (!zxv_truth(api_widget_is_toplevel(top_level(v)))) {
    return zx_bool(0);
  }
  font_children(v);
  font_select(v, name);
  return zx_bool(1);
}

static Value api_font_selection_get_preview_text(Value v) {
  return text_of(api_font_selection_get_preview_entry(v));
}

static void api_font_selection_set_preview_text(Value v, Value text) {
  set_text(api_font_selection_get_preview_entry(v), text);
}

static Value api_font_selection_dialog_get_font_name(Value v) {
  return api_font_selection_get_font_name(selection_child(v));
}

static Value api_font_selection_dialog_set_font_name(Value v, Value name) {
  return api_font_selection_set_font_name(selection_child(v), name);
}

static Value api_font_selection_dialog_get_preview_text(Value v) {
  return api_font_selection_get_preview_text(selection_child(v));
}

static void api_font_selection_dialog_set_preview_text(Value v, Value text) {
  api_font_selection_set_preview_text(selection_child(v), text);
}

static Value api_numerable_icon_new_with_style_context(Value base, Value context) {
  if (!zxv_truth(base)) {
    return zx_null();
  }
  return zx_props("gtkClass", "GtkNumerableIcon", "base", base, "context", context,
                  "count", 0, "label", zx_null(), "background", zx_null(),
                  "backgroundName", zx_null());
}

static Value api_numerable_icon_new(Value base) {
  return api_numerable_icon_new_with_style_context(base, zx_null());
}

static Value api_numerable_icon_get_style_context(Value v) {
  return zx_get(v, "context");
}

static void api_numerable_icon_set_style_context(Value v, Value context) {
  zx_set(v, "context", context);
}

static double api_numerable_icon_get_count(Value v) {
  return metric(v, zx("count"));
}

static void api_numerable_icon_set_count(Value v, double count) {
  count = count > 99 ? 99 : count < -99 ? -99 : (int)count;
  if (count != api_numerable_icon_get_count(v)) {
    zx_set(v, "label", zx_null());
    zx_set(v, "count", count);
  }
}

static Value api_numerable_icon_get_label(Value v) {
  return zx_get(v, "label");
}

static void api_numerable_icon_set_label(Value v, Value label) {
  if (zx_equal(label, zx_get(v, "label"))) {
    return;
  }
  zx_set(v, "label", zxv_truth(label) ? label : zx_null());
  zx_set(v, "count", 0);
}

static Value api_numerable_icon_get_background_gicon(Value v) {
  return zx_get(v, "background");
}

static void api_numerable_icon_set_background_gicon(Value v, Value icon) {
  zx_set(v, "background", icon);
  zx_set(v, "backgroundName", zx_null());
}

static Value api_numerable_icon_get_background_icon_name(Value v) {
  return zx_get(v, "backgroundName");
}

static void api_numerable_icon_set_background_icon_name(Value v, Value name) {
  zx_set(v, "backgroundName", name);
  zx_set(v, "background", zx_null());
}
