import * as g from "ziran/gtk3/view";
import { print } from "ziran";

function sample(out: any[], m: any) {
  out.push(g.gtk_tree_model_iter_n_children(m, null));
  const it = g.gtk_tree_model_get_iter_first(m);
  if (it) {
    do {
      out.push(g.gtk_tree_model_get(m, it, [0, -1])[0]);
    } while (g.gtk_tree_model_iter_next(m, it));
  }
}

function path(p: any) {
  return p ? p[0] : -1;
}

export function main() {
  const m = g.gtk_list_store_newv(2, ["int", "boolean"]);
  const a = g.gtk_list_store_insert_with_valuesv(m, -1, [0, 1], [8, true], 2),
    b = g.gtk_list_store_insert_with_valuesv(m, -1, [0, 1], [4, false], 2),
    c = g.gtk_list_store_insert_with_valuesv(m, -1, [0, 1], [2, true], 2);
  g.gtk_tree_model_rows_reordered_with_length(m, [], null, [0, 1, 2], 3);
  const f = g.gtk_tree_model_filter_new(m, null);
  g.gtk_tree_model_filter_set_visible_column(f, 1);
  const s = g.gtk_tree_model_sort_new_with_model(f);
  const out: any[] = [
    g.gtk_tree_model_get_flags(f),
    g.gtk_tree_model_get_flags(s),
    g.gtk_tree_sortable_get_sort_column_id(s).column,
    g.gtk_tree_sortable_has_default_sort_func(s) ? 1 : 0,
    g.gtk_tree_model_filter_get_model(f) === m ? 1 : 0,
    g.gtk_tree_model_sort_get_model(s) === f ? 1 : 0
  ];
  sample(out, s);
  g.gtk_tree_sortable_set_sort_column_id(s, 0, 0);
  sample(out, s);
  out.push(
    path(g.gtk_tree_model_filter_convert_child_path_to_path(f, [1])),
    path(g.gtk_tree_model_filter_convert_path_to_child_path(f, [1])),
    path(g.gtk_tree_model_sort_convert_child_path_to_path(s, [1])),
    path(g.gtk_tree_model_sort_convert_path_to_child_path(s, [0]))
  );
  const x = g.gtk_tree_model_filter_convert_child_iter_to_iter(f, c),
    y = g.gtk_tree_model_sort_convert_child_iter_to_iter(s, x);
  g.gtk_tree_model_ref_node(s, y);
  g.gtk_tree_model_sort_clear_cache(s);
  g.gtk_tree_model_filter_clear_cache(f);
  out.push(g.gtk_tree_model_sort_iter_is_valid(s, y) ? 1 : 0);
  const back = g.gtk_tree_model_sort_convert_iter_to_child_iter(s, y);
  g.gtk_tree_model_unref_node(s, y);
  out.push(
    g.gtk_tree_model_get_value(
      m,
      g.gtk_tree_model_filter_convert_iter_to_child_iter(f, back),
      0
    )
  );
  g.gtk_list_store_set_value(m, b, 1, true);
  sample(out, s);
  g.gtk_list_store_set_value(m, a, 0, 0);
  sample(out, s);
  const first = g.gtk_tree_model_get_iter_first(f);
  g.gtk_tree_model_ref_node(f, first);
  g.gtk_list_store_set_value(m, a, 0, 1);
  g.gtk_tree_model_unref_node(f, first);
  sample(out, s);
  g.gtk_list_store_remove(m, b);
  sample(out, s);
  g.gtk_tree_model_sort_reset_default_sort_func(s);
  g.gtk_tree_sortable_set_sort_column_id(s, -1, 0);
  g.gtk_list_store_swap(m, a, c);
  sample(out, s);
  const tree = g.gtk_tree_store_newv(1, ["int"]);
  const root = g.gtk_tree_store_insert_with_valuesv(tree, null, -1, [0], [99], 1);
  g.gtk_tree_store_insert_with_valuesv(tree, root, -1, [0], [3], 1);
  g.gtk_tree_store_insert_with_valuesv(tree, root, -1, [0], [7], 1);
  const threshold = { min: 5 },
    t = g.gtk_tree_model_filter_new(tree, [0]);
  g.gtk_tree_model_filter_set_visible_func(
    t,
    (m: any, it: any, d: any) => g.gtk_tree_model_get_value(m, it, 0) >= d.min,
    threshold,
    null
  );
  g.gtk_tree_model_filter_set_modify_func(
    t,
    1,
    ["int"],
    (m: any, it: any, col: number, d: number) =>
      g.gtk_tree_model_get_value(
        g.gtk_tree_model_filter_get_model(m),
        g.gtk_tree_model_filter_convert_iter_to_child_iter(m, it),
        0
      ) *
        d +
      col,
    3,
    null
  );
  out.push(g.gtk_tree_model_get_flags(t));
  sample(out, t);
  threshold.min = 0;
  g.gtk_tree_model_filter_refilter(t);
  sample(out, t);
  g.gtk_tree_store_remove(tree, root);
  sample(out, t);
  print(JSON.stringify(out));
}
