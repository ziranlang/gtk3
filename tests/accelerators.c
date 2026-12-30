#include <fcntl.h>
#include <unistd.h>
#include <gtk/gtk.h>
#include <stdio.h>

static void count_activation(GtkEntry *entry, gpointer data) {
  (void)entry;
  (*(int *)data)++;
}

static gboolean activate(GtkAccelGroup *group, GObject *obj, guint key,
                         GdkModifierType mods, gpointer data) {
  return GTK_IS_ACCEL_GROUP(group) && GTK_IS_WINDOW(obj) &&
         key == GPOINTER_TO_UINT(data) && mods == 4;
}

static gboolean match(GtkAccelKey *key, GClosure *c, gpointer data) {
  return key->accel_flags == 1 && c == data;
}

static void visit(gpointer data, const gchar *path, guint key, GdkModifierType mods,
                  gboolean changed) {
  if (g_str_has_prefix(path, "<Test>/")) {
    *(int *)data += key + mods + changed;
  }
}

static void sample(const char *s) {
  guint k, *codes = NULL;
  GdkModifierType m;
  gtk_accelerator_parse(s, &k, &m);
  char *name = gtk_accelerator_name(k, m), *label = gtk_accelerator_get_label(k, m);
  printf("%s|%u|%u|%s|%s|%d|", s, k, m, name, label, gtk_accelerator_valid(k, m));
  g_free(name);
  g_free(label);
  gtk_accelerator_parse_with_keycode(s, &k, &codes, &m);
  guint code = codes ? codes[0] : 0;
  name = gtk_accelerator_name_with_keycode(NULL, k, code, m);
  label = gtk_accelerator_get_label_with_keycode(NULL, k, code, m);
  printf("%u|%u|%s|%s", k, m, name, label);
  for (int i = 0; codes && codes[i]; i++) {
    printf("|%u", codes[i]);
  }
  puts("");
  g_free(name);
  g_free(label);
  g_free(codes);
}

int main(int argc, char **argv) {
  gtk_init(&argc, &argv);
  const char *cases[] = {
      "<ctrl>A",
      "<Shft><Alt>F5",
      "<ctl>Tab",
      "<Shift>space",
      "<Primary>Return",
      "<Mod1><Mod2><Mod3><Mod4><Mod5><Shift><Control><Super><Hyper><Meta><Release>x",
      "<bad>x",
      "<Ctrl>bad",
      "<Ctrl>",
      "<Ctrl>0x26",
      "<Ctrl>0x00",
      "<Ctrl>KP_Add",
      "<Meta>XF86AudioPlay",
      "<Ctrl>Greek_ALPHA",
      "<Ctrl>exclam",
      "Page_Up",
      "ISO_Left_Tab",
      "Escape",
      "BackSpace",
      "Left",
      "<Ctrl>Left",
      "<Ctrl>backslash",
      "<Ctrl>KP_Enter",
      "<Ctrl>F35",
      "<Ctrl>plus"};
  for (guint i = 0; i < G_N_ELEMENTS(cases); i++) {
    sample(cases[i]);
  }
  GtkAccelGroup *g = gtk_accel_group_new();
  GtkWindow *w = GTK_WINDOW(gtk_window_new(GTK_WINDOW_TOPLEVEL));
  gtk_window_add_accel_group(w, g);
  printf("%u|", gtk_accelerator_get_default_mod_mask());
  gtk_accelerator_set_default_mod_mask(16);
  printf("%u|%u|%d|", gtk_accelerator_get_default_mod_mask(),
         gtk_accel_group_get_modifier_mask(g),
         gtk_accel_groups_from_object(G_OBJECT(w))->data == g);
  gtk_accel_group_lock(g);
  gtk_accel_group_lock(g);
  gtk_accel_group_unlock(g);
  printf("%d|", gtk_accel_group_get_is_locked(g));
  gtk_accel_group_unlock(g);
  printf("%d\n", gtk_accel_group_get_is_locked(g));
  GClosure *c = g_cclosure_new(G_CALLBACK(activate), GUINT_TO_POINTER(97), NULL);
  gtk_accel_group_connect(g, 97, 4, 1, c);
  guint n = 0;
  gtk_accel_group_query(g, 97, 4, &n);
  printf("%u|%d|%u|%d|%d|", n, gtk_accel_group_from_accel_closure(c) == g,
         gtk_accel_group_find(g, match, c)->accel_key,
         gtk_accel_groups_activate(G_OBJECT(w), 97, 4),
         gtk_accel_group_activate(g, g_quark_from_string("<Primary>a"), G_OBJECT(w), 97,
                                  4));
  GtkAccelLabel *l = GTK_ACCEL_LABEL(gtk_accel_label_new("Test"));
  gtk_accel_label_set_accel_closure(l, c);
  gtk_accel_label_set_accel(l, 65, 6);
  guint k;
  GdkModifierType m;
  gtk_accel_label_get_accel(l, &k, &m);
  printf("%u|%u|%d|%u|", k, m, gtk_accel_label_refetch(l),
         gtk_accel_label_get_accel_width(l));
  printf("%d\n", gtk_accel_group_disconnect(g, c));
  const char *p = "<Test>/First", *q = "<Test>/Other";
  gtk_accel_map_add_entry(p, 97, 6);
  gtk_accel_map_add_entry(q, 98, 4);
  GtkAccelKey e;
  gtk_accel_map_lookup_entry(p, &e);
  printf("%d|%u|%u|", gtk_accel_map_get() == gtk_accel_map_get(), e.accel_key,
         e.accel_mods);
  gtk_accel_map_lock_path(p);
  printf("%d|", gtk_accel_map_change_entry(p, 99, 4, TRUE));
  gtk_accel_map_unlock_path(p);
  gtk_accel_group_connect_by_path(
      g, p, g_cclosure_new(G_CALLBACK(activate), GUINT_TO_POINTER(99), NULL));
  printf("%d|", gtk_accel_map_change_entry(p, 99, 4, TRUE));
  printf("%d|", gtk_accel_groups_activate(G_OBJECT(w), 99, 4));
  printf("%d|", gtk_accel_group_disconnect_key(g, 99, 4));
  gtk_accel_map_add_filter("*Other");
  int a = 0, b = 0;
  gtk_accel_map_foreach(&a, visit);
  gtk_accel_map_foreach_unfiltered(&b, visit);
  printf("%d|%d\n", a, b);
  GtkWidget *button = gtk_button_new();
  gtk_widget_add_accelerator(button, "clicked", g, 120, 4, 1);
  GList *closures = gtk_widget_list_accel_closures(button);
  printf("%u|%d|", g_list_length(closures),
         gtk_accel_group_from_accel_closure(closures->data) == g);
  g_list_free(closures);
  printf("%d|", gtk_widget_remove_accelerator(button, g, 120, 4));
  printf("%u\n", g_list_length(gtk_widget_list_accel_closures(button)));
  GScanner *scanner = g_scanner_new(NULL);
  const char *input = "; comment\n(gtk_accel_path \"<Test>/First\" \"<Primary>F2\")\n";
  g_scanner_input_text(scanner, input, strlen(input));
  gtk_accel_map_load_scanner(scanner);
  g_scanner_destroy(scanner);
  gtk_accel_map_lookup_entry(p, &e);
  printf("%u|%u|", e.accel_key, e.accel_mods);
  gtk_accel_map_save(argv[1]);
  gtk_accel_map_change_entry(p, 102, 0, TRUE);
  gtk_accel_map_load(argv[1]);
  gtk_accel_map_lookup_entry(p, &e);
  printf("%u|%u\n", e.accel_key, e.accel_mods);
  GtkWidget *entry = gtk_entry_new();
  int count = 0;
  g_signal_connect(entry, "activate", G_CALLBACK(count_activation), &count);
  GtkBindingSet *set = gtk_binding_set_new("TestKeys");
  printf("%d|", gtk_binding_set_find("TestKeys") == set);
  gtk_binding_entry_add_signal(set, GDK_KEY_f, GDK_CONTROL_MASK, "activate", 0);
  printf("%d|",
         gtk_binding_set_activate(set, GDK_KEY_f, GDK_CONTROL_MASK, G_OBJECT(entry)));
  gtk_binding_entry_remove(set, GDK_KEY_f, GDK_CONTROL_MASK);
  printf("%d|",
         gtk_binding_set_activate(set, GDK_KEY_f, GDK_CONTROL_MASK, G_OBJECT(entry)));
  GtkBindingSet *cls = gtk_binding_set_by_class(G_OBJECT_GET_CLASS(entry));
  gtk_binding_entry_add_signall(cls, GDK_KEY_F5, 0, "activate", NULL);
  printf("%d|", gtk_bindings_activate(G_OBJECT(entry), GDK_KEY_F5, 0));
  GdkEventKey event = {0};
  event.type = GDK_KEY_PRESS;
  event.keyval = GDK_KEY_F5;
  event.hardware_keycode = 71;
  printf("%d|", gtk_bindings_activate_event(G_OBJECT(entry), &event));
  gtk_binding_entry_skip(cls, GDK_KEY_F5, 0);
  printf("%d|", gtk_bindings_activate(G_OBJECT(entry), GDK_KEY_F5, 0));
  printf("%d|", gtk_bindings_activate(G_OBJECT(entry), GDK_KEY_Return, 0));
  printf("%d|%d\n", gtk_bindings_activate(G_OBJECT(entry), GDK_KEY_F7, 0), count);
  gtk_widget_show(GTK_WIDGET(l));
  gint minimum, natural;
  gtk_widget_get_preferred_width(GTK_WIDGET(l), &minimum, &natural);
  printf("%d|", gtk_accel_label_get_accel_width(l) > 0);
  printf("%d|", gtk_binding_entry_add_signal_from_string(
                    set, "bind \"<Control>g\" { \"activate\" () }"));
  printf("%d|", gtk_binding_set_activate(set, GDK_KEY_g, 4, G_OBJECT(entry)));
  G_GNUC_BEGIN_IGNORE_DEPRECATIONS
  gtk_binding_set_add_path(set, GTK_PATH_CLASS, "GtkEntry", GTK_PATH_PRIO_APPLICATION);
  G_GNUC_END_IGNORE_DEPRECATIONS
  printf("%d|", gtk_bindings_activate(G_OBJECT(entry), GDK_KEY_g, 4));
  printf("%d|", gtk_binding_entry_add_signal_from_string(set, "unbind \"<Control>g\""));
  printf("%d\n", gtk_binding_set_activate(set, GDK_KEY_g, 4, G_OBJECT(entry)));
  int fd = open(argv[1], O_RDWR | O_TRUNC);
  gtk_accel_map_save_fd(fd);
  gtk_accel_map_change_entry(p, 98, 0, TRUE);
  printf("%ld|", (long)lseek(fd, 0, SEEK_SET));
  gtk_accel_map_load_fd(fd);
  gtk_accel_map_lookup_entry(p, &e);
  printf("%u|%d\n", e.accel_key, close(fd));
  gtk_accel_group_connect_by_path(
      g, p, g_cclosure_new(G_CALLBACK(activate), GUINT_TO_POINTER(98), NULL));
  gtk_accel_group_connect_by_path(
      g, q, g_cclosure_new(G_CALLBACK(activate), GUINT_TO_POINTER(98), NULL));
  printf("%d|", gtk_accel_map_change_entry(p, 98, 4, FALSE));
  printf("%d|", gtk_accel_map_change_entry(p, 98, 4, TRUE));
  gtk_accel_map_lookup_entry(q, &e);
  printf("%u|%u|", e.accel_key, e.accel_mods);
  printf("%d\n", gtk_accel_group_activate(g, g_quark_from_string("<Primary>d"),
                                          G_OBJECT(w), 98, 4));
  return 0;
}
