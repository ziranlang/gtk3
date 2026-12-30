import * as g from "ziran/gtk3/view";
import { print } from "ziran";

function reject(family: any, face: any, data: any) {
  if (family && face) {
    data.seen = 1;
  }
  return false;
}

function cleanup(data: any) {
  print("destroy", data.seen);
}

function chooser(w: any) {
  const family = g.gtk_font_chooser_get_font_family(w),
    face = g.gtk_font_chooser_get_font_face(w);
  print(
    g.gtk_font_chooser_get_font(w) || "-",
    family ? family.name : "-",
    face ? face.name : "-",
    g.gtk_font_chooser_get_font_size(w),
    g.gtk_font_chooser_get_font_features(w) === "" ? 1 : 0
  );
}

function selection(s: any) {
  const list = g.gtk_font_selection_get_size_list(s);
  print(
    g.gtk_font_selection_get_font_name(s),
    g.gtk_font_selection_get_size(s),
    g.gtk_font_selection_get_family(s) ? 1 : 0,
    g.gtk_font_selection_get_face(s) ? 1 : 0,
    g.gtk_font_selection_get_family_list(s) === g.gtk_font_selection_get_family_list(s)
      ? 1
      : 0,
    g.gtk_font_selection_get_face_list(s) !== list ? 1 : 0,
    g.gtk_tree_model_iter_n_children(g.gtk_tree_view_get_model(list), null),
    "[" + g.gtk_entry_get_text(g.gtk_font_selection_get_size_entry(s)) + "]"
  );
}

function badge(i: any) {
  print(
    g.gtk_numerable_icon_get_count(i),
    g.gtk_numerable_icon_get_label(i) || "-",
    g.gtk_numerable_icon_get_background_icon_name(i) || "-",
    g.gtk_numerable_icon_get_background_gicon(i) ? 1 : 0,
    g.gtk_numerable_icon_get_style_context(i) ? 1 : 0
  );
}

export function main() {
  let s = g.gtk_font_selection_new();
  print(g.gtk_font_selection_set_font_name(s, "Serif Bold 14") ? 1 : 0);
  selection(s);
  const d = g.gtk_font_selection_dialog_new("Font");
  s = g.gtk_font_selection_dialog_get_font_selection(d);
  selection(s);
  g.gtk_font_selection_dialog_set_font_name(d, "Serif Bold 14.5");
  selection(s);
  g.gtk_font_selection_set_font_name(s, "NoSuchZXFamily 11");
  g.gtk_font_selection_dialog_set_preview_text(d, "Example");
  const e = g.gtk_font_selection_get_preview_entry(s);
  print(g.gtk_font_selection_dialog_get_font_name(d), g.gtk_entry_get_text(e));
  g.gtk_entry_set_text(e, "Edited");
  print(g.gtk_font_selection_dialog_get_preview_text(d));
  g.gtk_tree_selection_select_path(
    g.gtk_tree_view_get_selection(g.gtk_font_selection_get_size_list(s)),
    [7]
  );
  g.gtk_tree_selection_select_path(
    g.gtk_tree_view_get_selection(g.gtk_font_selection_get_face_list(s)),
    [1]
  );
  selection(s);
  const w = g.gtk_font_chooser_widget_new();
  chooser(w);
  g.gtk_font_chooser_set_font(w, "Serif Bold 14.5");
  chooser(w);
  const desc = g.gtk_font_chooser_get_font_desc(w);
  desc.size = 13 * 1024;
  chooser(w);
  g.gtk_font_chooser_set_font_desc(w, desc);
  chooser(w);
  g.gtk_font_chooser_set_filter_func(w, reject, { seen: 0 }, cleanup);
  chooser(w);
  g.gtk_font_chooser_set_filter_func(w, null, null, null);
  chooser(w);
  g.gtk_font_chooser_set_font(w, "NoSuchZXFamily 10");
  chooser(w);
  chooser(g.gtk_font_button_new_with_font("Sans Bold 14.5"));
  chooser(g.gtk_font_chooser_dialog_new("Pick", null));
  const base = { name: "folder" },
    style = g.gtk_style_context_new();
  g.gtk_style_context_set_path(style, g.gtk_widget_get_path(w));
  let i = g.gtk_numerable_icon_new(base);
  badge(i);
  g.gtk_numerable_icon_set_count(i, 126);
  badge(i);
  g.gtk_numerable_icon_set_label(i, "hello");
  g.gtk_numerable_icon_set_count(i, 0);
  badge(i);
  g.gtk_numerable_icon_set_count(i, -120);
  badge(i);
  g.gtk_numerable_icon_set_label(i, "");
  badge(i);
  g.gtk_numerable_icon_set_background_icon_name(i, "folder");
  badge(i);
  g.gtk_numerable_icon_set_background_gicon(i, base);
  badge(i);
  g.gtk_numerable_icon_set_background_gicon(i, null);
  g.gtk_numerable_icon_set_style_context(i, style);
  badge(i);
  i = g.gtk_numerable_icon_new_with_style_context(base, style);
  badge(i);
}
