#include <gdk/gdk.h>
#include <stdio.h>

int main(int argc, char **argv) {
  gdk_init(&argc, &argv);
  GdkDisplay *d = gdk_display_get_default();
  GdkScreen *s = gdk_screen_get_default();
  GdkMonitor *m = gdk_display_get_primary_monitor(d);
  GdkRectangle r;
  gdk_monitor_get_geometry(m, &r);
  printf("%d %d %d %d %d %d %d %d %d %d %d %d %d %d\n", gdk_display_get_n_screens(d),
         gdk_screen_get_number(s), gdk_screen_get_n_monitors(s),
         gdk_screen_get_primary_monitor(s), gdk_monitor_is_primary(m), r.x, r.y,
         r.width, r.height, gdk_monitor_get_scale_factor(m), gdk_screen_get_width_mm(s),
         gdk_screen_get_height_mm(s), gdk_monitor_get_width_mm(m),
         gdk_monitor_get_height_mm(m));
  printf("%d %d %d %d %d %d %d\n", gdk_display_get_default_screen(d) == s,
         gdk_screen_get_display(s) == d, gdk_monitor_get_display(m) == d,
         gdk_display_get_monitor_at_point(d, -300, 2000) == m,
         gdk_screen_get_monitor_at_window(s, gdk_screen_get_root_window(s)),
         gdk_visual_get_best_depth(), gdk_visual_get_best_type());
  GdkWindow *leader = gdk_display_get_default_group(d);
  printf("%d %d %d %d\n", gdk_window_get_window_type(leader),
         gdk_window_get_parent(leader) == gdk_screen_get_root_window(s),
         gdk_window_is_visible(leader), gdk_screen_is_composited(s));
  GdkVisual *v = gdk_visual_get_system();
  printf("%d %d %d %d %d %d %d %d %d\n", gdk_visual_get_depth(v),
         gdk_visual_get_visual_type(v), gdk_visual_get_byte_order(v),
         gdk_visual_get_colormap_size(v), gdk_visual_get_bits_per_rgb(v),
         gdk_visual_get_depth(gdk_screen_get_rgba_visual(s)),
         gdk_visual_get_best_with_depth(16) == NULL,
         gdk_visual_get_best_with_type(GDK_VISUAL_DIRECT_COLOR) != NULL,
         gdk_visual_get_best_with_both(32, GDK_VISUAL_TRUE_COLOR) != NULL);
  guint32 mask;
  int shift, p;
#define PIXEL(color)                                                                   \
  gdk_visual_get_##color##_pixel_details(v, &mask, &shift, &p);                        \
  printf("%u %d %d\n", mask, shift, p)
  PIXEL(red);
  PIXEL(green);
  PIXEL(blue);
  printf("%g ", gdk_screen_get_resolution(s));
  gdk_screen_set_resolution(s, 111.5);
  printf("%g ", gdk_screen_get_resolution(s));
  gdk_screen_set_resolution(s, -8);
  printf("%g\n", gdk_screen_get_resolution(s));
  GdkDisplayManager *manager = gdk_display_manager_get();
  GdkDisplay *other =
      gdk_display_manager_open_display(manager, gdk_display_get_name(d));
  gdk_display_manager_set_default_display(manager, other);
  printf("%d %d %d\n", other != d, gdk_display_get_default() == other,
         g_slist_length(gdk_display_manager_list_displays(manager)));
  g_object_ref(other);
  gdk_display_close(other);
  printf("%d %d\n", gdk_display_is_closed(other), gdk_display_get_default() == d);
  g_object_unref(other);
}
