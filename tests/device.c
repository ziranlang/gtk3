#include <gdk/gdk.h>
#include <stdio.h>

static void describe(GdkDevice *d) {
  printf("%s %d %d %d %d %d %u %d\n", gdk_device_get_name(d),
         gdk_device_get_device_type(d), gdk_device_get_source(d),
         gdk_device_get_mode(d), gdk_device_get_has_cursor(d), gdk_device_get_n_keys(d),
         gdk_device_get_axes(d), !!gdk_device_list_slave_devices(d));
}

static void prepare(GdkSeat *seat, GdkWindow *window, gpointer data) {
  printf("prepare %d %d\n", seat == data, gdk_window_is_visible(window));
}

int main(int argc, char **argv) {
  gdk_init(&argc, &argv);
  GdkDisplay *display = gdk_display_get_default();
  GdkSeat *seat = gdk_display_get_default_seat(display);
  GdkDevice *p = gdk_seat_get_pointer(seat), *k = gdk_seat_get_keyboard(seat);
  GdkDeviceManager *manager = gdk_display_get_device_manager(display);
  GdkWindow *root = gdk_get_default_root_window();
  describe(p);
  describe(k);
  printf("links %d %d %d %d %d %d %d %d %d\n", gdk_device_get_seat(p) == seat,
         gdk_seat_get_display(seat) == display, gdk_device_get_display(k) == display,
         gdk_device_get_associated_device(k) == p,
         gdk_device_manager_get_client_pointer(manager) == p,
         g_list_length(gdk_device_manager_list_devices(manager, 0)),
         !!g_list_find(gdk_display_list_devices(display), p),
         gdk_device_get_source(gdk_device_manager_list_devices(manager, 0)->data),
         gdk_seat_get_capabilities(seat));
  for (int i = 0; i < 16; i++) {
    printf("slaves %d %d\n", i, !!gdk_seat_get_slaves(seat, i));
  }
  for (int i = 0; i < 3; i++) {
    printf("mode %d %d %d\n", i, gdk_device_set_mode(p, i), gdk_device_set_mode(k, i));
  }
  gdk_device_set_mode(p, 1);
  gdk_device_set_mode(k, 1);
  guint key = 0;
  GdkModifierType mods = 0;
  gdk_device_set_key(k, 7, 65, 5);
  int ok = gdk_device_get_key(k, 7, &key, &mods);
  gdk_device_set_key(k, 7, 0, 0);
  printf("key %d %u %u %d\n", ok, key, mods, gdk_device_get_key(k, 7, NULL, NULL));
  double axes[] = {3.5, 7.25}, v = 0;
  GList *labels = gdk_device_list_axes(p);
  for (int i = 0; i < gdk_device_get_n_axes(p); i++) {
    GdkAtom label = g_list_nth_data(labels, i);
    ok = gdk_device_get_axis_value(p, axes, label, &v);
    printf("axis %s %d %d %g\n", gdk_atom_name(label), gdk_device_get_axis_use(p, i),
           ok, v);
    gdk_device_set_axis_use(p, i, GDK_AXIS_PRESSURE + i);
    ok = gdk_device_get_axis(p, axes, GDK_AXIS_PRESSURE + i, &v);
    printf("set %d %d %g %u\n", gdk_device_get_axis_use(p, i), ok, v,
           gdk_device_get_axes(p));
  }
  gdk_device_warp(p, gdk_display_get_default_screen(display), 41, 57);
  gdk_display_sync(display);
  int x, y;
  GdkScreen *screen;
  gdk_device_get_position(p, &screen, &x, &y);
  printf("pos %d %d %d\n", x, y, screen == gdk_display_get_default_screen(display));
  GdkWindow *w = gdk_device_get_window_at_position(p, &x, &y);
  printf("window %d %d %d %d\n", !!w, w == root, x, y);
  GdkWindowAttr attr = {.window_type = GDK_WINDOW_TOPLEVEL,
                        .width = 100,
                        .height = 100,
                        .wclass = GDK_INPUT_OUTPUT};
  GdkWindow *target = gdk_window_new(root, &attr, 0);
  gdk_window_show(target);
  gdk_display_sync(display);
  int status = gdk_seat_grab(seat, target, 15, TRUE, NULL, NULL, prepare, seat);
  printf("grab %d %d %d %d\n", status, gdk_pointer_is_grabbed(),
         gdk_display_device_is_grabbed(display, p),
         gdk_display_device_is_grabbed(display, k));
  gdk_seat_ungrab(seat);
  gdk_display_sync(display);
  while (g_main_context_iteration(NULL, FALSE)) {
  }
  printf("release %d %d\n", gdk_pointer_is_grabbed(),
         gdk_display_device_is_grabbed(display, k));
  int pointer_status =
      gdk_pointer_grab(target, FALSE, GDK_POINTER_MOTION_MASK, target, NULL, 0);
  int keyboard_status = gdk_keyboard_grab(target, TRUE, 0);
  GdkWindow *grab_window = NULL;
  gboolean owner = TRUE;
  int grabbed = gdk_device_grab_info_libgtk_only(display, p, &grab_window, &owner);
  printf("legacy %d %d %d %d %d\n", pointer_status, keyboard_status, grabbed,
         grab_window == target, owner);
  gdk_display_warp_pointer(display, screen, 151, 122);
  gdk_display_sync(display);
  gdk_display_get_pointer(display, &screen, &x, &y, &mods);
  printf("confine %d %d %u\n", x, y, mods);
  gdk_pointer_ungrab(0);
  gdk_keyboard_ungrab(0);
  gdk_display_sync(display);
  while (g_main_context_iteration(NULL, FALSE)) {
  }
  gdk_display_warp_pointer(display, screen, 23, 42);
  gdk_display_sync(display);
  w = gdk_display_get_window_at_pointer(display, &x, &y);
  printf("hit %d %d %d %d %d\n", w == target, x, y,
         gdk_display_pointer_is_grabbed(display),
         gdk_display_device_is_grabbed(display, k));
  gdk_window_destroy(target);
}
