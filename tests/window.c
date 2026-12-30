#include <zx.h>
#define GTK(name) zx_import("ziran/gtk3/view", name)

static void changed(Value button, Value label) {
  Value active = zx_call(GTK("gtk_toggle_button_get_active"), button);
  zx_call(GTK("gtk_label_set_text"), label,
          zxv_truth(active) ? zx("Selected") : zx("Ready"));
}

Value zx_view(void) {
  Value window = zx_call(GTK("gtk_window_new"), 0),
        box = zx_call(GTK("gtk_box_new"), 1, 8),
        label = zx_call(GTK("gtk_label_new"), "Ready"),
        button = zx_call(GTK("gtk_toggle_button_new_with_label"), "Select");
  zx_call(GTK("gtk_window_set_title"), window, "GTK3-ZX-Check");
  zx_call(GTK("gtk_window_set_default_size"), window, 240, 116);
  zx_call(GTK("gtk_container_set_border_width"), box, 12);
  zx_call(GTK("gtk_container_add"), window, box);
  zx_call(GTK("gtk_box_pack_start"), box, label, zx_bool(1), zx_bool(1), 0);
  zx_call(GTK("gtk_box_pack_end"), box, button, zx_bool(0), zx_bool(1), 0);
  zx_call(GTK("g_signal_connect"), button, "toggled", zxv_callback(changed), label);
  zx_call(GTK("gtk_widget_show_all"), window);
  return zx_call(GTK("gtk3_render_window"), window);
}
