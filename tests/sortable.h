#ifndef GTK3_TEST_SORTABLE_H
#define GTK3_TEST_SORTABLE_H

static gint compare_int(GtkTreeModel *m, GtkTreeIter *a, GtkTreeIter *b,
                        gpointer data) {
  int x, y;
  gtk_tree_model_get(m, a, 0, &x, -1);
  gtk_tree_model_get(m, b, 0, &y, -1);
  return GPOINTER_TO_INT(data) * (x - y);
}

static void check_sortable(void) {
  GtkListStore *list = gtk_list_store_new(1, G_TYPE_INT);
  GtkTreeModel *model = GTK_TREE_MODEL(list);
  GtkTreeSortable *sortable = GTK_TREE_SORTABLE(list);
  GtkTreeIter first, other;
  gtk_list_store_insert_with_values(list, &first, -1, 0, 3, -1);
  gtk_list_store_insert_with_values(list, &other, -1, 0, 1, -1);
  gtk_list_store_insert_with_values(list, &other, -1, 0, 2, -1);
  GtkTreeView *v =
      GTK_TREE_VIEW(g_object_ref_sink(gtk_tree_view_new_with_model(model)));
  GtkTreeViewColumn *c = gtk_tree_view_column_new();
  gtk_tree_view_append_column(v, c);
  gtk_tree_view_column_set_sort_column_id(c, 0);
  GtkTreeSelection *sel = gtk_tree_view_get_selection(v);
  gtk_tree_selection_select_iter(sel, &first);
  puts("{const "
       "sm=m.gtk_list_store_newv(1,['int']),sf=m.gtk_list_store_insert_with_valuesv(sm,"
       "-1,[0],[3],1);m.gtk_list_store_insert_with_valuesv(sm,-1,[0],[1],1);m.gtk_list_"
       "store_insert_with_valuesv(sm,-1,[0],[2],1);const "
       "sv=m.gtk_tree_view_new_with_model(sm),sc=m.gtk_tree_view_column_new();m.gtk_"
       "tree_view_append_column(sv,sc);m.gtk_tree_view_column_set_sort_column_id(sc,0);"
       "const "
       "ss=m.gtk_tree_view_get_selection(sv);m.gtk_tree_selection_select_iter(ss,sf);");
  gtk_tree_sortable_set_default_sort_func(sortable, compare_int, GINT_TO_POINTER(-1),
                                          NULL);
  puts("m.gtk_tree_sortable_set_default_sort_func(sm,(mo:any,x:any,y:any,d:any)=>d*(m."
       "gtk_tree_model_get_value(mo,x,0)-m.gtk_tree_model_get_value(mo,y,0)),-1);");
  for (int k = 0; k < 4; k++) {
    gtk_tree_view_column_clicked(c);
    int id;
    GtkSortType order;
    gboolean sorted = gtk_tree_sortable_get_sort_column_id(sortable, &id, &order);
    printf("m.gtk_tree_view_column_clicked(sc);if(m.gtk_tree_sortable_get_sort_column_"
           "id(sm).column!==%d||m.gtk_tree_sortable_get_sort_column_id(sm).order!==%d||"
           "m.gtk_tree_sortable_get_sort_column_id(sm).sorted!==%s||m.gtk_tree_view_"
           "column_get_sort_indicator(sc)!==%s)throw new Error('sort click %d');\n",
           id, order, boolean(sorted),
           boolean(gtk_tree_view_column_get_sort_indicator(c)), k);
    check_iter("m.gtk_tree_model_get_path(sm,sf)", model, &first);
    GList *paths = gtk_tree_selection_get_selected_rows(sel, NULL);
    check_path("m.gtk_tree_selection_get_selected_rows(ss)[0]", paths->data);
    g_list_free_full(paths, (GDestroyNotify)gtk_tree_path_free);
  }
  gtk_list_store_set(list, &first, 0, -5, -1);
  puts("m.gtk_list_store_set_value(sm,sf,0,-5);");
  check_iter("m.gtk_tree_model_get_path(sm,sf)", model, &first);
  gtk_list_store_insert_with_values(list, &other, -1, 0, -9, -1);
  puts("m.gtk_list_store_insert_with_valuesv(sm,-1,[0],[-9],1);");
  check_iter("m.gtk_tree_model_get_path(sm,sf)", model, &first);
  gtk_tree_sortable_set_sort_func(sortable, 4, compare_int, GINT_TO_POINTER(-1), NULL);
  gtk_tree_sortable_set_sort_column_id(sortable, 4, GTK_SORT_ASCENDING);
  puts("m.gtk_tree_sortable_set_sort_func(sm,4,(mo:any,x:any,y:any,d:any)=>d*(m.gtk_"
       "tree_model_get_value(mo,x,0)-m.gtk_tree_model_get_value(mo,y,0)),-1);m.gtk_"
       "tree_sortable_set_sort_column_id(sm,4,0);");
  check_iter("m.gtk_tree_model_get_path(sm,sf)", model, &first);
  g_object_unref(v);
  g_object_unref(list);
  GtkTreeStore *tree = gtk_tree_store_new(1, G_TYPE_STRING);
  GtkTreeIter root, child;
  gtk_tree_store_insert_with_values(tree, &root, NULL, -1, 0, "B", -1);
  gtk_tree_store_insert_with_values(tree, &other, NULL, -1, 0, "A", -1);
  gtk_tree_store_insert_with_values(tree, &child, &root, -1, 0, "z", -1);
  gtk_tree_store_insert_with_values(tree, &other, &root, -1, 0, "x", -1);
  gtk_tree_sortable_set_sort_column_id(GTK_TREE_SORTABLE(tree), 0, GTK_SORT_ASCENDING);
  puts("const "
       "stm=m.gtk_tree_store_newv(1,['string']),sr=m.gtk_tree_store_insert_with_"
       "valuesv(stm,null,-1,[0],['B'],1);m.gtk_tree_store_insert_with_valuesv(stm,null,"
       "-1,[0],['A'],1);const "
       "sch=m.gtk_tree_store_insert_with_valuesv(stm,sr,-1,[0],['z'],1);m.gtk_tree_"
       "store_insert_with_valuesv(stm,sr,-1,[0],['x'],1);m.gtk_tree_sortable_set_sort_"
       "column_id(stm,0,0);");
  check_iter("m.gtk_tree_model_get_path(stm,sch)", GTK_TREE_MODEL(tree), &child);
  puts("}");
  g_object_unref(tree);
}
#endif
