#include <gdk/gdk.h>
#include <stdio.h>

int main(int argc, char **argv) {
  gdk_init(&argc, &argv);
  GdkKeymap *map = gdk_keymap_get_for_display(gdk_display_get_default());
  printf("%d %d %d %d %d %d %u\n", map == gdk_keymap_get_default(),
         gdk_keymap_get_direction(map), gdk_keymap_have_bidi_layouts(map),
         gdk_keymap_get_caps_lock_state(map), gdk_keymap_get_num_lock_state(map),
         gdk_keymap_get_scroll_lock_state(map), gdk_keymap_get_modifier_state(map));
  for (int i = 0; i < 7; i++) {
    printf("%u\n", gdk_keymap_get_modifier_mask(map, i));
  }
  GdkModifierType mods = GDK_MOD4_MASK;
  gdk_keymap_add_virtual_modifiers(map, &mods);
  printf("%u\n", mods);
  mods = GDK_SUPER_MASK;
  int ok = gdk_keymap_map_virtual_modifiers(map, &mods);
  printf("%d %u\n", ok, mods);
  GdkKeymapKey *keys;
  guint *vals;
  int count;
  if (!gdk_keymap_get_entries_for_keycode(map, 29, &keys, &vals, &count)) {
    return 1;
  }
  for (int i = 0; i < count; i++) {
    printf("%u %d %d %u %u\n", keys[i].keycode, keys[i].group, keys[i].level, vals[i],
           gdk_keymap_lookup_key(map, keys + i));
  }
  guint val = vals[0];
  g_free(keys);
  g_free(vals);
  if (!gdk_keymap_get_entries_for_keyval(map, val, &keys, &count)) {
    return 1;
  }
  for (int i = 0; i < count; i++) {
    printf("%u %d %d\n", keys[i].keycode, keys[i].group, keys[i].level);
  }
  g_free(keys);
  for (int layout = 0; layout < 2; layout++) {
    for (int state = 0; state < 10; state++) {
      int group, level;
      GdkModifierType consumed;
      if (!gdk_keymap_translate_keyboard_state(map, 29, state < 8 ? state : state + 120,
                                               layout, &val, &group, &level,
                                               &consumed)) {
        return 1;
      }
      printf("%u %d %d %u\n", val, group, level, consumed);
    }
  }
  mods = GDK_SUPER_MASK | GDK_HYPER_MASK;
  ok = gdk_keymap_map_virtual_modifiers(map, &mods);
  printf("%d %u\n", ok, mods);
}
