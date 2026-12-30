#ifndef GTK3_TEST_BRANCHES_H
#define GTK3_TEST_BRANCHES_H

static gboolean filter_path(GtkTreeSelection *s, GtkTreeModel *m, GtkTreePath *p,
                            gboolean current, gpointer data) {
  (void)s;
  (void)m;
  (void)current;
  (void)data;
  return gtk_tree_path_get_depth(p) == 1;
}

static void record_expanded(GtkTreeView *v, GtkTreePath *p, gpointer data) {
  (void)v;
  char *name = gtk_tree_path_to_string(p);
  g_string_append_printf(data, "%s;", name);
  g_free(name);
}

static void check_branches(void) {
  GtkTreeStore *m = gtk_tree_store_new(1, G_TYPE_STRING);
  GtkTreeIter it;
  gtk_tree_store_insert_with_values(m, &it, NULL, -1, 0, "Parent", -1);
  gtk_tree_store_insert_with_values(m, NULL, &it, -1, 0, "Child", -1);
  gtk_tree_store_insert_with_values(m, NULL, NULL, -1, 0, "Other", -1);
  GtkTreeView *v =
      GTK_TREE_VIEW(g_object_ref_sink(gtk_tree_view_new_with_model(GTK_TREE_MODEL(m))));
  GtkTreeSelection *s = gtk_tree_view_get_selection(v);
  GString *changes = g_string_new("");
  gtk_tree_view_insert_column_with_attributes(
      v, -1, "Name", gtk_cell_renderer_text_new(), "text", 0, NULL);
  gtk_tree_selection_set_mode(s, GTK_SELECTION_MULTIPLE);
  gtk_tree_selection_set_select_function(s, filter_path, changes, NULL);
  gtk_tree_view_expand_all(v);
  gtk_tree_view_map_expanded_rows(v, record_expanded, changes);
  gtk_tree_selection_select_all(s);
  puts("{const "
       "model=m.gtk_tree_store_newv(1,['string']),parent=m.gtk_tree_store_insert_with_"
       "valuesv(model,null,-1,[0],['Parent'],1);m.gtk_tree_store_insert_with_valuesv("
       "model,parent,-1,[0],['Child'],1);m.gtk_tree_store_insert_with_valuesv(model,"
       "null,-1,[0],['Other'],1);const "
       "tv=m.gtk_tree_view_new_with_model(model),sel=m.gtk_tree_view_get_selection(tv),"
       "result={s:'',freed:0};m.gtk_tree_view_insert_column_with_attributes(tv,-1,'"
       "Name',m.gtk_cell_renderer_text_new(),'text',0);m.gtk_tree_selection_set_mode("
       "sel,3);m.gtk_tree_selection_set_select_function(sel,(s:any,m:any,p:any,old:any,"
       "d:any)=>p.length===1,result,(d:any)=>{d.freed++;});m.gtk_tree_view_expand_all("
       "tv);m.gtk_tree_view_map_expanded_rows(tv,(v:any,p:any,d:any)=>{d.s+=m.gtk_tree_"
       "path_to_string(p)+';';},result);m.gtk_tree_selection_select_all(sel);");
  printf("if(result.s!=='%s'||m.gtk_tree_selection_count_selected_rows(sel)!==%d||m."
         "gtk_tree_selection_get_user_data(sel)!==result||m.gtk_tree_view_get_search_"
         "column(tv)!==%d)throw new Error('tree map and filter');\n",
         changes->str, gtk_tree_selection_count_selected_rows(s),
         gtk_tree_view_get_search_column(v));
  puts("m.gtk_tree_selection_set_select_function(sel,null,null,null);m.gtk_tree_"
       "selection_unselect_all(sel);m.gtk_widget_show(tv);m.gtk_widget_size_allocate("
       "tv,m.gtk3_rectangle(0,0,200,60));const "
       "ui=m.gtk3_render_widget(tv),column=m.gtk_tree_view_get_column(tv,0);m.gtk_tree_"
       "view_set_cursor(tv,[0],column,false);ui.props.onKeyDown({key:'ArrowRight'});if("
       "m.gtk_tree_view_get_cursor(tv).path.length!==2||result.freed!==1)throw new "
       "Error('child "
       "focus');ui.props.onKeyDown({key:'ArrowLeft'});ui.props.onKeyDown({key:'"
       "ArrowLeft'});if(m.gtk_tree_view_row_expanded(tv,[0]))throw new "
       "Error('collapse');ui.props.onKeyDown({key:'End'});if(m.gtk_tree_view_get_"
       "cursor(tv).path[0]!==1)throw new Error('end');}");
  g_object_unref(v);
  g_object_unref(m);
  g_string_free(changes, TRUE);
  GtkNotebook *book = GTK_NOTEBOOK(g_object_ref_sink(gtk_notebook_new()));
  GtkWidget *one = gtk_label_new("A"), *two = gtk_label_new("B");
  gtk_widget_show(one);
  gtk_widget_show(two);
  gtk_notebook_append_page(book, one, NULL);
  gtk_notebook_prepend_page(book, two, NULL);
  gtk_notebook_set_tab_label_text(book, two, "Files");
  printf("{const "
         "b=m.gtk_notebook_new(),one=m.gtk_label_new('A'),two=m.gtk_label_new('B');m."
         "gtk_widget_show(one);m.gtk_widget_show(two);m.gtk_notebook_append_page(b,one,"
         "null);m.gtk_notebook_prepend_page(b,two,null);m.gtk_notebook_set_tab_label_"
         "text(b,two,'Files');if(m.gtk_notebook_get_current_page(b)!==%d||m.gtk_"
         "notebook_get_tab_label_text(b,two)!=='%s')throw new Error('notebook');\n",
         gtk_notebook_get_current_page(book),
         gtk_notebook_get_tab_label_text(book, two));
  gtk_notebook_prev_page(book);
  gtk_notebook_remove_page(book, 1);
  printf("m.gtk_notebook_prev_page(b);m.gtk_notebook_remove_page(b,1);if(m.gtk_"
         "notebook_get_current_page(b)!==%d||m.gtk_notebook_get_n_pages(b)!==%d||m.gtk_"
         "notebook_get_nth_page(b,0)!==two)throw new Error('page remove');}\n",
         gtk_notebook_get_current_page(book), gtk_notebook_get_n_pages(book));
  g_object_unref(book);
}
#endif
