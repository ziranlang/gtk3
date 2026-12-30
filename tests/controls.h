#ifndef GTK3_TEST_CONTROLS_H
#define GTK3_TEST_CONTROLS_H

static void check_controls(void) {
  GtkListBox *list = GTK_LIST_BOX(g_object_ref_sink(gtk_list_box_new()));
  GtkFlowBox *flow = GTK_FLOW_BOX(g_object_ref_sink(gtk_flow_box_new()));
  gtk_list_box_set_selection_mode(list, GTK_SELECTION_MULTIPLE);
  gtk_flow_box_set_selection_mode(flow, GTK_SELECTION_MULTIPLE);
  for (int i = 0; i < 3; i++) {
    gtk_list_box_insert(list, gtk_label_new("Item"), -1);
    gtk_flow_box_insert(flow, gtk_label_new("Item"), -1);
  }
  gtk_widget_show_all(GTK_WIDGET(list));
  gtk_widget_show_all(GTK_WIDGET(flow));
  GtkListBoxRow *row = gtk_list_box_get_row_at_index(list, 1);
  gtk_list_box_row_set_selectable(row, FALSE);
  gtk_list_box_select_all(list);
  gtk_flow_box_select_all(flow);
  GtkFlowBoxChild *child = gtk_flow_box_get_child_at_index(flow, 1);
  gtk_flow_box_unselect_child(flow, child);
  GList *rows = gtk_list_box_get_selected_rows(list),
        *kids = gtk_flow_box_get_selected_children(flow);
  puts("{const "
       "l=m.gtk_list_box_new(),f=m.gtk_flow_box_new();m.gtk_list_box_set_selection_"
       "mode(l,3);m.gtk_flow_box_set_selection_mode(f,3);for(let "
       "i=0;i<3;i++){m.gtk_list_box_insert(l,m.gtk_label_new('Item'),-1);m.gtk_flow_"
       "box_insert(f,m.gtk_label_new('Item'),-1);}m.gtk_widget_show_all(l);m.gtk_"
       "widget_show_all(f);const "
       "row=m.gtk_list_box_get_row_at_index(l,1),c=m.gtk_flow_box_get_child_at_index(f,"
       "1);m.gtk_list_box_row_set_selectable(row,false);m.gtk_list_box_select_all(l);m."
       "gtk_flow_box_select_all(f);m.gtk_flow_box_unselect_child(f,c);");
  printf(
      "if(m.gtk_list_box_get_selected_rows(l).length!==%u||m.gtk_flow_box_get_selected_"
      "children(f).length!==%u||m.gtk_list_box_row_is_selected(row)!==%s||m.gtk_flow_"
      "box_child_get_index(c)!==%d)throw new Error('wrapper selection');}\n",
      g_list_length(rows), g_list_length(kids),
      boolean(gtk_list_box_row_is_selected(row)), gtk_flow_box_child_get_index(child));
  g_list_free(rows);
  g_list_free(kids);
  g_object_unref(list);
  g_object_unref(flow);
  GtkEntryBuffer *b = gtk_entry_buffer_new("A😀B", -1);
  GtkEntry *entry = GTK_ENTRY(g_object_ref_sink(gtk_entry_new_with_buffer(b)));
  printf(
      "{const "
      "b=m.gtk_entry_buffer_new('A😀B',-1),entry=m.gtk_entry_new_with_buffer(b),other="
      "m.gtk_entry_new_with_buffer(b);if(m.gtk_entry_buffer_get_bytes(b)!==%zu||m.gtk_"
      "entry_get_text_length(entry)!==%u)throw new Error('entry encoding');\n",
      gtk_entry_buffer_get_bytes(b), gtk_entry_get_text_length(entry));
  gtk_entry_set_max_length(entry, 4);
  gtk_entry_buffer_insert_text(b, 1, "xyz", -1);
  printf("m.gtk_entry_set_max_length(entry,4);m.gtk_entry_buffer_insert_text(b,1,'xyz',"
         "-1);if(m.gtk_entry_get_text(other)!=='%s'||m.gtk_entry_get_max_length(other)!"
         "==%d)throw new Error('shared buffer');\n",
         gtk_entry_get_text(entry), gtk_entry_get_max_length(entry));
  gtk_editable_select_region(GTK_EDITABLE(entry), 1, 3);
  gtk_editable_delete_selection(GTK_EDITABLE(entry));
  gint pos = 1;
  gtk_editable_insert_text(GTK_EDITABLE(entry), "😀z", 4, &pos);
  printf("m.gtk_editable_select_region(entry,1,3);m.gtk_editable_delete_selection("
         "entry);if(m.gtk_editable_insert_text(entry,'😀z',4,1)!==%d||m.gtk_entry_get_"
         "text(other)!=='%s')throw new Error('editable bytes');}\n",
         pos, gtk_entry_get_text(entry));
  g_object_unref(entry);
  g_object_unref(b);
  GtkTextBuffer *text = gtk_text_buffer_new(NULL);
  gtk_text_buffer_set_text(text, "A😀\r\nB", -1);
  GtkTextIter it;
  gtk_text_buffer_get_iter_at_offset(text, &it, 1);
  printf("{const "
         "t=m.gtk_text_buffer_new(null);m.gtk_text_buffer_set_text(t,'A😀\\r\\nB',-1);"
         "const "
         "it=m.gtk_text_buffer_get_iter_at_offset(t,1);if(m.gtk_text_iter_get_char(it)!"
         "==%u||m.gtk_text_buffer_get_line_count(t)!==%d||m.gtk_text_buffer_get_char_"
         "count(t)!==%d)throw new Error('text iter');\n",
         gtk_text_iter_get_char(&it), gtk_text_buffer_get_line_count(text),
         gtk_text_buffer_get_char_count(text));
  gtk_text_buffer_insert(text, &it, "abc", 2);
  GtkTextIter start;
  gtk_text_buffer_get_start_iter(text, &start);
  char *prefix = gtk_text_iter_get_text(&start, &it);
  printf("m.gtk_text_buffer_insert(t,it,'abc',2);if(m.gtk_text_iter_get_text(m.gtk_"
         "text_buffer_get_start_iter(t),it)!=='%s')throw new Error('insert');}\n",
         prefix);
  g_free(prefix);
  g_object_unref(text);
  GtkComboBoxText *c = GTK_COMBO_BOX_TEXT(g_object_ref_sink(gtk_combo_box_text_new()));
  gtk_combo_box_text_append(c, "id", "Files");
  gtk_combo_box_set_active_id(GTK_COMBO_BOX(c), "id");
  gtk_combo_box_text_prepend_text(c, "Home");
  char *active = gtk_combo_box_text_get_active_text(c);
  printf("{const "
         "c=m.gtk_combo_box_text_new();m.gtk_combo_box_text_append(c,'id','Files');if(!"
         "m.gtk_combo_box_set_active_id(c,'id'))throw new Error('active "
         "id');m.gtk_combo_box_text_prepend_text(c,'Home');if(m.gtk_combo_box_text_get_"
         "active_text(c)!=='%s'||m.gtk_combo_box_get_active(c)!==%d)throw new "
         "Error('combo model');\n",
         active, gtk_combo_box_get_active(GTK_COMBO_BOX(c)));
  g_free(active);
  gtk_combo_box_text_remove(c, 1);
  printf("m.gtk_combo_box_text_remove(c,1);if(m.gtk_combo_box_get_active(c)!==%d)throw "
         "new Error('combo remove');}\n",
         gtk_combo_box_get_active(GTK_COMBO_BOX(c)));
  g_object_unref(c);
  GtkSpinButton *spin =
      GTK_SPIN_BUTTON(g_object_ref_sink(gtk_spin_button_new_with_range(-2, 5, 0.5)));
  gtk_spin_button_set_value(spin, 9);
  gtk_spin_button_set_wrap(spin, TRUE);
  gtk_spin_button_spin(spin, GTK_SPIN_STEP_FORWARD, 0);
  printf("{const "
         "s=m.gtk_spin_button_new_with_range(-2,5,0.5);m.gtk_spin_button_set_value(s,9)"
         ";m.gtk_spin_button_set_wrap(s,true);m.gtk_spin_button_spin(s,0,0);if(m.gtk_"
         "spin_button_get_value(s)!==%g||m.gtk_spin_button_get_digits(s)!==%u)throw "
         "new Error('spin wrap');}\n",
         gtk_spin_button_get_value(spin), gtk_spin_button_get_digits(spin));
  g_object_unref(spin);
  puts("{const "
       "g=m.gtk_grid_new(),a=m.gtk_label_new('one'),b=m.gtk_label_new('two');m.gtk_"
       "grid_attach(g,a,0,0,2,1);m.gtk_grid_attach_next_to(g,b,a,1,1,1);m.gtk_grid_"
       "insert_column(g,1);if(m.gtk_grid_get_child_at(g,2,0)!==a||m.gtk_grid_get_child_"
       "at(g,3,0)!==b)throw new Error('grid "
       "span');m.gtk_grid_remove_column(g,3);if(m.gtk_widget_get_parent(b)!==null)"
       "throw new Error('grid detach');const "
       "s=m.gtk_widget_get_style_context(a);m.gtk_style_context_add_class(s,'files');m."
       "gtk_style_context_save(s);m.gtk_style_context_remove_class(s,'files');m.gtk_"
       "style_context_restore(s);if(!m.gtk_style_context_has_class(s,'files'))throw "
       "new Error('style restore');}");
}
#endif
