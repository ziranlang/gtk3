#include <gtk/gtk.h>
#include "builder-fixture.h"

static void dump(GtkUIManager *u) {
  char *s = gtk_ui_manager_get_ui(u);
  puts(s);
  g_free(s);
}

static void picked(GtkButton *button, gpointer data) {
  printf("%s %s\n", gtk_buildable_get_name(GTK_BUILDABLE(button)), (char *)data);
}

int main(int argc, char **argv) {
  gtk_init(&argc, &argv);
  GtkBuilder *b = gtk_builder_new();
  const char *xml =
      "<interface><requires lib='gtk+' version='3.20'/><object class='GtkBox' "
      "id='root'><property name='orientation'>vertical</property><property "
      "name='spacing'>7</property><child><object class='GtkLabel' id='title'><property "
      "name='label'>Hé &amp; &#x41;</property><property "
      "name='visible'>yes</property></object><packing><property "
      "name='padding'>5</property></packing></child></object></interface>";
  printf("%u\n", gtk_builder_add_from_string(b, xml, -1, NULL));
  GtkWidget *root = GTK_WIDGET(gtk_builder_get_object(b, "root")),
            *title = GTK_WIDGET(gtk_builder_get_object(b, "title"));
  guint pad;
  gtk_box_query_child_packing(GTK_BOX(root), title, NULL, NULL, &pad, NULL);
  printf("%d %d %d %s %s %d %u\n", g_slist_length(gtk_builder_get_objects(b)),
         gtk_orientable_get_orientation(GTK_ORIENTABLE(root)),
         gtk_box_get_spacing(GTK_BOX(root)),
         gtk_buildable_get_name(GTK_BUILDABLE(title)),
         gtk_label_get_text(GTK_LABEL(title)), gtk_widget_get_visible(title), pad);
  GtkUIManager *u = gtk_ui_manager_new();
  GtkActionGroup *g = gtk_action_group_new("group");
  GtkAction *a = gtk_action_new("Open", "_Open", NULL, NULL);
  gtk_action_group_add_action(g, a);
  gtk_action_group_add_action(g, gtk_action_new("File", "File", NULL, NULL));
  gtk_ui_manager_insert_action_group(u, g, 0);
  dump(u);
  guint id = gtk_ui_manager_add_ui_from_string(
      u,
      "<ui><menubar name='bar'><menu action='File'><menuitem "
      "action='Open'/><separator/><placeholder name='extra'/></menu></menubar><toolbar "
      "name='tools'><toolitem action='Open'/></toolbar></ui>",
      -1, NULL);
  gtk_ui_manager_ensure_update(u);
  printf("%u %d %d %d %d\n", id, gtk_ui_manager_get_action(u, "/bar/File/Open") == a,
         !!gtk_ui_manager_get_widget(u, "/ui/bar/File"),
         g_slist_length(gtk_ui_manager_get_toplevels(u, 5)),
         gtk_ui_manager_get_add_tearoffs(u));
  printf("%d\n", g_slist_length(gtk_action_get_proxies(a)));
  dump(u);
  guint next = gtk_ui_manager_new_merge_id(u);
  printf("%u\n", next);
  gtk_ui_manager_add_ui(u, next, "/bar/File/extra", "second", "Open",
                        GTK_UI_MANAGER_MENUITEM, FALSE);
  dump(u);
  gtk_ui_manager_remove_ui(u, next);
  dump(u);
  gtk_ui_manager_remove_ui(u, id);
  dump(u);
  GtkBuilder *selected = gtk_builder_new();
  gtk_builder_set_translation_domain(selected, "example");
  gchar *ids[] = {"title", NULL};
  guint success = gtk_builder_add_objects_from_string(selected, xml, -1, ids, NULL);
  printf("%s %u %d %d\n", gtk_builder_get_translation_domain(selected), success,
         g_slist_length(gtk_builder_get_objects(selected)),
         !!gtk_builder_get_object(selected, "root"));
  GtkBuilder *data = gtk_builder_new_from_string(
      "<interface><object class='GtkListStore' id='store'><columns><column "
      "type='gchararray'/><column type='gint'/></columns><data><row><col "
      "id='0'>Apple</col><col id='1'>19</col></row></data></object></interface>",
      -1);
  GtkTreeModel *model = GTK_TREE_MODEL(gtk_builder_get_object(data, "store"));
  GtkTreeIter it;
  gtk_tree_model_get_iter_first(model, &it);
  char *name;
  int value;
  gtk_tree_model_get(model, &it, 0, &name, 1, &value, -1);
  printf("%s %d\n", name, value);
  g_free(name);
  printf("%u %u %u\n",
         gtk_builder_add_from_string(
             b, "<interface><object class='Invalid'/></interface>", -1, NULL),
         gtk_builder_add_from_string(b, "<interface></bad>", -1, NULL),
         gtk_ui_manager_add_ui_from_string(u, "<ui><bad/></ui>", -1, NULL));
  GtkBuilder *signals = gtk_builder_new_from_string(
      "<interface><object class='GtkButton' id='constructor'><signal name='clicked' "
      "handler='picked'/></object></interface>",
      -1);
  gtk_builder_add_callback_symbol(signals, "picked", G_CALLBACK(picked));
  gtk_builder_connect_signals(signals, "connected");
  gtk_button_clicked(GTK_BUTTON(gtk_builder_get_object(signals, "constructor")));
  GtkBuilder *ext = gtk_builder_new();
  GtkWidget *box = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 0);
  const char *tpl =
      "<interface><template class='GtkBox' parent='GtkContainer'><property "
      "name='spacing'>12</property><child><object class='GtkButton' "
      "id='go'/></child></template></interface>";
  GError *error = NULL;
  guint ok = gtk_builder_extend_with_template(ext, box, GTK_TYPE_BOX, tpl, strlen(tpl),
                                              &error);
  if (error) {
    g_error("%s", error->message);
  }
  printf("%u %d %d %d\n", ok, gtk_box_get_spacing(GTK_BOX(box)),
         gtk_builder_get_object(ext, "GtkBox") == G_OBJECT(box),
         !!gtk_builder_get_object(ext, "go"));
  GtkApplication *app = gtk_application_new(NULL, 0);
  gtk_builder_set_application(ext, app);
  printf("%d\n", gtk_builder_get_application(ext) == app);
  GValue v = G_VALUE_INIT;
  gtk_builder_value_from_string_type(ext, G_TYPE_INT, "0x2a", &v, NULL);
  printf("%d ", g_value_get_int(&v));
  g_value_unset(&v);
  gtk_builder_value_from_string_type(ext, GTK_TYPE_ORIENTATION, "vertical", &v, NULL);
  printf("%d ", g_value_get_enum(&v));
  g_value_unset(&v);
  gtk_builder_value_from_string(
      ext, g_object_class_find_property(G_OBJECT_GET_CLASS(box), "homogeneous"), "True",
      &v, NULL);
  printf("%d\n", g_value_get_boolean(&v));
  g_value_unset(&v);
  write_fixture();
  const char *file = "builder.ui";
  GtkBuilder *loaded = gtk_builder_new_from_file(file);
  GtkLabel *prompt = GTK_LABEL(gtk_builder_get_object(loaded, "prompt"));
  GtkEntry *entry = GTK_ENTRY(gtk_builder_get_object(loaded, "entry"));
  GtkUIManager *manager = GTK_UI_MANAGER(gtk_builder_get_object(loaded, "manager"));
  printf("%s %s %d %d %d\n", gtk_label_get_text(prompt), gtk_entry_get_text(entry),
         gtk_label_get_mnemonic_widget(prompt) == GTK_WIDGET(entry),
         G_OBJECT(gtk_ui_manager_get_widget(manager, "/tools")) ==
             gtk_builder_get_object(loaded, "tools"),
         G_OBJECT(gtk_ui_manager_get_action(manager, "/tools/Save")) ==
             gtk_builder_get_object(loaded, "Save"));
  GtkBuilder *part = gtk_builder_new();
  gchar *names[] = {"entry", NULL};
  guint count = gtk_builder_add_objects_from_file(part, file, names, NULL);
  printf("%u %d\n", count, g_slist_length(gtk_builder_get_objects(part)));
  return 0;
}
