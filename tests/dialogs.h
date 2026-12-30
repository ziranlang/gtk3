G_GNUC_BEGIN_IGNORE_DEPRECATIONS
static void check_dialogs(void) {
  GtkWidget *w = gtk_dialog_new_with_buttons("Choose", NULL, GTK_DIALOG_MODAL, "Cancel",
                                             GTK_RESPONSE_CANCEL, "Apply",
                                             GTK_RESPONSE_APPLY, NULL);
  GtkDialog *dialog = GTK_DIALOG(w);
  GtkWidget *apply = gtk_dialog_get_widget_for_response(dialog, GTK_RESPONSE_APPLY);
  gtk_dialog_set_response_sensitive(dialog, GTK_RESPONSE_APPLY, FALSE);
  printf(
      "{const "
      "d=m.gtk_dialog_new_with_buttons('Choose',null,1,['Cancel',-6,'Apply',-10]),b=m."
      "gtk_dialog_get_widget_for_response(d,-10);m.gtk_dialog_set_response_sensitive(d,"
      "-10,false);if(m.gtk_dialog_get_response_for_widget(d,b)!==%d||m.gtk_widget_get_"
      "sensitive(b)!==%s||m.gtk_window_get_modal(d)!==%s)throw new Error('dialog');let "
      "answer=0;m.g_signal_connect(d,'response',(d:any,id:number)=>{answer=id;},null);"
      "m.gtk_"
      "dialog_set_response_sensitive(d,-10,true);m.gtk_button_clicked(b);if(answer!==-"
      "10)throw new Error('response');m.gtk_widget_destroy(d);}\n",
      gtk_dialog_get_response_for_widget(dialog, apply),
      boolean(gtk_widget_get_sensitive(apply)),
      boolean(gtk_window_get_modal(GTK_WINDOW(w))));
  gtk_widget_destroy(w);
  GtkCalendar *c = GTK_CALENDAR(g_object_ref_sink(gtk_calendar_new()));
  gtk_calendar_select_month(c, 1, 2024);
  gtk_calendar_select_day(c, 29);
  gtk_calendar_mark_day(c, 12);
  guint y, m, d;
  gtk_calendar_get_date(c, &y, &m, &d);
  printf("{const "
         "c=m.gtk_calendar_new();m.gtk_calendar_select_month(c,1,2024);m.gtk_calendar_"
         "select_day(c,29);m.gtk_calendar_mark_day(c,12);const "
         "a=m.gtk_calendar_get_date(c);if(a.year!==%u||a.month!==%u||a.day!==%u||m.gtk_"
         "calendar_get_day_is_marked(c,12)!==%s)throw new Error('date');}\n",
         y, m, d, boolean(gtk_calendar_get_day_is_marked(c, 12)));
  g_object_unref(c);
  GtkTable *t = GTK_TABLE(g_object_ref_sink(gtk_table_new(1, 1, FALSE)));
  gtk_table_attach_defaults(t, gtk_label_new("a"), 0, 3, 0, 2);
  gtk_table_set_row_spacings(t, 7);
  gtk_table_set_row_spacing(t, 0, 4);
  guint rows, cols;
  gtk_table_get_size(t, &rows, &cols);
  printf("{const "
         "t=m.gtk_table_new(1,1,false);m.gtk_table_attach_defaults(t,m.gtk_label_new('"
         "a'),0,3,0,2);m.gtk_table_set_row_spacings(t,7);m.gtk_table_set_row_spacing(t,"
         "0,4);const "
         "a=m.gtk_table_get_size(t);if(a.rows!==%u||a.columns!==%u||m.gtk_table_get_"
         "row_spacing(t,0)!==%u||m.gtk_table_get_default_row_spacing(t)!==%u)throw new "
         "Error('table');}\n",
         rows, cols, gtk_table_get_row_spacing(t, 0),
         gtk_table_get_default_row_spacing(t));
  g_object_unref(t);
  GtkLabel *l = GTK_LABEL(g_object_ref_sink(gtk_label_new("")));
  gtk_label_set_markup_with_mnemonic(l, "<b>_Open</b>");
  printf("{const "
         "l=m.gtk_label_new('');m.gtk_label_set_markup_with_mnemonic(l,'<b>_Open</"
         "b>');if(m.gtk_label_get_text(l)!=='%s'||m.gtk_label_get_mnemonic_keyval(l)!=="
         "%u)throw new Error('mnemonic');}\n",
         gtk_label_get_text(l), gtk_label_get_mnemonic_keyval(l));
  g_object_unref(l);
}

G_GNUC_END_IGNORE_DEPRECATIONS
