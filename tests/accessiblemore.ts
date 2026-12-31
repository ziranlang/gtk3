import * as g from "ziran/gtk3/view";
import { print } from "ziran";

function activated(v: any, path: any, col: any, data: any) {
  if (col === data.col && path[0] === 0 && g.gtk_tree_view_get_model(v)) {
    data.hits++;
  }
}

function relations() {
  const entry = g.gtk_entry_new(),
    label = g.gtk_label_new("Name"),
    hint = g.gtk_label_new("Required");
  const field = g.gtk_widget_get_accessible(entry),
    caption = g.gtk_widget_get_accessible(label),
    help = g.gtk_widget_get_accessible(hint),
    targets = [caption, help];
  const set = g.atk_object_ref_relation_set(field),
    first = g.atk_relation_new(targets, 1, 4);
  targets[0] = help;
  g.atk_relation_set_add(set, first);
  g.atk_relation_set_add(set, first);
  print(
    g.atk_relation_get_target(first).length,
    +(g.atk_relation_get_target(first)[0] === caption)
  );
  targets[0] = caption;
  g.atk_relation_set_add(set, g.atk_relation_new(targets, 2, 4));
  const desc = g.atk_relation_new([help], 1, 14);
  g.atk_relation_set_add(set, desc);
  const again = g.atk_object_ref_relation_set(field);
  print(
    +(set === again),
    g.atk_relation_set_get_n_relations(again),
    +(g.atk_relation_set_get_relation_by_type(again, 4) === first),
    g.atk_relation_get_target(first).length,
    +(g.atk_relation_get_target(first)[1] === help),
    +(g.atk_relation_set_get_relation(again, 1) === desc),
    g.atk_relation_set_get_n_relations(g.atk_object_ref_relation_set(caption))
  );
  const panel = g.gtk_box_new(1, 0);
  g.gtk_container_add(panel, label);
  g.gtk_container_add(panel, hint);
  g.gtk_container_add(panel, entry);
  g.gtk_widget_show_all(panel);
  const props = g.gtk3_render_widget(entry).props,
    hintId = g.gtk3_render_widget(hint).props.id;
  if (
    props["aria-labelledby"] !== g.gtk3_render_widget(label).props.id + " " + hintId ||
    props["aria-describedby"] !== hintId
  ) {
    throw new Error("Explicit ATK label and description targets");
  }
  g.atk_object_set_name(field, "Filename");
  g.atk_object_set_description(field, "Current name");
  g.atk_object_set_role(field, 28);
  print(
    g.atk_object_get_name(field),
    g.atk_object_get_description(field),
    g.atk_object_get_role(field)
  );
}

export function main() {
  relations();
  const container = g.gtk_container_cell_accessible_new(),
    renderer = g.gtk_cell_renderer_text_new(),
    one = g.gtk_renderer_cell_accessible_new(renderer),
    two = g.gtk_renderer_cell_accessible_new(renderer);
  g.gtk_container_cell_accessible_add_child(container, one);
  g.gtk_container_cell_accessible_add_child(container, two);
  const label = g.gtk_label_new("a");
  g.gtk_accessible_set_widget(container, label);
  print(
    g.atk_object_get_role(container),
    g.atk_object_get_role(one),
    g.atk_object_get_n_accessible_children(container),
    +(g.atk_object_ref_accessible_child(container, 1) === two),
    +(g.atk_object_get_parent(one) === container),
    +(g.gtk_accessible_get_widget(one) === label)
  );
  g.gtk_container_cell_accessible_remove_child(container, one);
  g.gtk_accessible_connect_widget_destroyed(container);
  g.gtk_widget_destroy(label);
  print(
    +(g.gtk_container_cell_accessible_get_children(container)[0] === two),
    +(g.gtk_accessible_get_widget(container) === null),
    +(g.gtk_accessible_get_widget(two) === null)
  );
  const book = g.gtk_notebook_new(),
    child = g.gtk_label_new("body");
  g.gtk_notebook_append_page(book, child, g.gtk_label_new("Tab"));
  const nb = g.gtk_widget_get_accessible(book),
    page = g.gtk_notebook_page_accessible_new(nb, child);
  print(
    g.atk_object_get_role(page),
    g.atk_object_get_index_in_parent(page),
    +(g.atk_object_get_parent(page) === nb),
    +(
      g.atk_object_ref_accessible_child(page, 0) === g.gtk_widget_get_accessible(child)
    ),
    g.atk_object_get_name(page)
  );
  g.gtk_notebook_page_accessible_invalidate(page);
  print(
    +(g.atk_object_get_parent(page) === null),
    g.atk_object_get_n_accessible_children(page),
    +(g.atk_object_ref_accessible_child(page, 0) === null)
  );
  const store = g.gtk_tree_store_newv(1, ["string"]),
    it = g.gtk_tree_store_insert_with_valuesv(store, null, -1, [0], ["parent"], 1);
  g.gtk_tree_store_insert_with_valuesv(store, it, -1, [0], ["child"], 1);
  const v = g.gtk_tree_view_new_with_model(store),
    win = g.gtk_window_new(0),
    col = g.gtk_tree_view_column_new_with_attributes(
      "Name",
      g.gtk_cell_renderer_text_new(),
      "text",
      0
    );
  g.gtk_tree_view_append_column(v, col);
  const multi = g.gtk_tree_view_column_new_with_attributes(
    "More",
    g.gtk_cell_renderer_text_new(),
    "text",
    0
  );
  g.gtk_tree_view_column_pack_start(multi, g.gtk_cell_renderer_toggle_new(), false);
  g.gtk_tree_view_append_column(v, multi);
  g.gtk_container_add(win, v);
  g.gtk_window_set_default_size(win, 320, 160);
  g.gtk_widget_show_all(win);
  g.gtk_widget_realize(v);
  g.gtk_widget_size_allocate(win, { x: 0, y: 0, width: 320, height: 160 });
  g.gtk3_render_widget(v);
  const root = g.atk_get_root();
  print(
    g.atk_object_get_role(root),
    +(g.gtk_toplevel_accessible_get_children(root).indexOf(win) >= 0)
  );
  const p = g.gtk_widget_get_accessible(v),
    cell = g.atk_table_ref_at(p, 0, 0);
  g.gtk_tree_view_column_set_sort_indicator(col, true);
  g.gtk_tree_selection_unselect_all(g.gtk_tree_view_get_selection(v));
  print(
    g.gtk_cell_accessible_parent_get_child_index(p, cell),
    g.gtk_cell_accessible_parent_get_renderer_state(p, cell),
    +(g.gtk_accessible_get_widget(cell) === v)
  );
  g.gtk_cell_accessible_parent_expand_collapse(p, cell);
  const kid = g.atk_table_ref_at(p, 1, 1),
    sub = g.atk_object_ref_accessible_child(kid, 1);
  print(
    g.gtk_cell_accessible_parent_get_renderer_state(p, cell),
    g.atk_object_get_n_accessible_children(kid),
    +(g.atk_object_get_parent(sub) === kid),
    g.atk_object_get_index_in_parent(sub),
    g.gtk_cell_accessible_parent_get_child_index(p, sub)
  );
  const pos = g.gtk_cell_accessible_parent_get_cell_position(p, kid),
    headers = g.gtk_cell_accessible_parent_get_column_header_cells(p, kid);
  print(
    pos.row,
    pos.column,
    headers.length,
    +(headers[0] === g.atk_object_ref_accessible_child(p, 1)),
    +(g.gtk_cell_accessible_parent_get_row_header_cells(p, cell) === null)
  );
  const t = g.atk_table_cell_get_position(kid);
  print(
    t.row,
    t.column,
    +(g.atk_table_cell_get_table(kid) === p),
    g.atk_table_cell_get_column_header_cells(kid).length,
    +(g.atk_table_cell_get_row_header_cells(kid) === null)
  );
  const span = g.atk_table_cell_get_row_column_span(kid);
  print(
    span.row,
    span.column,
    span.row_span,
    span.column_span,
    g.atk_table_cell_get_row_span(kid),
    g.atk_table_cell_get_column_span(kid)
  );
  const set = g.atk_relation_set_new();
  g.gtk_cell_accessible_parent_update_relationset(p, cell, set);
  print(g.atk_relation_set_get_n_relations(set), +g.atk_relation_set_contains(set, 16));
  g.gtk3_render_widget(v);
  const base = g.gtk_tree_view_get_cell_area(v, [0], col),
    area = g.gtk_cell_accessible_parent_get_cell_area(p, cell),
    ext = g.gtk_cell_accessible_parent_get_cell_extents(p, cell, 1);
  print(
    area.x - base.x,
    base.width - area.width,
    area.y - base.y,
    +(ext.x === area.x),
    +(ext.width === area.width),
    +(ext.height === area.height)
  );
  const data = { hits: 0, col };
  g.g_signal_connect(v, "row-activated", activated, data);
  g.gtk_cell_accessible_parent_activate(p, cell);
  const focus = g.gtk_cell_accessible_parent_grab_focus(p, cell);
  g.gtk_cell_accessible_parent_edit(p, cell);
  print(data.hits, +focus, +g.atk_table_is_row_selected(p, 0));
  g.gtk_cell_accessible_parent_expand_collapse(p, cell);
  g.gtk_cell_accessible_parent_update_relationset(p, cell, set);
  print(g.atk_table_get_n_rows(p), g.atk_relation_set_get_n_relations(set));
}
