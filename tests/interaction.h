static void check_interaction(void) {
  GtkEntryCompletion *completion = gtk_entry_completion_new();
  GtkListStore *store = gtk_list_store_new(1, G_TYPE_STRING);
  gtk_list_store_insert_with_values(store, NULL, -1, 0, "apple", -1);
  gtk_list_store_insert_with_values(store, NULL, -1, 0, "application", -1);
  gtk_list_store_insert_with_values(store, NULL, -1, 0, "other", -1);
  gtk_entry_completion_set_model(completion, GTK_TREE_MODEL(store));
  gtk_entry_completion_set_text_column(completion, 0);
  GtkWidget *e = g_object_ref_sink(gtk_entry_new());
  GtkWidget *win = gtk_window_new(GTK_WINDOW_TOPLEVEL);
  gtk_container_add(GTK_CONTAINER(win), e);
  gtk_entry_set_completion(GTK_ENTRY(e), completion);
  gtk_entry_set_text(GTK_ENTRY(e), "ap");
  gtk_entry_completion_complete(completion);
  char *prefix = gtk_entry_completion_compute_prefix(completion, "ap");
  printf("{const "
         "c=m.gtk_entry_completion_new(),l=m.gtk_list_store_newv(1,['string']),e=m.gtk_"
         "entry_new();for(const t of "
         "['apple','application','other'])m.gtk_list_store_insert_with_valuesv(l,-1,[0]"
         ",[t],1);m.gtk_entry_completion_set_model(c,l);m.gtk_entry_completion_set_"
         "text_column(c,0);m.gtk_entry_set_completion(e,c);m.gtk_entry_set_text(e,'ap')"
         ";m.gtk_entry_completion_complete(c);if(m.gtk_entry_completion_"
         "get_entry(c)!==e||m.gtk_entry_completion_compute_prefix(c,'ap')!=='%s')throw "
         "new Error('prefix expected %s got "
         "'+m.gtk_entry_completion_compute_prefix(c,'ap'));\n",
         prefix, prefix);
  g_free(prefix);
  gtk_entry_set_text(GTK_ENTRY(e), "aé😊b");
  gtk_editable_select_region(GTK_EDITABLE(e), 1, 3);
  gtk_editable_cut_clipboard(GTK_EDITABLE(e));
  printf("m.gtk_entry_set_text(e,'aé😊b');m.gtk_editable_select_region(e,1,3);m.gtk_"
         "editable_cut_clipboard(e);if(m.gtk_entry_get_text(e)!=='%s')throw new "
         "Error('cut');m.gtk_editable_paste_clipboard(e);if(m.gtk_entry_get_text(e)!=='"
         "aé😊b')throw new Error('paste');}\n",
         gtk_entry_get_text(GTK_ENTRY(e)));
  gtk_widget_destroy(win);
  g_object_unref(e);
  g_object_unref(completion);
  g_object_unref(store);
}
