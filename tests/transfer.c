#include <gtk/gtk.h>

static void dump(GtkTargetList *l) {
  int n;
  GtkTargetEntry *t = gtk_target_table_new_from_list(l, &n);
  for (int i = 0; i < n; i++) {
    printf("%s %u %u\n", t[i].target, t[i].flags, t[i].info);
  }
  gtk_target_table_free(t, n);
}

static void targets(GtkClipboard *c) {
  GdkAtom *a = NULL;
  int n = 0;
  gtk_clipboard_wait_for_targets(c, &a, &n);
  for (int i = 0; i < n; i++) {
    char *s = gdk_atom_name(a[i]);
    puts(s);
    g_free(s);
  }
  g_free(a);
}

static void describe(GtkSelectionData *d) {
  if (!d) {
    puts("missing");
    return;
  }
  char *t = gdk_atom_name(gtk_selection_data_get_data_type(d));
  printf("%s %d %d %d %d %d\n", t, gtk_selection_data_get_format(d),
         gtk_selection_data_get_length(d), gtk_selection_data_targets_include_text(d),
         gtk_selection_data_targets_include_image(d, FALSE),
         gtk_selection_data_targets_include_uri(d));
  g_free(t);
}

static void supply(GtkClipboard *c, GtkSelectionData *d, guint info, gpointer owner) {
  gchar *uris[] = {"file:///tmp/a%20b", "https://ziran.run/", NULL};
  printf("provide %u %d\n", info, gtk_clipboard_get_owner(c) == owner);
  if (info == 3) {
    gtk_selection_data_set_uris(d, uris);
  } else {
    gtk_selection_data_set_text(d, "héllo", 3);
  }
}

static void released(GtkClipboard *c, gpointer owner) {
  printf("release %d\n", gtk_clipboard_get_owner(c) == owner);
}

static void receive(GtkClipboard *c, const gchar *text, gpointer data) {
  printf("%s %d\n", text, c == data);
}

static void custom(GtkClipboard *c) {
  GObject *owner = g_object_new(G_TYPE_OBJECT, NULL);
  GtkTargetEntry entries[] = {{"text/uri-list", 0, 3}, {"UTF8_STRING", 0, 4}};
  gtk_clipboard_set_with_owner(c, entries, 2, supply, released, owner);
  targets(c);
  gtk_clipboard_request_text(c, receive, c);
  GtkSelectionData *d = gtk_clipboard_wait_for_contents(
      c, gdk_atom_intern_static_string("text/uri-list"));
  GtkSelectionData *copy = gtk_selection_data_copy(d);
  gtk_selection_data_free(d);
  describe(copy);
  gchar **uris = gtk_selection_data_get_uris(copy);
  for (int i = 0; uris && uris[i]; i++) {
    puts(uris[i]);
  }
  g_strfreev(uris);
  gtk_selection_data_free(copy);
  gtk_clipboard_set_text(c, "other", -1);
  gtk_clipboard_clear(c);
  g_object_unref(owner);
  GtkTargetList *l = gtk_target_list_new(entries, 2);
  GdkAtom t = gdk_atom_intern_static_string("UTF8_STRING");
  gtk_target_list_add(l, t, GTK_TARGET_OTHER_APP, 99);
  guint info = 0;
  gtk_target_list_find(l, t, &info);
  printf("%u\n", info);
  gtk_target_list_remove(l, t);
  dump(l);
  gtk_target_list_unref(l);
  GtkWidget *w = g_object_ref_sink(gtk_button_new());
  gtk_drag_source_set(w, GDK_BUTTON1_MASK, entries, 2, GDK_ACTION_COPY);
  gtk_drag_source_add_uri_targets(w);
  dump(gtk_drag_source_get_target_list(w));
  gtk_drag_source_unset(w);
  g_object_unref(w);
  GdkPixbuf *p = gdk_pixbuf_new(GDK_COLORSPACE_RGB, FALSE, 8, 3, 2);
  gdk_pixbuf_fill(p, 0x123456ff);
  gtk_clipboard_set_image(c, p);
  GdkPixbuf *q = gtk_clipboard_wait_for_image(c);
  printf("%d %d %d\n", gtk_clipboard_wait_is_image_available(c),
         gdk_pixbuf_get_width(q), gdk_pixbuf_get_height(q));
  g_object_unref(q);
  g_object_unref(p);
  gtk_clipboard_clear(c);
}

int main(int argc, char **argv) {
  gtk_init(&argc, &argv);
  GtkTargetList *l = gtk_target_list_new(NULL, 0);
  gtk_target_list_add_text_targets(l, 7);
  gtk_target_list_add_uri_targets(l, 8);
  gtk_target_list_add_image_targets(l, 9, TRUE);
  gtk_target_list_add_image_targets(l, 10, FALSE);
  dump(l);
  gtk_target_list_unref(l);
  GtkWidget *w = g_object_ref_sink(gtk_label_new("x"));
  gtk_drag_dest_set(w, GTK_DEST_DEFAULT_ALL, NULL, 0, GDK_ACTION_COPY);
  printf("%d %d %d\n", !!gtk_drag_dest_get_target_list(w),
         gtk_drag_check_threshold(w, 0, 0, 8, 8),
         gtk_drag_check_threshold(w, 0, 0, 9, 0));
  gtk_drag_dest_add_text_targets(w);
  gtk_drag_dest_add_uri_targets(w);
  dump(gtk_drag_dest_get_target_list(w));
  gtk_drag_dest_unset(w);
  g_object_unref(w);
  GtkClipboard *c = gtk_clipboard_get(GDK_SELECTION_CLIPBOARD);
  gtk_clipboard_set_text(c, "café\nx", -1);
  targets(c);
  const char *names[] = {"TARGETS",
                         "UTF8_STRING",
                         "STRING",
                         "TEXT",
                         "COMPOUND_TEXT",
                         "text/plain",
                         "text/plain;charset=utf-8",
                         "text/uri-list"};
  for (int i = 0; i < 8; i++) {
    GtkSelectionData *d =
        gtk_clipboard_wait_for_contents(c, gdk_atom_intern(names[i], FALSE));
    describe(d);
    if (d) {
      gtk_selection_data_free(d);
    }
  }
  gtk_clipboard_clear(c);
  printf("%d\n", gtk_clipboard_wait_is_text_available(c));
  custom(c);
  GtkWidget *window = gtk_window_new(GTK_WINDOW_TOPLEVEL), *src = gtk_button_new(),
            *dest = gtk_label_new("dest"),
            *box = gtk_box_new(GTK_ORIENTATION_VERTICAL, 0);
  gtk_container_add(GTK_CONTAINER(window), box);
  gtk_container_add(GTK_CONTAINER(box), src);
  gtk_container_add(GTK_CONTAINER(box), dest);
  gtk_widget_show_all(window);
  GtkTargetEntry offered[] = {{"UTF8_STRING", 0, 1}, {"text/uri-list", 0, 2}},
                 accepted[] = {{"text/uri-list", GTK_TARGET_SAME_WIDGET, 3},
                               {"UTF8_STRING", GTK_TARGET_SAME_APP, 4}};
  gtk_drag_dest_set(dest, 0, accepted, 2, GDK_ACTION_COPY);
  gtk_drag_dest_set_track_motion(dest, TRUE);
  GtkTargetList *list = gtk_target_list_new(offered, 2);
  GdkDragContext *ctx =
      gtk_drag_begin_with_coordinates(src, list, GDK_ACTION_COPY, 1, NULL, 2, 3);
  g_assert_nonnull(ctx);
  gchar *name = gdk_atom_name(gtk_drag_dest_find_target(dest, ctx, NULL));
  printf("%d %d %s\n", gtk_drag_dest_get_track_motion(dest),
         gtk_drag_get_source_widget(ctx) == src, name);
  g_free(name);
  gtk_drag_cancel(ctx);
  gtk_target_list_unref(list);
  gtk_widget_destroy(window);
  return 0;
}
