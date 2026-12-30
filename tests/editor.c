#include <zx.h>
#define GTK(name) zx_import("ziran/gtk3/view", name)

static void renamed(Value cell, Value path, Value text, Value model) {
  (void)cell;
  Value it = zx_call(GTK("gtk_tree_model_get_iter_from_string"), model, path);
  zx_call(GTK("gtk_list_store_set_value"), model, it, 0, text);
}

Value zx_view(void) {
  Value window = zx_call(GTK("gtk_window_new"), 0),
        box = zx_call(GTK("gtk_box_new"), 1, 0),
        files = zx_call(GTK("gtk_list_store_newv"), 1, zx_list("string"));
  zx_call(GTK("gtk_list_store_insert_with_valuesv"), files, -1, zx_list(0),
          zx_list("Alpha"), 1);
  Value icons = zx_call(GTK("gtk_icon_view_new_with_model"), files),
        tree = zx_call(GTK("gtk_tree_view_new_with_model"), files);
  for (int i = 0; i < 2; i++) {
    Value cell = zx_call(GTK("gtk_cell_renderer_text_new"));
    zx_call(GTK("gtk3_cell_renderer_text_set_editable"), cell, zx_bool(1));
    zx_call(GTK("g_signal_connect"), cell, "edited", zxv_callback(renamed), files);
    if (i) {
      Value column = zx_call(GTK("gtk_tree_view_column_new_with_attributes"), "Name",
                             cell, "text", 0);
      zx_call(GTK("gtk_tree_view_append_column"), tree, column);
    } else {
      zx_call(GTK("gtk_cell_layout_pack_start"), icons, cell, zx_bool(1));
      zx_call(GTK("gtk_cell_layout_add_attribute"), icons, cell, "text", 0);
    }
  }
  zx_call(GTK("gtk_window_set_title"), window, "GTK3-ZX-Check");
  zx_call(GTK("gtk_window_set_default_size"), window, 240, 140);
  zx_call(GTK("gtk_container_add"), window, box);
  zx_call(GTK("gtk_widget_set_size_request"), icons, 240, 60);
  zx_call(GTK("gtk_box_pack_start"), box, icons, zx_bool(0), zx_bool(1), 0);
  zx_call(GTK("gtk_box_pack_start"), box, tree, zx_bool(1), zx_bool(1), 0);
  zx_call(GTK("gtk_widget_show_all"), window);
  return zx_call(GTK("gtk3_render_window"), window);
}
