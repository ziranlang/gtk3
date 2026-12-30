#include <gtk/gtk.h>
#include <stdio.h>

static int number(GtkTreeModel *m, GtkTreeIter *it) {
  int v;
  gtk_tree_model_get(m, it, 0, &v, -1);
  return v;
}

static gboolean visible(GtkTreeModel *m, GtkTreeIter *it, gpointer data) {
  return number(m, it) >= *(int *)data;
}

static void modify(GtkTreeModel *m, GtkTreeIter *it, GValue *v, int col,
                   gpointer data) {
  GtkTreeIter child;
  GtkTreeModelFilter *f = GTK_TREE_MODEL_FILTER(m);
  gtk_tree_model_filter_convert_iter_to_child_iter(f, &child, it);
  g_value_set_int(
      v,
      number(gtk_tree_model_filter_get_model(f), &child) * GPOINTER_TO_INT(data) + col);
}

static void sample(GtkTreeModel *m) {
  GtkTreeIter it;
  printf(",%d", gtk_tree_model_iter_n_children(m, NULL));
  if (gtk_tree_model_get_iter_first(m, &it)) {
    do {
      printf(",%d", number(m, &it));
    } while (gtk_tree_model_iter_next(m, &it));
  }
}

static void path(GtkTreePath *p) {
  printf(",%d", p ? gtk_tree_path_get_indices(p)[0] : -1);
  if (p) {
    gtk_tree_path_free(p);
  }
}

int main(void) {
  GtkListStore *l = gtk_list_store_new(2, G_TYPE_INT, G_TYPE_BOOLEAN);
  GtkTreeModel *m = GTK_TREE_MODEL(l);
  GtkTreeIter a, b, c, x, y;
  gtk_list_store_insert_with_values(l, &a, -1, 0, 8, 1, TRUE, -1);
  gtk_list_store_insert_with_values(l, &b, -1, 0, 4, 1, FALSE, -1);
  gtk_list_store_insert_with_values(l, &c, -1, 0, 2, 1, TRUE, -1);
  GtkTreePath *empty = gtk_tree_path_new();
  int identity[] = {0, 1, 2};
  gtk_tree_model_rows_reordered_with_length(m, empty, NULL, identity, 3);
  gtk_tree_path_free(empty);
  GtkTreeModel *f = gtk_tree_model_filter_new(m, NULL);
  GtkTreeModelFilter *filter = GTK_TREE_MODEL_FILTER(f);
  gtk_tree_model_filter_set_visible_column(filter, 1);
  GtkTreeModel *s = gtk_tree_model_sort_new_with_model(f);
  GtkTreeModelSort *sort = GTK_TREE_MODEL_SORT(s);
  GtkTreeSortable *sortable = GTK_TREE_SORTABLE(s);
  int id;
  GtkSortType order;
  gtk_tree_sortable_get_sort_column_id(sortable, &id, &order);
  printf("[%d,%d,%d,%d,%d,%d", gtk_tree_model_get_flags(f), gtk_tree_model_get_flags(s),
         id, gtk_tree_sortable_has_default_sort_func(sortable),
         gtk_tree_model_filter_get_model(filter) == m,
         gtk_tree_model_sort_get_model(sort) == f);
  sample(s);
  gtk_tree_sortable_set_sort_column_id(sortable, 0, GTK_SORT_ASCENDING);
  sample(s);
  GtkTreePath *p = gtk_tree_path_new_from_indices(1, -1),
              *q = gtk_tree_path_new_first();
  path(gtk_tree_model_filter_convert_child_path_to_path(filter, p));
  path(gtk_tree_model_filter_convert_path_to_child_path(filter, p));
  path(gtk_tree_model_sort_convert_child_path_to_path(sort, p));
  path(gtk_tree_model_sort_convert_path_to_child_path(sort, q));
  gtk_tree_model_filter_convert_child_iter_to_iter(filter, &x, &c);
  gtk_tree_model_sort_convert_child_iter_to_iter(sort, &y, &x);
  gtk_tree_model_ref_node(s, &y);
  gtk_tree_model_sort_clear_cache(sort);
  gtk_tree_model_filter_clear_cache(filter);
  printf(",%d", gtk_tree_model_sort_iter_is_valid(sort, &y));
  gtk_tree_model_sort_convert_iter_to_child_iter(sort, &x, &y);
  gtk_tree_model_unref_node(s, &y);
  gtk_tree_model_filter_convert_iter_to_child_iter(filter, &y, &x);
  printf(",%d", number(m, &y));
  gtk_list_store_set(l, &b, 1, TRUE, -1);
  sample(s);
  gtk_list_store_set(l, &a, 0, 0, -1);
  sample(s);
  gtk_tree_model_get_iter_first(f, &x);
  gtk_tree_model_ref_node(f, &x);
  gtk_list_store_set(l, &a, 0, 1, -1);
  gtk_tree_model_unref_node(f, &x);
  sample(s);
  gtk_list_store_remove(l, &b);
  sample(s);
  gtk_tree_model_sort_reset_default_sort_func(sort);
  gtk_tree_sortable_set_sort_column_id(sortable, -1, GTK_SORT_ASCENDING);
  gtk_list_store_swap(l, &a, &c);
  sample(s);
  GtkTreeStore *tree = gtk_tree_store_new(1, G_TYPE_INT);
  gtk_tree_store_insert_with_values(tree, &a, NULL, -1, 0, 99, -1);
  gtk_tree_store_insert_with_values(tree, &b, &a, -1, 0, 3, -1);
  gtk_tree_store_insert_with_values(tree, &c, &a, -1, 0, 7, -1);
  int threshold = 5;
  GtkTreeModel *t = gtk_tree_model_filter_new(GTK_TREE_MODEL(tree), q);
  GtkTreeModelFilter *sub = GTK_TREE_MODEL_FILTER(t);
  gtk_tree_model_filter_set_visible_func(sub, visible, &threshold, NULL);
  GType types[] = {G_TYPE_INT};
  gtk_tree_model_filter_set_modify_func(sub, 1, types, modify, GINT_TO_POINTER(3),
                                        NULL);
  printf(",%d", gtk_tree_model_get_flags(t));
  sample(t);
  threshold = 0;
  gtk_tree_model_filter_refilter(sub);
  sample(t);
  gtk_tree_store_remove(tree, &a);
  sample(t);
  puts("]");
  gtk_tree_path_free(p);
  gtk_tree_path_free(q);
  g_object_unref(t);
  g_object_unref(tree);
  g_object_unref(s);
  g_object_unref(f);
  g_object_unref(l);
}
