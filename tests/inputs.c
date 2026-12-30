#include <zx.h>
#define GTK(name) zx_import("ziran/gtk3/view", name)

static void changed(Value slider, Value bar) {
  zx_call(GTK("gtk_progress_bar_set_fraction"), bar,
          zx_number(zx_call(GTK("gtk_range_get_value"), slider)) / 100);
}

Value zx_view(void) {
  Value window = zx_call(GTK("gtk_window_new"), 0),
        box = zx_call(GTK("gtk_box_new"), 1, 0),
        slider = zx_call(GTK("gtk_scale_new_with_range"), 0, 0, 100, 1),
        bar = zx_call(GTK("gtk_progress_bar_new")),
        image = zx_props("src", zx_call(zx_import("./picture.ts", "picture")), "width",
                         24, "height", 24);
  zx_call(GTK("gtk_window_set_title"), window, "GTK3-ZX-Check");
  zx_call(GTK("gtk_window_set_default_size"), window, 240, 160);
  zx_call(GTK("gtk_container_add"), window, box);
  zx_call(GTK("gtk_box_set_homogeneous"), box, zx_bool(1));
  Value children = zx_list(zx_call(GTK("gtk_switch_new")), slider, bar,
                           zx_call(GTK("gtk_image_new_from_pixbuf"), image));
  for (int i = 0; i < 4; i++) {
    zx_call(GTK("gtk_box_pack_start"), box, zx_get(children, i), zx_bool(1), zx_bool(1),
            0);
  }
  zx_call(GTK("g_signal_connect"), slider, "value-changed", zxv_callback(changed), bar);
  zx_call(GTK("gtk_widget_show_all"), window);
  return zx_call(GTK("gtk3_render_window"), window);
}
