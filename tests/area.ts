import * as g from "ziran/gtk3/view";
import { print } from "ziran";

function context(c: any) {
  const r = g.gtk_cell_area_context_get_allocation(c),
    w = g.gtk_cell_area_context_get_preferred_width(c),
    h = g.gtk_cell_area_context_get_preferred_height(c);
  print("ctx", r.width, r.height, w.minimum, w.natural, h.minimum, h.natural);
}

function packing(a: any, c: any) {
  const p = g.gtk_cell_area_cell_get(a, c, [
    "expand",
    "pack-type",
    "align",
    "fixed-size"
  ]);
  print(
    "pack",
    p.expand ? 1 : 0,
    p["pack-type"],
    p.align ? 1 : 0,
    p["fixed-size"] ? 1 : 0
  );
}

function alloc(c: any, r: any, b: any, data: any) {
  print("rect", c === data ? 1 : 0, r.x, r.y, r.width, r.height, b.x, b.width);
  return false;
}

const w = g.gtk_label_new(""),
  a = g.gtk_cell_area_box_new(),
  t = g.gtk_cell_renderer_text_new(),
  b = g.gtk_cell_renderer_toggle_new();
let c = g.gtk_cell_area_create_context(a);
context(c);
g.gtk_cell_area_context_push_preferred_width(c, 7, 12);
g.gtk_cell_area_context_push_preferred_width(c, 9, 10);
g.gtk_cell_area_context_allocate(c, 30, 40);
context(c);
context(g.gtk_cell_area_copy_context(a, c));
g.gtk_cell_area_context_reset(c);
context(c);
g.gtk_cell_area_add(a, t);
g.gtk_cell_area_box_pack_end(a, b, true, true, true);
c = g.gtk_cell_area_create_context(a);
packing(a, t);
packing(a, b);
g.gtk_cell_area_box_set_spacing(a, 4);
const cells = [
  t,
  b,
  g.gtk_cell_renderer_pixbuf_new(),
  g.gtk_cell_renderer_spinner_new(),
  g.gtk_cell_renderer_progress_new()
];
for (let i = 0; i < cells.length; i++) {
  const cell = cells[i],
    align = g.gtk_cell_renderer_get_alignment(cell);
  print(
    "cell",
    align.xalign,
    align.yalign,
    g.gtk_cell_renderer_get_request_mode(cell),
    g.gtk_cell_renderer_get_preferred_width(cell, w).minimum,
    g.gtk_cell_renderer_get_preferred_height(cell, w).minimum
  );
}
for (let i = 0; i < 32; i++) {
  if (!i || !(i & (i - 1))) {
    print("state", i, g.gtk_cell_renderer_get_state(b, w, i));
  }
}
g.gtk_cell_renderer_set_fixed_size(t, 30, 18);
g.gtk_cell_renderer_set_fixed_size(b, 22, 20);
const store = g.gtk_list_store_newv(1, ["string"]),
  it = g.gtk_list_store_append(store);
g.gtk_cell_area_apply_attributes(a, store, it, false, false);
const size = g.gtk_cell_area_get_preferred_width(a, c, w);
print("width", size.minimum, size.natural, g.gtk_cell_area_get_request_mode(a));
g.gtk_cell_area_get_preferred_height(a, c, w);
context(c);
context(g.gtk_cell_area_copy_context(a, c));
g.gtk_cell_area_context_allocate(c, 80, 26);
const r = g.gtk3_rectangle(4, 2, 80, 26),
  bg = g.gtk3_rectangle(0, 0, 88, 30);
g.gtk_cell_area_foreach_alloc(a, c, w, r, bg, alloc, t);
const aligned = g.gtk_cell_renderer_get_aligned_area(b, w, 0, r);
print("aligned", aligned.x, aligned.y, aligned.width, aligned.height);
g.gtk_cell_area_add_focus_sibling(a, b, t);
const focused = g.gtk_cell_area_focus(a, 0);
print(
  "focus",
  focused ? 1 : 0,
  g.gtk_cell_area_get_focus_cell(a) === b ? 1 : 0,
  g.gtk_cell_area_get_focus_from_sibling(a, t) === b ? 1 : 0,
  g.gtk_cell_area_is_activatable(a) ? 1 : 0
);
g.gtk_cell_area_remove_focus_sibling(a, b, t);
g.gtk_cell_area_attribute_connect(a, t, "text", 2);
print("attr", g.gtk_cell_area_attribute_get_column(a, t, "text"));
g.gtk_cell_area_attribute_disconnect(a, t, "text");
print("attr", g.gtk_cell_area_attribute_get_column(a, t, "text"));
print(
  "path",
  g.gtk_cell_area_get_current_path_string(a),
  g.gtk_cell_layout_get_area(a) === a ? 1 : 0,
  g.gtk_cell_area_context_get_area(c) === a ? 1 : 0
);
g.gtk_cell_area_context_allocate(c, -1, 42);
context(c);
const req = g.gtk_cell_renderer_get_preferred_size(t, w);
print(
  "size",
  req.minimum.width,
  req.minimum.height,
  req.natural.width,
  req.natural.height
);
g.gtk_cell_renderer_set_alignment(b, 0.25, 1);
const moved = g.gtk_cell_renderer_get_aligned_area(b, w, 0, r);
print("aligned", moved.x, moved.y, moved.width, moved.height);
const hit = g.gtk_cell_area_get_cell_at_position(a, c, w, r, 45, 10);
print("hit", hit.renderer === b ? 1 : 0, hit.allocation.x, hit.allocation.width);
print(
  "activate",
  g.gtk_cell_renderer_activate(b, null, w, "0", r, r, 0) ? 1 : 0,
  g.gtk_cell_renderer_toggle_get_active(b) ? 1 : 0
);
g.gtk_cell_area_cell_set(a, t, { expand: true, align: true });
packing(a, t);
g.gtk_cell_layout_set_attributes(a, t, { text: 0 });
g.gtk_list_store_set_value(store, it, 0, "example");
g.gtk_cell_area_apply_attributes(a, store, it, false, false);
print("model", t.text, g.gtk_cell_area_attribute_get_column(a, t, "text"));
g.gtk_cell_area_remove(a, t);
print(
  "remove",
  g.gtk_cell_area_has_renderer(a, t) ? 1 : 0,
  g.gtk_cell_area_has_renderer(a, b) ? 1 : 0
);
