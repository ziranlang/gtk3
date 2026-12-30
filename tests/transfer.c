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
  return 0;
}
