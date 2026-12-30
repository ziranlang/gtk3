#include <gdk/gdk.h>
#include <stdio.h>

int main(int argc, char **argv) {
  gdk_init(&argc, &argv);
  GdkWindowAttr a = {.window_type = GDK_WINDOW_TOPLEVEL, .width = 100, .height = 100};
  GdkWindow *w = gdk_window_new(NULL, &a, 0);
  gdk_window_show(w);
  GdkDevice *device =
      gdk_seat_get_pointer(gdk_display_get_default_seat(gdk_display_get_default()));
  GList *targets = g_list_append(NULL, GDK_SELECTION_TYPE_STRING);
  targets = g_list_append(targets, gdk_atom_intern_static_string("text/plain"));
  GdkDragContext *c = gdk_drag_begin_from_point(w, device, targets, 11, 12);
  g_list_free(targets);
  GList *items = gdk_drag_context_list_targets(c);
  printf("%d %d %d %d %d %d %d %d %d %d %d %d\n",
         gdk_drag_context_get_source_window(c) == w,
         gdk_drag_context_get_device(c) == device,
         gdk_drag_context_get_dest_window(c) == NULL, gdk_drag_context_get_protocol(c),
         gdk_drag_context_get_actions(c), gdk_drag_context_get_suggested_action(c),
         gdk_drag_context_get_selected_action(c), g_list_length(items),
         items->data == GDK_SELECTION_TYPE_STRING,
         !!gdk_drag_context_get_drag_window(c), !!gdk_drag_get_selection(c),
         gdk_drag_drop_succeeded(c));
  gdk_drag_context_set_hotspot(c, 2, 3);
  gdk_drag_abort(c, 1);
  printf("%d %d\n", gdk_drag_context_get_dest_window(c) == NULL,
         gdk_drag_context_get_selected_action(c));
  g_object_unref(c);
  gdk_window_destroy(w);
}
