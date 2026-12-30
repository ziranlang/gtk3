#include <gdk/gdk.h>
#include <stdio.h>

// Exported by GDK 3, declared in its private event header.
extern void gdk_synthesize_window_state(GdkWindow *, GdkWindowState, GdkWindowState);

static void transitions(GdkWindow *w) {
  GdkEvent *event;
  while ((event = gdk_event_get())) {
    if (event->type == GDK_WINDOW_STATE && event->window_state.window == w) {
      printf("change %d %d %d\n", event->window_state.changed_mask,
             event->window_state.new_window_state, event->window_state.send_event);
    }
    gdk_event_free(event);
  }
  printf("state %d\n", gdk_window_get_state(w));
}

static void describe(GdkWindow *w) {
  int x, y, width, height, rx, ry;
  gdk_window_get_geometry(w, &x, &y, &width, &height);
  gdk_window_get_origin(w, &rx, &ry);
  printf("%d %d %d %d %d %d %d %d %d %d %d %d %d %d %d\n",
         gdk_window_get_window_type(w), x, y, width, height, rx, ry,
         gdk_window_get_state(w), gdk_window_is_visible(w), gdk_window_is_viewable(w),
         gdk_window_has_native(w), gdk_window_get_events(w),
         gdk_window_get_accept_focus(w), gdk_window_get_focus_on_map(w),
         gdk_window_get_event_compression(w));
}

int main(int argc, char **argv) {
  gdk_init(&argc, &argv);
  GdkWindowAttr a = {.width = 160,
                     .height = 90,
                     .x = 11,
                     .y = 21,
                     .window_type = GDK_WINDOW_TOPLEVEL,
                     .event_mask = GDK_BUTTON_PRESS_MASK};
  GdkWindow *p = gdk_window_new(NULL, &a, GDK_WA_X | GDK_WA_Y);
  describe(p);
  a.window_type = GDK_WINDOW_CHILD;
  a.width = 20;
  a.height = 15;
  GdkWindow *c = gdk_window_new(p, &a, GDK_WA_X), *s = gdk_window_new(p, &a, 0);
  gdk_synthesize_window_state(p, 0, 4);
  gdk_synthesize_window_state(p, 0, 2);
  gdk_synthesize_window_state(c, 0, 4);
  transitions(p);
  gdk_synthesize_window_state(p, 2, 0);
  gdk_synthesize_window_state(p, 0, 2);
  transitions(p);
  gdk_synthesize_window_state(p, 4, 4);
  transitions(p);
  gdk_synthesize_window_state(c, 4, 0);
  transitions(c);
  gdk_synthesize_window_state(p, 2, 0);
  transitions(p);
  gdk_window_show(c);
  describe(c);
  gdk_window_show(p);
  describe(p);
  describe(c);
  gdk_window_move_resize(c, -3, 7, 35, 18);
  gdk_window_set_events(c, GDK_BUTTON_RELEASE_MASK);
  gdk_window_set_event_compression(c, FALSE);
  describe(c);
  gdk_window_lower(c);
  GList *list = gdk_window_get_children(p);
  gdk_window_raise(c);
  printf("%d %d %d %d %d\n", list->data == s, gdk_window_peek_children(p)->data == c,
         gdk_window_get_toplevel(c) == p,
         gdk_window_get_display(c) == gdk_display_get_default(),
         gdk_window_get_screen(c) == gdk_screen_get_default());
  g_list_free(list);
  GdkDevice *pointer =
      gdk_seat_get_pointer(gdk_display_get_default_seat(gdk_display_get_default()));
  gdk_window_set_device_events(c, pointer, GDK_BUTTON_PRESS_MASK);
  gdk_window_set_source_events(c, GDK_SOURCE_MOUSE, GDK_BUTTON_RELEASE_MASK);
  printf("%d %d\n", gdk_window_get_device_events(c, pointer),
         gdk_window_get_source_events(c, GDK_SOURCE_MOUSE));
  cairo_region_t *clip = gdk_window_get_visible_region(c);
  GdkRectangle r;
  cairo_region_get_extents(clip, &r);
  printf("%d %d %d %d\n", r.x, r.y, r.width, r.height);
  cairo_region_destroy(clip);
  cairo_region_t *parent_area = gdk_window_get_update_area(p);
  if (parent_area) {
    cairo_region_destroy(parent_area);
  }
  GdkRectangle parent_rect = {-1, 4, 8, 9};
  gdk_window_invalidate_rect(p, &parent_rect, FALSE);
  parent_area = gdk_window_get_update_area(p);
  cairo_region_get_extents(parent_area, &r);
  cairo_region_destroy(parent_area);
  parent_area = gdk_window_get_update_area(p);
  printf("%d %d %d %d %d\n", r.x, r.y, r.width, r.height, !!parent_area);
  if (parent_area) {
    cairo_region_destroy(parent_area);
  }
  cairo_region_t *previous = gdk_window_get_update_area(c);
  if (previous) {
    cairo_region_destroy(previous);
  }
  GdkRectangle rect = {-1, 4, 8, 9};
  gdk_window_invalidate_rect(c, &rect, FALSE);
  cairo_region_t *damage = gdk_window_get_update_area(c);
  cairo_region_get_extents(damage, &r);
  printf("%d %d %d %d %d\n", r.x, r.y, r.width, r.height,
         !gdk_window_get_update_area(c));
  cairo_region_destroy(damage);
  gdk_window_hide(p);
  describe(c);
  describe(p);
  a.window_type = GDK_WINDOW_OFFSCREEN;
  GdkWindow *o = gdk_window_new(NULL, &a, 12);
  describe(o);
  cairo_surface_t *surface = gdk_offscreen_window_get_surface(o);
  gdk_offscreen_window_set_embedder(o, p);
  printf("%d %d %d %d\n", surface && surface == gdk_offscreen_window_get_surface(o),
         gdk_offscreen_window_get_embedder(o) == p,
         gdk_window_get_effective_parent(o) == p,
         gdk_window_get_effective_toplevel(o) == p);
  gdk_window_destroy(o);
  gdk_window_destroy(p);
  printf("%d %d\n", gdk_window_is_destroyed(c), gdk_window_is_destroyed(s));
  g_object_unref(c);
  g_object_unref(s);
}
