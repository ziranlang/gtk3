#ifndef GTK3_TEST_COLUMNS_H
#define GTK3_TEST_COLUMNS_H

static void check_columns(void) {
  GtkListStore *list = gtk_list_store_new(1, G_TYPE_STRING);
  GtkTreeIter it;
  gtk_list_store_append(list, &it);
  gtk_list_store_append(list, &it);
  GtkTreeView *v = GTK_TREE_VIEW(
      g_object_ref_sink(gtk_tree_view_new_with_model(GTK_TREE_MODEL(list))));
  GtkIconView *grid = GTK_ICON_VIEW(
      g_object_ref_sink(gtk_icon_view_new_with_model(GTK_TREE_MODEL(list))));
  GtkTreeViewColumn *a = gtk_tree_view_column_new(), *b = gtk_tree_view_column_new();
  puts("{const "
       "data=m.gtk_list_store_newv(1,['string']);m.gtk_list_store_append(data);m.gtk_"
       "list_store_append(data);const "
       "tv=m.gtk_tree_view_new_with_model(data),iv=m.gtk_icon_view_new_with_model(data)"
       ",ca=m.gtk_tree_view_column_new(),cb=m.gtk_tree_view_column_new();");
  printf("if(m.gtk_tree_view_append_column(tv,ca)!==%d)throw new Error('append');\n",
         gtk_tree_view_append_column(v, a));
  printf("if(m.gtk_tree_view_insert_column(tv,cb,0)!==%d)throw new Error('insert');\n",
         gtk_tree_view_insert_column(v, b, 0));
  gtk_tree_view_move_column_after(v, a, NULL);
  gtk_tree_view_set_expander_column(v, b);
  printf("m.gtk_tree_view_move_column_after(tv,ca,null);m.gtk_tree_view_set_expander_"
         "column(tv,cb);if(m.gtk_tree_view_get_columns(tv)[0]!==%s||m.gtk_tree_view_"
         "get_expander_column(tv)!==%s||m.gtk_tree_view_column_get_tree_view(ca)!==tv)"
         "throw new Error('order');\n",
         gtk_tree_view_get_column(v, 0) == a ? "ca" : "cb",
         gtk_tree_view_get_expander_column(v) == a ? "ca" : "cb");
  gtk_tree_view_column_set_max_width(a, 40);
  gtk_tree_view_column_set_min_width(a, 90);
  gtk_tree_view_column_set_resizable(a, TRUE);
  gtk_tree_view_column_set_sizing(a, GTK_TREE_VIEW_COLUMN_AUTOSIZE);
  printf("m.gtk_tree_view_column_set_max_width(ca,40);m.gtk_tree_view_column_set_min_"
         "width(ca,90);m.gtk_tree_view_column_set_resizable(ca,true);m.gtk_tree_view_"
         "column_set_sizing(ca,m.GTK_TREE_VIEW_COLUMN_AUTOSIZE);if(m.gtk_tree_view_"
         "column_get_max_width(ca)!==%d||m.gtk_tree_view_column_get_resizable(ca)!==%s)"
         "throw new Error('size');\n",
         gtk_tree_view_column_get_max_width(a),
         boolean(gtk_tree_view_column_get_resizable(a)));
  gtk_tree_view_column_set_resizable(a, TRUE);
  gtk_tree_view_set_headers_clickable(v, TRUE);
  printf("m.gtk_tree_view_column_set_resizable(ca,true);m.gtk_tree_view_set_headers_"
         "clickable(tv,true);if(m.gtk_tree_view_column_get_sizing(ca)!==%d||m.gtk_tree_"
         "view_get_headers_clickable(tv)!==%s)throw new Error('headers');\n",
         gtk_tree_view_column_get_sizing(a),
         boolean(gtk_tree_view_get_headers_clickable(v)));
  GtkTreeSelection *sel = gtk_tree_view_get_selection(v);
  gtk_tree_selection_set_mode(sel, GTK_SELECTION_MULTIPLE);
  gtk_tree_selection_select_all(sel);
  GtkTreePath *p = gtk_tree_path_new_from_indices(1, -1), *out = NULL;
  gtk_tree_view_set_cursor(v, p, b, FALSE);
  gtk_tree_view_get_cursor(v, &out, NULL);
  puts("const "
       "st=m.gtk_tree_view_get_selection(tv),cp=m.gtk_tree_path_new_from_string('1');m."
       "gtk_tree_selection_set_mode(st,m.GTK_SELECTION_MULTIPLE);m.gtk_tree_selection_"
       "select_all(st);m.gtk_tree_view_set_cursor(tv,cp,cb,false);");
  check_path("m.gtk_tree_view_get_cursor(tv).path", out);
  gtk_tree_path_free(out);
  printf("if(m.gtk_tree_selection_count_selected_rows(st)!==%d||m.gtk_tree_view_get_"
         "cursor(tv).column!==cb)throw new Error('tree cursor');\n",
         gtk_tree_selection_count_selected_rows(sel));
  gtk_icon_view_set_cursor(grid, p, NULL, FALSE);
  gtk_icon_view_get_cursor(grid, &out, NULL);
  puts("m.gtk_icon_view_set_cursor(iv,cp,null,false);");
  check_path("m.gtk_icon_view_get_cursor(iv).path", out);
  gtk_tree_path_free(out);
  printf("if(m.gtk_icon_view_path_is_selected(iv,cp)!==%s)throw new Error('icon "
         "cursor');\n",
         boolean(gtk_icon_view_path_is_selected(grid, p)));
  puts("m.gtk_tree_view_column_set_visible(ca,false);m.gtk3_set_row_cells(tv,cp,[m."
       "gtk3_rectangle(0,0,42,20)]);if(m.gtk_tree_view_get_path_at_pos(tv,1,1).column!="
       "=cb||m.gtk_tree_view_get_background_area(tv,cp,cb).width!==42)throw new "
       "Error('column geometry');");
  printf("if(m.gtk_tree_view_remove_column(tv,ca)!==%d||m.gtk_tree_view_column_get_"
         "tree_view(ca)!==null)throw new Error('remove');}\n",
         gtk_tree_view_remove_column(v, a));
  gtk_tree_path_free(p);
  gtk_icon_view_set_model(grid, NULL);
  g_object_unref(grid);
  g_object_unref(v);
  g_object_unref(list);
}
#endif
