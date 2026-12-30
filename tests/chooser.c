#include <gtk/gtk.h>
#include <stdio.h>

// Compare against live GTK on a private display with a fresh XDG history.
static void patterns(void) {
  const char *patterns[] = {"*.txt", "[a-c]ar.?xt", "bar.*z", "*.TXT",
                            "b*r*t", "[^b]ar.*",    NULL};
  GtkFileFilterInfo info = {GTK_FILE_FILTER_DISPLAY_NAME | GTK_FILE_FILTER_MIME_TYPE,
                            NULL, NULL, "bar.txt", "text/plain"};
  puts("let info={contains:12,display_name:'bar.txt',mime_type:'text/plain'};let "
       "f=m.gtk_file_filter_new();");
  for (int i = 0; patterns[i]; i++) {
    GtkFileFilter *f = gtk_file_filter_new();
    gtk_file_filter_add_pattern(f, patterns[i]);
    printf("f=m.gtk_file_filter_new();m.gtk_file_filter_add_pattern(f,'%s');eq(m.gtk_"
           "file_filter_get_needed(f),%u);eq(m.gtk_file_filter_filter(f,info),%d);\n",
           patterns[i], gtk_file_filter_get_needed(f),
           gtk_file_filter_filter(f, &info));
    g_object_unref(f);
  }
  GtkFileFilter *f = gtk_file_filter_new();
  gtk_file_filter_set_name(f, "Texts");
  gtk_file_filter_add_mime_type(f, "text/*");
  gtk_file_filter_add_pattern(f, "*.pdf");
  GtkFileFilter *copy =
      gtk_file_filter_new_from_gvariant(gtk_file_filter_to_gvariant(f));
  printf("f=m.gtk_file_filter_new();m.gtk_file_filter_set_name(f,'Texts');m.gtk_file_"
         "filter_add_mime_type(f,'text/"
         "*');m.gtk_file_filter_add_pattern(f,'*.pdf');f=m.gtk_file_filter_new_from_"
         "gvariant(m.gtk_file_filter_to_gvariant(f));eq(m.gtk_file_filter_get_name(f),'"
         "%s');eq(m.gtk_file_filter_filter(f,info),%d);\n",
         gtk_file_filter_get_name(copy), gtk_file_filter_filter(copy, &info));
  gtk_file_filter_add_pixbuf_formats(f);
  info.mime_type = "image/png";
  printf("m.gtk_file_filter_add_pixbuf_formats(f);info.mime_type='image/"
         "png';eq(m.gtk_file_filter_filter(f,info),%d);\n",
         gtk_file_filter_filter(f, &info));
  GtkRecentFilter *rf = gtk_recent_filter_new();
  gtk_recent_filter_add_age(rf, 3);
  gtk_recent_filter_add_group(rf, "work");
  gtk_recent_filter_add_application(rf, "Reader");
  const char *groups[] = {"work", NULL};
  GtkRecentFilterInfo ri = {
      .contains = GTK_RECENT_FILTER_AGE, .age = 3, .groups = groups};
  printf("let "
         "rf=m.gtk_recent_filter_new();m.gtk_recent_filter_add_age(rf,3);m.gtk_recent_"
         "filter_add_group(rf,'work');m.gtk_recent_filter_add_application(rf,'Reader');"
         "eq(m.gtk_recent_filter_get_needed(rf),%u);eq(m.gtk_recent_filter_filter(rf,{"
         "contains:32,age:3}),%d);\n",
         gtk_recent_filter_get_needed(rf), gtk_recent_filter_filter(rf, &ri));
  ri.contains = GTK_RECENT_FILTER_GROUP;
  printf("eq(m.gtk_recent_filter_filter(rf,{contains:16,groups:['work']}),%d);\n",
         gtk_recent_filter_filter(rf, &ri));
}

static void files(void) {
  GtkFileChooser *v =
      GTK_FILE_CHOOSER(gtk_file_chooser_widget_new(GTK_FILE_CHOOSER_ACTION_SAVE));
  const char *opts[] = {"x", "y", NULL};
  gtk_file_chooser_add_choice(v, "flag", "Flag", NULL, NULL);
  gtk_file_chooser_add_choice(v, "type", "Type", opts, opts);
  gtk_file_chooser_set_choice(v, "type", "y");
  printf("let "
         "v=m.gtk_file_chooser_widget_new(1);m.gtk_file_chooser_add_choice(v,'flag','"
         "Flag',null,null);m.gtk_file_chooser_add_choice(v,'type','Type',['x','y'],['x'"
         ",'y']);m.gtk_file_chooser_set_choice(v,'type','y');eq(m.gtk_file_chooser_get_"
         "choice(v,'flag'),'%s');eq(m.gtk_file_chooser_get_choice(v,'type'),'%s');\n",
         gtk_file_chooser_get_choice(v, "flag"),
         gtk_file_chooser_get_choice(v, "type"));
  GtkWidget *window = gtk_window_new(GTK_WINDOW_TOPLEVEL);
  gtk_container_add(GTK_CONTAINER(window), GTK_WIDGET(v));
  gtk_widget_show_all(window);
  gtk_file_chooser_set_current_folder(v, "/tmp");
  gtk_file_chooser_set_current_name(v, "café #1.txt");
  for (int i = 0; i < 2000; i++) {
    if (gtk_file_chooser_get_current_folder(v)) {
      break;
    }
    g_usleep(1000);
    g_main_context_iteration(NULL, FALSE);
  }
  char *uri = gtk_file_chooser_get_uri(v);
  g_assert_nonnull(uri);
  printf("m.gtk_file_chooser_set_current_folder(v,'/"
         "tmp');m.gtk_file_chooser_set_current_name(v,'café "
         "#1.txt');eq(m.gtk_file_chooser_get_uri(v),'%s');eq(m.gtk_file_chooser_get_"
         "filename(v),'%s');\n",
         uri, gtk_file_chooser_get_filename(v));
  puts("v=m.gtk_file_chooser_widget_new(0);m.gtk_file_chooser_set_select_multiple(v,"
       "true);m.gtk_file_chooser_select_filename(v,'/tmp/"
       "one');m.gtk_file_chooser_select_uri(v,'file:///tmp/"
       "two');eq(m.gtk_file_chooser_get_files(v).length,2);m.gtk_file_chooser_unselect_"
       "uri(v,'file:///tmp/one');eq(m.gtk_file_chooser_get_filename(v),'/tmp/two');");
}

static void recent(void) {
  GtkRecentManager *manager = gtk_recent_manager_new();
  char *groups[] = {"work", NULL};
  GtkRecentData d = {"Custom",  "Desc", "text/plain", "Reader",
                     "read %u", groups, FALSE};
  const char *uri = "file:///tmp/a%20b.txt";
  gtk_recent_manager_add_full(manager, uri, &d);
  gtk_recent_manager_add_full(manager, uri, &d);
  GtkRecentInfo *e = gtk_recent_manager_lookup_item(manager, uri, NULL);
  const char *cmd = NULL;
  guint count;
  gtk_recent_info_get_application_info(e, "Reader", &cmd, &count, NULL);
  puts("let manager=m.gtk_recent_manager_new();let u='file:///tmp/a%20b.txt';let "
       "data={display_name:'Custom',description:'Desc',mime_type:'text/"
       "plain',app_name:'Reader',app_exec:'read "
       "%u',groups:['work'],is_private:false};m.gtk_recent_manager_add_full(manager,u,"
       "data);m.gtk_recent_manager_add_full(manager,u,data);let "
       "e=m.gtk_recent_manager_lookup_item(manager,u);");
#define TEXT(k)                                                                        \
  printf("eq(m.gtk_recent_info_get_" #k "(e),'%s');\n", gtk_recent_info_get_##k(e))
  TEXT(display_name);
  TEXT(short_name);
  TEXT(description);
  TEXT(mime_type);
  TEXT(uri_display);
  TEXT(uri);
  printf("eq(m.gtk_recent_info_get_application_info(e,'Reader').count,%u);eq(m.gtk_"
         "recent_info_get_application_info(e,'Reader').app_exec,'%s');eq(m.gtk_recent_"
         "info_get_age(e),%d);eq(m.gtk_recent_info_has_group(e,'work'),%d);\n",
         count, cmd, gtk_recent_info_get_age(e), gtk_recent_info_has_group(e, "work"));
  GtkRecentChooser *c =
      GTK_RECENT_CHOOSER(gtk_recent_chooser_widget_new_for_manager(manager));
  gtk_recent_chooser_set_show_not_found(c, TRUE);
  gsize n;
  gtk_recent_chooser_get_uris(c, &n);
  printf(
      "let "
      "c=m.gtk_recent_chooser_widget_new_for_manager(manager);m.gtk_recent_chooser_set_"
      "show_not_found(c,true);eq(m.gtk_recent_chooser_get_uris(c).length,%zu);\n",
      n);
  printf("eq(m.gtk_recent_manager_move_item(manager,u,'file:///tmp/new'),%d);\n",
         gtk_recent_manager_move_item(manager, uri, "file:///tmp/new", NULL));
  TEXT(uri);
  printf("eq(m.gtk_recent_manager_purge_items(manager),%d);\n",
         gtk_recent_manager_purge_items(manager, NULL));
}

int main(int argc, char **argv) {
  gtk_init(&argc, &argv);
  puts("import * as m from 'ziran/gtk3/view';import {print} from 'ziran';function "
       "eq(a:any,b:any){if(a!==b)throw new Error('got '+a+' expected '+b);}export "
       "function main(){");
  patterns();
  files();
  recent();
  puts("print('GTK 3.24.49 chooser passed');}");
  return 0;
}
