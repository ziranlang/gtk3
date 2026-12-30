#include <gtk/gtk.h>

static void item(GtkToolItem *i) {
  printf("item %d %d %d %d %g %d %d %d\n", gtk_tool_item_get_icon_size(i),
         gtk_tool_item_get_orientation(i), gtk_tool_item_get_toolbar_style(i),
         gtk_tool_item_get_relief_style(i), gtk_tool_item_get_text_alignment(i),
         gtk_tool_item_get_text_orientation(i), gtk_tool_item_get_ellipsize_mode(i),
         !!gtk_tool_item_get_text_size_group(i));
}

static void shell(GtkToolShell *s) {
  printf("shell %d %d %d %d %g %d %d %d\n", gtk_tool_shell_get_icon_size(s),
         gtk_tool_shell_get_orientation(s), gtk_tool_shell_get_style(s),
         gtk_tool_shell_get_relief_style(s), gtk_tool_shell_get_text_alignment(s),
         gtk_tool_shell_get_text_orientation(s), gtk_tool_shell_get_ellipsize_mode(s),
         !!gtk_tool_shell_get_text_size_group(s));
}

int main(int argc, char **argv) {
  gtk_init(&argc, &argv);
  GtkToolPalette *p = GTK_TOOL_PALETTE(gtk_tool_palette_new());
  GtkToolItemGroup *a = GTK_TOOL_ITEM_GROUP(gtk_tool_item_group_new("A")),
                   *b = GTK_TOOL_ITEM_GROUP(gtk_tool_item_group_new("B"));
  GtkToolbar *t = GTK_TOOLBAR(gtk_toolbar_new());
  GtkToolItem *i = gtk_tool_button_new(NULL, "One"), *j = gtk_tool_item_new();
  item(i);
  shell(GTK_TOOL_SHELL(t));
  shell(GTK_TOOL_SHELL(a));
  printf("palette %d %d %d %d %d\n", gtk_tool_palette_get_icon_size(p),
         gtk_tool_palette_get_style(p),
         gtk_orientable_get_orientation(GTK_ORIENTABLE(p)),
         !!gtk_tool_palette_get_hadjustment(p), !!gtk_tool_palette_get_vadjustment(p));
  gtk_container_add(GTK_CONTAINER(p), GTK_WIDGET(a));
  gtk_container_add(GTK_CONTAINER(p), GTK_WIDGET(b));
  gtk_tool_item_group_insert(a, i, -1);
  gtk_toolbar_insert(t, j, -1);
  item(i);
  item(j);
  gtk_tool_palette_set_exclusive(p, a, TRUE);
  gtk_tool_palette_set_expand(p, b, TRUE);
  gtk_tool_palette_set_group_position(p, b, 0);
  printf("group %d %d %d %d %d %d\n", gtk_tool_palette_get_group_position(p, a),
         gtk_tool_palette_get_group_position(p, b),
         gtk_tool_palette_get_exclusive(p, a), gtk_tool_palette_get_expand(p, b),
         gtk_tool_item_group_get_collapsed(a), gtk_tool_item_group_get_collapsed(b));
  gtk_tool_palette_set_icon_size(p, 5);
  gtk_tool_palette_set_style(p, 3);
  gtk_tool_item_group_set_ellipsize(a, 2);
  item(i);
  gtk_orientable_set_orientation(GTK_ORIENTABLE(p), 0);
  item(i);
  gtk_tool_palette_unset_icon_size(p);
  gtk_tool_palette_unset_style(p);
  item(i);
  gtk_toolbar_set_style(t, 1);
  gtk_toolbar_set_icon_size(t, 4);
  gtk_orientable_set_orientation(GTK_ORIENTABLE(t), 1);
  item(j);
  printf("bar %d %d\n", gtk_toolbar_get_relief_style(t),
         gtk_toolbar_get_drop_index(t, 3, 4));
  const GtkTargetEntry *x = gtk_tool_palette_get_drag_target_group(),
                       *y = gtk_tool_palette_get_drag_target_item();
  printf("targets %s %u %u %s %u %u\n", x->target, x->flags, x->info, y->target,
         y->flags, y->info);
  GtkWidget *label = gtk_label_new("label"), *m = gtk_menu_item_new_with_label("menu");
  gtk_container_add(GTK_CONTAINER(j), label);
  gtk_tool_item_set_tooltip_text(j, "tip");
  printf("tip %s ", gtk_widget_get_tooltip_text(label));
  gtk_tool_item_set_tooltip_markup(j, "<b>tip</b>");
  printf("%s\n", gtk_widget_get_tooltip_markup(label));
  gtk_tool_item_set_proxy_menu_item(j, "test", m);
  printf("proxy %d %d %d\n", gtk_tool_item_get_proxy_menu_item(j, "test") == m,
         gtk_tool_item_get_proxy_menu_item(j, "other") == NULL,
         gtk_tool_item_retrieve_proxy_menu_item(j) == m);
  gtk_tool_item_rebuild_menu(j);
  gtk_tool_shell_rebuild_menu(GTK_TOOL_SHELL(t));
  gtk_tool_item_toolbar_reconfigured(j);
  GtkToolItem *mark = gtk_tool_item_new();
  g_object_ref_sink(mark);
  gtk_toolbar_set_drop_highlight_item(t, mark, 0);
  printf("mark %d %d ", gtk_widget_get_parent(GTK_WIDGET(mark)) == GTK_WIDGET(t),
         gtk_toolbar_get_n_items(t));
  gtk_toolbar_set_drop_highlight_item(t, NULL, -1);
  printf("%d\n", !gtk_widget_get_parent(GTK_WIDGET(mark)));
  gtk_tool_palette_set_drag_source(p, 1);
  gtk_tool_palette_add_drag_dest(p, label, 0, 3, 2);
  GtkTargetList *list = gtk_drag_dest_get_target_list(label);
  printf("dest %d %d\n",
         gtk_target_list_find(list, gdk_atom_intern_static_string(x->target), NULL),
         gtk_target_list_find(list, gdk_atom_intern_static_string(y->target), NULL));
  gtk_widget_show_all(GTK_WIDGET(p));
  GtkAllocation pr = {0, 0, 200, 150}, ar = {10, 10, 100, 100}, ir = {8, 9, 20, 20};
  gtk_widget_set_allocation(GTK_WIDGET(p), &pr);
  gtk_widget_set_allocation(GTK_WIDGET(a), &ar);
  gtk_widget_set_allocation(GTK_WIDGET(i), &ir);
  printf("drop %d %d %d %d\n", gtk_tool_palette_get_drop_group(p, 18, 19) == a,
         gtk_tool_item_group_get_drop_item(a, 8, 9) == i,
         gtk_tool_palette_get_drop_item(p, 18, 19) == i,
         !gtk_tool_palette_get_drop_item(p, 38, 19));
  return 0;
}
