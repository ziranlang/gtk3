import * as g from "ziran/gtk3/gdk";
import { print } from "ziran";

function line(fields: any[]) {
  print(fields.join(" "));
}

export function main() {
  // Explicit subset of the XKB us,de fixture from the private X server.
  const lower = { level: 0, consumed: 24579 };
  const upper = { level: 1, consumed: 24579 };
  const deLower = { level: 0, consumed: 24707 };
  const deUpper = { level: 1, consumed: 24707 };
  const layout = {
    group: 0,
    directions: [0, 0],
    caps_lock: false,
    num_lock: false,
    scroll_lock: false,
    modifier_state: 0,
    modifier_masks: [4, 0, 1, 4, 12, 0, 469762061],
    virtual_modifiers: [
      { physical: 64, virtual: 67108864 },
      { physical: 64, virtual: 134217728 }
    ],
    codes: [
      {
        keycode: 29,
        groups: [
          { levels: [121, 89, 0, 0], mask: 3, rules: [lower, upper, upper, lower] },
          {
            levels: [122, 90, 2299, 165],
            mask: 131,
            rules: {
              0: deLower,
              1: deUpper,
              2: deUpper,
              3: deLower,
              128: { level: 2, consumed: 24707 },
              129: { level: 3, consumed: 24707 }
            }
          }
        ]
      },
      { keycode: 52, groups: [{ levels: [122, 90] }, { levels: [121, 89] }] }
    ]
  };
  const display = g.gdk_display_open({ width: 800, height: 600, keymap: layout });
  const map = g.gdk_keymap_get_for_display(display);
  line([
    map === g.gdk_keymap_get_default() ? 1 : 0,
    g.gdk_keymap_get_direction(map),
    g.gdk_keymap_have_bidi_layouts(map) ? 1 : 0,
    g.gdk_keymap_get_caps_lock_state(map) ? 1 : 0,
    g.gdk_keymap_get_num_lock_state(map) ? 1 : 0,
    g.gdk_keymap_get_scroll_lock_state(map) ? 1 : 0,
    g.gdk_keymap_get_modifier_state(map)
  ]);
  for (let i = 0; i < 7; i++) {
    print(g.gdk_keymap_get_modifier_mask(map, i));
  }
  print(g.gdk_keymap_add_virtual_modifiers(map, 64));
  const mapped = g.gdk_keymap_map_virtual_modifiers(map, 67108864);
  line([mapped.success ? 1 : 0, mapped.state]);
  const result = g.gdk_keymap_get_entries_for_keycode(map, 29);
  for (let i = 0; i < result.keys.length; i++) {
    const k = result.keys[i];
    line([
      k.keycode,
      k.group,
      k.level,
      result.keyvals[i],
      g.gdk_keymap_lookup_key(map, k)
    ]);
  }
  const keys = g.gdk_keymap_get_entries_for_keyval(map, result.keyvals[0]);
  for (let i = 0; i < keys.length; i++) {
    const k = keys[i];
    line([k.keycode, k.group, k.level]);
  }
  for (let group = 0; group < 2; group++) {
    for (let state = 0; state < 10; state++) {
      const t = g.gdk_keymap_translate_keyboard_state(
        map,
        29,
        state < 8 ? state : state + 120,
        group
      );
      line([t.keyval, t.effective_group, t.level, t.consumed_modifiers]);
    }
  }
  const collision = g.gdk_keymap_map_virtual_modifiers(map, 201326592);
  line([collision.success ? 1 : 0, collision.state]);
  const none = g.gdk_display_open({ width: 400, height: 300 });
  if (
    g.gdk_keymap_get_for_display(none) ||
    g.gdk_keymap_translate_keyboard_state(map, 99, 0, 0)
  ) {
    print("unexpected layout");
  }
}
