#ifndef GTK3_ICONS_H
#define GTK3_ICONS_H
// GTK 3.24.49 semantics over ZX image records. The registries belong to this image.
static Value icon_original_ids;
static Value icon_sizes, icon_aliases, icon_defaults, icon_ids, icon_items,
    icon_translators;
static Value icon_builtins, icon_default_theme;

static Value icon_array_copy(Value a) {
  return zxv_range(a, 0, zxv_length(a));
}

static Value icon_size_entry(Value name, double w, double h) {
  return zx_props("name", name, "width", w, "height", h);
}

static Value icon_size_table(void) {
  if (!zxv_truth(icon_sizes)) {
    icon_aliases = zx_object();
    icon_sizes = zx_list(zx_null(), icon_size_entry(zx("gtk-menu"), 16, 16),
                         icon_size_entry(zx("gtk-small-toolbar"), 16, 16),
                         icon_size_entry(zx("gtk-large-toolbar"), 24, 24),
                         icon_size_entry(zx("gtk-button"), 16, 16),
                         icon_size_entry(zx("gtk-dnd"), 32, 32),
                         icon_size_entry(zx("gtk-dialog"), 48, 48));
  }
  return icon_sizes;
}

static Value api_icon_size_lookup(double size) {
  Value a = icon_size_table();
  if (size <= 0 || size >= zxv_length(a)) {
    return zx_null();
  }
  Value e = zx_get(a, size);
  return zx_props("width", zx_get(e, "width"), "height", zx_get(e, "height"));
}

static Value api_icon_size_lookup_for_settings(Value settings, double size) {
  (void)settings;
  return api_icon_size_lookup(size);
}

static Value api_icon_size_get_name(double size) {
  Value a = icon_size_table();
  return size > 0 && size < zxv_length(a) ? zx_get(zx_get(a, size), "name") : zx_null();
}

static double api_icon_size_from_name(Value name) {
  Value a = icon_size_table();
  for (int i = 1; i < zxv_length(a); i++) {
    if (zx_equal(zx_get(zx_get(a, i), "name"), name)) {
      return i;
    }
  }
  Value alias = zx_get(icon_aliases, name);
  return zxv_is_number(alias) ? zx_number(alias) : 0;
}

static double api_icon_size_register(Value name, double width, double height) {
  if (width <= 0 || height <= 0 || api_icon_size_from_name(name)) {
    return 0;
  }
  zxv_append(icon_sizes, icon_size_entry(name, width, height));
  return zxv_length(icon_sizes) - 1;
}

static void api_icon_size_register_alias(Value alias, double target) {
  if (zxv_truth(api_icon_size_lookup(target)) && !api_icon_size_from_name(alias)) {
    zx_set(icon_aliases, alias, target);
  }
}

static Value api_icon_source_new(void) {
  return zx_props("filename", zx_null(), "icon_name", zx_null(), "pixbuf", zx_null(),
                  "direction", 0, "state", 0, "size", 0, "direction_wildcarded", 1,
                  "state_wildcarded", 1, "size_wildcarded", 1);
}

static Value api_icon_source_copy(Value source) {
  Value out = api_icon_source_new();
  Value keys = zx_list("filename", "icon_name", "pixbuf", "direction", "state", "size",
                       "direction_wildcarded", "state_wildcarded", "size_wildcarded");
  for (int i = 0; i < zxv_length(keys); i++) {
    Value key = zx_get(keys, i);
    zx_set(out, key, zx_get(source, key));
  }
  return out;
}

static void api_icon_source_free(Value s) {
  zx_set(s, "pixbuf", zx_null());
  zx_set(s, "filename", zx_null());
  zx_set(s, "icon_name", zx_null());
}

static Value api_icon_source_get_filename(Value s) {
  return zx_get(s, "filename");
}

static void api_icon_source_set_filename(Value s, Value value) {
  if (zxv_truth(value) && zxv_char_code(value, 0) != 47) {
    return;
  }
  if (!zxv_truth(value) && !zxv_truth(zx_get(s, "filename"))) {
    return;
  }
  api_icon_source_free(s);
  zx_set(s, "filename", value);
}

static Value api_icon_source_get_icon_name(Value s) {
  return zx_get(s, "icon_name");
}

static void api_icon_source_set_icon_name(Value s, Value value) {
  if (!zxv_truth(value) && !zxv_truth(zx_get(s, "icon_name"))) {
    return;
  }
  api_icon_source_free(s);
  zx_set(s, "icon_name", value);
}

static Value api_icon_source_get_pixbuf(Value s) {
  return zx_get(s, "pixbuf");
}

static void api_icon_source_set_pixbuf(Value s, Value value) {
  if (!zxv_truth(value) && !zxv_truth(zx_get(s, "pixbuf"))) {
    return;
  }
  api_icon_source_free(s);
  zx_set(s, "pixbuf", value);
}

static double api_icon_source_get_direction(Value s) {
  return zx_number(zx_get(s, "direction"));
}

static void api_icon_source_set_direction(Value s, double value) {
  zx_set(s, "direction", value);
}

static double api_icon_source_get_state(Value s) {
  return zx_number(zx_get(s, "state"));
}

static void api_icon_source_set_state(Value s, double value) {
  zx_set(s, "state", value);
}

static double api_icon_source_get_size(Value s) {
  return zx_number(zx_get(s, "size"));
}

static void api_icon_source_set_size(Value s, double value) {
  zx_set(s, "size", value);
}

static double api_icon_source_get_direction_wildcarded(Value s) {
  return zx_number(zx_get(s, "direction_wildcarded"));
}

static void api_icon_source_set_direction_wildcarded(Value s, double value) {
  zx_set(s, "direction_wildcarded", value != 0);
}

static double api_icon_source_get_state_wildcarded(Value s) {
  return zx_number(zx_get(s, "state_wildcarded"));
}

static void api_icon_source_set_state_wildcarded(Value s, double value) {
  zx_set(s, "state_wildcarded", value != 0);
}

static double api_icon_source_get_size_wildcarded(Value s) {
  return zx_number(zx_get(s, "size_wildcarded"));
}

static void api_icon_source_set_size_wildcarded(Value s, double value) {
  zx_set(s, "size_wildcarded", value != 0);
}

static Value api_icon_set_new(void) {
  return zx_props("sources", zx_array(), "refs", 1);
}

static Value api_icon_set_ref(Value set) {
  zx_set(set, "refs", zx_number(zx_get(set, "refs")) + 1);
  return set;
}

static void api_icon_set_unref(Value set) {
  double n = zx_number(zx_get(set, "refs")) - 1;
  zx_set(set, "refs", n);
  if (n == 0) {
    zx_set(set, "sources", zx_array());
  }
}

static int icon_priority(Value s) {
  return 4 * api_icon_source_get_direction_wildcarded(s) +
         2 * api_icon_source_get_state_wildcarded(s) +
         api_icon_source_get_size_wildcarded(s);
}

static void api_icon_set_add_source(Value set, Value s) {
  if (!zxv_truth(api_icon_source_get_pixbuf(s)) &&
      !zxv_truth(api_icon_source_get_filename(s)) &&
      !zxv_truth(api_icon_source_get_icon_name(s))) {
    return;
  }
  Value a = zx_get(set, "sources");
  int i = 0;
  while (i < zxv_length(a) && icon_priority(zx_get(a, i)) < icon_priority(s)) {
    i++;
  }
  zxv_splice(a, i, 0, zx_list(api_icon_source_copy(s)));
}

static Value api_icon_set_new_from_pixbuf(Value p) {
  Value set = api_icon_set_new(), s = api_icon_source_new();
  api_icon_source_set_pixbuf(s, p);
  api_icon_set_add_source(set, s);
  return set;
}

static Value api_icon_set_copy(Value set) {
  Value copy = api_icon_set_new(), a = zx_get(set, "sources");
  for (int i = 0; i < zxv_length(a); i++) {
    zxv_append(zx_get(copy, "sources"), api_icon_source_copy(zx_get(a, i)));
  }
  return copy;
}

static Value api_icon_set_get_sizes(Value set) {
  Value a = zx_get(set, "sources"), out = zx_array();
  for (int i = 0; i < zxv_length(a); i++) {
    Value s = zx_get(a, i);
    if (api_icon_source_get_size_wildcarded(s)) {
      out = zx_array();
      for (int k = 1; k < zxv_length(icon_size_table()); k++) {
        zxv_append(out, zx(k));
      }
      return out;
    }
    zxv_append(out, zx_get(s, "size"));
  }
  return out;
}

static Value api_icon_factory_new(void) {
  return zx_object();
}

static Value api_icon_factory_lookup(Value factory, Value id) {
  Value set = zx_get(factory, id);
  return zxv_truth(set) ? set : zx_null();
}

static Value api_stock_item_copy(Value item) {
  return zx_props("stock_id", zx_get(item, "stock_id"), "label", zx_get(item, "label"),
                  "modifier", zx_get(item, "modifier"), "keyval",
                  zx_get(item, "keyval"), "translation_domain",
                  zx_get(item, "translation_domain"));
}

static void api_stock_item_free(Value item) {
  zx_set(item, "stock_id", zx_null());
  zx_set(item, "label", zx_null());
  zx_set(item, "translation_domain", zx_null());
}

// C-locale public stock metadata enumerated with gtk_stock_list_ids and
// gtk_stock_lookup.
static void icon_stock_entry(Value id, Value label, double modifier, double keyval,
                             Value domain) {
  zxv_append(icon_ids, id);
  if (zxv_truth(label)) {
    zx_set(icon_items, id,
           zx_props("stock_id", id, "label", label, "modifier", modifier, "keyval",
                    keyval, "translation_domain", domain));
  }
}

static void icon_init_stock(void) {
  if (zxv_truth(icon_ids)) {
    return;
  }
  icon_defaults = zx_array();
  icon_ids = zx_array();
  icon_items = zx_object();
  icon_translators = zx_object();
  icon_stock_entry(zx("gtk-zoom-out"), zx("Zoom _Out"), 0, 0, zx("gtk30"));
  icon_stock_entry(zx("gtk-zoom-in"), zx("Zoom _In"), 0, 0, zx("gtk30"));
  icon_stock_entry(zx("gtk-zoom-fit"), zx("Best _Fit"), 0, 0, zx("gtk30"));
  icon_stock_entry(zx("gtk-zoom-100"), zx("_Normal Size"), 0, 0, zx("gtk30"));
  icon_stock_entry(zx("gtk-yes"), zx("_Yes"), 0, 0, zx("gtk30"));
  icon_stock_entry(zx("gtk-unindent"), zx("Decrease Indent"), 0, 0, zx("gtk30"));
  icon_stock_entry(zx("gtk-undo"), zx("_Undo"), 0, 0, zx("gtk30"));
  icon_stock_entry(zx("gtk-underline"), zx("_Underline"), 0, 0, zx("gtk30"));
  icon_stock_entry(zx("gtk-undelete"), zx("_Undelete"), 0, 0, zx("gtk30"));
  icon_stock_entry(zx("gtk-strikethrough"), zx("_Strikethrough"), 0, 0, zx("gtk30"));
  icon_stock_entry(zx("gtk-stop"), zx("_Stop"), 0, 0, zx("gtk30"));
  icon_stock_entry(zx("gtk-spell-check"), zx("_Spell Check"), 0, 0, zx("gtk30"));
  icon_stock_entry(zx("gtk-sort-descending"), zx("_Descending"), 0, 0, zx("gtk30"));
  icon_stock_entry(zx("gtk-sort-ascending"), zx("_Ascending"), 0, 0, zx("gtk30"));
  icon_stock_entry(zx("gtk-select-font"), zx("_Font"), 0, 0, zx("gtk30"));
  icon_stock_entry(zx("gtk-select-color"), zx("_Color"), 0, 0, zx("gtk30"));
  icon_stock_entry(zx("gtk-select-all"), zx("Select _All"), 0, 0, zx("gtk30"));
  icon_stock_entry(zx("gtk-save-as"), zx("Save _As"), 0, 0, zx("gtk30"));
  icon_stock_entry(zx("gtk-save"), zx("_Save"), 4, 115, zx("gtk30"));
  icon_stock_entry(zx("gtk-revert-to-saved"), zx("_Revert"), 0, 0, zx("gtk30"));
  icon_stock_entry(zx("gtk-remove"), zx("_Remove"), 0, 0, zx("gtk30"));
  icon_stock_entry(zx("gtk-refresh"), zx("_Refresh"), 0, 0, zx("gtk30"));
  icon_stock_entry(zx("gtk-redo"), zx("_Redo"), 0, 0, zx("gtk30"));
  icon_stock_entry(zx("gtk-quit"), zx("_Quit"), 4, 113, zx("gtk30"));
  icon_stock_entry(zx("gtk-properties"), zx("_Properties"), 0, 0, zx("gtk30"));
  icon_stock_entry(zx("gtk-print-warning"), zx(""), 0, 0, zx(""));
  icon_stock_entry(zx("gtk-print-report"), zx(""), 0, 0, zx(""));
  icon_stock_entry(zx("gtk-print-preview"), zx("Print Pre_view"), 0, 0, zx("gtk30"));
  icon_stock_entry(zx("gtk-print-paused"), zx(""), 0, 0, zx(""));
  icon_stock_entry(zx("gtk-print-error"), zx(""), 0, 0, zx(""));
  icon_stock_entry(zx("gtk-print"), zx("_Print"), 0, 0, zx("gtk30"));
  icon_stock_entry(zx("gtk-preferences"), zx("_Preferences"), 0, 0, zx("gtk30"));
  icon_stock_entry(zx("gtk-paste"), zx("_Paste"), 4, 118, zx("gtk30"));
  icon_stock_entry(zx("gtk-page-setup"), zx("Page Set_up"), 0, 0, zx("gtk30"));
  icon_stock_entry(zx("gtk-orientation-reverse-portrait"), zx("Reverse portrait"), 0, 0,
                   zx("gtk30"));
  icon_stock_entry(zx("gtk-orientation-reverse-landscape"), zx("Reverse landscape"), 0,
                   0, zx("gtk30"));
  icon_stock_entry(zx("gtk-orientation-portrait"), zx("Portrait"), 0, 0, zx("gtk30"));
  icon_stock_entry(zx("gtk-orientation-landscape"), zx("Landscape"), 0, 0, zx("gtk30"));
  icon_stock_entry(zx("gtk-open"), zx("_Open"), 4, 111, zx("gtk30"));
  icon_stock_entry(zx("gtk-ok"), zx("_OK"), 0, 0, zx("gtk30"));
  icon_stock_entry(zx("gtk-no"), zx("_No"), 0, 0, zx("gtk30"));
  icon_stock_entry(zx("gtk-new"), zx("_New"), 4, 110, zx("gtk30"));
  icon_stock_entry(zx("gtk-network"), zx("_Network"), 0, 0, zx("gtk30"));
  icon_stock_entry(zx("gtk-missing-image"), zx(""), 0, 0, zx(""));
  icon_stock_entry(zx("gtk-media-stop"), zx("_Stop"), 0, 0, zx("gtk30-media"));
  icon_stock_entry(zx("gtk-media-rewind"), zx("R_ewind"), 0, 0, zx("gtk30-media"));
  icon_stock_entry(zx("gtk-media-record"), zx("_Record"), 0, 0, zx("gtk30-media"));
  icon_stock_entry(zx("gtk-media-previous"), zx("Pre_vious"), 0, 0, zx("gtk30-media"));
  icon_stock_entry(zx("gtk-media-play"), zx("_Play"), 0, 0, zx("gtk30-media"));
  icon_stock_entry(zx("gtk-media-pause"), zx("P_ause"), 0, 0, zx("gtk30-media"));
  icon_stock_entry(zx("gtk-media-next"), zx("_Next"), 0, 0, zx("gtk30-media"));
  icon_stock_entry(zx("gtk-media-forward"), zx("_Forward"), 0, 0, zx("gtk30-media"));
  icon_stock_entry(zx("gtk-leave-fullscreen"), zx("_Leave Fullscreen"), 0, 0,
                   zx("gtk30"));
  icon_stock_entry(zx("gtk-justify-right"), zx("_Right"), 0, 0, zx("gtk30"));
  icon_stock_entry(zx("gtk-justify-left"), zx("_Left"), 0, 0, zx("gtk30"));
  icon_stock_entry(zx("gtk-justify-fill"), zx("_Fill"), 0, 0, zx("gtk30"));
  icon_stock_entry(zx("gtk-justify-center"), zx("_Center"), 0, 0, zx("gtk30"));
  icon_stock_entry(zx("gtk-jump-to"), zx("_Jump to"), 0, 0, zx("gtk30"));
  icon_stock_entry(zx("gtk-italic"), zx("_Italic"), 0, 0, zx("gtk30"));
  icon_stock_entry(zx("gtk-info"), zx("_Information"), 0, 0, zx("gtk30"));
  icon_stock_entry(zx("gtk-index"), zx("_Index"), 0, 0, zx("gtk30"));
  icon_stock_entry(zx("gtk-indent"), zx("Increase Indent"), 0, 0, zx("gtk30"));
  icon_stock_entry(zx("gtk-home"), zx("_Home"), 0, 0, zx("gtk30"));
  icon_stock_entry(zx("gtk-help"), zx("_Help"), 0, 65470, zx("gtk30"));
  icon_stock_entry(zx("gtk-harddisk"), zx("_Hard Disk"), 0, 0, zx("gtk30"));
  icon_stock_entry(zx("gtk-goto-top"), zx("_Top"), 0, 0, zx("gtk30-navigation"));
  icon_stock_entry(zx("gtk-goto-last"), zx("_Last"), 0, 0, zx("gtk30-navigation"));
  icon_stock_entry(zx("gtk-goto-first"), zx("_First"), 0, 0, zx("gtk30-navigation"));
  icon_stock_entry(zx("gtk-goto-bottom"), zx("_Bottom"), 0, 0, zx("gtk30-navigation"));
  icon_stock_entry(zx("gtk-go-up"), zx("_Up"), 0, 0, zx("gtk30-navigation"));
  icon_stock_entry(zx("gtk-go-forward"), zx("_Forward"), 0, 0, zx("gtk30-navigation"));
  icon_stock_entry(zx("gtk-go-down"), zx("_Down"), 0, 0, zx("gtk30-navigation"));
  icon_stock_entry(zx("gtk-go-back"), zx("_Back"), 0, 0, zx("gtk30-navigation"));
  icon_stock_entry(zx("gtk-fullscreen"), zx("_Fullscreen"), 0, 0, zx("gtk30"));
  icon_stock_entry(zx("gtk-floppy"), zx("_Floppy"), 0, 0, zx("gtk30"));
  icon_stock_entry(zx("gtk-find-and-replace"), zx("Find and _Replace"), 4, 114,
                   zx("gtk30"));
  icon_stock_entry(zx("gtk-find"), zx("_Find"), 4, 102, zx("gtk30"));
  icon_stock_entry(zx("gtk-file"), zx("_File"), 0, 0, zx("gtk30"));
  icon_stock_entry(zx("gtk-execute"), zx("_Execute"), 0, 0, zx("gtk30"));
  icon_stock_entry(zx("gtk-edit"), zx("_Edit"), 0, 0, zx("gtk30"));
  icon_stock_entry(zx("gtk-dnd-multiple"), zx(""), 0, 0, zx(""));
  icon_stock_entry(zx("gtk-dnd"), zx(""), 0, 0, zx(""));
  icon_stock_entry(zx("gtk-disconnect"), zx("_Disconnect"), 0, 0, zx("gtk30"));
  icon_stock_entry(zx("gtk-discard"), zx("_Discard"), 0, 0, zx("gtk30"));
  icon_stock_entry(zx("gtk-directory"), zx(""), 0, 0, zx(""));
  icon_stock_entry(zx("gtk-dialog-warning"), zx("Warning"), 0, 0, zx("gtk30"));
  icon_stock_entry(zx("gtk-dialog-question"), zx("Question"), 0, 0, zx("gtk30"));
  icon_stock_entry(zx("gtk-dialog-info"), zx("Information"), 0, 0, zx("gtk30"));
  icon_stock_entry(zx("gtk-dialog-error"), zx("Error"), 0, 0, zx("gtk30"));
  icon_stock_entry(zx("gtk-dialog-authentication"), zx(""), 0, 0, zx(""));
  icon_stock_entry(zx("gtk-delete"), zx("_Delete"), 0, 0, zx("gtk30"));
  icon_stock_entry(zx("gtk-cut"), zx("Cu_t"), 4, 120, zx("gtk30"));
  icon_stock_entry(zx("gtk-copy"), zx("_Copy"), 4, 99, zx("gtk30"));
  icon_stock_entry(zx("gtk-convert"), zx("_Convert"), 0, 0, zx("gtk30"));
  icon_stock_entry(zx("gtk-connect"), zx("C_onnect"), 0, 0, zx("gtk30"));
  icon_stock_entry(zx("gtk-color-picker"), zx(""), 0, 0, zx(""));
  icon_stock_entry(zx("gtk-close"), zx("_Close"), 4, 119, zx("gtk30"));
  icon_stock_entry(zx("gtk-clear"), zx("_Clear"), 0, 0, zx("gtk30"));
  icon_stock_entry(zx("gtk-cdrom"), zx("_CD-ROM"), 0, 0, zx("gtk30"));
  icon_stock_entry(zx("gtk-caps-lock-warning"), zx(""), 0, 0, zx(""));
  icon_stock_entry(zx("gtk-cancel"), zx("_Cancel"), 0, 0, zx("gtk30"));
  icon_stock_entry(zx("gtk-bold"), zx("_Bold"), 0, 0, zx("gtk30"));
  icon_stock_entry(zx("gtk-apply"), zx("_Apply"), 0, 0, zx("gtk30"));
  icon_stock_entry(zx("gtk-add"), zx("_Add"), 0, 0, zx("gtk30"));
  icon_stock_entry(zx("gtk-about"), zx("_About"), 0, 0, zx("gtk30"));
  icon_original_ids = icon_array_copy(icon_ids);
}

static Value icon_stock_factory;

static Value api_icon_factory_lookup_default(Value id) {
  icon_init_stock();
  for (int i = zxv_length(icon_defaults) - 1; i >= 0; i--) {
    Value set = api_icon_factory_lookup(zx_get(icon_defaults, i), id);
    if (zxv_truth(set)) {
      return set;
    }
  }
  if (!zxv_truth(icon_stock_factory)) {
    icon_stock_factory = api_icon_factory_new();
  }
  Value set = api_icon_factory_lookup(icon_stock_factory, id);
  if (!zxv_truth(set) && zxv_index(icon_original_ids, id, 0) >= 0 &&
      !zx_equal(id, zx("gtk-discard"))) {
    Value source = api_icon_source_new();
    api_icon_source_set_icon_name(source, id);
    set = api_icon_set_new();
    api_icon_set_add_source(set, source);
    zx_set(icon_stock_factory, id, set);
  }
  return set;
}

static void api_icon_factory_add_default(Value f) {
  icon_init_stock();
  zxv_append(icon_defaults, f);
}

static void api_icon_factory_remove_default(Value f) {
  icon_init_stock();
  for (int i = zxv_length(icon_defaults) - 1; i >= 0; i--) {
    if (zx_equal(zx_get(icon_defaults, i), f)) {
      zxv_splice(icon_defaults, i, 1, zxv_undefined());
      return;
    }
  }
}

static Value api_stock_list_ids(void) {
  icon_init_stock();
  return icon_array_copy(icon_ids);
}

static int icon_id_before(Value a, Value b) {
  int i = 0;
  while (i < zxv_length(a) && i < zxv_length(b)) {
    int d = zxv_char_code(a, i) - zxv_char_code(b, i);
    if (d) {
      return d > 0;
    }
    i++;
  }
  return zxv_length(a) > zxv_length(b);
}

static void icon_record_id(Value id) {
  icon_init_stock();
  if (zxv_index(icon_ids, id, 0) < 0) {
    int j = 0;
    while (j < zxv_length(icon_ids) && icon_id_before(zx_get(icon_ids, j), id)) {
      j++;
    }
    zxv_splice(icon_ids, j, 0, zx_list(id));
  }
}

static void api_icon_factory_add(Value factory, Value id, Value set) {
  icon_record_id(id);
  Value old = api_icon_factory_lookup(factory, id);
  zx_set(factory, id, api_icon_set_ref(set));
  if (zxv_truth(old)) {
    api_icon_set_unref(old);
  }
}

static void api_stock_add(Value items, double count) {
  icon_init_stock();
  for (int i = 0; i < count && i < zxv_length(items); i++) {
    Value item = zx_get(items, i), id = zx_get(item, "stock_id");
    icon_record_id(id);
    zx_set(icon_items, id, api_stock_item_copy(item));
  }
}

static void api_stock_add_static(Value items, double count) {
  api_stock_add(items, count);
}

static void api_stock_set_translate_func(Value domain, Value func, Value data,
                                         Value notify) {
  icon_init_stock();
  Value old = zx_get(icon_translators, domain);
  if (zxv_truth(old) && zxv_truth(zx_get(old, "notify"))) {
    zx_call(zx_get(old, "notify"), zx_get(old, "data"));
  }
  zx_set(icon_translators, domain,
         zx_props("func", func, "data", data, "notify", notify));
}

static Value api_stock_lookup(Value id) {
  icon_init_stock();
  Value item = zx_get(icon_items, id);
  if (!zxv_truth(item)) {
    return zx_null();
  }
  Value out = api_stock_item_copy(item),
        tr = zx_get(icon_translators, zx_get(item, "translation_domain"));
  if (zxv_truth(tr) && zxv_truth(zx_get(tr, "func"))) {
    zx_set(out, "label",
           zx_call(zx_get(tr, "func"), zx_get(item, "label"), zx_get(tr, "data")));
  }
  return out;
}

// Search roots may carry an embedded icons array. This keeps resource discovery
// independent of the host filesystem. Entries use name, size, scale, context,
// filename and pixbuf, with optional theme and symbolic metadata.
static Value icon_builtin_list(void) {
  if (!zxv_truth(icon_builtins)) {
    icon_builtins = zx_array();
  }
  return icon_builtins;
}

static Value api_icon_theme_new(void) {
  return zx_props("paths", zx_array(), "resources", zx_array(), "custom", zx_null(),
                  "screen", zx_null(), "revision", 0);
}

static Value api_icon_theme_get_default(void) {
  if (!zxv_truth(icon_default_theme)) {
    icon_default_theme = api_icon_theme_new();
  }
  return icon_default_theme;
}

static void api_icon_theme_set_screen(Value t, Value screen) {
  zx_set(t, "screen", screen);
}

static Value api_icon_theme_get_for_screen(Value screen) {
  if (!zxv_truth(screen)) {
    return api_icon_theme_get_default();
  }
  Value theme = zx_get(screen, "iconTheme");
  if (!zxv_truth(theme)) {
    theme = api_icon_theme_new();
    api_icon_theme_set_screen(theme, screen);
    zx_set(screen, "iconTheme", theme);
  }
  return theme;
}

static void api_icon_theme_set_search_path(Value t, Value paths, double count) {
  zx_set(t, "paths", count > 0 ? zxv_range(paths, 0, count) : zx_array());
}

static Value api_icon_theme_get_search_path(Value t) {
  return icon_array_copy(zx_get(t, "paths"));
}

static void api_icon_theme_append_search_path(Value t, Value path) {
  zxv_append(zx_get(t, "paths"), path);
}

static void api_icon_theme_prepend_search_path(Value t, Value path) {
  zxv_splice(zx_get(t, "paths"), 0, 0, zx_list(path));
}

static void api_icon_theme_add_resource_path(Value t, Value path) {
  zxv_append(zx_get(t, "resources"), path);
}

static void api_icon_theme_set_custom_theme(Value t, Value name) {
  if (!zx_equal(t, icon_default_theme)) {
    zx_set(t, "custom", name);
  }
}

static Value icon_roots(Value t) {
  Value roots = api_icon_theme_get_search_path(t), resources = zx_get(t, "resources"),
        screen = zx_get(t, "screen");
  for (int i = 0; i < zxv_length(resources); i++) {
    zxv_append(roots, zx_get(resources, i));
  }
  if (zxv_truth(screen)) {
    // Resolve native-style path strings against the image's mounted icon roots.
    Value mounts = zx_get(screen, "iconRoots");
    if (zxv_truth(mounts)) {
      for (int i = 0; i < zxv_length(roots); i++) {
        Value path = zx_get(roots, i);
        if (zxv_is_string(path) && zxv_truth(zx_get(mounts, path))) {
          zx_set(roots, i, zx_get(mounts, path));
        }
      }
    }
    zxv_append(roots, screen);
  }
  return roots;
}

static double icon_number(Value o, Value key, double def) {
  if (!zxv_truth(o)) {
    return def;
  }
  Value v = zx_get(o, key);
  return zxv_is_number(v) ? zx_number(v) : def;
}

static double api_icon_theme_rescan_if_needed(Value t) {
  Value roots = icon_roots(t);
  double revision = 0;
  for (int i = 0; i < zxv_length(roots); i++) {
    Value root = zx_get(roots, i);
    if (!zxv_is_string(root)) {
      revision += icon_number(root, zx("revision"), 0);
    }
  }
  if (revision == zx_number(zx_get(t, "revision"))) {
    return 0;
  }
  zx_set(t, "revision", revision);
  return 1;
}

static Value api_icon_theme_get_example_icon_name(Value t) {
  Value roots = icon_roots(t);
  for (int i = 0; i < zxv_length(roots); i++) {
    Value r = zx_get(roots, i);
    if (!zxv_is_string(r) && zxv_truth(zx_get(r, "example"))) {
      return zx_get(r, "example");
    }
  }
  return zx_null();
}

static void api_icon_theme_add_builtin_icon(Value name, double size, Value pixbuf) {
  zxv_splice(icon_builtin_list(), 0, 0,
             zx_list(zx_props("name", name, "size", size, "scale", 1, "pixbuf", pixbuf,
                              "builtin", 1, "filename", zx_null())));
}

static Value icon_catalog(Value t, int builtin) {
  Value roots = icon_roots(t), out = zx_array(), custom = zx_get(t, "custom");
  for (int i = 0; i < zxv_length(roots); i++) {
    Value r = zx_get(roots, i);
    if (zxv_is_string(r)) {
      continue;
    }
    Value icons = zx_get(r, "icons");
    if (!zxv_is_array(icons)) {
      continue;
    }
    for (int j = 0; j < zxv_length(icons); j++) {
      Value e = zx_get(icons, j), theme = zx_get(e, "theme");
      if (!zxv_truth(custom) || !zxv_truth(theme) || zx_equal(custom, theme) ||
          zx_equal(theme, zx("hicolor"))) {
        zxv_append(out, e);
      }
    }
  }
  if (builtin) {
    Value a = icon_builtin_list();
    for (int i = 0; i < zxv_length(a); i++) {
      zxv_append(out, zx_get(a, i));
    }
  }
  return out;
}

static Value icon_distinct(Value t, Value key, Value filter, Value match, int builtin) {
  Value a = icon_catalog(t, builtin), out = zx_array();
  for (int i = 0; i < zxv_length(a); i++) {
    Value e = zx_get(a, i), v = zx_get(e, key);
    if (zxv_truth(v) && (!zxv_truth(match) || zx_equal(zx_get(e, filter), match)) &&
        zxv_index(out, v, 0) < 0) {
      zxv_append(out, v);
    }
  }
  return out;
}

static Value api_icon_theme_list_icons(Value t, Value context) {
  return icon_distinct(t, zx("name"), zx("context"), context, 0);
}

static Value api_icon_theme_list_contexts(Value t) {
  return icon_distinct(t, zx("context"), zx("name"), zx_null(), 0);
}

static Value api_icon_theme_get_icon_sizes(Value t, Value name) {
  return icon_distinct(t, zx("size"), zx("name"), name, 1);
}

static double api_icon_theme_has_icon(Value t, Value name) {
  return zxv_length(api_icon_theme_get_icon_sizes(t, name)) > 0;
}

static int icon_symbolic_name(Value name) {
  int n = zxv_length(name);
  return n >= 9 && zx_equal(zxv_units(name, n - 9, 9), zx("-symbolic"));
}

static Value icon_info(Value entry, double size, double scale, double flags) {
  return zx_props("entry", entry, "size", size, "scale", scale, "flags", flags, "refs",
                  1, "raw", 0);
}

static Value api_icon_info_new_for_pixbuf(Value theme, Value p) {
  (void)theme;
  return icon_info(zx_props("pixbuf", p, "size", 0, "scale", 1, "filename", zx_null()),
                   0, 1, 0);
}

static Value api_icon_info_copy(Value info) {
  zx_set(info, "refs", zx_number(zx_get(info, "refs")) + 1);
  return info;
}

static void api_icon_info_free(Value info) {
  double n = zx_number(zx_get(info, "refs")) - 1;
  zx_set(info, "refs", n);
  if (n == 0) {
    zx_set(info, "entry", zx_null());
  }
}

static double api_icon_info_get_base_size(Value info) {
  return icon_number(zx_get(info, "entry"), zx("size"), 0);
}

static double api_icon_info_get_base_scale(Value info) {
  return icon_number(zx_get(info, "entry"), zx("scale"), 1);
}

static Value icon_metadata(Value info, Value key) {
  Value v = zx_get(zx_get(info, "entry"), key);
  return zxv_truth(v) ? v : zx_null();
}

static Value api_icon_info_get_filename(Value info) {
  return icon_metadata(info, zx("filename"));
}

static Value api_icon_info_get_display_name(Value info) {
  return icon_metadata(info, zx("display_name"));
}

static Value api_icon_info_get_builtin_pixbuf(Value info) {
  return zxv_truth(icon_metadata(info, zx("builtin")))
             ? icon_metadata(info, zx("pixbuf"))
             : zx_null();
}

static double api_icon_info_is_symbolic(Value info) {
  return zxv_truth(icon_metadata(info, zx("symbolic")));
}

static void api_icon_info_set_raw_coordinates(Value info, double raw) {
  zx_set(info, "raw", raw != 0);
}

static double icon_coordinate_scale(Value info) {
  if (zxv_truth(zx_get(info, "raw"))) {
    return 1;
  }
  double base = api_icon_info_get_base_size(info),
         scale = zx_number(zx_get(info, "scale"));
  if (base < 0) {
    return zx_number(zx_get(info, "size")) * scale / 1000;
  }
  if (base > 0 && ((int)zx_number(zx_get(info, "flags")) & 16)) {
    return zx_number(zx_get(info, "size")) * scale /
           (base * api_icon_info_get_base_scale(info));
  }
  return scale / api_icon_info_get_base_scale(info);
}

static Value icon_position(Value p, double ratio) {
  return zx_props("x", (int)(zx_number(zx_get(p, "x")) * ratio + 0.5), "y",
                  (int)(zx_number(zx_get(p, "y")) * ratio + 0.5));
}

static Value api_icon_info_get_embedded_rect(Value info) {
  Value rect = icon_metadata(info, zx("embedded_rect"));
  if (!zxv_truth(rect)) {
    return zx_null();
  }
  double ratio = icon_coordinate_scale(info);
  Value out = icon_position(rect, ratio);
  zx_set(out, "width", (int)(zx_number(zx_get(rect, "width")) * ratio + 0.5));
  zx_set(out, "height", (int)(zx_number(zx_get(rect, "height")) * ratio + 0.5));
  return out;
}

static Value api_icon_info_get_attach_points(Value info) {
  Value points = icon_metadata(info, zx("attach_points"));
  if (!zxv_truth(points)) {
    return zx_null();
  }
  Value out = zx_array();
  double ratio = icon_coordinate_scale(info);
  for (int i = 0; i < zxv_length(points); i++) {
    zxv_append(out, icon_position(zx_get(points, i), ratio));
  }
  return out;
}

static Value icon_find(Value entries, Value name, double size, double scale,
                       int flags) {
  Value best = zx_null();
  double score = 0;
  for (int i = 0; i < zxv_length(entries); i++) {
    Value e = zx_get(entries, i);
    if (!zx_equal(zx_get(e, "name"), name)) {
      continue;
    }
    double base = icon_number(e, zx("size"), 0),
           density = icon_number(e, zx("scale"), 1);
    if ((flags & 1) && base < 0) {
      continue;
    }
    double delta = base < 0 ? 0 : base * density - size * scale;
    double cost = (delta < 0 ? 1000000 - delta : delta) * 2 + (density != scale);
    if (!zxv_truth(best) || cost < score) {
      score = cost;
      best = e;
    }
  }
  return zxv_truth(best) ? icon_info(best, size, scale, flags) : zx_null();
}

static Value api_icon_theme_choose_icon_for_scale(Value theme, Value names, double size,
                                                  double scale, double flags) {
  int f = flags;
  if (scale < 1 || (f & 3) == 3) {
    return zx_null();
  }
  Value entries = icon_catalog(theme, f & 4);
  for (int i = 0; i < zxv_length(names); i++) {
    Value name = zx_get(names, i);
    if (!zxv_is_string(name)) {
      break;
    }
    Value preferred = name;
    if ((f & 64) && !icon_symbolic_name(name)) {
      preferred = zx_join(name, "-symbolic");
    }
    if ((f & 32) && icon_symbolic_name(name)) {
      preferred = zxv_units(name, 0, zxv_length(name) - 9);
    }
    for (int j = 0; j < 2; j++) {
      Value candidate = j ? name : preferred;
      if (j && zx_equal(name, preferred)) {
        break;
      }
      if (f & 384) {
        Value dir =
            icon_find(entries, zx_join(candidate, (f & 128) ? zx("-ltr") : zx("-rtl")),
                      size, scale, f);
        if (zxv_truth(dir)) {
          return dir;
        }
      }
      Value found = icon_find(entries, candidate, size, scale, f);
      if (zxv_truth(found)) {
        return found;
      }
    }
  }
  return zx_null();
}

static Value api_icon_theme_choose_icon(Value t, Value names, double size,
                                        double flags) {
  return api_icon_theme_choose_icon_for_scale(t, names, size, 1, flags);
}

static Value api_icon_theme_lookup_icon_for_scale(Value t, Value name, double size,
                                                  double scale, double flags) {
  Value names = zx_list(name);
  if ((int)flags & 8) {
    for (int i = zxv_length(name) - 1; i > 0; i--) {
      if (zxv_char_code(name, i) == 45) {
        zxv_append(names, zxv_units(name, 0, i));
      }
    }
  }
  return api_icon_theme_choose_icon_for_scale(t, names, size, scale, flags);
}

static Value api_icon_theme_lookup_icon(Value t, Value name, double size,
                                        double flags) {
  return api_icon_theme_lookup_icon_for_scale(t, name, size, 1, flags);
}

static Value api_icon_theme_lookup_by_gicon_for_scale(Value t, Value g, double size,
                                                      double scale, double flags) {
  if (zxv_is_string(g)) {
    return api_icon_theme_lookup_icon_for_scale(t, g, size, scale, flags);
  }
  if (zxv_truth(zx_get(g, "src"))) {
    return api_icon_info_new_for_pixbuf(t, g);
  }
  Value names = zx_get(g, "names");
  return api_icon_theme_choose_icon_for_scale(
      t, zxv_is_array(names) ? names : zx_list(zx_get(g, "name")), size, scale, flags);
}

static Value api_icon_theme_lookup_by_gicon(Value t, Value g, double size,
                                            double flags) {
  return api_icon_theme_lookup_by_gicon_for_scale(t, g, size, 1, flags);
}

// Quarks are interned identifiers in the ZX value model.
static Value api_icon_theme_error_quark(void) {
  return zx("gtk-icon-theme-error-quark");
}

static Value icon_resize(Value p, double target, double scale) {
  if (!zxv_truth(p)) {
    return zx_null();
  }
  if (zxv_is_string(p)) {
    p = zx_props("src", p);
  }
  double w = icon_number(p, zx("width"), target),
         h = icon_number(p, zx("height"), target);
  if (w <= 0 || h <= 0) {
    return zx_null();
  }
  double ratio = target > 0 ? target / (w > h ? w : h) : scale;
  int width = w * ratio + 0.5, height = h * ratio + 0.5;
  return zx_props("src", zx_get(p, "src"), "width", width > 0 ? width : 1, "height",
                  height > 0 ? height : 1);
}

static Value api_icon_info_load_icon(Value info) {
  if (!zxv_truth(info)) {
    return zx_null();
  }
  double scale = zx_number(zx_get(info, "scale")),
         size = zx_number(zx_get(info, "size"));
  int flags = zx_number(zx_get(info, "flags"));
  Value p = icon_metadata(info, zx("pixbuf"));
  if (!zxv_truth(p)) {
    p = api_icon_info_get_filename(info);
  }
  double base = api_icon_info_get_base_size(info);
  if (zxv_is_string(p) && base > 0) {
    double extent = base * api_icon_info_get_base_scale(info);
    p = zx_props("src", p, "width", extent, "height", extent);
  }
  return icon_resize(p, ((flags & 16) || base < 0) ? size * scale : 0,
                     scale / api_icon_info_get_base_scale(info));
}

static Value icon_surface(Value p, double scale, Value window) {
  if (!zxv_truth(p)) {
    return zx_null();
  }
  zx_set(p, "device_scale", scale);
  zx_set(p, "window", window);
  return p;
}

static Value api_icon_info_load_surface(Value info, Value window) {
  return icon_surface(api_icon_info_load_icon(info), icon_number(info, zx("scale"), 1),
                      window);
}

static Value api_icon_theme_load_icon_for_scale(Value t, Value name, double size,
                                                double scale, double flags) {
  return api_icon_info_load_icon(
      api_icon_theme_lookup_icon_for_scale(t, name, size, scale, (int)flags | 4));
}

static Value api_icon_theme_load_icon(Value t, Value name, double size, double flags) {
  return api_icon_theme_load_icon_for_scale(t, name, size, 1, flags);
}

static Value api_icon_theme_load_surface(Value t, Value name, double size, double scale,
                                         Value window, double flags) {
  return icon_surface(api_icon_theme_load_icon_for_scale(t, name, size, scale, flags),
                      scale, window);
}

static Value api_icon_info_load_symbolic(Value info, Value fg, Value success,
                                         Value warning, Value error) {
  Value p = api_icon_info_load_icon(info);
  if (!zxv_truth(p)) {
    return zx_null();
  }
  double symbolic = api_icon_info_is_symbolic(info);
  zx_set(p, "was_symbolic", symbolic);
  if (symbolic) {
    zx_set(p, "color", fg);
    zx_set(p, "success_color", success);
    zx_set(p, "warning_color", warning);
    zx_set(p, "error_color", error);
  }
  return p;
}

static Value api_icon_info_load_symbolic_for_context(Value info, Value context) {
  return api_icon_info_load_symbolic(
      info, zx_get(context, "color"), zx_get(context, "success_color"),
      zx_get(context, "warning_color"), zx_get(context, "error_color"));
}

static Value api_icon_info_load_symbolic_for_style(Value info, Value style,
                                                   double state) {
  Value fg = zx_get(style, "fg");
  return api_icon_info_load_symbolic(info, zxv_is_array(fg) ? zx_get(fg, state) : fg,
                                     zx_null(), zx_null(), zx_null());
}

static Value icon_ready(Value job, Value args) {
  (void)args;
  Value cancel = zx_get(job, "cancel");
  if (zxv_truth(cancel) && zxv_truth(zx_get(cancel, "cancelled"))) {
    zx_set(job, "result", zx_null());
  }
  zx_call(zx_get(job, "callback"), zx_get(job, "info"), job, zx_get(job, "data"));
  return zx_null();
}

static void icon_async(Value info, Value result, Value cancel, Value callback,
                       Value data) {
  if (!zxv_truth(callback)) {
    return;
  }
  Value job = zx_props("info", info, "result", result, "cancel", cancel, "callback",
                       callback, "data", data);
  Value pending = zxv_awaitable_new();
  zxv_awaitable_react(pending, zxv_callback(icon_ready), zxv_callback(icon_ready), job);
  zxv_awaitable_settle(pending, zx_null(), 0);
}

static void api_icon_info_load_icon_async(Value info, Value cancel, Value callback,
                                          Value data) {
  icon_async(info, api_icon_info_load_icon(info), cancel, callback, data);
}

static void api_icon_info_load_symbolic_async(Value info, Value fg, Value success,
                                              Value warning, Value error, Value cancel,
                                              Value callback, Value data) {
  icon_async(info, api_icon_info_load_symbolic(info, fg, success, warning, error),
             cancel, callback, data);
}

static void api_icon_info_load_symbolic_for_context_async(Value info, Value context,
                                                          Value cancel, Value callback,
                                                          Value data) {
  icon_async(info, api_icon_info_load_symbolic_for_context(info, context), cancel,
             callback, data);
}

static Value api_icon_info_load_icon_finish(Value info, Value job) {
  return zx_equal(info, zx_get(job, "info")) ? zx_get(job, "result") : zx_null();
}

static Value api_icon_info_load_symbolic_finish(Value info, Value job) {
  return api_icon_info_load_icon_finish(info, job);
}

static Value api_icon_info_load_symbolic_for_context_finish(Value info, Value job) {
  return api_icon_info_load_icon_finish(info, job);
}

static Value icon_render(Value set, double direction, double state, double size,
                         double scale, Value context) {
  Value a = zx_get(set, "sources"), dims = api_icon_size_lookup(size);
  double pixels = icon_number(dims, zx("width"), 0) * scale;
  for (int i = 0; i < zxv_length(a); i++) {
    Value s = zx_get(a, i);
    if ((!api_icon_source_get_direction_wildcarded(s) &&
         direction != api_icon_source_get_direction(s)) ||
        (!api_icon_source_get_state_wildcarded(s) &&
         state != api_icon_source_get_state(s)) ||
        (size != -1 && !api_icon_source_get_size_wildcarded(s) &&
         size != api_icon_source_get_size(s))) {
      continue;
    }
    Value p = api_icon_source_get_pixbuf(s), name = api_icon_source_get_icon_name(s);
    if (zxv_truth(name)) {
      Value theme = zxv_truth(context) ? zx_get(context, "iconTheme") : zx_null();
      p = api_icon_theme_load_icon_for_scale(
          zxv_truth(theme) ? theme : api_icon_theme_get_default(), name, pixels / scale,
          scale, direction == 2 ? 256 : 128);
    } else if (!zxv_truth(p)) {
      p = api_icon_source_get_filename(s);
    }
    if (zxv_truth(p)) {
      Value image =
          icon_resize(p, api_icon_source_get_size_wildcarded(s) ? pixels : 0, 1);
      if (!zxv_truth(image)) {
        continue;
      }
      // GtkIconSet stretches wildcarded pixbuf sources to the registered rectangle.
      if (!zxv_truth(name) && api_icon_source_get_size_wildcarded(s) &&
          zxv_truth(dims)) {
        zx_set(image, "width", pixels);
        zx_set(image, "height", zx_number(zx_get(dims, "height")) * scale);
      }
      if (api_icon_source_get_state_wildcarded(s) && state == 4) {
        zx_set(image, "opacity", 0.5);
      }
      return image;
    }
  }
  return zx_null();
}

static Value api_icon_set_render_icon(Value set, Value style, double direction,
                                      double state, double size, Value widget,
                                      Value detail) {
  (void)detail;
  return icon_render(set, direction, state, size, 1,
                     zxv_truth(widget) ? widget : style);
}

static Value api_icon_set_render_icon_pixbuf(Value set, Value context, double size) {
  return icon_render(set, icon_number(context, zx("direction"), 1),
                     icon_number(context, zx("state"), 0), size, 1, context);
}

static Value api_icon_set_render_icon_surface(Value set, Value context, double size,
                                              double scale, Value window) {
  return icon_surface(icon_render(set, icon_number(context, zx("direction"), 1),
                                  icon_number(context, zx("state"), 0), size, scale,
                                  context),
                      scale, window);
}
#endif
