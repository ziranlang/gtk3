#ifndef GTK3_TEST_ACCESSIBLE_H
#define GTK3_TEST_ACCESSIBLE_H

// All names in this fixture are controlled literals without quotes.
static void check_object(AtkObject *obj, const char *var) {
  const char *name = atk_object_get_name(obj);
  printf("if(m.atk_object_get_role(%s)!==%d||m.atk_object_get_name(%s)!==%s%s%s||m.atk_"
         "object_get_n_accessible_children(%s)!==%d||m.atk_object_get_index_in_parent(%"
         "s)!==%d)throw new Error('accessible %s %d %s %d %d');\n",
         var, atk_object_get_role(obj), var, name ? "'" : "", name ? name : "null",
         name ? "'" : "", var, atk_object_get_n_accessible_children(obj), var,
         atk_object_get_index_in_parent(obj), var, atk_object_get_role(obj),
         name ? name : "null", atk_object_get_n_accessible_children(obj),
         atk_object_get_index_in_parent(obj));
  AtkStateSet *set = atk_object_ref_state_set(obj);
  AtkStateType states[] = {ATK_STATE_SELECTED, ATK_STATE_CHECKED, ATK_STATE_EXPANDED,
                           ATK_STATE_EXPANDABLE, ATK_STATE_DEFUNCT};
  for (unsigned i = 0; i < G_N_ELEMENTS(states); i++) {
    printf("if(m.atk_state_set_contains_state(m.atk_object_ref_state_set(%s),%d)!==%s)"
           "throw new Error('state %s %d');\n",
           var, states[i], boolean(atk_state_set_contains_state(set, states[i])), var,
           states[i]);
  }
  g_object_unref(set);
}

static void check_relation(AtkObject *a, AtkRelationType type, AtkObject *b,
                           const char *source, const char *target) {
  AtkRelationSet *set = atk_object_ref_relation_set(a);
  AtkRelation *rel = atk_relation_set_get_relation_by_type(set, type);
  g_assert(rel && g_ptr_array_index(atk_relation_get_target(rel), 0) == b);
  printf("if(m.atk_relation_get_target(m.atk_relation_set_get_relation_by_type(m.atk_"
         "object_ref_relation_set(%s),%d))[0]!==%s)throw new Error('relation %s');\n",
         source, type, target, source);
  g_object_unref(set);
}

static void check_accessible(void) {
  GtkListStore *s = gtk_list_store_new(1, G_TYPE_STRING);
  GtkTreeIter first;
  gtk_list_store_insert_with_values(s, &first, -1, 0, "A😀B", -1);
  gtk_list_store_insert_with_values(s, NULL, -1, 0, "Bravo", -1);
  GtkWidget *win = gtk_window_new(GTK_WINDOW_TOPLEVEL),
            *box = gtk_box_new(GTK_ORIENTATION_VERTICAL, 0),
            *label = gtk_label_new("Files"), *entry = gtk_entry_new(),
            *toggle = gtk_toggle_button_new_with_label("Show"),
            *iv = gtk_icon_view_new_with_model(GTK_TREE_MODEL(s)),
            *tv = gtk_tree_view_new_with_model(GTK_TREE_MODEL(s));
  gtk_window_set_title(GTK_WINDOW(win), "Browser");
  gtk_container_add(GTK_CONTAINER(win), box);
  gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(toggle), TRUE);
  gtk_label_set_mnemonic_widget(GTK_LABEL(label), entry);
  gtk_icon_view_set_text_column(GTK_ICON_VIEW(iv), 0);
  gtk_icon_view_set_selection_mode(GTK_ICON_VIEW(iv), GTK_SELECTION_MULTIPLE);
  gtk_tree_view_insert_column_with_attributes(
      GTK_TREE_VIEW(tv), -1, "Name", gtk_cell_renderer_text_new(), "text", 0, NULL);
  GtkWidget *widgets[] = {label, entry, toggle, iv, tv};
  const char *vars[] = {"al", "ae", "at", "ai", "av"};
  for (unsigned i = 0; i < G_N_ELEMENTS(widgets); i++) {
    gtk_box_pack_start(GTK_BOX(box), widgets[i], TRUE, TRUE, 0);
  }
  gtk_widget_grab_focus(entry);
  gtk_widget_show_all(win);
  while (gtk_events_pending()) {
    gtk_main_iteration();
  }
  puts("{const "
       "s=m.gtk_list_store_newv(1,['string']),first=m.gtk_list_store_insert_with_"
       "valuesv(s,-1,[0],['A😀B'],1),second=m.gtk_list_store_insert_with_valuesv(s,-1,["
       "0],['Bravo'],1),win=m.gtk_window_new(0),box=m.gtk_box_new(1,0),label=m.gtk_"
       "label_new('Files'),entry=m.gtk_entry_new(),toggle=m.gtk_toggle_button_new_with_"
       "label('Show'),iv=m.gtk_icon_view_new_with_model(s),tv=m.gtk_tree_view_new_with_"
       "model(s);"
       "m.gtk_window_set_title(win,'Browser');m.gtk_container_add(win,box);m.gtk_"
       "toggle_button_set_active(toggle,true);m.gtk_label_set_mnemonic_widget(label,"
       "entry);m.gtk_icon_view_set_text_column(iv,0);m.gtk_icon_view_set_selection_"
       "mode(iv,3);m.gtk_tree_view_append_column(tv,m.gtk_tree_view_column_new_with_"
       "attributes('Name',m.gtk_cell_renderer_text_new(),'text',0));"
       "const ws=[label,entry,toggle,iv,tv];for(let "
       "j=0;j<5;j++)m.gtk_box_pack_start(box,ws[j],true,true,0);m.gtk_widget_show_all("
       "win);const "
       "aw=m.gtk_widget_get_accessible(win),ab=m.atk_object_ref_accessible_child(aw,0)"
       ";");
  check_object(gtk_widget_get_accessible(win), "aw");
  check_object(gtk_widget_get_accessible(box), "ab");
  for (unsigned i = 0; i < G_N_ELEMENTS(widgets); i++) {
    printf("const "
           "%s=m.atk_object_ref_accessible_child(ab,%u);if(%s!==m.gtk_widget_get_"
           "accessible(ws[%u])||m.atk_object_get_parent(%s)!==ab)throw new "
           "Error('parent %s');\n",
           vars[i], i, vars[i], i, vars[i], vars[i]);
    check_object(gtk_widget_get_accessible(widgets[i]), vars[i]);
  }
  AtkObject *al = gtk_widget_get_accessible(label),
            *ae = gtk_widget_get_accessible(entry), *ai = gtk_widget_get_accessible(iv),
            *av = gtk_widget_get_accessible(tv);
  check_relation(al, ATK_RELATION_LABEL_FOR, ae, "al", "ae");
  check_relation(ae, ATK_RELATION_LABELLED_BY, al, "ae", "al");
  AtkObject *icon = atk_object_ref_accessible_child(ai, 0),
            *cell = atk_table_ref_at(ATK_TABLE(av), 0, 0),
            *head = atk_object_ref_accessible_child(av, 0);
  puts("const "
       "icon=m.atk_object_ref_accessible_child(ai,0),cell=m.atk_table_ref_at(av,0,0),"
       "head=m.atk_object_ref_accessible_child(av,0),events={n:0};m.g_signal_connect("
       "ai,'selection-changed',(a:any,d:any)=>{d.n++;},events);");
  printf("if(m.atk_selection_add_selection(ai,0)!==%s||m.atk_selection_add_selection("
         "av,1)!==%s)throw new Error('select');\n",
         boolean(atk_selection_add_selection(ATK_SELECTION(ai), 0)),
         boolean(atk_selection_add_selection(ATK_SELECTION(av), 1)));
  check_object(icon, "icon");
  check_object(head, "head");
  check_object(cell, "cell");
  char *part = atk_text_get_text(ATK_TEXT(icon), 1, 2);
  printf("if(m.atk_text_get_text(icon,1,2)!=='%s'||m.atk_text_get_character_count(icon)"
         "!==%d||m.atk_selection_get_selection_count(av)!==%d||m.atk_selection_ref_"
         "selection(ai,0)!==icon||events.n!==1)throw new Error('text or selection');\n",
         part, atk_text_get_character_count(ATK_TEXT(icon)),
         atk_selection_get_selection_count(ATK_SELECTION(av)));
  g_free(part);
  puts("m.gtk_widget_size_allocate(iv,m.gtk3_rectangle(0,0,260,150));const "
       "ui=m.gtk3_render_widget(iv);if(ui.props.role!=='listbox'||ui.children[0].props["
       "'aria-label']!=='A😀B'||!ui.children[0].props['aria-selected'])throw new "
       "Error('ZX "
       "option');if(m.gtk3_render_widget(entry).props['aria-labelledby']!==m.gtk3_"
       "render_widget(label).props.id)throw new Error('ZX label');");
  puts("m.atk_object_set_name(icon,'Document');m.atk_object_set_description(icon,'"
       "Preview');m.gtk_icon_view_set_cursor(iv,[0],null,false);const "
       "named=m.gtk3_render_widget(iv),option=named.children[0].props;if(option['aria-"
       "label']!=='Document'||option['aria-description']!=='Preview'||!option.id||"
       "option.id!==ui.children[0].props.id||"
       "named.props['aria-activedescendant']!==option.id)throw new Error('ZX focus');");
  gtk_list_store_set(s, &first, 0, "Rename", -1);
  puts("m.gtk_list_store_set_value(s,first,0,'Rename');");
  check_object(cell, "cell");
  puts("m.gtk_list_store_swap(s,first,second);if(m.atk_object_ref_accessible_child(ai,"
       "1)!==icon||m.atk_table_ref_at(av,1,0)!==cell||m.atk_text_get_text(icon,0,-1)!=="
       "'Rename')throw new Error('row identity');m.gtk_list_store_remove(s,first);");
  gtk_list_store_remove(s, &first);
  AtkStateSet *dead = atk_object_ref_state_set(icon),
              *gone = atk_object_ref_state_set(cell);
  printf("if(events.n!==2||m.atk_state_set_contains_state(m.atk_object_ref_state_set("
         "icon),5)!==%s||m.atk_state_set_contains_state(m.atk_object_ref_state_set("
         "cell),5)!==%s)throw new Error('deleted');\n",
         boolean(atk_state_set_contains_state(dead, ATK_STATE_DEFUNCT)),
         boolean(atk_state_set_contains_state(gone, ATK_STATE_DEFUNCT)));
  g_object_unref(dead);
  g_object_unref(gone);
  g_object_unref(icon);
  g_object_unref(head);
  g_object_unref(cell);
  GtkTreeStore *ts = gtk_tree_store_new(1, G_TYPE_STRING);
  gtk_tree_store_insert_with_values(ts, &first, NULL, -1, 0, "Parent", -1);
  gtk_tree_store_insert_with_values(ts, NULL, &first, -1, 0, "Child", -1);
  gtk_tree_view_set_model(GTK_TREE_VIEW(tv), GTK_TREE_MODEL(ts));
  gtk_tree_view_expand_all(GTK_TREE_VIEW(tv));
  AtkObject *p = atk_table_ref_at(ATK_TABLE(av), 0, 0),
            *kid = atk_table_ref_at(ATK_TABLE(av), 1, 0);
  puts("const "
       "ts=m.gtk_tree_store_newv(1,['string']),it=m.gtk_tree_store_insert_with_valuesv("
       "ts,null,-1,[0],['Parent'],1);m.gtk_tree_store_insert_with_valuesv(ts,it,-1,[0],"
       "['Child'],1);m.gtk_tree_view_set_model(tv,ts);m.gtk_tree_view_expand_all(tv);"
       "const ap=m.atk_table_ref_at(av,0,0),kid=m.atk_table_ref_at(av,1,0);");
  check_object(p, "ap");
  check_object(kid, "kid");
  check_relation(p, ATK_RELATION_NODE_PARENT_OF, kid, "ap", "kid");
  check_relation(kid, ATK_RELATION_NODE_CHILD_OF, p, "kid", "ap");
  puts("}");
  g_object_unref(p);
  g_object_unref(kid);
  gtk_widget_destroy(win);
  g_object_unref(s);
  g_object_unref(ts);
}
#endif
