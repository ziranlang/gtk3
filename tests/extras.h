static gint sort_rows(GtkListBoxRow *a, GtkListBoxRow *b, gpointer data) {
  (void)b;
  return a == data ? -1 : 1;
}

static gboolean filter_rows(GtkListBoxRow *a, gpointer data) {
  return a != data;
}

static void check_extras(void) {
  GtkTreeStore *s = gtk_tree_store_new(2, G_TYPE_STRING, G_TYPE_INT);
  GtkTreeIter root, leaf;
  gtk_tree_store_insert_with_values(s, &root, NULL, -1, 0, "parent", -1);
  gtk_tree_store_insert_with_values(s, &leaf, &root, -1, 0, "child", 1, 3, -1);
  gtk_tree_store_set(s, &leaf, 1, 42, -1);
  int val;
  char *str;
  gtk_tree_model_get(GTK_TREE_MODEL(s), &leaf, 1, &val, 0, &str, -1);
  printf("{const "
         "s=m.gtk_tree_store_new(2,['string','int']),r=m.gtk_tree_store_insert_with_"
         "values(s,null,-1,[0,'parent',-1]),leaf=m.gtk_tree_store_insert_with_values(s,"
         "r,-1,[0,'child',1,3,-1]);m.gtk_tree_store_set(s,leaf,[1,42,-1]);const "
         "vals=m.gtk_tree_model_get_valist(s,leaf,[1,0,-1]);if(vals[0]!==%d||vals[1]!=="
         "'%s')throw new Error('store pairs');\n",
         val, str);
  g_free(str);
  GtkTreePath *p = gtk_tree_path_new_from_indices(0, 0, -1);
  gboolean deleted = gtk_tree_drag_source_drag_data_delete(GTK_TREE_DRAG_SOURCE(s), p);
  printf("const "
         "d={target:'GTK_TREE_MODEL_ROW'},p=m.gtk_tree_path_new_from_indices([0,0,-1]);"
         "if(!m.gtk_tree_drag_source_drag_data_get(s,[0],d)||m.gtk_tree_drag_dest_row_"
         "drop_possible(s,p,d)||!m.gtk_tree_drag_dest_drag_data_received(s,[1],d)||m."
         "gtk_tree_model_get_value(s,m.gtk_tree_model_get_iter(s,[1,0]),1)!==%d)throw "
         "new Error('drag "
         "subtree');if(+m.gtk_tree_drag_source_drag_data_delete(s,p)!==%d||m.gtk_tree_"
         "model_iter_n_children(s,r)!==%d)throw new Error('drag delete');}\n",
         val, deleted, gtk_tree_model_iter_n_children(GTK_TREE_MODEL(s), &root));
  gtk_tree_path_free(p);
  g_object_unref(s);
  GtkWidget *list = g_object_ref_sink(gtk_list_box_new()), *a = gtk_list_box_row_new(),
            *b = gtk_list_box_row_new();
  gtk_container_add(GTK_CONTAINER(list), a);
  gtk_container_add(GTK_CONTAINER(list), b);
  gtk_widget_show_all(list);
  gtk_list_box_set_sort_func(GTK_LIST_BOX(list), sort_rows, b, NULL);
  gtk_list_box_set_filter_func(GTK_LIST_BOX(list), filter_rows, b, NULL);
  printf("{const "
         "l=m.gtk_list_box_new(),a=m.gtk_list_box_row_new(),b=m.gtk_list_box_row_new();"
         "m.gtk_container_add(l,a);m.gtk_container_add(l,b);m.gtk_widget_show_all(l);m."
         "gtk_list_box_set_sort_func(l,(x:any,y:any,t:any)=>x===t?-1:1,b,null);m.gtk_"
         "list_box_set_filter_func(l,(x:any,t:any)=>x!==t,b,null);if(m.gtk_list_box_"
         "row_get_index(b)!==%d||+m.gtk_widget_get_child_visible(b)!==%d||+m.gtk_"
         "widget_get_child_visible(a)!==%d)throw new Error('row "
         "callbacks');m.gtk_list_box_set_filter_func(l,null,null,null);if(!m.gtk_"
         "widget_get_child_visible(b))throw new Error('clear filter');}\n",
         gtk_list_box_row_get_index(GTK_LIST_BOX_ROW(b)),
         gtk_widget_get_child_visible(b), gtk_widget_get_child_visible(a));
  g_object_unref(list);
  GtkWidget *box = g_object_ref_sink(gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 2)),
            *label = gtk_label_new("file");
  gtk_container_add_with_properties(GTK_CONTAINER(box), label, "expand", TRUE, "fill",
                                    FALSE, "padding", 7, NULL);
  gboolean expand, fill;
  guint pad;
  gtk_container_child_get(GTK_CONTAINER(box), label, "expand", &expand, "fill", &fill,
                          "padding", &pad, NULL);
  printf("{const "
         "box=m.gtk_box_new(0,2),label=m.gtk_label_new('file');m.gtk_container_add_"
         "with_properties(box,label,{expand:true,fill:false,padding:7});const "
         "props=m.gtk_container_child_get(box,label,['expand','fill','padding']);if(+"
         "props.expand!==%d||+props.fill!==%d||props.padding!==%u)throw new "
         "Error('child packing');}\n",
         expand, fill, pad);
  g_object_unref(box);
}
