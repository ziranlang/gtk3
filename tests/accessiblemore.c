#include <gtk/gtk.h>
#include <gtk/gtk-a11y.h>

static int hits;

static void activated(GtkTreeView *v, GtkTreePath *path, GtkTreeViewColumn *col,
                      gpointer data) {
  if (col == data && gtk_tree_path_get_indices(path)[0] == 0 &&
      gtk_tree_view_get_model(v)) {
    hits++;
  }
}

static void relations(void) {
  GtkWidget *entry = gtk_entry_new(), *label = gtk_label_new("Name"),
            *hint = gtk_label_new("Required");
  AtkObject *field = gtk_widget_get_accessible(entry),
            *caption = gtk_widget_get_accessible(label),
            *help = gtk_widget_get_accessible(hint), *targets[] = {caption, help};
  AtkRelationSet *set = atk_object_ref_relation_set(field);
  AtkRelation *first = atk_relation_new(targets, 1, ATK_RELATION_LABELLED_BY);
  targets[0] = help;
  atk_relation_set_add(set, first);
  atk_relation_set_add(set, first);
  printf("%u %d\n", atk_relation_get_target(first)->len,
         g_ptr_array_index(atk_relation_get_target(first), 0) == caption);
  targets[0] = caption;
  AtkRelation *more = atk_relation_new(targets, 2, ATK_RELATION_LABELLED_BY);
  atk_relation_set_add(set, more);
  AtkRelation *desc = atk_relation_new(&help, 1, ATK_RELATION_DESCRIBED_BY);
  atk_relation_set_add(set, desc);
  AtkRelationSet *again = atk_object_ref_relation_set(field);
  AtkRelationSet *reverse = atk_object_ref_relation_set(caption);
  printf(
      "%d %d %d %u %d %d %d\n", set == again, atk_relation_set_get_n_relations(again),
      atk_relation_set_get_relation_by_type(again, ATK_RELATION_LABELLED_BY) == first,
      atk_relation_get_target(first)->len,
      g_ptr_array_index(atk_relation_get_target(first), 1) == help,
      atk_relation_set_get_relation(again, 1) == desc,
      atk_relation_set_get_n_relations(reverse));
  atk_object_set_name(field, "Filename");
  atk_object_set_description(field, "Current name");
  atk_object_set_role(field, ATK_ROLE_LABEL);
  printf("%s %s %d\n", atk_object_get_name(field), atk_object_get_description(field),
         atk_object_get_role(field));
  g_object_unref(reverse);
  g_object_unref(again);
  g_object_unref(desc);
  g_object_unref(more);
  g_object_unref(first);
  g_object_unref(set);
  gtk_widget_destroy(entry);
  gtk_widget_destroy(label);
  gtk_widget_destroy(hint);
}

int main(int argc, char **argv) {
  gtk_init(&argc, &argv);
  relations();
  GtkContainerCellAccessible *container = gtk_container_cell_accessible_new();
  GtkCellRenderer *renderer = gtk_cell_renderer_text_new();
  AtkObject *one = gtk_renderer_cell_accessible_new(renderer),
            *two = gtk_renderer_cell_accessible_new(renderer);
  gtk_container_cell_accessible_add_child(container, GTK_CELL_ACCESSIBLE(one));
  gtk_container_cell_accessible_add_child(container, GTK_CELL_ACCESSIBLE(two));
  GtkWidget *label = gtk_label_new("a");
  gtk_accessible_set_widget(GTK_ACCESSIBLE(container), label);
  printf("%d %d %d %d %d %d\n", atk_object_get_role(ATK_OBJECT(container)),
         atk_object_get_role(one),
         atk_object_get_n_accessible_children(ATK_OBJECT(container)),
         atk_object_ref_accessible_child(ATK_OBJECT(container), 1) == two,
         atk_object_get_parent(one) == ATK_OBJECT(container),
         gtk_accessible_get_widget(GTK_ACCESSIBLE(one)) == label);
  gtk_container_cell_accessible_remove_child(container, GTK_CELL_ACCESSIBLE(one));
  gtk_accessible_connect_widget_destroyed(GTK_ACCESSIBLE(container));
  gtk_widget_destroy(label);
  printf("%d %d %d\n",
         gtk_container_cell_accessible_get_children(container)->data == two,
         gtk_accessible_get_widget(GTK_ACCESSIBLE(container)) == NULL,
         gtk_accessible_get_widget(GTK_ACCESSIBLE(two)) == NULL);
  GtkWidget *book = gtk_notebook_new(), *child = gtk_label_new("body");
  gtk_notebook_append_page(GTK_NOTEBOOK(book), child, gtk_label_new("Tab"));
  AtkObject *nb = gtk_widget_get_accessible(book);
  AtkObject *page =
      gtk_notebook_page_accessible_new(GTK_NOTEBOOK_ACCESSIBLE(nb), child);
  printf("%d %d %d %d %s\n", atk_object_get_role(page),
         atk_object_get_index_in_parent(page), atk_object_get_parent(page) == nb,
         atk_object_ref_accessible_child(page, 0) == gtk_widget_get_accessible(child),
         atk_object_get_name(page));
  gtk_notebook_page_accessible_invalidate(GTK_NOTEBOOK_PAGE_ACCESSIBLE(page));
  printf("%d %d %d\n", atk_object_get_parent(page) == NULL,
         atk_object_get_n_accessible_children(page),
         atk_object_ref_accessible_child(page, 0) == NULL);
  GtkTreeStore *store = gtk_tree_store_new(1, G_TYPE_STRING);
  GtkTreeIter it;
  gtk_tree_store_insert_with_values(store, &it, NULL, -1, 0, "parent", -1);
  gtk_tree_store_insert_with_values(store, NULL, &it, -1, 0, "child", -1);
  GtkWidget *v = gtk_tree_view_new_with_model(GTK_TREE_MODEL(store)),
            *win = gtk_window_new(GTK_WINDOW_TOPLEVEL);
  GtkTreeViewColumn *col = gtk_tree_view_column_new_with_attributes(
      "Name", gtk_cell_renderer_text_new(), "text", 0, NULL);
  gtk_tree_view_append_column(GTK_TREE_VIEW(v), col);
  GtkTreeViewColumn *multi = gtk_tree_view_column_new_with_attributes(
      "More", gtk_cell_renderer_text_new(), "text", 0, NULL);
  gtk_tree_view_column_pack_start(multi, gtk_cell_renderer_toggle_new(), FALSE);
  gtk_tree_view_append_column(GTK_TREE_VIEW(v), multi);
  gtk_container_add(GTK_CONTAINER(win), v);
  gtk_window_set_default_size(GTK_WINDOW(win), 320, 160);
  gtk_widget_show_all(win);
  AtkObject *root = atk_get_root();
  printf(
      "%d %d\n", atk_object_get_role(root),
      g_list_find(gtk_toplevel_accessible_get_children(GTK_TOPLEVEL_ACCESSIBLE(root)),
                  win) != NULL);
  AtkObject *a = gtk_widget_get_accessible(v);
  GtkCellAccessibleParent *p = GTK_CELL_ACCESSIBLE_PARENT(a);
  GtkCellAccessible *cell = GTK_CELL_ACCESSIBLE(atk_table_ref_at(ATK_TABLE(a), 0, 0));
  gtk_tree_view_column_set_sort_indicator(col, TRUE);
  gtk_tree_selection_unselect_all(gtk_tree_view_get_selection(GTK_TREE_VIEW(v)));
  printf("%d %d %d\n", gtk_cell_accessible_parent_get_child_index(p, cell),
         gtk_cell_accessible_parent_get_renderer_state(p, cell),
         gtk_accessible_get_widget(GTK_ACCESSIBLE(cell)) == v);
  gtk_cell_accessible_parent_expand_collapse(p, cell);
  AtkObject *kid = atk_table_ref_at(ATK_TABLE(a), 1, 1),
            *sub = atk_object_ref_accessible_child(kid, 1);
  printf("%d %d %d %d %d\n", gtk_cell_accessible_parent_get_renderer_state(p, cell),
         atk_object_get_n_accessible_children(kid), atk_object_get_parent(sub) == kid,
         atk_object_get_index_in_parent(sub),
         gtk_cell_accessible_parent_get_child_index(p, GTK_CELL_ACCESSIBLE(sub)));
  int r = -1, c = -1, rs = -1, cs = -1;
  gtk_cell_accessible_parent_get_cell_position(p, GTK_CELL_ACCESSIBLE(kid), &r, &c);
  GPtrArray *headers =
      gtk_cell_accessible_parent_get_column_header_cells(p, GTK_CELL_ACCESSIBLE(kid));
  printf("%d %d %d %d %d\n", r, c, headers->len,
         g_ptr_array_index(headers, 0) == atk_object_ref_accessible_child(a, 1),
         gtk_cell_accessible_parent_get_row_header_cells(p, cell) == NULL);
  AtkTableCell *tc = ATK_TABLE_CELL(kid);
  atk_table_cell_get_position(tc, &r, &c);
  printf("%d %d %d %d %d\n", r, c, atk_table_cell_get_table(tc) == a,
         atk_table_cell_get_column_header_cells(tc)->len,
         atk_table_cell_get_row_header_cells(tc) == NULL);
  atk_table_cell_get_row_column_span(tc, &r, &c, &rs, &cs);
  printf("%d %d %d %d %d %d\n", r, c, rs, cs, atk_table_cell_get_row_span(tc),
         atk_table_cell_get_column_span(tc));
  AtkRelationSet *set = atk_relation_set_new();
  gtk_cell_accessible_parent_update_relationset(p, cell, set);
  printf("%d %d\n", atk_relation_set_get_n_relations(set),
         atk_relation_set_contains(set, ATK_RELATION_NODE_PARENT_OF));
  GdkRectangle area, base;
  int x, y, w, h;
  GtkTreePath *path = gtk_tree_path_new_first();
  gtk_tree_view_get_cell_area(GTK_TREE_VIEW(v), path, col, &base);
  gtk_cell_accessible_parent_get_cell_area(p, cell, &area);
  gtk_cell_accessible_parent_get_cell_extents(p, cell, &x, &y, &w, &h, ATK_XY_WINDOW);
  printf("%d %d %d %d %d %d\n", area.x - base.x, base.width - area.width,
         area.y - base.y, x == area.x, w == area.width, h == area.height);
  g_signal_connect(v, "row-activated", G_CALLBACK(activated), col);
  gtk_cell_accessible_parent_activate(p, cell);
  int focus = gtk_cell_accessible_parent_grab_focus(p, cell);
  g_test_expect_message("GLib-GObject", G_LOG_LEVEL_CRITICAL,
                        "*real-select-cursor-row*invalid*");
  gtk_cell_accessible_parent_edit(p, cell);
  g_test_assert_expected_messages();
  printf("%d %d %d\n", hits, focus, atk_table_is_row_selected(ATK_TABLE(a), 0));
  gtk_cell_accessible_parent_expand_collapse(p, cell);
  gtk_cell_accessible_parent_update_relationset(p, cell, set);
  printf("%d %d\n", atk_table_get_n_rows(ATK_TABLE(a)),
         atk_relation_set_get_n_relations(set));
  return 0;
}
