#ifndef GTK3_TEST_NAVIGATION_H
#define GTK3_TEST_NAVIGATION_H

static void navigation_check(void) {
  const char *auth = g_getenv("XAUTHORITY");
  if (!auth || !strstr(auth, "/xvfb-run.")) {
    g_error("Private Xvfb required");
  }

  GtkWidget *win = gtk_window_new(GTK_WINDOW_TOPLEVEL),
            *pane = gtk_scrolled_window_new(NULL, NULL);
  GtkListStore *store = gtk_list_store_new(2, G_TYPE_STRING, GDK_TYPE_PIXBUF);
  GdkPixbuf *pix = gdk_pixbuf_new(GDK_COLORSPACE_RGB, TRUE, 8, 24, 24);
  gdk_pixbuf_fill(pix, 0xff0000ff);
  for (int i = 0; i < 12; i++) {
    gtk_list_store_insert_with_values(store, NULL, -1, 0, "file", 1, pix, -1);
  }
  GtkIconView *v = GTK_ICON_VIEW(gtk_icon_view_new_with_model(GTK_TREE_MODEL(store)));
  gtk_icon_view_set_columns(v, 2);
  gtk_icon_view_set_pixbuf_column(v, 1);
  gtk_icon_view_set_text_column(v, 0);
  gtk_icon_view_set_selection_mode(v, GTK_SELECTION_MULTIPLE);
  gtk_window_set_default_size(GTK_WINDOW(win), 242, 120);
  gtk_container_add(GTK_CONTAINER(win), pane);
  gtk_container_add(GTK_CONTAINER(pane), GTK_WIDGET(v));
  gtk_widget_show_all(win);
  gtk_widget_grab_focus(GTK_WIDGET(v));
  gdk_window_focus(gtk_widget_get_window(win), GDK_CURRENT_TIME);
  gdk_display_sync(gdk_display_get_default());
  while (gtk_events_pending()) {
    gtk_main_iteration();
  }
  int w = gtk_widget_get_allocated_width(GTK_WIDGET(v)),
      h = gtk_widget_get_allocated_height(GTK_WIDGET(v));
  printf("{const files=m.gtk_list_store_newv(2,['string','pixbuf']);for(let "
         "j=0;j<12;j++)m.gtk_list_store_insert_with_valuesv(files,-1,[0,1],['file',{"
         "width:24,height:24}],2);const "
         "grid=m.gtk_icon_view_new_with_model(files);m.gtk_icon_view_set_columns(grid,"
         "2);m.gtk_icon_view_set_pixbuf_column(grid,1);m.gtk_icon_view_set_text_column("
         "grid,0);m.gtk_icon_view_set_selection_mode(grid,3);m.gtk_widget_show(grid);m."
         "gtk_widget_size_allocate(grid,m.gtk3_rectangle(0,0,%d,%d));const "
         "ui=m.gtk3_render_widget(grid);\n",
         w, h);
  // Deliver GTK pointer events in the icon bin window, including reverse motion.
  GList *windows = gdk_window_get_children(gtk_widget_get_window(GTK_WIDGET(v)));
  g_assert(windows);
  GdkDevice *mouse =
      gdk_seat_get_pointer(gdk_display_get_default_seat(gdk_display_get_default()));
  int left, top;
  gdk_window_get_origin(windows->data, &left, &top);
  for (int k = 0; k < 4; k++) {
    GdkEvent *event = gdk_event_new(k == 0   ? GDK_BUTTON_PRESS
                                    : k == 3 ? GDK_BUTTON_RELEASE
                                             : GDK_MOTION_NOTIFY);
    event->any.window = g_object_ref(windows->data);
    gdk_event_set_device(event, mouse);
    if (k == 0 || k == 3) {
      event->button.x = k == 0 ? 4 : 80;
      event->button.y = k == 0 ? 4 : 48;
      event->button.button = 1;
    } else {
      event->motion.x = k == 1 ? 190 : 80;
      event->motion.y = 48;
      event->motion.state = GDK_BUTTON1_MASK;
    }
    // GtkIconView queries the seat during a rubberband update. Move only the Xvfb
    // pointer.
    gdk_device_warp(mouse, gtk_widget_get_screen(GTK_WIDGET(v)),
                    left + (k == 0   ? 4
                            : k == 1 ? 190
                                     : 80),
                    top + (k == 0 ? 4 : 48));
    gdk_display_sync(gdk_display_get_default());
    gtk_widget_event(GTK_WIDGET(v), event);
    gdk_event_free(event);
    printf("ui.props.onPointer%s({clientX:%d,clientY:%d,button:0});\n",
           k == 0   ? "Down"
           : k == 3 ? "Up"
                    : "Move",
           k == 0   ? 4
           : k == 1 ? 190
                    : 80,
           k == 0 ? 4 : 48);
    for (int j = 0; j < 4; j++) {
      GtkTreePath *path = gtk_tree_path_new_from_indices(j, -1);
      gboolean selected = gtk_icon_view_path_is_selected(v, path);
      g_assert(selected == (k > 0 && (j == 0 || (k == 1 && j == 1))));
      printf("if(m.gtk_icon_view_path_is_selected(grid,[%d])!==%s)throw new "
             "Error('drag step %d item %d');\n",
             j, boolean(selected), k, j);
      gtk_tree_path_free(path);
    }
  }
  g_list_free(windows);
  GtkTreePath *p = gtk_tree_path_new_from_indices(0, -1);
  gtk_icon_view_set_cursor(v, p, NULL, FALSE);
  gtk_icon_view_select_path(v, p);
  gtk_tree_path_free(p);
  puts("m.gtk_icon_view_set_cursor(grid,[0],null,false);m.gtk_icon_view_select_path("
       "grid,[0]);");
  guint keys[] = {GDK_KEY_Down, GDK_KEY_Right, GDK_KEY_Home, GDK_KEY_End};
  const char *names[] = {"ArrowDown", "ArrowRight", "Home", "End"};
  for (int k = 0; k < 4; k++) {
    g_assert(gtk_bindings_activate(G_OBJECT(v), keys[k], 0));
    gtk_icon_view_get_cursor(v, &p, NULL);
    printf("ui.props.onKeyDown({key:'%s',shiftKey:%s});if(m.gtk_icon_view_get_cursor("
           "grid).path[0]!==%d)throw new Error('cursor %s');\n",
           names[k], boolean(FALSE), gtk_tree_path_get_indices(p)[0], names[k]);
    gtk_tree_path_free(p);
    for (int j = 0; j < 12; j++) {
      p = gtk_tree_path_new_from_indices(j, -1);
      printf("if(m.gtk_icon_view_path_is_selected(grid,[%d])!==%s)throw new Error('key "
             "%s item %d');\n",
             j, boolean(gtk_icon_view_path_is_selected(v, p)), names[k], j);
      gtk_tree_path_free(p);
    }
  }
  for (int k = 0; k < 3; k++) {
    p = gtk_tree_path_new_from_indices(6, -1);
    gtk_icon_view_scroll_to_path(v, p, TRUE, k * .5, 0);
    int bx, by;
    gtk_icon_view_convert_widget_to_bin_window_coords(v, 0, 0, &bx, &by);
    GdkRectangle r;
    gtk_icon_view_get_cell_rect(v, p, NULL, &r);
    GtkTreePath *first = NULL, *last = NULL;
    g_assert(gtk_icon_view_get_visible_range(v, &first, &last));
    printf("m.gtk_icon_view_scroll_to_path(grid,[6],true,%s,0);m.gtk3_render_widget("
           "grid);h=m.gtk_icon_view_convert_widget_to_bin_window_coords(grid,0,0);if(h."
           "x!==%d||h.y!==%d)throw new Error('scroll "
           "'+h.y);h=m.gtk_icon_view_get_cell_rect(grid,[6],null);if(h.y!==%d||h."
           "height!==%d)throw new Error('item "
           "rect');h=m.gtk_icon_view_get_visible_range(grid);if(h.start[0]!==%d||h.end["
           "0]!==%d)throw new Error('range');\n",
           k == 0   ? "0"
           : k == 1 ? "0.5"
                    : "1",
           bx, by, r.y, r.height, gtk_tree_path_get_indices(first)[0],
           gtk_tree_path_get_indices(last)[0]);
    gtk_tree_path_free(first);
    gtk_tree_path_free(last);
    gtk_tree_path_free(p);
  }
  puts("}");
  gtk_widget_destroy(win);
  g_object_unref(store);
  g_object_unref(pix);
}
#endif
