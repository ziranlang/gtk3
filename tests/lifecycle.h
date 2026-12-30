G_GNUC_BEGIN_IGNORE_DEPRECATIONS
static void check_lifecycle(void) {
  GtkWidget *w = gtk_window_new(GTK_WINDOW_TOPLEVEL),
            *b = gtk_button_new_with_label("Launch");
  gtk_container_add(GTK_CONTAINER(w), b);
  puts("{const "
       "w=m.gtk_window_new(0),b=m.gtk_button_new_with_label('Launch');m.gtk_container_"
       "add(w,b);");
  for (int i = 0; i < 3; i++) {
    if (i == 1) {
      gtk_widget_show_all(w);
      puts("m.gtk_widget_show_all(w);");
    }
    if (i == 2) {
      gtk_widget_hide(w);
      puts("m.gtk_widget_hide(w);");
    }
    printf("if(m.gtk_widget_get_realized(b)!==%s||m.gtk_widget_get_mapped(b)!==%s||m."
           "gtk_widget_is_drawable(b)!==%s)throw new Error('mapping %d');\n",
           boolean(gtk_widget_get_realized(b)), boolean(gtk_widget_get_mapped(b)),
           boolean(gtk_widget_is_drawable(b)), i);
  }
  gtk_widget_set_sensitive(b, FALSE);
  gtk_widget_set_state_flags(b, GTK_STATE_FLAG_SELECTED, FALSE);
  printf("m.gtk_widget_set_sensitive(b,false);m.gtk_widget_set_state_flags(b,4,false);"
         "if((m.gtk_widget_get_state_flags(b)&12)!==%d||m.gtk_widget_get_state(b)!==%d)"
         "throw new Error('flags');\n",
         gtk_widget_get_state_flags(b) & 12, gtk_widget_get_state(b));
  gtk_widget_destroy(w);
  puts("let "
       "destroyed=0;m.g_signal_connect(b,'destroy',()=>{destroyed++;},null);m.gtk_"
       "widget_destroy(w);m.gtk_widget_destroy(w);if(destroyed!==1||m.gtk_window_list_"
       "toplevels().indexOf(w)>=0)throw new Error('destroy');}");
}

G_GNUC_END_IGNORE_DEPRECATIONS
static void check_paths(void) {
  GtkWidgetPath *p = gtk_widget_path_new();
  gtk_widget_path_append_type(p, GTK_TYPE_WINDOW);
  gtk_widget_path_append_type(p, GTK_TYPE_BUTTON);
  gtk_widget_path_iter_set_name(p, -1, "apply");
  gtk_widget_path_iter_add_class(p, -1, "primary");
  GtkWidgetPath *copy = gtk_widget_path_copy(p);
  gtk_widget_path_iter_clear_classes(p, -1);
  char *str = gtk_widget_path_to_string(copy);
  printf(
      "{const "
      "p=m.gtk_widget_path_new();m.gtk_widget_path_append_type(p,'GtkWindow');m.gtk_"
      "widget_path_append_type(p,'GtkButton');m.gtk_widget_path_iter_set_name(p,-1,'"
      "apply');m.gtk_widget_path_iter_add_class(p,-1,'primary');const "
      "copy=m.gtk_widget_path_copy(p);m.gtk_widget_path_iter_clear_classes(p,-1);if(m."
      "gtk_widget_path_to_string(copy)!=='%s'||m.gtk_widget_path_iter_has_class(p,-1,'"
      "primary')!==%s)throw new Error('path '+m.gtk_widget_path_to_string(copy));}\n",
      str, boolean(gtk_widget_path_iter_has_class(p, -1, "primary")));
  g_free(str);
  gtk_widget_path_unref(copy);
  gtk_widget_path_unref(p);
}
