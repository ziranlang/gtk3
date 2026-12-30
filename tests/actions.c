#include <gtk/gtk.h>

static char *translate(const char *s, gpointer data) {
  return !strcmp(s, "Open") ? data : (char *)s;
}

static void called(GtkAction *a, gpointer data) {
  g_print("call %s %s\n", gtk_action_get_name(a), (char *)data);
}

static void changed(GtkRadioAction *a, GtkRadioAction *current, gpointer data) {
  g_print("radio %d %s %s\n", gtk_radio_action_get_current_value(a),
          gtk_action_get_name(GTK_ACTION(current)), (char *)data);
}

static void detached(GtkWidget *w, GtkMenu *m) {
  g_print("detach %d %d\n", gtk_menu_get_attach_widget(m) == NULL,
          g_list_length(gtk_menu_get_for_attach_widget(w)));
}

static void released(gpointer data) {
  g_print("released %s\n", (char *)data);
}

int main(int argc, char **argv) {
  gtk_init(&argc, &argv);
  GtkActionGroup *g = gtk_action_group_new("main");
  gtk_action_group_set_translate_func(g, translate, "_Open", NULL);
  GtkActionEntry entries[] = {
      {"open", NULL, "Open", "<Control>o", "File", G_CALLBACK(called)}};
  gtk_action_group_add_actions(g, entries, 1, "ok");
  GtkAction *a = gtk_action_group_get_action(g, "open");
  gtk_action_set_accel_group(a, gtk_accel_group_new());
  GtkWidget *p = gtk_action_create_menu_item(a), *t = gtk_action_create_tool_item(a);
  g_print("proxy %s %s %s %d %d %d\n", gtk_action_get_accel_path(a),
          gtk_menu_item_get_label(GTK_MENU_ITEM(p)),
          gtk_tool_button_get_label(GTK_TOOL_BUTTON(t)),
          g_slist_length(gtk_action_get_proxies(a)), gtk_action_create_menu(a) == NULL,
          gtk_action_create_icon(a, GTK_ICON_SIZE_MENU) == NULL);
  gtk_menu_item_activate(GTK_MENU_ITEM(p));
  gtk_action_group_set_sensitive(g, FALSE);
  gtk_action_set_visible(a, FALSE);
  gtk_action_set_short_label(a, "Short");
  gtk_action_set_label(a, "Long");
  g_print("sync %d %d %s %s\n", gtk_widget_get_sensitive(p), gtk_widget_get_visible(p),
          gtk_menu_item_get_label(GTK_MENU_ITEM(p)),
          gtk_tool_button_get_label(GTK_TOOL_BUTTON(t)));
  gtk_activatable_set_use_action_appearance(GTK_ACTIVATABLE(p), FALSE);
  gtk_action_set_label(a, "Next");
  gtk_activatable_set_related_action(GTK_ACTIVATABLE(t), NULL);
  g_print("drop %s %d\n", gtk_menu_item_get_label(GTK_MENU_ITEM(p)),
          g_slist_length(gtk_action_get_proxies(a)));
  gtk_action_group_set_sensitive(g, TRUE);
  GtkToggleActionEntry toggles[] = {
      {"tick", NULL, "Check", NULL, NULL, G_CALLBACK(called), TRUE}};
  gtk_action_group_add_toggle_actions(g, toggles, 1, "toggle");
  GtkAction *tick = gtk_action_group_get_action(g, "tick");
  gtk_action_activate(tick);
  g_print("tick %d\n", gtk_toggle_action_get_active(GTK_TOGGLE_ACTION(tick)));
  GtkRadioActionEntry radios[] = {{"one", NULL, "One", NULL, NULL, 1},
                                  {"two", NULL, "Two", NULL, NULL, 2}};
  gtk_action_group_add_radio_actions(g, radios, 2, 2, G_CALLBACK(changed), "data");
  GtkRadioAction *r = GTK_RADIO_ACTION(gtk_action_group_get_action(g, "one"));
  g_print("initial %d %d\n", gtk_radio_action_get_current_value(r),
          g_slist_length(gtk_radio_action_get_group(r)));
  gtk_radio_action_set_current_value(r, 1);
  GtkWidget *w = gtk_button_new();
  gtk_actionable_set_detailed_action_name(GTK_ACTIONABLE(w), "app.open::file");
  g_print("detail %s %s\n", gtk_actionable_get_action_name(GTK_ACTIONABLE(w)),
          g_variant_get_string(
              gtk_actionable_get_action_target_value(GTK_ACTIONABLE(w)), NULL));
  GtkMenu *m = GTK_MENU(gtk_menu_new());
  gtk_menu_attach_to_widget(m, w, detached);
  gtk_menu_attach(m, gtk_menu_item_new_with_label("First"), 0, 1, 0, 1);
  g_print("menu %d %d %s\n", gtk_menu_get_attach_widget(m) == w,
          g_list_length(gtk_menu_get_for_attach_widget(w)),
          gtk_menu_item_get_label(GTK_MENU_ITEM(gtk_menu_get_active(m))));
  gtk_menu_detach(m);
  GtkWidget *x = gtk_radio_menu_item_new(NULL), *y = gtk_radio_menu_item_new(NULL);
  gtk_radio_menu_item_join_group(GTK_RADIO_MENU_ITEM(y), GTK_RADIO_MENU_ITEM(x));
  gtk_menu_item_activate(GTK_MENU_ITEM(y));
  gtk_menu_item_activate(GTK_MENU_ITEM(y));
  g_print("items %d %d\n", gtk_check_menu_item_get_active(GTK_CHECK_MENU_ITEM(x)),
          gtk_check_menu_item_get_active(GTK_CHECK_MENU_ITEM(y)));
  GtkAccelGroup *keys =
      gtk_accel_group_from_accel_closure(gtk_action_get_accel_closure(a));
  g_print("accel %d\n",
          gtk_accel_group_activate(keys, g_quark_from_string("<Primary>o"), G_OBJECT(w),
                                   GDK_KEY_o, GDK_CONTROL_MASK));
  gtk_widget_destroy(p);
  g_print("destroy %d\n", g_slist_length(gtk_action_get_proxies(a)));
  GMenu *model = g_menu_new();
  g_menu_append(model, "Red", "app.red");
  g_menu_append(model, "Blue", "app.blue");
  GtkWidget *popup = gtk_menu_new_from_model(G_MENU_MODEL(model));
  GList *items = gtk_container_get_children(GTK_CONTAINER(popup));
  g_print("model %d %s %d %d\n", g_list_length(items),
          gtk_menu_item_get_label(items->data),
          gtk_actionable_get_action_name(items->next->data) == NULL,
          gtk_widget_get_sensitive(items->data));
  g_list_free(items);
  GtkWidget *mb = gtk_menu_button_new();
  gtk_menu_button_set_menu_model(GTK_MENU_BUTTON(mb), G_MENU_MODEL(model));
  g_print("popover %d %d\n", gtk_menu_button_get_popover(GTK_MENU_BUTTON(mb)) != NULL,
          gtk_menu_button_get_popup(GTK_MENU_BUTTON(mb)) != NULL);
  gtk_menu_button_set_use_popover(GTK_MENU_BUTTON(mb), FALSE);
  g_print("popup %d %d\n", gtk_menu_button_get_popover(GTK_MENU_BUTTON(mb)) != NULL,
          gtk_menu_button_get_popup(GTK_MENU_BUTTON(mb)) != NULL);
  gtk_menu_popup(GTK_MENU(popup), NULL, NULL, NULL, NULL, 0, GDK_CURRENT_TIME);
  g_print("shown %d\n", gtk_widget_get_visible(popup));
  gtk_menu_popdown(GTK_MENU(popup));
  g_print("hidden %d\n", gtk_widget_get_visible(popup));
  gtk_actionable_set_detailed_action_name(GTK_ACTIONABLE(w), "app.count(42)");
  g_print(
      "number %s %d\n", gtk_actionable_get_action_name(GTK_ACTIONABLE(w)),
      g_variant_get_int32(gtk_actionable_get_action_target_value(GTK_ACTIONABLE(w))));
  GtkActionEntry batch[] = {{"A", NULL, "A", NULL, NULL, G_CALLBACK(called)},
                            {"B", NULL, "B", NULL, NULL, G_CALLBACK(called)}};
  gtk_action_group_add_actions_full(g, batch, 2, "batch", released);
  gtk_action_group_remove_action(g, gtk_action_group_get_action(g, "A"));
  gtk_action_activate(gtk_action_group_get_action(g, "B"));
  gtk_action_group_remove_action(g, gtk_action_group_get_action(g, "B"));
  GtkActionEntry stock[] = {{"save", "gtk-save", NULL, NULL, NULL, NULL}};
  gtk_action_group_add_actions(g, stock, 1, NULL);
  GtkAction *save = gtk_action_group_get_action(g, "save");
  GtkAccelKey key = {0};
  gtk_accel_map_lookup_entry(gtk_action_get_accel_path(save), &key);
  g_print("stock %s %s %u %u %d\n", gtk_action_get_label(save),
          gtk_action_get_short_label(save), key.accel_key, key.accel_mods,
          gtk_action_create_icon(save, GTK_ICON_SIZE_MENU) != NULL);
  return 0;
}
