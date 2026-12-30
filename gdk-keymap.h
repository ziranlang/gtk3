// Independent C99 adapter for GDK 3.24.49 gdkkeys (LGPL-2.1+). The generated
// keymap.h converts symbols to Unicode and cannot describe physical keyboards.
// Supply surface.keymap (or surface.host.keymap) and update it in place for
// layout/lock changes. ZX has no automatic XKB subscription or GType registry.
// See tests/gdk-keymap.ts for a two-layout descriptor. Missing data stays absent.
static Value gkm_get_for_display(Value display) {
  if (!zxv_truth(display) || zxv_truth(zx_get(display, "closed"))) {
    return zx_null();
  }
  Value surface = zx_get(display, "surface");
  if (!zxv_truth(surface)) {
    return zx_null();
  }
  Value map = zx_get(surface, "keymap"), host = zx_get(surface, "host");
  if (!zxv_truth(map) && zxv_truth(host)) {
    map = zx_get(host, "keymap");
  }
  return zxv_truth(map) ? map : zx_null();
}

static Value gkm_get_default(void) {
  return gkm_get_for_display(gd_default_display());
}

static Value gkm_code(Value map, double code) {
  Value codes = zx_get(map, "codes");
  for (int i = 0; i < zxv_length(codes); i++) {
    Value key = zx_get(codes, i);
    if (zx_number(zx_get(key, "keycode")) == code) {
      return key;
    }
  }
  return zx_null();
}

static Value gkm_entries(Value map, double target, int by_code) {
  Value codes = zx_get(map, "codes"), keys = zx_array(), values = zx_array();
  for (int i = 0; i < zxv_length(codes); i++) {
    Value key = zx_get(codes, i), groups = zx_get(key, "groups");
    double code = zx_number(zx_get(key, "keycode"));
    if (by_code && code != target) {
      continue;
    }
    for (int j = 0; j < zxv_length(groups); j++) {
      Value levels = zx_get(zx_get(groups, j), "levels");
      for (int k = 0; k < zxv_length(levels); k++) {
        Value val = zx_get(levels, k);
        if (!by_code && zx_number(val) != target) {
          continue;
        }
        zxv_append(keys, zx_props("keycode", code, "group", j, "level", k));
        if (by_code) {
          zxv_append(values, val);
        }
      }
    }
  }
  if (!zxv_length(keys)) {
    return zx_null();
  }
  return by_code ? zx_props("keys", keys, "keyvals", values) : keys;
}

static Value gkm_get_entries_for_keyval(Value map, double val) {
  return val ? gkm_entries(map, val, 0) : zx_null();
}

static Value gkm_get_entries_for_keycode(Value map, double code) {
  return gkm_entries(map, code, 1);
}

static double gkm_lookup_key(Value map, Value entry) {
  Value key = gkm_code(map, zx_number(zx_get(entry, "keycode")));
  if (!zxv_truth(key)) {
    return 0;
  }
  Value group = zx_get(zx_get(key, "groups"), zx_get(entry, "group"));
  return zxv_truth(group) ? gd_number(zx_get(group, "levels"), zx_get(entry, "level"))
                          : 0;
}

// Each group supplies its key type as a mask and a table indexed by masked
// state. A rule may override the symbol for transformations such as Caps Lock.
static Value gkm_translate_keyboard_state(Value map, double code, double state,
                                          double group) {
  Value key = gkm_code(map, code);
  if (!zxv_truth(key) || group < 0 || group > 3) {
    return zx_null();
  }
  Value groups = zx_get(key, "groups"), redirect = zx_get(key, "effective_groups");
  if (zxv_is_array(redirect)) {
    group = zx_number(zx_get(redirect, group));
  }
  Value layout = zx_get(groups, group);
  if (!zxv_truth(layout)) {
    return zx_null();
  }
  Value rules = zx_get(layout, "rules"), mask = zx_get(layout, "mask");
  if (!zxv_truth(rules) || !zxv_is_number(mask)) {
    return zx_null();
  }
  Value rule = zx_get(rules, (int)state & (int)zx_number(mask));
  if (!zxv_truth(rule)) {
    return zx_null();
  }
  Value level = zx_get(rule, "level"), consumed = zx_get(rule, "consumed"),
        val = zx_get(rule, "keyval");
  if (!zxv_is_number(level) || !zxv_is_number(consumed)) {
    return zx_null();
  }
  if (!zxv_is_number(val)) {
    val = zx_get(zx_get(layout, "levels"), level);
  }
  if (!zxv_truth(val)) {
    return zx_null();
  }
  return zx_props("keyval", val, "effective_group", group, "level", level,
                  "consumed_modifiers", consumed);
}

static Value gkm_get_direction(Value map) {
  Value directions = zx_get(map, "directions"), group = zx_get(map, "group");
  return zxv_is_array(directions) && zxv_is_number(group) ? zx_get(directions, group)
                                                          : zx_null();
}

static Value gkm_have_bidi_layouts(Value map) {
  Value directions = zx_get(map, "directions");
  if (!zxv_is_array(directions) || !zxv_length(directions)) {
    return zx_null();
  }
  int left = 0, right = 0;
  for (int i = 0; i < zxv_length(directions); i++) {
    double direction = zx_number(zx_get(directions, i));
    if (direction == 0) {
      left = 1;
    }
    if (direction == 1) {
      right = 1;
    }
  }
  return zx_bool(left && right);
}

static Value gkm_get_caps_lock_state(Value map) {
  return zx_get(map, "caps_lock");
}

static Value gkm_get_num_lock_state(Value map) {
  return zx_get(map, "num_lock");
}

static Value gkm_get_scroll_lock_state(Value map) {
  return zx_get(map, "scroll_lock");
}

static Value gkm_get_modifier_state(Value map) {
  return zx_get(map, "modifier_state");
}

static Value gkm_get_modifier_mask(Value map, double intent) {
  Value masks = zx_get(map, "modifier_masks");
  return zxv_truth(masks) ? zx_get(masks, intent) : zx_null();
}

static Value gkm_add_virtual_modifiers(Value map, double state) {
  Value mods = zx_get(map, "virtual_modifiers");
  if (!zxv_is_array(mods)) {
    return zx_null();
  }
  int result = (int)state;
  for (int i = 0; i < zxv_length(mods); i++) {
    Value pair = zx_get(mods, i);
    if ((int)state & (int)zx_number(zx_get(pair, "physical"))) {
      result |= (int)zx_number(zx_get(pair, "virtual"));
    }
  }
  return zx(result);
}

static Value gkm_map_virtual_modifiers(Value map, double state) {
  Value mods = zx_get(map, "virtual_modifiers");
  if (!zxv_is_array(mods)) {
    return zx_null();
  }
  int result = (int)state, ok = 1;
  for (int i = 0; i < zxv_length(mods); i++) {
    Value pair = zx_get(mods, i);
    if ((int)state & (int)zx_number(zx_get(pair, "virtual"))) {
      int physical = (int)zx_number(zx_get(pair, "physical"));
      if (result & physical) {
        ok = 0;
      }
      result |= physical;
    }
  }
  return zx_props("success", zx_bool(ok), "state", result);
}

#define register_gdk_keymap()                                                          \
  zxv_export("gdk_keymap_get_for_display", zxv_callback(gkm_get_for_display));         \
  zxv_export("gdk_keymap_get_default", zxv_callback(gkm_get_default));                 \
  zxv_export("gdk_keymap_get_entries_for_keyval",                                      \
             zxv_callback(gkm_get_entries_for_keyval));                                \
  zxv_export("gdk_keymap_get_entries_for_keycode",                                     \
             zxv_callback(gkm_get_entries_for_keycode));                               \
  zxv_export("gdk_keymap_lookup_key", zxv_callback(gkm_lookup_key));                   \
  zxv_export("gdk_keymap_translate_keyboard_state",                                    \
             zxv_callback(gkm_translate_keyboard_state));                              \
  zxv_export("gdk_keymap_get_direction", zxv_callback(gkm_get_direction));             \
  zxv_export("gdk_keymap_have_bidi_layouts", zxv_callback(gkm_have_bidi_layouts));     \
  zxv_export("gdk_keymap_get_caps_lock_state", zxv_callback(gkm_get_caps_lock_state)); \
  zxv_export("gdk_keymap_get_num_lock_state", zxv_callback(gkm_get_num_lock_state));   \
  zxv_export("gdk_keymap_get_scroll_lock_state",                                       \
             zxv_callback(gkm_get_scroll_lock_state));                                 \
  zxv_export("gdk_keymap_get_modifier_state", zxv_callback(gkm_get_modifier_state));   \
  zxv_export("gdk_keymap_get_modifier_mask", zxv_callback(gkm_get_modifier_mask));     \
  zxv_export("gdk_keymap_add_virtual_modifiers",                                       \
             zxv_callback(gkm_add_virtual_modifiers));                                 \
  zxv_export("gdk_keymap_map_virtual_modifiers",                                       \
             zxv_callback(gkm_map_virtual_modifiers));
