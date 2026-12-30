import * as g from "ziran/gtk3/view";
import { print } from "ziran";

function dump(l: any) {
  const a = g.gtk_target_table_new_from_list(l);
  for (let i = 0; i < a.length; i++) {
    print([a[i].target, a[i].flags, a[i].info].join(" "));
  }
  g.gtk_target_table_free(a, a.length);
}

function describe(d: any) {
  if (!d) {
    print("missing");
    return;
  }
  print(
    [
      g.gtk_selection_data_get_data_type(d),
      g.gtk_selection_data_get_format(d),
      g.gtk_selection_data_get_length(d),
      g.gtk_selection_data_targets_include_text(d),
      g.gtk_selection_data_targets_include_image(d, 0),
      g.gtk_selection_data_targets_include_uri(d)
    ].join(" ")
  );
}

export function main() {
  const l = g.gtk_target_list_new(null, 0);
  g.gtk_target_list_add_text_targets(l, 7);
  g.gtk_target_list_add_uri_targets(l, 8);
  g.gtk_target_list_add_image_targets(l, 9, 1);
  g.gtk_target_list_add_image_targets(l, 10, 0);
  dump(l);
  g.gtk_target_list_unref(l);
  const w = g.gtk_label_new("x");
  g.gtk_drag_dest_set(w, 7, null, 0, 2);
  print(
    [
      g.gtk_drag_dest_get_target_list(w) ? 1 : 0,
      g.gtk_drag_check_threshold(w, 0, 0, 8, 8),
      g.gtk_drag_check_threshold(w, 0, 0, 9, 0)
    ].join(" ")
  );
  g.gtk_drag_dest_add_text_targets(w);
  g.gtk_drag_dest_add_uri_targets(w);
  dump(g.gtk_drag_dest_get_target_list(w));
  g.gtk_drag_dest_unset(w);
  const c = g.gtk_clipboard_get("CLIPBOARD");
  g.gtk_clipboard_set_text(c, "café\nx", -1);
  const a = g.gtk_clipboard_wait_for_targets(c);
  for (let i = 0; i < a.length; i++) {
    print(a[i]);
  }
  const names = [
    "TARGETS",
    "UTF8_STRING",
    "STRING",
    "TEXT",
    "COMPOUND_TEXT",
    "text/plain",
    "text/plain;charset=utf-8",
    "text/uri-list"
  ];
  for (let i = 0; i < names.length; i++) {
    const d = g.gtk_clipboard_wait_for_contents(c, names[i]);
    describe(d);
    if (d) {
      g.gtk_selection_data_free(d);
    }
  }
  g.gtk_clipboard_clear(c);
  print(g.gtk_clipboard_wait_is_text_available(c));
}
