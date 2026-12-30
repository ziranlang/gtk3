#ifndef GTK3_TEST_EDITOR_H
#define GTK3_TEST_EDITOR_H
static GtkCellEditable *current_editor;
static GString *edit_events;

static void done_edit(GtkCellEditable *e, gpointer data) {
  (void)e;
  (void)data;
  g_string_append(edit_events, "D");
}

static void removed_edit(GtkCellEditable *e, gpointer data) {
  (void)e;
  (void)data;
  g_string_append(edit_events, "R");
}

static void start_edit(GtkCellRenderer *c, GtkCellEditable *e, const char *path,
                       gpointer data) {
  (void)c;
  (void)data;
  current_editor = g_object_ref(e);
  g_string_append_printf(edit_events, "S%s=%s;", path,
                         gtk_entry_get_text(GTK_ENTRY(e)));
  g_signal_connect(e, "editing-done", G_CALLBACK(done_edit), NULL);
  g_signal_connect(e, "remove-widget", G_CALLBACK(removed_edit), NULL);
}

static void cancel_edit(GtkCellRenderer *c, gpointer data) {
  (void)c;
  (void)data;
  g_string_append(edit_events, "C");
}

static void edited_cell(GtkCellRendererText *c, const char *path, const char *text,
                        gpointer data) {
  (void)c;
  (void)data;
  g_string_append_printf(edit_events, "E%s=%s;", path, text);
}

static void check_editor(int tree_mode) {
  GtkWidget *window = gtk_window_new(GTK_WINDOW_TOPLEVEL);
  GtkListStore *store = gtk_list_store_new(1, G_TYPE_STRING);
  gtk_list_store_insert_with_values(store, NULL, -1, 0, "first", -1);
  gtk_list_store_insert_with_values(store, NULL, -1, 0, "café", -1);
  GtkWidget *v = tree_mode ? gtk_tree_view_new_with_model(GTK_TREE_MODEL(store))
                           : gtk_icon_view_new_with_model(GTK_TREE_MODEL(store));
  GtkCellRenderer *c = gtk_cell_renderer_text_new();
  GtkTreeViewColumn *col = NULL;
  if (tree_mode) {
    col = gtk_tree_view_column_new_with_attributes("Name", c, "text", 0, NULL);
    gtk_tree_view_append_column(GTK_TREE_VIEW(v), col);
  } else {
    gtk_cell_layout_pack_start(GTK_CELL_LAYOUT(v), c, TRUE);
    gtk_cell_layout_add_attribute(GTK_CELL_LAYOUT(v), c, "text", 0);
  }
  gtk_container_add(GTK_CONTAINER(window), v);
  gtk_window_set_default_size(GTK_WINDOW(window), 280, 140);
  gtk_widget_show_all(window);
  while (gtk_events_pending()) {
    gtk_main_iteration();
  }
  edit_events = g_string_new(NULL);
  g_signal_connect(c, "editing-started", G_CALLBACK(start_edit), NULL);
  g_signal_connect(c, "editing-canceled", G_CALLBACK(cancel_edit), NULL);
  g_signal_connect(c, "edited", G_CALLBACK(edited_cell), NULL);
  GtkTreePath *p = gtk_tree_path_new_from_indices(1, -1);
  puts("{const "
       "model=m.gtk_list_store_newv(1,['string']);m.gtk_list_store_insert_with_valuesv("
       "model,-1,[0],['first'],1);const "
       "row=m.gtk_list_store_insert_with_valuesv(model,-1,[0],['café'],1);const "
       "cell=m.gtk_cell_renderer_text_new();const trace={s:''};");
  if (tree_mode) {
    puts("const "
         "view=m.gtk_tree_view_new_with_model(model),column=m.gtk_tree_view_column_new_"
         "with_attributes('Name',cell,'text',0);m.gtk_tree_view_append_column(view,"
         "column);");
  } else {
    puts("const "
         "view=m.gtk_icon_view_new_with_model(model);m.gtk_cell_layout_pack_start(view,"
         "cell,true);m.gtk_cell_layout_add_attribute(view,cell,'text',0);");
  }
  puts("m.gtk_widget_show(view);m.gtk_widget_size_allocate(view,m.gtk3_rectangle(0,0,"
       "280,140));const ui=m.gtk3_render_widget(view);"
       "m.g_signal_connect(cell,'editing-started',(c:any,e:any,p:any,d:any)=>{d.s+='S'+"
       "p+'='+m.gtk_entry_get_text(e)+';';m.g_signal_connect(e,'editing-done',(e:any,d:"
       "any)=>{d.s+='D';},d);m.g_signal_connect(e,'remove-widget',(e:any,d:any)=>{d.s+="
       "'R';},d);},trace);"
       "m.g_signal_connect(cell,'edited',(c:any,p:any,t:any,d:any)=>{d.s+='E'+p+'='+t+'"
       ";';},trace);m.g_signal_connect(cell,'editing-canceled',(c:any,d:any)=>{d.s+='C'"
       ";},trace);");
  for (int k = 0; k < 3; k++) {
    g_object_set(c, "editable", k != 0, NULL);
    current_editor = NULL;
    if (tree_mode) {
      gtk_tree_view_set_cursor_on_cell(GTK_TREE_VIEW(v), p, col, c, TRUE);
    } else {
      gtk_icon_view_set_cursor(GTK_ICON_VIEW(v), p, c, TRUE);
    }
    if (current_editor) {
      gtk_entry_set_text(GTK_ENTRY(current_editor), k == 1 ? "新.txt" : "discard");
      if (k == 2) {
        g_object_set(current_editor, "editing-canceled", TRUE, NULL);
      }
      gtk_cell_editable_editing_done(current_editor);
      gtk_cell_editable_remove_widget(current_editor);
      g_object_unref(current_editor);
    }
    printf("m.gtk3_cell_renderer_text_set_editable(cell,%s);if(m.gtk_cell_renderer_is_"
           "activatable(cell)!==%s)throw new Error('activatable');",
           boolean(k != 0), boolean(gtk_cell_renderer_is_activatable(c)));
    if (k == 2) {
      puts("ui.props.onKeyDown({key:'F2'});");
    } else if (tree_mode) {
      puts("m.gtk_tree_view_set_cursor_on_cell(view,[1],column,cell,true);");
    } else {
      puts("m.gtk_icon_view_set_cursor(view,[1],cell,true);");
    }
    if (k == 0) {
      puts("if(m.gtk3_get_cell_editor(view)!==null)throw new Error('read only');");
    } else {
      printf(
          "{const e=m.gtk3_get_cell_editor(view);const "
          "field=m.gtk3_render_widget(view).children[%d];if(!e||field.tag!=='input'||"
          "field.props.value!=='café')throw new Error('inline "
          "editor');field.props.onInput('%s');ui.props.onKeyDown({key:'%s'});field."
          "props.onSubmit();if(m.gtk3_get_cell_editor(view)!==null||m.gtk_tree_model_"
          "get_value(model,row,0)!=='café')throw new Error('stale submit');}\n",
          tree_mode ? 3 : 1, k == 1 ? "新.txt" : "discard",
          k == 1 ? "Enter" : "Escape");
    }
    printf("if(trace.s!=='%s')throw new Error('edit lifecycle '+trace.s);\n",
           edit_events->str);
  }
  puts("ui.props.onKeyDown({key:'F2'});const "
       "stale=m.gtk3_get_cell_editor(view);m.gtk_list_store_remove(model,row);m.gtk_"
       "entry_set_text(stale,'removed');m.gtk_cell_editable_editing_done(stale);m.gtk_"
       "cell_editable_remove_widget(stale);if(trace.s.indexOf('removed')>=0)throw new "
       "Error('deleted row');}");
  gtk_tree_path_free(p);
  gtk_widget_destroy(window);
  g_object_unref(store);
  g_string_free(edit_events, TRUE);
}
#endif
