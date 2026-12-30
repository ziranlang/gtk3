import * as g from "ziran/gtk3/view";
import { print } from "ziran";

function item(i: any) {
  print(
    "item",
    g.gtk_tool_item_get_icon_size(i),
    g.gtk_tool_item_get_orientation(i),
    g.gtk_tool_item_get_toolbar_style(i),
    g.gtk_tool_item_get_relief_style(i),
    g.gtk_tool_item_get_text_alignment(i),
    g.gtk_tool_item_get_text_orientation(i),
    g.gtk_tool_item_get_ellipsize_mode(i),
    g.gtk_tool_item_get_text_size_group(i) ? 1 : 0
  );
}

function shell(s: any) {
  print(
    "shell",
    g.gtk_tool_shell_get_icon_size(s),
    g.gtk_tool_shell_get_orientation(s),
    g.gtk_tool_shell_get_style(s),
    g.gtk_tool_shell_get_relief_style(s),
    g.gtk_tool_shell_get_text_alignment(s),
    g.gtk_tool_shell_get_text_orientation(s),
    g.gtk_tool_shell_get_ellipsize_mode(s),
    g.gtk_tool_shell_get_text_size_group(s) ? 1 : 0
  );
}

const p = g.gtk_tool_palette_new(),
  a = g.gtk_tool_item_group_new("A"),
  b = g.gtk_tool_item_group_new("B"),
  t = g.gtk_toolbar_new(),
  i = g.gtk_tool_button_new(null, "One"),
  j = g.gtk_tool_item_new();
item(i);
shell(t);
shell(a);
print(
  "palette",
  g.gtk_tool_palette_get_icon_size(p),
  g.gtk_tool_palette_get_style(p),
  g.gtk_orientable_get_orientation(p),
  g.gtk_tool_palette_get_hadjustment(p) ? 1 : 0,
  g.gtk_tool_palette_get_vadjustment(p) ? 1 : 0
);
g.gtk_container_add(p, a);
g.gtk_container_add(p, b);
g.gtk_tool_item_group_insert(a, i, -1);
g.gtk_toolbar_insert(t, j, -1);
item(i);
item(j);
g.gtk_tool_palette_set_exclusive(p, a, true);
g.gtk_tool_palette_set_expand(p, b, true);
g.gtk_tool_palette_set_group_position(p, b, 0);
print(
  "group",
  g.gtk_tool_palette_get_group_position(p, a),
  g.gtk_tool_palette_get_group_position(p, b),
  g.gtk_tool_palette_get_exclusive(p, a) ? 1 : 0,
  g.gtk_tool_palette_get_expand(p, b) ? 1 : 0,
  g.gtk_tool_item_group_get_collapsed(a) ? 1 : 0,
  g.gtk_tool_item_group_get_collapsed(b) ? 1 : 0
);
g.gtk_tool_palette_set_icon_size(p, 5);
g.gtk_tool_palette_set_style(p, 3);
g.gtk_tool_item_group_set_ellipsize(a, 2);
item(i);
g.gtk_orientable_set_orientation(p, 0);
item(i);
g.gtk_tool_palette_unset_icon_size(p);
g.gtk_tool_palette_unset_style(p);
item(i);
g.gtk_toolbar_set_style(t, 1);
g.gtk_toolbar_set_icon_size(t, 4);
g.gtk_orientable_set_orientation(t, 1);
item(j);
print("bar", g.gtk_toolbar_get_relief_style(t), g.gtk_toolbar_get_drop_index(t, 3, 4));
const x = g.gtk_tool_palette_get_drag_target_group(),
  y = g.gtk_tool_palette_get_drag_target_item();
print("targets", x.target, x.flags, x.info, y.target, y.flags, y.info);
const label = g.gtk_label_new("label"),
  m = g.gtk_menu_item_new_with_label("menu");
g.gtk_container_add(j, label);
g.gtk_tool_item_set_tooltip_text(j, "tip");
const tip = g.gtk_widget_get_tooltip_text(label);
g.gtk_tool_item_set_tooltip_markup(j, "<b>tip</b>");
print("tip", tip, g.gtk_widget_get_tooltip_markup(label));
g.gtk_tool_item_set_proxy_menu_item(j, "test", m);
print(
  "proxy",
  g.gtk_tool_item_get_proxy_menu_item(j, "test") === m ? 1 : 0,
  g.gtk_tool_item_get_proxy_menu_item(j, "other") === null ? 1 : 0,
  g.gtk_tool_item_retrieve_proxy_menu_item(j) === m ? 1 : 0
);
g.gtk_tool_item_rebuild_menu(j);
g.gtk_tool_shell_rebuild_menu(t);
g.gtk_tool_item_toolbar_reconfigured(j);
const mark = g.gtk_tool_item_new();
g.gtk_toolbar_set_drop_highlight_item(t, mark, 0);
const attached = g.gtk_widget_get_parent(mark) === t,
  n = g.gtk_toolbar_get_n_items(t);
g.gtk_toolbar_set_drop_highlight_item(t, null, -1);
print("mark", attached ? 1 : 0, n, g.gtk_widget_get_parent(mark) ? 0 : 1);
g.gtk_tool_palette_set_drag_source(p, 1);
g.gtk_tool_palette_add_drag_dest(p, label, 0, 3, 2);
const list = g.gtk_drag_dest_get_target_list(label);
print(
  "dest",
  g.gtk_target_list_find(list, x.target) === 0 ? 1 : 0,
  g.gtk_target_list_find(list, y.target) === 0 ? 1 : 0
);
g.gtk_widget_show_all(p);
g.gtk_widget_set_allocation(p, { x: 0, y: 0, width: 200, height: 150 });
g.gtk_widget_set_allocation(a, { x: 10, y: 10, width: 100, height: 100 });
g.gtk_widget_set_allocation(i, { x: 8, y: 9, width: 20, height: 20 });
print(
  "drop",
  g.gtk_tool_palette_get_drop_group(p, 18, 19) === a ? 1 : 0,
  g.gtk_tool_item_group_get_drop_item(a, 8, 9) === i ? 1 : 0,
  g.gtk_tool_palette_get_drop_item(p, 18, 19) === i ? 1 : 0,
  g.gtk_tool_palette_get_drop_item(p, 38, 19) ? 0 : 1
);
// Check identity through ZX's in-image drag signal path.
let received = false;
g.g_signal_connect(
  label,
  "drag-data-received",
  (w: any, ctx: any, cx: number, cy: number, data: any) => {
    received =
      g.gtk_tool_palette_get_drag_item(p, data) === i &&
      g.gtk_tool_palette_get_drag_item(g.gtk_tool_palette_new(), data) === null;
  },
  null
);
const context = g.gtk_drag_begin_with_coordinates(
  i,
  g.gtk_drag_source_get_target_list(i),
  2,
  1,
  null,
  0,
  0
);
g.gtk_drag_get_data(label, context, y.target, 0);
if (!received) {
  throw new Error("palette drag identity");
}
