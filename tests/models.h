#ifndef GTK3_TEST_MODELS_H
#define GTK3_TEST_MODELS_H

static void check_path(const char *expr, GtkTreePath *path) {
  char *text = gtk_tree_path_to_string(path);
  printf("if(m.gtk_tree_path_to_string(%s)!=='%s')throw new Error('path %s expected "
         "%s');\n",
         expr, text, expr, text);
  g_free(text);
}

static void check_iter(const char *expr, GtkTreeModel *model, GtkTreeIter *iter) {
  GtkTreePath *path = gtk_tree_model_get_path(model, iter);
  check_path(expr, path);
  gtk_tree_path_free(path);
}

static gboolean visit(GtkTreeModel *model, GtkTreePath *path, GtkTreeIter *it,
                      gpointer user) {
  (void)model;
  (void)it;
  GString *log = user;
  char *text = gtk_tree_path_to_string(path);
  g_string_append_printf(log, "[%s]", text);
  g_free(text);
  return gtk_tree_path_get_depth(path) == 3;
}

static void selected_visit(GtkTreeModel *model, GtkTreePath *path, GtkTreeIter *it,
                           gpointer user) {
  visit(model, path, it, user);
}

static void icon_visit(GtkIconView *v, GtkTreePath *path, gpointer user) {
  (void)v;
  visit(NULL, path, NULL, user);
}

static void models(void) {
  GtkTreePath *path = gtk_tree_path_new_from_string("2:11:4");
  GtkTreePath *copy = gtk_tree_path_copy(path);
  puts("const "
       "path=m.gtk_tree_path_new_from_string('2:11:4'),copy=m.gtk_tree_path_copy(path)"
       ";");
  gtk_tree_path_next(path);
  gtk_tree_path_prepend_index(path, 3);
  gtk_tree_path_append_index(path, 6);
  puts("m.gtk_tree_path_next(path);m.gtk_tree_path_prepend_index(path,3);m.gtk_tree_"
       "path_append_index(path,6);");
  check_path("path", path);
  check_path("copy", copy);
  gtk_tree_path_up(path);
  gtk_tree_path_prev(path);
  gtk_tree_path_down(copy);
  puts("m.gtk_tree_path_up(path);m.gtk_tree_path_prev(path);m.gtk_tree_path_down(copy)"
       ";");
  check_path("path", path);
  printf("if(m.gtk_tree_path_compare(path,copy)!==%d||m.gtk_tree_path_get_depth(path)!="
         "=%d)throw new Error('path order');\n",
         gtk_tree_path_compare(path, copy), gtk_tree_path_get_depth(path));
  gtk_tree_path_free(path);
  gtk_tree_path_free(copy);
  GtkListStore *list = gtk_list_store_new(2, G_TYPE_STRING, G_TYPE_INT);
  GtkTreeModel *lm = GTK_TREE_MODEL(list);
  GtkTreeIter one, two, zero;
  gtk_list_store_append(list, &one);
  gtk_list_store_append(list, &two);
  gtk_list_store_set(list, &two, 0, "café 😀", 1, 42, -1);
  GtkWidget *grid = gtk_icon_view_new_with_model(lm);
  g_object_ref_sink(grid);
  gtk_icon_view_set_text_column(GTK_ICON_VIEW(grid), 0);
  GtkTreePath *second = gtk_tree_model_get_path(lm, &two);
  GtkTreeRowReference *ref = gtk_tree_row_reference_new(lm, second);
  gtk_icon_view_select_path(GTK_ICON_VIEW(grid), second);
  puts("const "
       "list=m.gtk_list_store_newv(2,['string','int']),one=m.gtk_list_store_append("
       "list),two=m.gtk_list_store_append(list);m.gtk_list_store_set_valuesv(list,two,["
       "0,1],['café 😀',42],2);const "
       "grid=m.gtk_icon_view_new_with_model(list),second=m.gtk_tree_model_get_path("
       "list,two),ref=m.gtk_tree_row_reference_new(list,second);m.gtk_icon_view_select_"
       "path(grid,second);");
  gtk_list_store_prepend(list, &zero);
  puts("const zero=m.gtk_list_store_prepend(list);");
  check_iter("m.gtk_tree_model_get_path(list,two)", lm, &two);
  int order[] = {2, 0, 1};
  gtk_list_store_reorder(list, order);
  puts("m.gtk_list_store_reorder(list,[2,0,1]);");
  GtkTreePath *moved = gtk_tree_row_reference_get_path(ref);
  check_path("m.gtk_tree_row_reference_get_path(ref)", moved);
  char *name = NULL;
  int number = 0;
  gtk_tree_model_get(lm, &two, 0, &name, 1, &number, -1);
  printf("if(m.gtk_tree_model_get_value(list,two,0)!=='%s'||m.gtk_tree_model_get_value("
         "list,two,1)!==%d||m.gtk_icon_view_path_is_selected(grid,m.gtk_tree_row_"
         "reference_get_path(ref))!==%s)throw new Error('list move');\n",
         name, number,
         boolean(gtk_icon_view_path_is_selected(GTK_ICON_VIEW(grid), moved)));
  g_free(name);
  gtk_tree_path_free(moved);
  gtk_tree_path_free(second);
  gboolean next = gtk_list_store_remove(list, &two);
  printf("if(m.gtk_list_store_remove(list,two)!==%s||m.gtk_tree_row_reference_valid("
         "ref)!==%s)throw new Error('remove row');\n",
         boolean(next), boolean(gtk_tree_row_reference_valid(ref)));
  check_iter("m.gtk_tree_model_get_path(list,two)", lm, &two);
  GtkTreeIter inserted, extra;
  int cols[] = {1};
  GValue data[1] = {G_VALUE_INIT};
  g_value_init(data, G_TYPE_INT);
  g_value_set_int(data, 64);
  gtk_list_store_insert_with_valuesv(list, &inserted, 1, cols, data, 1);
  g_value_unset(data);
  gtk_list_store_insert_before(list, &extra, &inserted);
  gtk_list_store_move_after(list, &inserted, NULL);
  gtk_list_store_move_before(list, &extra, NULL);
  puts("const "
       "inserted=m.gtk_list_store_insert_with_valuesv(list,1,[1],[64],1),extra=m.gtk_"
       "list_store_insert_before(list,inserted);m.gtk_list_store_move_after(list,"
       "inserted,null);m.gtk_list_store_move_before(list,extra,null);");
  check_iter("m.gtk_tree_model_get_path(list,inserted)", lm, &inserted);
  check_iter("m.gtk_tree_model_get_path(list,extra)", lm, &extra);
  gtk_tree_model_get(lm, &inserted, 1, &number, -1);
  printf("if(m.gtk_tree_model_get_value(list,inserted,1)!==%d)throw new Error('insert "
         "values');\n",
         number);
  gtk_icon_view_set_selection_mode(GTK_ICON_VIEW(grid), GTK_SELECTION_MULTIPLE);
  gtk_icon_view_select_all(GTK_ICON_VIEW(grid));
  GString *log = g_string_new("");
  gtk_icon_view_selected_foreach(GTK_ICON_VIEW(grid), icon_visit, log);
  printf("m.gtk_icon_view_set_selection_mode(grid,3);m.gtk_icon_view_select_all(grid);"
         "const "
         "trace={text:''};m.gtk_icon_view_selected_foreach(grid,(v:any,p:any,d:any)=>{"
         "d.text+='['+m.gtk_tree_path_to_string(p)+']';},trace);if(trace.text!=='%s')"
         "throw new Error('foreach icons');\n",
         log->str);
  gtk_tree_row_reference_free(ref);
  gtk_icon_view_set_model(GTK_ICON_VIEW(grid), NULL);
  g_object_unref(grid);
  g_object_unref(list);
  GtkTreeStore *store = gtk_tree_store_new(1, G_TYPE_STRING);
  GtkTreeModel *tm = GTK_TREE_MODEL(store);
  GtkTreeIter root, child, sibling, grand;
  gtk_tree_store_append(store, &root, NULL);
  gtk_tree_store_append(store, &child, &root);
  gtk_tree_store_append(store, &grand, &child);
  gtk_tree_store_prepend(store, &sibling, &root);
  GtkTreePath *leaf = gtk_tree_model_get_path(tm, &grand);
  GtkTreeRowReference *leafref = gtk_tree_row_reference_new(tm, leaf);
  GtkWidget *view = gtk_tree_view_new_with_model(tm);
  g_object_ref_sink(view);
  GtkTreeSelection *sel = gtk_tree_view_get_selection(GTK_TREE_VIEW(view));
  puts(
      "const "
      "store=m.gtk_tree_store_newv(1,['string']),root=m.gtk_tree_store_append(store,"
      "null),child=m.gtk_tree_store_append(store,root),grand=m.gtk_tree_store_append("
      "store,child),sibling=m.gtk_tree_store_prepend(store,root),leaf=m.gtk_tree_model_"
      "get_path(store,grand),leafref=m.gtk_tree_row_reference_new(store,leaf),view=m."
      "gtk_tree_view_new_with_model(store),sel=m.gtk_tree_view_get_selection(view);");
  check_path("leaf", leaf);
  check_iter(
      "m.gtk_tree_model_get_path(store,m.gtk_tree_model_iter_parent(store,grand))", tm,
      &child);
  printf("if(m.gtk_tree_store_iter_depth(store,grand)!==%d||m.gtk_tree_store_is_"
         "ancestor(store,root,grand)!==%s||m.gtk_tree_model_iter_n_children(store,root)"
         "!==%d)throw new Error('ancestry');\n",
         gtk_tree_store_iter_depth(store, &grand),
         boolean(gtk_tree_store_is_ancestor(store, &root, &grand)),
         gtk_tree_model_iter_n_children(tm, &root));
  gtk_tree_view_expand_to_path(GTK_TREE_VIEW(view), leaf);
  gtk_tree_selection_select_iter(sel, &grand);
  puts("m.gtk_tree_view_expand_to_path(view,leaf);m.gtk_tree_selection_select_iter(sel,"
       "grand);m.gtk3_set_row_cells(view,leaf,[m.gtk3_rectangle(4,20,50,10)]);h=m.gtk_"
       "tree_view_get_path_at_pos(view,5,21);");
  check_path("h.path", leaf);
  printf("if(m.gtk_tree_selection_iter_is_selected(sel,grand)!==%s)throw new "
         "Error('select leaf');\n",
         boolean(gtk_tree_selection_iter_is_selected(sel, &grand)));
  gtk_tree_store_swap(store, &child, &sibling);
  puts("m.gtk_tree_store_swap(store,child,sibling);");
  check_iter("m.gtk_tree_model_get_path(store,m.gtk_tree_selection_get_selected(sel))",
             tm, &grand);
  GtkTreeIter relative;
  gtk_tree_store_insert_after(store, &relative, NULL, &child);
  gtk_tree_store_move_before(store, &sibling, &child);
  puts("const "
       "relative=m.gtk_tree_store_insert_after(store,null,child);m.gtk_tree_store_move_"
       "before(store,sibling,child);");
  check_iter("m.gtk_tree_model_get_path(store,relative)", tm, &relative);
  g_string_truncate(log, 0);
  gtk_tree_model_foreach(tm, visit, log);
  printf("trace.text='';m.gtk_tree_model_foreach(store,(model:any,p:any,it:any,d:any)=>"
         "{d.text+='['+m.gtk_tree_model_get_string_from_iter(model,it)+']';return "
         "m.gtk_tree_path_get_depth(p)===3;},trace);if(trace.text!=='%s')throw new "
         "Error('foreach tree');\n",
         log->str);
  g_string_truncate(log, 0);
  gtk_tree_selection_selected_foreach(sel, selected_visit, log);
  printf("trace.text='';m.gtk_tree_selection_selected_foreach(sel,(model:any,p:any,it:"
         "any,d:any)=>{d.text+='['+m.gtk_tree_path_to_string(p)+']';},trace);if(trace."
         "text!=='%s')throw new Error('foreach selection');\n",
         log->str);
  g_string_free(log, TRUE);
  gtk_tree_store_remove(store, &child);
  printf("m.gtk_tree_store_remove(store,child);if(m.gtk_tree_row_reference_valid("
         "leafref)!==%s||m.gtk_tree_selection_count_selected_rows(sel)!==%d)throw new "
         "Error('detach subtree');\n",
         boolean(gtk_tree_row_reference_valid(leafref)),
         gtk_tree_selection_count_selected_rows(sel));
  gtk_tree_row_reference_free(leafref);
  gtk_tree_path_free(leaf);
  g_object_unref(view);
  g_object_unref(store);
}
#endif
