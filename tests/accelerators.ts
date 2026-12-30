import { open_map, rewind_map, close_map } from "./accelerators-fd.c";
import * as g from "ziran/gtk3/view";
import { print } from "ziran";

function sample(s: string) {
  const a = g.gtk_accelerator_parse(s),
    b = g.gtk_accelerator_parse_with_keycode(s),
    code = b.keycodes.length ? b.keycodes[0] : 0;
  const row: any[] = [
    s,
    a.key,
    a.mods,
    g.gtk_accelerator_name(a.key, a.mods),
    g.gtk_accelerator_get_label(a.key, a.mods),
    g.gtk_accelerator_valid(a.key, a.mods) ? 1 : 0,
    b.key,
    b.mods,
    g.gtk_accelerator_name_with_keycode(null, b.key, code, b.mods),
    g.gtk_accelerator_get_label_with_keycode(null, b.key, code, b.mods)
  ];
  for (const c of b.keycodes) {
    row.push(c);
  }
  print(row.join("|"));
}

function visit(data: any, path: string, key: number, mods: number, changed: boolean) {
  data.total += key + mods + (changed ? 1 : 0);
}

export function main() {
  for (const s of [
    "<ctrl>A",
    "<Shft><Alt>F5",
    "<ctl>Tab",
    "<Shift>space",
    "<Primary>Return",
    "<Mod1><Mod2><Mod3><Mod4><Mod5><Shift><Control><Super><Hyper><Meta><Release>x",
    "<bad>x",
    "<Ctrl>bad",
    "<Ctrl>",
    "<Ctrl>0x26",
    "<Ctrl>0x00",
    "<Ctrl>KP_Add",
    "<Meta>XF86AudioPlay",
    "<Ctrl>Greek_ALPHA",
    "<Ctrl>exclam",
    "Page_Up",
    "ISO_Left_Tab",
    "Escape",
    "BackSpace",
    "Left",
    "<Ctrl>Left",
    "<Ctrl>backslash",
    "<Ctrl>KP_Enter",
    "<Ctrl>F35",
    "<Ctrl>plus"
  ]) {
    sample(s);
  }
  const group = g.gtk_accel_group_new(),
    w = g.gtk_window_new(0);
  g.gtk_window_add_accel_group(w, group);
  const masks = [g.gtk_accelerator_get_default_mod_mask()];
  g.gtk_accelerator_set_default_mod_mask(16);
  masks.push(
    g.gtk_accelerator_get_default_mod_mask(),
    g.gtk_accel_group_get_modifier_mask(group),
    g.gtk_accel_groups_from_object(w)[0] === group ? 1 : 0
  );
  g.gtk_accel_group_lock(group);
  g.gtk_accel_group_lock(group);
  g.gtk_accel_group_unlock(group);
  masks.push(g.gtk_accel_group_get_is_locked(group) ? 1 : 0);
  g.gtk_accel_group_unlock(group);
  masks.push(g.gtk_accel_group_get_is_locked(group) ? 1 : 0);
  print(masks.join("|"));
  const closure = (owner: any, obj: any, key: number, mods: number) =>
    owner === group && obj === w && key === 97 && mods === 4;
  g.gtk_accel_group_connect(group, 97, 4, 1, closure);
  const entries = [
    g.gtk_accel_group_query(group, 97, 4).length,
    g.gtk_accel_group_from_accel_closure(closure) === group ? 1 : 0,
    g.gtk_accel_group_find(
      group,
      (e: any, c: any, d: any) => e.flags === 1 && c === d,
      closure
    ).key,
    g.gtk_accel_groups_activate(w, 97, 4) ? 1 : 0,
    g.gtk_accel_group_activate(group, "<Primary>a", w, 97, 4) ? 1 : 0
  ];
  const l = g.gtk_accel_label_new("Test");
  g.gtk_accel_label_set_accel_closure(l, closure);
  g.gtk_accel_label_set_accel(l, 65, 6);
  const manual = g.gtk_accel_label_get_accel(l);
  entries.push(
    manual.key,
    manual.mods,
    g.gtk_accel_label_refetch(l) ? 1 : 0,
    g.gtk_accel_label_get_accel_width(l),
    g.gtk_accel_group_disconnect(group, closure) ? 1 : 0
  );
  print(entries.join("|"));
  const p = "<Test>/First",
    q = "<Test>/Other";
  g.gtk_accel_map_add_entry(p, 97, 6);
  g.gtk_accel_map_add_entry(q, 98, 4);
  const e = g.gtk_accel_map_lookup_entry(p);
  const paths = [
    g.gtk_accel_map_get() === g.gtk_accel_map_get() ? 1 : 0,
    e.key,
    e.mods
  ];
  g.gtk_accel_map_lock_path(p);
  paths.push(g.gtk_accel_map_change_entry(p, 99, 4, true) ? 1 : 0);
  g.gtk_accel_map_unlock_path(p);
  g.gtk_accel_group_connect_by_path(
    group,
    p,
    (owner: any, obj: any, key: number, mods: number) =>
      owner === group && obj === w && key === 99 && mods === 4
  );
  paths.push(
    g.gtk_accel_map_change_entry(p, 99, 4, true) ? 1 : 0,
    g.gtk_accel_groups_activate(w, 99, 4) ? 1 : 0,
    g.gtk_accel_group_disconnect_key(group, 99, 4) ? 1 : 0
  );
  g.gtk_accel_map_add_filter("*Other");
  const a = { total: 0 },
    b = { total: 0 };
  g.gtk_accel_map_foreach(a, visit);
  g.gtk_accel_map_foreach_unfiltered(b, visit);
  paths.push(a.total, b.total);
  print(paths.join("|"));

  const button = g.gtk_button_new();
  g.gtk_widget_add_accelerator(button, "clicked", group, 120, 4, 1);
  const closures = g.gtk_widget_list_accel_closures(button);
  print(
    [
      closures.length,
      g.gtk_accel_group_from_accel_closure(closures[0]) === group ? 1 : 0,
      g.gtk_widget_remove_accelerator(button, group, 120, 4) ? 1 : 0,
      g.gtk_widget_list_accel_closures(button).length
    ].join("|")
  );
  g.gtk_accel_map_load_scanner({
    text: '; comment\n(gtk_accel_path "<Test>/First" "<Primary>F2")\n'
  });
  const first = g.gtk_accel_map_lookup_entry(p);
  g.gtk_accel_map_save("accelerators.map");
  g.gtk_accel_map_change_entry(p, 102, 0, true);
  g.gtk_accel_map_load("accelerators.map");
  const restored = g.gtk_accel_map_lookup_entry(p);
  print([first.key, first.mods, restored.key, restored.mods].join("|"));
  const entry = g.gtk_entry_new();
  let count = 0;
  g.g_signal_connect(
    entry,
    "activate",
    () => {
      count++;
    },
    null
  );
  const set = g.gtk_binding_set_new("TestKeys");
  const result = [g.gtk_binding_set_find("TestKeys") === set ? 1 : 0];
  g.gtk_binding_entry_add_signal(set, 102, 4, "activate", []);
  result.push(g.gtk_binding_set_activate(set, 102, 4, entry) ? 1 : 0);
  g.gtk_binding_entry_remove(set, 102, 4);
  result.push(g.gtk_binding_set_activate(set, 102, 4, entry) ? 1 : 0);
  const cls = g.gtk_binding_set_by_class(entry);
  g.gtk_binding_entry_add_signall(cls, 65474, 0, "activate", null);
  result.push(
    g.gtk_bindings_activate(entry, 65474, 0) ? 1 : 0,
    g.gtk_bindings_activate_event(entry, {
      type: 8,
      keyval: 65474,
      hardware_keycode: 71,
      state: 0
    })
      ? 1
      : 0
  );
  g.gtk_binding_entry_skip(cls, 65474, 0);
  result.push(
    g.gtk_bindings_activate(entry, 65474, 0) ? 1 : 0,
    g.gtk_bindings_activate(entry, 65293, 0) ? 1 : 0,
    g.gtk_bindings_activate(entry, 65476, 0) ? 1 : 0,
    count
  );
  print(result.join("|"));
  g.gtk_widget_show(l);
  g.gtk_widget_get_preferred_width(l);
  const parsed = [
    g.gtk_accel_label_get_accel_width(l) > 0 ? 1 : 0,
    g.gtk_binding_entry_add_signal_from_string(
      set,
      'bind "<Control>g" { "activate" () }'
    ),
    g.gtk_binding_set_activate(set, 103, 4, entry) ? 1 : 0
  ];
  g.gtk_binding_set_add_path(set, 2, "GtkEntry", 8);
  parsed.push(
    g.gtk_bindings_activate(entry, 103, 4) ? 1 : 0,
    g.gtk_binding_entry_add_signal_from_string(set, 'unbind "<Control>g"'),
    g.gtk_binding_set_activate(set, 103, 4, entry) ? 1 : 0
  );
  print(parsed.join("|"));
  const fd = open_map();
  g.gtk_accel_map_save_fd(fd);
  g.gtk_accel_map_change_entry(p, 98, 0, true);
  const offset = rewind_map(fd);
  g.gtk_accel_map_load_fd(fd);
  print([offset, g.gtk_accel_map_lookup_entry(p).key, close_map(fd)].join("|"));
  g.gtk_accel_group_connect_by_path(group, p, () => true);
  g.gtk_accel_group_connect_by_path(group, q, () => true);
  const collision = [
    g.gtk_accel_map_change_entry(p, 98, 4, false) ? 1 : 0,
    g.gtk_accel_map_change_entry(p, 98, 4, true) ? 1 : 0
  ];
  const other = g.gtk_accel_map_lookup_entry(q);
  collision.push(
    other.key,
    other.mods,
    g.gtk_accel_group_activate(group, "<Primary>d", w, 98, 4) ? 1 : 0
  );
  print(collision.join("|"));
}
