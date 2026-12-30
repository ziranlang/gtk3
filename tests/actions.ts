import * as g from "ziran/gtk3/view";
import { print } from "ziran";

function translate(s: string, data: string) {
  return s === "Open" ? data : s;
}

function called(a: any, data: string) {
  print("call", g.gtk_action_get_name(a), data);
}

function changed(a: any, current: any, data: string) {
  print(
    "radio",
    g.gtk_radio_action_get_current_value(a),
    g.gtk_action_get_name(current),
    data
  );
}

function detached(w: any, m: any) {
  print(
    "detach",
    g.gtk_menu_get_attach_widget(m) === null ? 1 : 0,
    g.gtk_menu_get_for_attach_widget(w).length
  );
}

const group = g.gtk_action_group_new("main");
g.gtk_action_group_set_translate_func(group, translate, "_Open", null);
g.gtk_action_group_add_actions(
  group,
  [
    {
      name: "open",
      label: "Open",
      accelerator: "<Control>o",
      tooltip: "File",
      callback: called
    }
  ],
  1,
  "ok"
);
const a = g.gtk_action_group_get_action(group, "open");
g.gtk_action_set_accel_group(a, g.gtk_accel_group_new());
const p = g.gtk_action_create_menu_item(a),
  t = g.gtk_action_create_tool_item(a);
print(
  "proxy",
  g.gtk_action_get_accel_path(a),
  g.gtk_menu_item_get_label(p),
  g.gtk_tool_button_get_label(t),
  g.gtk_action_get_proxies(a).length,
  g.gtk_action_create_menu(a) === null ? 1 : 0,
  g.gtk_action_create_icon(a, 1) === null ? 1 : 0
);
g.gtk_menu_item_activate(p);
g.gtk_action_group_set_sensitive(group, false);
g.gtk_action_set_visible(a, false);
g.gtk_action_set_short_label(a, "Short");
g.gtk_action_set_label(a, "Long");
print(
  "sync",
  g.gtk_widget_get_sensitive(p) ? 1 : 0,
  g.gtk_widget_get_visible(p) ? 1 : 0,
  g.gtk_menu_item_get_label(p),
  g.gtk_tool_button_get_label(t)
);
g.gtk_activatable_set_use_action_appearance(p, false);
g.gtk_action_set_label(a, "Next");
g.gtk_activatable_set_related_action(t, null);
print("drop", g.gtk_menu_item_get_label(p), g.gtk_action_get_proxies(a).length);
g.gtk_action_group_set_sensitive(group, true);
g.gtk_action_group_add_toggle_actions(
  group,
  [{ name: "tick", label: "Check", callback: called, is_active: true }],
  1,
  "toggle"
);
const tick = g.gtk_action_group_get_action(group, "tick");
g.gtk_action_activate(tick);
print("tick", g.gtk_toggle_action_get_active(tick) ? 1 : 0);
g.gtk_action_group_add_radio_actions(
  group,
  [
    { name: "one", label: "One", value: 1 },
    { name: "two", label: "Two", value: 2 }
  ],
  2,
  2,
  changed,
  "data"
);
const r = g.gtk_action_group_get_action(group, "one");
print(
  "initial",
  g.gtk_radio_action_get_current_value(r),
  g.gtk_radio_action_get_group(r).length
);
g.gtk_radio_action_set_current_value(r, 1);
const w = g.gtk_button_new();
g.gtk_actionable_set_detailed_action_name(w, "app.open::file");
print(
  "detail",
  g.gtk_actionable_get_action_name(w),
  g.gtk_actionable_get_action_target_value(w)
);
const m = g.gtk_menu_new();
g.gtk_menu_attach_to_widget(m, w, detached);
g.gtk_menu_attach(m, g.gtk_menu_item_new_with_label("First"), 0, 1, 0, 1);
print(
  "menu",
  g.gtk_menu_get_attach_widget(m) === w ? 1 : 0,
  g.gtk_menu_get_for_attach_widget(w).length,
  g.gtk_menu_item_get_label(g.gtk_menu_get_active(m))
);
g.gtk_menu_detach(m);
const x = g.gtk_radio_menu_item_new(null),
  y = g.gtk_radio_menu_item_new(null);
g.gtk_radio_menu_item_join_group(y, x);
g.gtk_menu_item_activate(y);
g.gtk_menu_item_activate(y);
print(
  "items",
  g.gtk_check_menu_item_get_active(x) ? 1 : 0,
  g.gtk_check_menu_item_get_active(y) ? 1 : 0
);
