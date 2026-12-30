#include <gtk/gtk.h>
#include <stdio.h>

static void dimensions(GdkPixbuf *p) {
  printf("%d %d\n", gdk_pixbuf_get_width(p), gdk_pixbuf_get_height(p));
  g_object_unref(p);
}

static void ready(GObject *info, GAsyncResult *r, gpointer data) {
  dimensions(gtk_icon_info_load_icon_finish(GTK_ICON_INFO(info), r, NULL));
  g_main_loop_quit(data);
}

static void sizes(GtkIconSet *set) {
  int n;
  GtkIconSize *list;
  gtk_icon_set_get_sizes(set, &list, &n);
  for (int i = 0; i < n; i++) {
    printf("size %d\n", list[i]);
  }
  g_free(list);
}

static void source(GtkIconSource *s) {
  printf(
      "%d %d %d %d %d %d %d %d %d\n", gtk_icon_source_get_direction(s),
      gtk_icon_source_get_state(s), gtk_icon_source_get_size(s),
      gtk_icon_source_get_direction_wildcarded(s),
      gtk_icon_source_get_state_wildcarded(s), gtk_icon_source_get_size_wildcarded(s),
      gtk_icon_source_get_icon_name(s) != NULL, gtk_icon_source_get_filename(s) != NULL,
      gtk_icon_source_get_pixbuf(s) != NULL);
}

static void theme_fixture(const char *root, GdkPixbuf *pixbuf) {
  char *dir = g_build_filename(root, "Demo", "22x22", "actions", NULL);
  char *index = g_build_filename(root, "Demo", "index.theme", NULL);
  char *file = g_build_filename(dir, "demo-action.png", NULL);
  g_assert_cmpint(g_mkdir_with_parents(dir, 0700), ==, 0);
  g_assert(g_file_set_contents(
      index,
      "[Icon "
      "Theme]\nName=Demo\nDirectories=22x22/actions\nExample=demo-action\n[22x22/"
      "actions]\nSize=22\nType=Fixed\nContext=Actions\n",
      -1, NULL));
  g_assert(gdk_pixbuf_save(pixbuf, file, "png", NULL, NULL));
  GtkIconTheme *theme = gtk_icon_theme_new();
  gtk_icon_theme_set_search_path(theme, &root, 1);
  gtk_icon_theme_set_custom_theme(theme, "Demo");
  GList *icons = gtk_icon_theme_list_icons(theme, "Actions");
  printf("%s %d %d\n", gtk_icon_theme_get_example_icon_name(theme),
         gtk_icon_theme_has_icon(theme, "demo-action"),
         g_list_find_custom(icons, "demo-action", (GCompareFunc)g_strcmp0) != NULL);
  GtkIconInfo *i = gtk_icon_theme_lookup_icon(theme, "demo-action-extra", 14,
                                              GTK_ICON_LOOKUP_GENERIC_FALLBACK |
                                                  GTK_ICON_LOOKUP_FORCE_SIZE);
  printf("%d %d\n", gtk_icon_info_get_base_size(i),
         g_str_equal(file, gtk_icon_info_get_filename(i)));
  dimensions(gtk_icon_info_load_icon(i, NULL));
  g_object_unref(i);
  g_list_free_full(icons, g_free);
  g_object_unref(theme);
  g_free(dir);
  g_free(index);
  g_free(file);
}

int main(int argc, char **argv) {
  g_assert_cmpint(argc, ==, 2);
  gtk_init(NULL, NULL);
  GtkIconSize custom = gtk_icon_size_register("test-size", 17, 31);
  gtk_icon_size_register_alias("alias", custom);
  printf("%d %d\n", custom, gtk_icon_size_from_name("alias"));
  for (int i = 1; i <= (int)custom; i++) {
    int w, h;
    gtk_icon_size_lookup(i, &w, &h);
    printf("%s %d %d\n", gtk_icon_size_get_name(i), w, h);
  }
  GdkPixbuf *p = gdk_pixbuf_new(GDK_COLORSPACE_RGB, TRUE, 8, 21, 13);
  gdk_pixbuf_fill(p, 0x336699ff);
  theme_fixture(argv[1], p);
  GtkIconSource *s = gtk_icon_source_new();
  source(s);
  gtk_icon_source_set_icon_name(s, "example");
  gtk_icon_source_set_direction(s, GTK_TEXT_DIR_RTL);
  gtk_icon_source_set_size(s, GTK_ICON_SIZE_DIALOG);
  gtk_icon_source_set_state(s, GTK_STATE_ACTIVE);
  gtk_icon_source_set_size_wildcarded(s, FALSE);
  source(s);
  GtkIconSource *copy = gtk_icon_source_copy(s);
  gtk_icon_source_set_filename(s, "/tmp/example.png");
  source(s);
  gtk_icon_source_set_pixbuf(s, p);
  source(s);
  source(copy);
  GtkIconSet *set = gtk_icon_set_new();
  gtk_icon_set_add_source(set, s);
  gtk_icon_source_set_size(s, 1);
  sizes(set);
  GtkIconSet *second = gtk_icon_set_new_from_pixbuf(p);
  sizes(second);
  GtkWidget *button = gtk_button_new();
  GtkStyleContext *ctx = gtk_widget_get_style_context(button);
  dimensions(gtk_icon_set_render_icon_pixbuf(second, ctx, GTK_ICON_SIZE_MENU));
  dimensions(gtk_icon_set_render_icon_pixbuf(second, ctx, GTK_ICON_SIZE_DIALOG));
  dimensions(gtk_icon_set_render_icon_pixbuf(second, ctx, custom));
  dimensions(gtk_icon_set_render_icon_pixbuf(set, ctx, GTK_ICON_SIZE_DIALOG));
  sizes(gtk_icon_set_copy(set));
  GtkIconFactory *f = gtk_icon_factory_new();
  gtk_icon_factory_add(f, "test-item", set);
  printf("%d %d\n", gtk_icon_factory_lookup(f, "test-item") == set,
         gtk_icon_factory_lookup_default("test-item") != NULL);
  gtk_icon_factory_add_default(f);
  printf("%d\n", gtk_icon_factory_lookup_default("test-item") == set);
  gtk_icon_factory_remove_default(f);
  printf("%d\n", gtk_icon_factory_lookup_default("test-item") != NULL);
  GtkStockItem custom_item = {"sample-stock", "Sample", 4, 32, "example"};
  gtk_stock_add(&custom_item, 1);
  GSList *ids = gtk_stock_list_ids();
  for (GSList *l = ids; l; l = l->next) {
    GtkStockItem item = {0};
    gtk_stock_lookup(l->data, &item);
    printf("%s %s %u %u %s %d\n", (char *)l->data, item.label ? item.label : "-",
           item.modifier, item.keyval,
           item.translation_domain ? item.translation_domain : "-",
           gtk_icon_factory_lookup_default(l->data) != NULL);
  }
  g_slist_free_full(ids, g_free);
  GtkIconTheme *t = gtk_icon_theme_new();
  const char *paths[] = {"/one", "/two"};
  gtk_icon_theme_set_search_path(t, paths, 2);
  gtk_icon_theme_append_search_path(t, "/three");
  gtk_icon_theme_prepend_search_path(t, "/zero");
  char **out;
  int n;
  gtk_icon_theme_get_search_path(t, &out, &n);
  for (int i = 0; i < n; i++) {
    puts(out[i]);
  }
  g_strfreev(out);
  GtkIconInfo *info = gtk_icon_info_new_for_pixbuf(t, p);
  printf("%d %d %d %d %d\n", gtk_icon_info_get_base_size(info),
         gtk_icon_info_get_base_scale(info),
         gtk_icon_info_get_builtin_pixbuf(info) == p, gtk_icon_info_is_symbolic(info),
         gtk_icon_info_copy(info) == info);
  dimensions(gtk_icon_info_load_icon(info, NULL));
  gtk_icon_theme_add_builtin_icon("zx-fixture", 22, p);
  int *values = gtk_icon_theme_get_icon_sizes(t, "zx-fixture");
  printf("%d %d\n", gtk_icon_theme_has_icon(t, "zx-fixture"), values[0]);
  g_free(values);
  const char *names[] = {"zx-nonexistent", "zx-fixture", NULL};
  for (int scale = 1; scale <= 2; scale++) {
    for (int flags = 4; flags <= 20; flags += 16) {
      GtkIconInfo *found =
          gtk_icon_theme_choose_icon_for_scale(t, names, 16, scale, flags);
      printf("%d %d %d\n", gtk_icon_info_get_base_size(found),
             gtk_icon_info_get_base_scale(found),
             gtk_icon_info_get_builtin_pixbuf(found) == p);
      dimensions(gtk_icon_info_load_icon(found, NULL));
      g_object_unref(found);
    }
  }
  dimensions(
      gtk_icon_theme_load_icon(t, "zx-fixture", 14, GTK_ICON_LOOKUP_FORCE_SIZE, NULL));
  GMainLoop *loop = g_main_loop_new(NULL, FALSE);
  gtk_icon_info_load_icon_async(info, NULL, ready, loop);
  puts("scheduled");
  g_main_loop_run(loop);
  g_main_loop_unref(loop);
  return 0;
}
