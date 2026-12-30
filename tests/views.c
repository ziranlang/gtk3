#include <zx.h>
#define GTK(name) zx_import("ziran/gtk3/view", name)

static void renamed(Value v, Value path, Value model) {
  (void)v;
  Value it = zx_call(GTK("gtk_tree_model_get_iter"), model, path);
  zx_call(GTK("gtk_list_store_set_value"), model, it, 0, "Opened");
}

Value zx_view(void) {
  Value window = zx_call(GTK("gtk_window_new"), 0),
        box = zx_call(GTK("gtk_box_new"), 1, 0),
        files = zx_call(GTK("gtk_list_store_newv"), 2, zx_list("string", "pixbuf"));
  Value image = zx_props("src", zx_call(zx_import("./picture.ts", "picture")), "width",
                         24, "height", 24);
  for (int i = 0; i < 6; i++) {
    zx_call(GTK("gtk_list_store_insert_with_valuesv"), files, -1, zx_list(0, 1),
            zx_list(i ? zx("Bravo") : zx("Alpha"), image), 2);
  }
  Value icons = zx_call(GTK("gtk_icon_view_new_with_model"), files),
        tree = zx_call(GTK("gtk_tree_view_new_with_model"), files);
  zx_call(GTK("gtk_icon_view_set_selection_mode"), icons, 3);
  zx_call(GTK("gtk_icon_view_set_columns"), icons, 2);
  zx_call(GTK("gtk_icon_view_set_pixbuf_column"), icons, 1);
  zx_call(GTK("gtk_icon_view_set_text_column"), icons, 0);
  zx_call(GTK("gtk_icon_view_set_activate_on_single_click"), icons, zx_bool(1));
  zx_call(GTK("g_signal_connect"), icons, "item-activated", zxv_callback(renamed),
          files);
  Value name = zx_call(GTK("gtk_tree_view_column_new_with_attributes"), "Name",
                       zx_call(GTK("gtk_cell_renderer_text_new")), "text", 0);
  zx_call(GTK("gtk_tree_view_append_column"), tree, name);
  zx_call(GTK("gtk_window_set_title"), window, "GTK3-ZX-Check");
  zx_call(GTK("gtk_window_set_default_size"), window, 242, 160);
  zx_call(GTK("gtk_container_add"), window, box);
  zx_call(GTK("gtk_widget_set_size_request"), icons, 242, 75);
  zx_call(GTK("gtk_box_pack_start"), box, icons, zx_bool(0), zx_bool(1), 0);
  zx_call(GTK("gtk_box_pack_start"), box, tree, zx_bool(1), zx_bool(1), 0);
  zx_call(GTK("gtk_widget_show_all"), window);
  return zx_call(GTK("gtk3_render_window"), window);
}
