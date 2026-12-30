#ifndef GTK3_TEST_SIGNALS_H
#define GTK3_TEST_SIGNALS_H
static GString *events;

static void note(gpointer instance, gpointer data) {
  (void)instance;
  g_string_append(events, data);
}

static void note_path(GtkTreeModel *m, GtkTreePath *p, gpointer data) {
  (void)m;
  char *text = gtk_tree_path_to_string(p);
  g_string_append_printf(events, "%s%s", (char *)data, text);
  g_free(text);
}

static void note_row(GtkTreeModel *m, GtkTreePath *p, GtkTreeIter *it, gpointer data) {
  int x;
  gtk_tree_model_get(m, it, 0, &x, -1);
  note_path(m, p, data);
  g_string_append_printf(events, "=%d", x);
}

static void note_order(GtkTreeModel *m, GtkTreePath *p, GtkTreeIter *it, gint *order,
                       gpointer data) {
  (void)m;
  (void)it;
  (void)data;
  g_string_append_printf(events, "R%d%d%d", gtk_tree_path_get_depth(p), order[0],
                         order[1]);
}

static void check_trace(const char *label) {
  printf("if(ev.log!=='%s')throw new Error('%s expected %s got '+ev.log);ev.log='';\n",
         events->str, label, events->str);
  g_string_truncate(events, 0);
}

static void check_signals(void) {
  events = g_string_new(NULL);
  GtkWidget *button = g_object_ref_sink(gtk_toggle_button_new());
  g_signal_connect_after(button, "clicked", G_CALLBACK(note), "A");
  gulong h = g_signal_connect(button, "clicked", G_CALLBACK(note), "C");
  g_signal_connect(button, "toggled", G_CALLBACK(note), "T");
  gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(button), TRUE);
  gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(button), TRUE);
  g_signal_handler_block(button, h);
  g_signal_handler_block(button, h);
  g_signal_handler_unblock(button, h);
  gtk_button_clicked(GTK_BUTTON(button));
  g_signal_handler_unblock(button, h);
  gtk_button_clicked(GTK_BUTTON(button));
  g_signal_handler_disconnect(button, h);
  gtk_button_clicked(GTK_BUTTON(button));
  puts("{const "
       "ev={log:''},logEvent=(o:any,d:any)=>{ev.log+=d;},bt=m.gtk_toggle_button_new();"
       "m.g_signal_connect_after(bt,'clicked',logEvent,'A');const "
       "handle=m.g_signal_connect(bt,'clicked',logEvent,'C');m.g_signal_connect(bt,'"
       "toggled',logEvent,'T');m.gtk_toggle_button_set_active(bt,true);m.gtk_toggle_"
       "button_set_active(bt,true);m.g_signal_handler_block(bt,handle);m.g_signal_"
       "handler_block(bt,handle);m.g_signal_handler_unblock(bt,handle);m.gtk_button_"
       "clicked(bt);m.g_signal_handler_unblock(bt,handle);m.gtk_button_clicked(bt);m.g_"
       "signal_handler_disconnect(bt,handle);m.gtk_button_clicked(bt);if(m.g_signal_"
       "handler_is_connected(bt,handle))throw new Error('disconnect');");
  check_trace("toggle");
  g_object_unref(button);
  GtkTreeViewColumn *header = g_object_ref_sink(gtk_tree_view_column_new());
  g_signal_connect(header, "clicked", G_CALLBACK(note), "H");
  g_signal_connect_after(header, "clicked", G_CALLBACK(note), "A");
  gtk_tree_view_column_clicked(header);
  gtk_tree_view_column_set_clickable(header, TRUE);
  gtk_tree_view_column_clicked(header);
  gtk_tree_view_column_set_clickable(header, FALSE);
  gtk_tree_view_column_clicked(header);
  puts("const header=m.gtk_tree_view_column_new();"
       "m.g_signal_connect(header,'clicked',logEvent,'H');"
       "m.g_signal_connect_after(header,'clicked',logEvent,'A');"
       "m.gtk_tree_view_column_clicked(header);"
       "m.gtk_tree_view_column_set_clickable(header,true);"
       "m.gtk_tree_view_column_clicked(header);"
       "m.gtk_tree_view_column_set_clickable(header,false);"
       "m.gtk_tree_view_column_clicked(header);");
  check_trace("column click");
  g_object_unref(header);
  GtkWidget *entry = g_object_ref_sink(gtk_entry_new());
  g_signal_connect(entry, "changed", G_CALLBACK(note), "E");
  g_signal_connect(entry, "show", G_CALLBACK(note), "S");
  g_signal_connect(entry, "hide", G_CALLBACK(note), "H");
  gtk_widget_show(entry);
  gtk_widget_show(entry);
  gtk_entry_set_text(GTK_ENTRY(entry), "A");
  gtk_entry_set_text(GTK_ENTRY(entry), "A");
  gtk_entry_set_text(GTK_ENTRY(entry), "B");
  gtk_widget_hide(entry);
  puts("const "
       "en=m.gtk_entry_new();m.g_signal_connect(en,'changed',logEvent,'E');m.g_signal_"
       "connect(en,'show',logEvent,'S');m.g_signal_connect(en,'hide',logEvent,'H');m."
       "gtk_widget_show(en);m.gtk_widget_show(en);m.gtk_entry_set_text(en,'A');m.gtk_"
       "entry_set_text(en,'A');m.gtk_entry_set_text(en,'B');m.gtk_widget_hide(en);");
  check_trace("entry");
  g_object_unref(entry);
  GtkAdjustment *a = g_object_ref_sink(gtk_adjustment_new(5, 0, 100, 1, 5, 10));
  g_signal_connect(a, "changed", G_CALLBACK(note), "C");
  g_signal_connect(a, "value-changed", G_CALLBACK(note), "V");
  gtk_adjustment_set_value(a, 105);
  gtk_adjustment_set_value(a, 101);
  gtk_adjustment_set_lower(a, 1);
  gtk_adjustment_set_lower(a, 1);
  gtk_adjustment_configure(a, 10, 0, 200, 1, 5, 10);
  gtk_adjustment_configure(a, 20, 0, 200, 1, 5, 10);
  gtk_adjustment_clamp_page(a, 45, 50);
  puts("const "
       "adj=m.gtk_adjustment_new(5,0,100,1,5,10);m.g_signal_connect(adj,'changed',"
       "logEvent,'C');m.g_signal_connect(adj,'value-changed',logEvent,'V');m.gtk_"
       "adjustment_set_value(adj,105);m.gtk_adjustment_set_value(adj,101);m.gtk_"
       "adjustment_set_lower(adj,1);m.gtk_adjustment_set_lower(adj,1);m.gtk_adjustment_"
       "configure(adj,10,0,200,1,5,10);m.gtk_adjustment_configure(adj,20,0,200,1,5,10);"
       "m.gtk_adjustment_clamp_page(adj,45,50);");
  check_trace("adjustment");
  g_object_unref(a);
  GtkTreeStore *store = gtk_tree_store_new(1, G_TYPE_INT);
  GtkTreeIter root, child, other;
  g_signal_connect(store, "row-inserted", G_CALLBACK(note_row), "I");
  g_signal_connect(store, "row-changed", G_CALLBACK(note_row), "C");
  g_signal_connect(store, "row-has-child-toggled", G_CALLBACK(note_row), "T");
  g_signal_connect(store, "row-deleted", G_CALLBACK(note_path), "D");
  g_signal_connect(store, "rows-reordered", G_CALLBACK(note_order), NULL);
  gtk_tree_store_insert_with_values(store, &root, NULL, -1, 0, 7, -1);
  gtk_tree_store_append(store, &child, &root);
  gtk_tree_store_set(store, &child, 0, 4, -1);
  gtk_tree_store_remove(store, &child);
  gtk_tree_store_append(store, &other, NULL);
  gtk_tree_store_swap(store, &root, &other);
  puts("const "
       "em=m.gtk_tree_store_newv(1,['int']),logRow=(o:any,p:any,it:any,d:any)=>{ev.log+"
       "=d+m.gtk_tree_path_to_string(p)+'='+m.gtk_tree_model_get_value(o,it,0);};m.g_"
       "signal_connect(em,'row-inserted',logRow,'I');m.g_signal_connect(em,'row-"
       "changed',logRow,'C');m.g_signal_connect(em,'row-has-child-toggled',logRow,'T');"
       "m.g_signal_connect(em,'row-deleted',(o:any,p:any,d:any)=>{ev.log+=d+m.gtk_tree_"
       "path_to_string(p);},'D');m.g_signal_connect(em,'rows-reordered',(o:any,p:any,"
       "it:any,ord:any,d:any)=>{ev.log+='R'+m.gtk_tree_path_get_depth(p)+ord[0]+ord[1];"
       "},null);const "
       "er=m.gtk_tree_store_insert_with_valuesv(em,null,-1,[0],[7],1),ec=m.gtk_tree_"
       "store_append(em,er);m.gtk_tree_store_set_value(em,ec,0,4);m.gtk_tree_store_"
       "remove(em,ec);const "
       "eo=m.gtk_tree_store_append(em,null);m.gtk_tree_store_swap(em,er,eo);");
  check_trace("row events");
  GtkTreeView *tv = GTK_TREE_VIEW(
      g_object_ref_sink(gtk_tree_view_new_with_model(GTK_TREE_MODEL(store))));
  GtkTreeSelection *s = gtk_tree_view_get_selection(tv);
  gtk_tree_selection_set_mode(s, GTK_SELECTION_MULTIPLE);
  g_signal_connect(s, "changed", G_CALLBACK(note), "S");
  gtk_tree_selection_select_iter(s, &root);
  gtk_tree_selection_select_iter(s, &root);
  gtk_tree_selection_select_all(s);
  gtk_tree_selection_select_all(s);
  gtk_tree_selection_unselect_all(s);
  gtk_tree_selection_unselect_all(s);
  puts("const "
       "et=m.gtk_tree_view_new_with_model(em),es=m.gtk_tree_view_get_selection(et);m."
       "gtk_tree_selection_set_mode(es,3);m.g_signal_connect(es,'changed',logEvent,'S')"
       ";m.gtk_tree_selection_select_iter(es,er);m.gtk_tree_selection_select_iter(es,"
       "er);m.gtk_tree_selection_select_all(es);m.gtk_tree_selection_select_all(es);m."
       "gtk_tree_selection_unselect_all(es);m.gtk_tree_selection_unselect_all(es);");
  check_trace("selection");
  GtkIconView *iv = GTK_ICON_VIEW(
      g_object_ref_sink(gtk_icon_view_new_with_model(GTK_TREE_MODEL(store))));
  g_signal_connect(iv, "selection-changed", G_CALLBACK(note), "I");
  GtkTreePath *path = gtk_tree_model_get_path(GTK_TREE_MODEL(store), &root);
  gtk_icon_view_select_path(iv, path);
  gtk_icon_view_select_path(iv, path);
  gtk_tree_selection_select_iter(s, &root);
  puts("const "
       "ei=m.gtk_icon_view_new_with_model(em);m.g_signal_connect(ei,'selection-changed'"
       ",logEvent,'I');const "
       "ep=m.gtk_tree_model_get_path(em,er);m.gtk_icon_view_select_path(ei,ep);m.gtk_"
       "icon_view_select_path(ei,ep);m.gtk_tree_selection_select_iter(es,er);");
  check_trace("icon selection");
  gtk_tree_store_remove(store, &root);
  puts("m.gtk_tree_store_remove(em,er);");
  check_trace("selected deletion");
  gtk_tree_path_free(path);
  gtk_icon_view_set_model(iv, NULL);
  g_object_unref(iv);
  puts("}");
  g_object_unref(tv);
  g_object_unref(store);
  g_string_free(events, TRUE);
}
#endif
