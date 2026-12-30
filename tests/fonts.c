#include <gtk/gtk.h>
#include <stdio.h>

static gboolean reject(const PangoFontFamily *family, const PangoFontFace *face,
                       gpointer data) {
  if (family && face) {
    *(int *)data = 1;
  }
  return FALSE;
}

static void cleanup(gpointer data) {
  printf("destroy %d\n", *(int *)data);
}

static void chooser(GtkFontChooser *w) {
  PangoFontFamily *family = gtk_font_chooser_get_font_family(w);
  PangoFontFace *face = gtk_font_chooser_get_font_face(w);
  char *font = gtk_font_chooser_get_font(w),
       *features = gtk_font_chooser_get_font_features(w);
  printf("%s %s %s %d %d\n", font ? font : "-",
         family ? pango_font_family_get_name(family) : "-",
         face ? pango_font_face_get_face_name(face) : "-",
         gtk_font_chooser_get_font_size(w), features && !*features);
  g_free(features);
  g_free(font);
}

static void selection(GtkFontSelection *s) {
  GtkWidget *list = gtk_font_selection_get_size_list(s);
  printf("%s %d %d %d %d %d %d [%s]\n", gtk_font_selection_get_font_name(s),
         gtk_font_selection_get_size(s), gtk_font_selection_get_family(s) != NULL,
         gtk_font_selection_get_face(s) != NULL,
         gtk_font_selection_get_family_list(s) == gtk_font_selection_get_family_list(s),
         gtk_font_selection_get_face_list(s) != list,
         gtk_tree_model_iter_n_children(gtk_tree_view_get_model(GTK_TREE_VIEW(list)),
                                        NULL),
         gtk_entry_get_text(GTK_ENTRY(gtk_font_selection_get_size_entry(s))));
}

static void badge(GtkNumerableIcon *i) {
  const char *label = gtk_numerable_icon_get_label(i),
             *name = gtk_numerable_icon_get_background_icon_name(i);
  printf("%d %s %s %d %d\n", gtk_numerable_icon_get_count(i), label ? label : "-",
         name ? name : "-", gtk_numerable_icon_get_background_gicon(i) != NULL,
         gtk_numerable_icon_get_style_context(i) != NULL);
}

int main(int argc, char **argv) {
  gtk_init(&argc, &argv);
  GtkFontSelection *s = GTK_FONT_SELECTION(gtk_font_selection_new());
  printf("%d\n", gtk_font_selection_set_font_name(s, "Serif Bold 14"));
  selection(s);
  GtkFontSelectionDialog *d =
      GTK_FONT_SELECTION_DIALOG(gtk_font_selection_dialog_new("Font"));
  s = GTK_FONT_SELECTION(gtk_font_selection_dialog_get_font_selection(d));
  selection(s);
  gtk_font_selection_dialog_set_font_name(d, "Serif Bold 14.5");
  selection(s);
  gtk_font_selection_set_font_name(s, "NoSuchZXFamily 11");
  gtk_font_selection_dialog_set_preview_text(d, "Example");
  GtkEntry *e = GTK_ENTRY(gtk_font_selection_get_preview_entry(s));
  printf("%s %s\n", gtk_font_selection_dialog_get_font_name(d), gtk_entry_get_text(e));
  gtk_entry_set_text(e, "Edited");
  printf("%s\n", gtk_font_selection_dialog_get_preview_text(d));
  GtkTreePath *path = gtk_tree_path_new_from_indices(7, -1);
  gtk_tree_selection_select_path(
      gtk_tree_view_get_selection(GTK_TREE_VIEW(gtk_font_selection_get_size_list(s))),
      path);
  gtk_tree_path_free(path);
  path = gtk_tree_path_new_from_indices(1, -1);
  gtk_tree_selection_select_path(
      gtk_tree_view_get_selection(GTK_TREE_VIEW(gtk_font_selection_get_face_list(s))),
      path);
  gtk_tree_path_free(path);
  selection(s);
  GtkFontChooser *w = GTK_FONT_CHOOSER(gtk_font_chooser_widget_new());
  chooser(w);
  gtk_font_chooser_set_font(w, "Serif Bold 14.5");
  chooser(w);
  PangoFontDescription *desc = gtk_font_chooser_get_font_desc(w);
  pango_font_description_set_size(desc, 13 * PANGO_SCALE);
  chooser(w);
  gtk_font_chooser_set_font_desc(w, desc);
  chooser(w);
  pango_font_description_free(desc);
  int seen = 0;
  gtk_font_chooser_set_filter_func(w, reject, &seen, cleanup);
  chooser(w);
  gtk_font_chooser_set_filter_func(w, NULL, NULL, NULL);
  chooser(w);
  gtk_font_chooser_set_font(w, "NoSuchZXFamily 10");
  chooser(w);
  chooser(GTK_FONT_CHOOSER(gtk_font_button_new_with_font("Sans Bold 14.5")));
  chooser(GTK_FONT_CHOOSER(gtk_font_chooser_dialog_new("Pick", NULL)));
  GIcon *base = g_themed_icon_new("folder");
  GtkStyleContext *style = gtk_style_context_new();
  gtk_style_context_set_path(style, gtk_widget_get_path(GTK_WIDGET(w)));
  GtkNumerableIcon *i = GTK_NUMERABLE_ICON(gtk_numerable_icon_new(base));
  badge(i);
  gtk_numerable_icon_set_count(i, 126);
  badge(i);
  gtk_numerable_icon_set_label(i, "hello");
  gtk_numerable_icon_set_count(i, 0);
  badge(i);
  gtk_numerable_icon_set_count(i, -120);
  badge(i);
  gtk_numerable_icon_set_label(i, "");
  badge(i);
  gtk_numerable_icon_set_background_icon_name(i, "folder");
  badge(i);
  gtk_numerable_icon_set_background_gicon(i, base);
  badge(i);
  gtk_numerable_icon_set_background_gicon(i, NULL);
  gtk_numerable_icon_set_style_context(i, style);
  badge(i);
  i = GTK_NUMERABLE_ICON(gtk_numerable_icon_new_with_style_context(base, style));
  badge(i);
  return 0;
}
