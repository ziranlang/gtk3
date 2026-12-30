#define NATIVE_IM
#include "im-fixture.c"
#include <gtk/gtk.h>
#include <stdio.h>
static GdkEventKey e;

static void commit(GtkIMContext *c, const char *s, gpointer data) {
  (void)c;
  (void)data;
  printf("commit %s\n", s);
}

static void phase(GtkIMContext *c, const char *s) {
  (void)c;
  puts(s);
}

static gboolean retrieve(GtkIMContext *c, gpointer data) {
  (void)data;
  gtk_im_context_set_surrounding(c, "aé中b", 6, 3);
  return TRUE;
}

static gboolean del(GtkIMContext *c, int off, int n, gpointer data) {
  (void)c;
  (void)data;
  return off == -2 && n == 3;
}

static void press(GtkIMContext *c, guint key, guint mods) {
  e.keyval = key;
  e.state = mods;
  int handled = gtk_im_context_filter_keypress(c, &e);
  gchar *s;
  int pos = 0;
  PangoAttrList *attrs;
  gtk_im_context_get_preedit_string(c, &s, &attrs, &pos);
  PangoAttrIterator *it = pango_attr_list_get_iterator(attrs);
  PangoAttribute *u = pango_attr_iterator_get(it, PANGO_ATTR_UNDERLINE);
  printf("%d|%s|%d|%u\n", handled, s, pos, u ? u->end_index : 0);
  pango_attr_iterator_destroy(it);
  pango_attr_list_unref(attrs);
  g_free(s);
}

int main(int argc, char **argv) {
  gtk_init(&argc, &argv);
  e.window = gdk_get_default_root_window();
  e.type = GDK_KEY_PRESS;
  GtkIMContext *c = gtk_im_context_simple_new();
  GdkRectangle r = {1, 2, 3, 4};
  gtk_im_context_set_client_window(c, e.window);
  gtk_im_context_focus_in(c);
  gtk_im_context_set_cursor_location(c, &r);
  gtk_im_context_set_use_preedit(c, FALSE);
  g_signal_connect(c, "commit", G_CALLBACK(commit), NULL);
  g_signal_connect(c, "preedit-start", G_CALLBACK(phase), "start");
  g_signal_connect(c, "preedit-changed", G_CALLBACK(phase), "change");
  g_signal_connect(c, "preedit-end", G_CALLBACK(phase), "end");
  gtk_im_context_set_surrounding(c, "absent", -1, 0);
  printf("%d\n", gtk_im_context_get_surrounding(c, NULL, NULL));
  g_signal_connect(c, "retrieve-surrounding", G_CALLBACK(retrieve), NULL);
  g_signal_connect(c, "delete-surrounding", G_CALLBACK(del), NULL);
  gchar *s;
  int pos = 0;
  gtk_im_context_get_surrounding(c, &s, &pos);
  printf("%s|%d|%d|%d\n", s, pos, gtk_im_context_delete_surrounding(c, -2, 3),
         gtk_im_context_delete_surrounding(c, 1, 1));
  g_free(s);
  press(c, 'a', 0);
  press(c, 'a', 4);
  press(c, 0xff0d, 0);
  e.type = GDK_KEY_RELEASE;
  press(c, 'a', 0);
  e.type = GDK_KEY_PRESS;
  press(c, 0xfe51, 0);
  press(c, 'e', 0);
  press(c, 0xff20, 0);
  press(c, 'o', 0);
  press(c, 'c', 0);
  press(c, 0xfe50, 0);
  press(c, 0xff08, 0);
  press(c, 0xfe50, 0);
  gtk_im_context_reset(c);
  press(c, 'U', 5);
  press(c, '4', 5);
  press(c, '1', 5);
  press(c, 32, 5);
  guint16 table[] = {0xff20, 'q', 'z', 1, 0xf642};
  gtk_im_context_simple_add_table(GTK_IM_CONTEXT_SIMPLE(c), table, 3, 1);
  write_compose();
  gtk_im_context_simple_add_compose_file(GTK_IM_CONTEXT_SIMPLE(c), "im.compose");
  press(c, 0xff20, 0);
  press(c, 'q', 0);
  press(c, 'z', 0);
  press(c, 0xff20, 0);
  press(c, 'q', 0);
  press(c, 'q', 0);
  gtk_im_context_focus_out(c);
  gtk_im_context_set_client_window(c, NULL);
  GtkIMContext *m = gtk_im_multicontext_new();
  GtkIMMulticontext *multi = GTK_IM_MULTICONTEXT(m);
  puts(gtk_im_multicontext_get_context_id(multi));
  GtkWidget *menu = gtk_menu_new();
  gtk_im_multicontext_append_menuitems(multi, GTK_MENU_SHELL(menu));
  GList *items = gtk_container_get_children(GTK_CONTAINER(menu));
  for (GList *p = items; p; p = p->next) {
    printf("%s|%d\n", gtk_menu_item_get_label(p->data),
           gtk_check_menu_item_get_active(p->data));
  }
  gtk_menu_item_activate(items->next->data);
  for (GList *p = items; p; p = p->next) {
    printf("%d\n", gtk_check_menu_item_get_active(p->data));
  }
  g_list_free(items);
  gtk_im_multicontext_set_context_id(multi, "gtk-im-context-none");
  puts(gtk_im_multicontext_get_context_id(multi));
  press(m, 0xfe51, 0);
  puts(gtk_im_multicontext_get_context_id(multi));
  GtkEntry *entry = GTK_ENTRY(gtk_entry_new());
  GtkTextView *view = GTK_TEXT_VIEW(gtk_text_view_new());
  gtk_entry_set_text(entry, "abc");
  gtk_editable_select_region(GTK_EDITABLE(entry), 1, 2);
  e.state = 0;
  e.keyval = 0xfe51;
  gtk_entry_im_context_filter_keypress(entry, &e);
  gtk_text_view_im_context_filter_keypress(view, &e);
  gtk_entry_reset_im_context(entry);
  e.keyval = 'e';
  int a = gtk_entry_im_context_filter_keypress(entry, &e),
      b = gtk_text_view_im_context_filter_keypress(view, &e);
  gtk_text_view_reset_im_context(view);
  GtkTextBuffer *buf = gtk_text_view_get_buffer(view);
  GtkTextIter start, end;
  gtk_text_buffer_get_bounds(buf, &start, &end);
  s = gtk_text_buffer_get_text(buf, &start, &end, TRUE);
  printf("%d|%s|%d|%s\n", a, gtk_entry_get_text(entry), b, s);
  g_free(s);
  g_object_unref(c);
  g_object_unref(m);
  return 0;
}
