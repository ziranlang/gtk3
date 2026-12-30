#ifndef GTK3_TEST_PAINT_H
#define GTK3_TEST_PAINT_H

static void check_paint(void) {
  puts("{const files=m.gtk_list_store_newv(2,['string','pixbuf']);const "
       "file1=m.gtk_list_store_insert_with_valuesv(files,-1,[0,1],['one',{width:24,"
       "height:24}],2),file2=m.gtk_list_store_insert_with_valuesv(files,-1,[0,1],['two'"
       ",{width:24,height:24}],2);const "
       "iconsAuto=m.gtk_icon_view_new_with_model(files),treeAuto=m.gtk_tree_view_new_"
       "with_model(files);m.gtk_icon_view_set_pixbuf_column(iconsAuto,1);m.gtk_icon_"
       "view_set_text_column(iconsAuto,0);m.gtk_icon_view_set_columns(iconsAuto,2);m."
       "gtk_icon_view_set_spacing(iconsAuto,5);const "
       "renderers=m.gtk_cell_layout_get_cells(iconsAuto);const "
       "nameCol=m.gtk_tree_view_column_new_with_attributes('Name',m.gtk_cell_renderer_"
       "text_new(),'text',0),otherCol=m.gtk_tree_view_column_new_with_attributes('Name'"
       ",m.gtk_cell_renderer_text_new(),'text',0);m.gtk_tree_view_append_column("
       "treeAuto,nameCol);m.gtk_tree_view_append_column(treeAuto,otherCol);m.gtk_tree_"
       "view_column_set_fixed_width(nameCol,53);m.gtk_widget_show(iconsAuto);m.gtk_"
       "widget_show(treeAuto);");
  printf("m.gtk_widget_size_allocate(iconsAuto,m.gtk3_rectangle(0,0,%d,100));m.gtk_"
         "widget_size_allocate(treeAuto,m.gtk3_rectangle(0,0,%d,100));\n",
         gtk_widget_get_allocated_width(GTK_WIDGET(icons)),
         gtk_widget_get_allocated_width(GTK_WIDGET(tree)));
  puts("const painted=m.gtk3_render_widget(iconsAuto);const "
       "logPaint={names:''};m.gtk_tree_view_column_set_cell_data_func(nameCol,m.gtk_"
       "cell_layout_get_cells(nameCol)[0],(col:any,cell:any,model:any,it:any,d:any)=>{"
       "d.names+=m.gtk_tree_model_get_value(model,it,0);},logPaint);const "
       "paintedTree=m.gtk3_render_widget(treeAuto);if(logPaint.names!=='onetwo')throw "
       "new Error('render callback '+logPaint.names);");
  for (int i = 0; i < 2; i++) {
    for (int j = 0; j < 2; j++) {
      GdkRectangle a;
      gtk_icon_view_get_cell_rect(icons, paths[i], g_list_nth_data(cells, j), &a);
      printf("h=m.gtk_icon_view_get_cell_rect(iconsAuto,[%d],renderers[%d]);if(!h||h.x!"
             "==%d||h.y!==%d||h.width!==%d||h.height!==%d)throw new Error('icon "
             "geometry '+JSON.stringify(h));\n",
             i, j, a.x, a.y, a.width, a.height);
      printf("h=m.gtk_icon_view_get_item_at_pos(iconsAuto,%d,%d);if(!h||h.path[0]!==%d|"
             "|h.cell!==renderers[%d])throw new Error('icon renderer identity');\n",
             a.x + 1, a.y + 1, i, j);
      gtk_tree_view_get_background_area(tree, paths[i], columns[j], &a);
      printf("h=m.gtk_tree_view_get_background_area(treeAuto,[%d],%s);if(!h||h.x!==%d||"
             "h.y!==%d||h.width!==%d||h.height!==%d)throw new Error('column geometry "
             "'+JSON.stringify(h));\n",
             i, j ? "otherCol" : "nameCol", a.x, a.y, a.width, a.height);
    }
  }
  puts("m.gtk_widget_size_allocate(treeAuto,m.gtk3_rectangle(0,0,242,50));"
       "m.gtk3_set_scroll_offsets(treeAuto,0,25,25);logPaint.names='';"
       "m.gtk3_render_widget(treeAuto);const "
       "range=m.gtk_tree_view_get_visible_range(treeAuto);"
       "if(!range||range.start[0]!==1||range.end[0]!==1||logPaint.names!=='two')"
       "throw new Error('scrolled visible rows');");
  puts("if(m.gtk_icon_view_get_item_at_pos(iconsAuto,115,20)!==null)throw new "
       "Error('icon gap');const "
       "act={path:''};m.gtk_icon_view_set_activate_on_single_click(iconsAuto,true);m.g_"
       "signal_connect(iconsAuto,'item-activated',(source:any,path:any,d:any)=>{d.path="
       "m.gtk_tree_path_to_string(path);},act);painted.children[3].props.onClick({});"
       "if(act.path!=='1'||!m.gtk_icon_view_path_is_selected(iconsAuto,[1]))throw new "
       "Error('icon "
       "activation');paintedTree.children[1].props.onClick({});if(!m.gtk_tree_"
       "selection_path_is_selected(m.gtk_tree_view_get_selection(treeAuto),[0]))throw "
       "new Error('tree selection');m.gtk_list_store_swap(files,file1,file2);const "
       "repainted=m.gtk3_render_widget(iconsAuto);if(repainted.children[1].children[0]!"
       "=='two'||!m.gtk_icon_view_path_is_selected(iconsAuto,[0]))throw new "
       "Error('reorder');m.gtk_list_store_remove(files,file2);painted.children[3]."
       "props.onClick({});if(m.gtk_icon_view_get_selected_items(iconsAuto).length!==0)"
       "throw new Error('stale click');}");
}
#endif
