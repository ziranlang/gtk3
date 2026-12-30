#ifndef GTK3_TEST_LAYOUT_H
#define GTK3_TEST_LAYOUT_H

static void compare_bounds(GtkWidget *widget, const char *id) {
  GtkAllocation a;
  gtk_widget_get_allocation(widget, &a);
  printf("h=m.gtk_widget_get_allocation(%s);if(h.x!==%d||h.y!==%d||h.width!==%d||h."
         "height!==%d)throw new Error('%s expected %d,%d %dx%d got '+h.x+','+h.y+' "
         "'+h.width+'x'+h.height);\n",
         id, a.x, a.y, a.width, a.height, id, a.x, a.y, a.width, a.height);
}

static void check_layout(void) {
  GtkWidget *panel = g_object_ref_sink(gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 5)),
            *a = gtk_drawing_area_new(), *b = gtk_drawing_area_new(),
            *c = gtk_drawing_area_new();
  gtk_container_set_border_width(GTK_CONTAINER(panel), 3);
  gtk_widget_set_size_request(a, 30, 20);
  gtk_widget_set_size_request(b, 50, 23);
  gtk_widget_set_size_request(c, 27, 19);
  gtk_box_pack_start(GTK_BOX(panel), a, TRUE, TRUE, 2);
  gtk_box_pack_end(GTK_BOX(panel), b, FALSE, TRUE, 0);
  gtk_box_pack_start(GTK_BOX(panel), c, TRUE, FALSE, 1);
  gtk_widget_set_margin_start(a, 4);
  gtk_widget_set_margin_bottom(b, 6);
  gtk_widget_set_valign(c, GTK_ALIGN_CENTER);
  gtk_widget_show_all(panel);
  puts("{const "
       "bx=m.gtk_box_new(0,5),wa=m.gtk_drawing_area_new(),wb=m.gtk_drawing_area_new(),"
       "wc=m.gtk_drawing_area_new();m.gtk_container_set_border_width(bx,3);m.gtk_"
       "widget_set_size_request(wa,30,20);m.gtk_widget_set_size_request(wb,50,23);m."
       "gtk_widget_set_size_request(wc,27,19);m.gtk_box_pack_start(bx,wa,true,true,2);"
       "m.gtk_box_pack_end(bx,wb,false,true,0);m.gtk_box_pack_start(bx,wc,true,false,1)"
       ";m.gtk_widget_set_margin_start(wa,4);m.gtk_widget_set_margin_bottom(wb,6);m."
       "gtk_widget_set_valign(wc,3);m.gtk_widget_show_all(bx);");
  for (int k = 0; k < 4; k++) {
    gtk_orientable_set_orientation(GTK_ORIENTABLE(panel), k % 2);
    gtk_box_set_homogeneous(GTK_BOX(panel), k >= 2);
    GtkRequisition min, nat;
    gtk_widget_get_preferred_size(panel, &min, &nat);
    printf(
        "m.gtk_orientable_set_orientation(bx,%d);m.gtk_box_set_homogeneous(bx,%s);h=m."
        "gtk_widget_get_preferred_size(bx);if(h.minimum.width!==%d||h.minimum.height!=="
        "%d||h.natural.width!==%d||h.natural.height!==%d)throw new Error('preferred %d "
        "expected %d,%d got '+h.minimum.width+','+h.minimum.height);\n",
        k % 2, boolean(k >= 2), min.width, min.height, nat.width, nat.height, k,
        min.width, min.height);
    GtkAllocation area = {10, 15, 251, 173};
    gtk_widget_size_allocate(panel, &area);
    puts("m.gtk_widget_size_allocate(bx,m.gtk3_rectangle(10,15,251,173));");
    compare_bounds(panel, "bx");
    compare_bounds(a, "wa");
    compare_bounds(b, "wb");
    compare_bounds(c, "wc");
  }
  puts("const "
       "btn=m.gtk_toggle_button_new_with_label('Open');m.gtk_widget_show(btn);m.gtk_"
       "widget_size_allocate(btn,m.gtk3_rectangle(0,0,100,40));const "
       "node=m.gtk3_render_widget(btn);if(node.tag!=='button'||node.children[0]!=='"
       "Open')throw new Error('button "
       "node');node.props.onClick();if(!m.gtk_toggle_button_get_active(btn))throw new "
       "Error('button "
       "click');m.gtk_widget_set_sensitive(btn,false);node.props.onClick();if(!m.gtk_"
       "toggle_button_get_active(btn))throw new Error('disabled click');}");
  g_object_unref(panel);
}
#endif
