#include <gdk/gdk.h>
#include <stdio.h>

static GdkEventSelection next(GdkDisplay *d, GdkEventType type) {
  gdk_display_sync(d);
  GdkEvent *e;
  while ((e = gdk_display_get_event(d))) {
    if (e->type == type) {
      GdkEventSelection result = e->selection;
      gdk_event_free(e);
      return result;
    }
    gdk_event_free(e);
  }
  g_error("missing event %d", type);
}

int main(int argc, char **argv) {
  gdk_init(&argc, &argv);
  GdkDisplay *d = gdk_display_get_default();
  GdkWindowAttr a = {.width = 50, .height = 40, .window_type = GDK_WINDOW_TOPLEVEL};
  GdkWindow *w = gdk_window_new(NULL, &a, 0), *r = gdk_window_new(NULL, &a, 0);
  GdkAtom p = gdk_atom_intern("ZX_TEST", TRUE),
          u = gdk_atom_intern_static_string("UTF8_STRING"), s = GDK_SELECTION_CLIPBOARD,
          t = GDK_TARGET_STRING, actual;
  printf("%s %s %s %d\n", gdk_atom_name(GDK_NONE), gdk_atom_name(s), gdk_atom_name(p),
         p == gdk_atom_intern_static_string("ZX_TEST"));
  gdk_property_change(r, p, t, 8, 0, (guchar *)"bcde", 4);
  gdk_property_change(r, p, t, 8, 1, (guchar *)"a", 1);
  gdk_property_change(r, p, t, 8, 2, (guchar *)"fg", 2);
  int format, n;
  guchar *data;
  for (int i = 0; i < 2; i++) {
    g_assert(gdk_property_get(r, p, t, i, 1, 1, &actual, &format, &n, &data));
    printf("%s %d %d %.*s\n", gdk_atom_name(actual), format, n, n, data);
    g_free(data);
  }
  printf("%d\n", gdk_property_get(r, p, t, 0, 20, 0, &actual, &format, &n, &data));
  guint16 half[] = {65535, 123};
  gulong words[] = {123456, 777};
  for (int f = 16; f <= 32; f *= 2) {
    gdk_property_change(r, p, GDK_SELECTION_TYPE_INTEGER, f, 0,
                        f == 16 ? (guchar *)half : (guchar *)words, 2);
    g_assert(
        gdk_property_get(r, p, GDK_NONE, 0, 16, TRUE, &actual, &format, &n, &data));
    printf("%d %d %lu\n", format, n,
           f == 16 ? ((guint16 *)data)[0] : ((gulong *)data)[0]);
    g_free(data);
  }
  char *str = gdk_utf8_to_string_target("A\001\tB\r\nC\ré€😀");
  for (unsigned char *b = (unsigned char *)str; *b; b++) {
    printf("%d ", *b);
  }
  puts(".");
  g_free(str);
  guchar bytes[] = {65, 0, 0, 195, 169, 0, 66};
  for (int i = 0; i < 2; i++) {
    char **list;
    n = gdk_text_property_to_utf8_list_for_display(d, i ? u : t, 8, bytes, 7, &list);
    for (int j = 0; j < n; j++) {
      printf("[%s]", list[j]);
    }
    puts("");
    g_strfreev(list);
  }
  g_assert(gdk_selection_owner_set_for_display(d, w, s, 0, TRUE));
  printf("%d\n", gdk_selection_owner_get(s) == w);
  gdk_selection_convert(r, s, u, 0);
  GdkEventSelection e = next(d, GDK_SELECTION_REQUEST);
  printf("%d %d %s\n", e.window == w, e.requestor == r, gdk_atom_name(e.property));
  gdk_property_change(r, e.property, u, 8, 0, bytes, 7);
  gdk_selection_send_notify_for_display(d, r, s, u, e.property, 0);
  e = next(d, GDK_SELECTION_NOTIFY);
  n = gdk_selection_property_get(r, &data, &actual, &format);
  printf("%d %s %d %d %d\n", e.window == r, gdk_atom_name(actual), format, n, data[6]);
  g_free(data);
  gdk_property_delete(r, e.property);
  g_assert(gdk_selection_owner_set(NULL, s, 0, FALSE));
  printf("%d\n", gdk_selection_owner_get_for_display(d, s) == NULL);
  gdk_selection_convert(r, s, p, 0);
  e = next(d, GDK_SELECTION_NOTIFY);
  printf("%s\n", gdk_atom_name(e.property));
  gdk_selection_send_notify(r, s, u, GDK_NONE, 0);
  e = next(d, GDK_SELECTION_NOTIFY);
  printf("%s\n", gdk_atom_name(e.property));
  return 0;
}
