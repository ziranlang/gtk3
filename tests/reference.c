// Generate ZX assertions from realized GTK widgets on the private X server.
#include <gtk/gtk.h>
#include <stdio.h>

static GtkIconView *icons;
static GtkTreeView *tree;
static GtkTreeSelection *selection;
static GtkTreePath *paths[2];
static GList *cells;
static GtkTreeViewColumn *columns[2];

static void point(int t, int x, int y) {
  GtkCellRenderer *cell = NULL;
  GtkTreeViewColumn *col = NULL;
  GtkTreePath *p = NULL;
  int dx, dy;
  int ok = t ? gtk_tree_view_get_path_at_pos(tree, x, y, &p, &col, &dx, &dy)
             : gtk_icon_view_get_item_at_pos(icons, x, y, &p, &cell);
  printf("h=m.gtk_%s(%c,%d,%d);",
         t ? "tree_view_get_path_at_pos" : "icon_view_get_item_at_pos", t ? 't' : 'i',
         x, y);
  if (!ok) {
    puts("if(h!==null)throw new Error('miss');");
  } else {
    printf("if(!h||h.path!==%d||h.%s!==%d", gtk_tree_path_get_indices(p)[0],
           t ? "column" : "cell", t ? (col == columns[1]) : g_list_index(cells, cell));
    if (t) {
      printf("||h.cell_x!==%d||h.cell_y!==%d", dx, dy);
    }
    printf(")throw new Error('hit %d %d %d');\n", t, x, y);
    gtk_tree_path_free(p);
  }
}

static void check(int stage) {
  for (int k = 0; k < 2; k++) {
    printf("if(m.gtk_icon_view_path_is_selected(i,%d)!==%s)throw new Error('icon stage "
           "%d');\n",
           k, gtk_icon_view_path_is_selected(icons, paths[k]) ? "true" : "false",
           stage);
    printf("if(m.gtk_tree_selection_path_is_selected(s,%d)!==%s)throw new Error('tree "
           "stage %d');\n",
           k,
           gtk_tree_selection_path_is_selected(selection, paths[k]) ? "true" : "false",
           stage);
  }
}

static const char *boolean(gboolean value) {
  return value ? "true" : "false";
}

#include "models.h"
#include "columns.h"
#include "sortable.h"
#include "signals.h"
#include "layout.h"
#include "paint.h"
#include "navigation.h"
#include "editor.h"
#include "accessible.h"
#include "branches.h"
#include "controls.h"
#include "lifecycle.h"
#include "dialogs.h"
#include "interaction.h"
#include "extras.h"

static void controls(void) {
  GtkWidget *panel = gtk_box_new(GTK_ORIENTATION_VERTICAL, 7);
  g_object_ref_sink(panel);
  GtkWidget *label = gtk_label_new("café 😀"),
            *toggle = gtk_toggle_button_new_with_label("Select"),
            *entry = gtk_entry_new();
  g_object_ref_sink(label);
  gtk_container_add(GTK_CONTAINER(panel), label);
  gtk_container_add(GTK_CONTAINER(panel), toggle);
  gtk_container_add(GTK_CONTAINER(panel), entry);
  gtk_entry_set_text(GTK_ENTRY(entry), gtk_label_get_text(GTK_LABEL(label)));
  gtk_widget_set_no_show_all(entry, TRUE);
  gtk_widget_show_all(panel);
  gtk_widget_set_sensitive(panel, FALSE);
  gtk_widget_set_opacity(panel, 0.5);
  puts("const "
       "panel=m.gtk_box_new(m.GTK_ORIENTATION_VERTICAL,7),label=m.gtk_label_new('café "
       "😀'),toggle=m.gtk_toggle_button_new_with_label('Select'),entry=m.gtk_entry_new("
       ");m.gtk_container_add(panel,label);m.gtk_container_add(panel,toggle);m.gtk_"
       "container_add(panel,entry);m.gtk_entry_set_text(entry,m.gtk_label_get_text("
       "label));m.gtk_widget_set_no_show_all(entry,true);m.gtk_widget_show_all(panel);"
       "m.gtk_widget_set_sensitive(panel,false);m.gtk_widget_set_opacity(panel,0.5);");
  printf("if(m.gtk_box_get_spacing(panel)!==%d||m.gtk_entry_get_text(entry)!=='%s'||m."
         "gtk_widget_get_visible(entry)!==%s||m.gtk_widget_is_visible(label)!==%s||m."
         "gtk_widget_is_sensitive(label)!==%s||m.gtk_widget_get_sensitive(label)!==%s)"
         "throw new Error('container');\n",
         gtk_box_get_spacing(GTK_BOX(panel)), gtk_entry_get_text(GTK_ENTRY(entry)),
         boolean(gtk_widget_get_visible(entry)), boolean(gtk_widget_is_visible(label)),
         boolean(gtk_widget_is_sensitive(label)),
         boolean(gtk_widget_get_sensitive(label)));
  printf("if(Math.abs(m.gtk_widget_get_opacity(panel)-%.17g)>1e-10)throw new "
         "Error('opacity');\n",
         gtk_widget_get_opacity(panel));
  gtk_button_clicked(GTK_BUTTON(toggle));
  printf("m.gtk_button_clicked(toggle);if(m.gtk_toggle_button_get_active(toggle)!==%s)"
         "throw new Error('toggle');\n",
         boolean(gtk_toggle_button_get_active(GTK_TOGGLE_BUTTON(toggle))));
  gtk_container_remove(GTK_CONTAINER(panel), label);
  printf("m.gtk_container_remove(panel,label);if(m.gtk_container_get_children(panel)."
         "length!==2||m.gtk_widget_get_parent(label)!==null||m.gtk_widget_is_sensitive("
         "label)!==%s)throw new Error('remove');\n",
         boolean(gtk_widget_is_sensitive(label)));
  gtk_widget_set_sensitive(panel, TRUE);
  gtk_container_add(GTK_CONTAINER(panel), label);
  printf("m.gtk_widget_set_sensitive(panel,true);m.gtk_container_add(panel,label);if(m."
         "gtk_widget_is_sensitive(label)!==%s)throw new Error('reparent');\n",
         boolean(gtk_widget_is_sensitive(label)));
  gtk_widget_set_sensitive(panel, FALSE);
  gtk_widget_set_sensitive(panel, TRUE);
  printf(
      "m.gtk_widget_set_sensitive(panel,false);m.gtk_widget_set_sensitive(panel,true);"
      "if(m.gtk_widget_is_sensitive(label)!==%s)throw new Error('propagate');\n",
      boolean(gtk_widget_is_sensitive(label)));
  g_object_unref(label);
  g_object_unref(panel);
  GtkAdjustment *adj = gtk_adjustment_new(300, 10, 100, 2, 20, 15);
  g_object_ref_sink(adj);
  printf("const "
         "adj=m.gtk_adjustment_new(300,10,100,2,20,15);if(m.gtk_adjustment_get_value("
         "adj)!==%g)throw new Error('upper');\n",
         gtk_adjustment_get_value(adj));
  gtk_adjustment_clamp_page(adj, 20, 25);
  printf("m.gtk_adjustment_clamp_page(adj,20,25);if(m.gtk_adjustment_get_value(adj)!==%"
         "g)throw new Error('clamp');\n",
         gtk_adjustment_get_value(adj));
  gtk_adjustment_configure(adj, -10, 2, 50, 0, 5, 80);
  printf("m.gtk_adjustment_configure(adj,-10,2,50,0,5,80);if(m.gtk_adjustment_get_"
         "value(adj)!==%g||m.gtk_adjustment_get_minimum_increment(adj)!==%g)throw new "
         "Error('configure');\n",
         gtk_adjustment_get_value(adj), gtk_adjustment_get_minimum_increment(adj));
  g_object_unref(adj);
}

int main(int argc, char **argv) {
  gtk_init(&argc, &argv);
  GtkListStore *store = gtk_list_store_new(2, G_TYPE_STRING, GDK_TYPE_PIXBUF);
  GdkPixbuf *pix = gdk_pixbuf_new(GDK_COLORSPACE_RGB, TRUE, 8, 24, 24);
  gdk_pixbuf_fill(pix, 0xff0000ff);
  for (int k = 0; k < 2; k++) {
    GtkTreeIter it;
    gtk_list_store_insert_with_values(store, &it, -1, 0, k ? "two" : "one", 1, pix, -1);
    paths[k] = gtk_tree_path_new_from_indices(k, -1);
  }
  GtkWidget *win = gtk_window_new(GTK_WINDOW_TOPLEVEL),
            *box = gtk_box_new(GTK_ORIENTATION_VERTICAL, 0);
  gtk_container_add(GTK_CONTAINER(win), box);
  icons = GTK_ICON_VIEW(gtk_icon_view_new_with_model(GTK_TREE_MODEL(store)));
  gtk_icon_view_set_pixbuf_column(icons, 1);
  gtk_icon_view_set_text_column(icons, 0);
  gtk_icon_view_set_columns(icons, 2);
  gtk_icon_view_set_spacing(icons, 5);
  tree = GTK_TREE_VIEW(gtk_tree_view_new_with_model(GTK_TREE_MODEL(store)));
  selection = gtk_tree_view_get_selection(tree);
  for (int j = 0; j < 2; j++) {
    columns[j] = gtk_tree_view_column_new_with_attributes(
        "Name", gtk_cell_renderer_text_new(), "text", 0, NULL);
    gtk_tree_view_append_column(tree, columns[j]);
  }
  gtk_container_add(GTK_CONTAINER(box), GTK_WIDGET(icons));
  gtk_container_add(GTK_CONTAINER(box), GTK_WIDGET(tree));
  gtk_widget_show_all(win);
  while (gtk_events_pending()) {
    gtk_main_iteration();
  }
  cells = gtk_cell_layout_get_cells(GTK_CELL_LAYOUT(icons));
  g_assert_cmpint(g_list_length(cells), ==, 2);
  puts("import * as m from 'ziran/gtk3/view';import {print} from 'ziran';export "
       "function main(){const "
       "i=m.gtk_icon_view_new(),t=m.gtk_tree_view_new(),s=m.gtk_tree_view_get_"
       "selection(t);let h:any=null;");
  for (int t = 0; t < 2; t++) {
    GdkRectangle r[2][2];
    for (int k = 0; k < 2; k++) {
      printf("m.gtk3_append_row(%c,[", t ? 't' : 'i');
      for (int j = 0; j < 2; j++) {
        GdkRectangle *a = &r[k][j];
        if (t) {
          gtk_tree_view_get_background_area(tree, paths[k], columns[j], a);
        } else {
          g_assert(gtk_icon_view_get_cell_rect(icons, paths[k],
                                               g_list_nth_data(cells, j), a));
        }
        printf("m.gtk3_rectangle(%d,%d,%d,%d),", a->x, a->y, a->width, a->height);
      }
      puts("]);");
    }
    for (int k = 0; k < 2; k++) {
      for (int j = 0; j < 2; j++) {
        GdkRectangle a = r[k][j];
        if (!t) {
          for (int d = -1; d <= 1; d++) {
            GdkRectangle probe = {a.x + a.width + d, a.y, 1, 1};
            GdkRectangle l = r[k][0], n = r[k][1];
            int expected = gdk_rectangle_intersect(&probe, &l, NULL) ||
                           gdk_rectangle_intersect(&probe, &n, NULL);
            printf("if(m.gtk3_cell_intersects(%d,%d,1,1,%d,%d,%d,%d,%d,%d,%d,%d)!==%d)"
                   "throw new Error('rectangle');\n",
                   probe.x, probe.y, l.x, l.y, l.width, l.height, n.x, n.y, n.width,
                   n.height, expected);
          }
        }
        printf("h=m.%s(%c,%d,%d);if(h.x!==%d||h.y!==%d||h.width!==%d||h.height!==%d)"
               "throw new Error('allocation');\n",
               t ? "gtk_tree_view_get_background_area" : "gtk_icon_view_get_cell_rect",
               t ? 't' : 'i', k, j, a.x, a.y, a.width, a.height);
        point(t, a.x, a.y);
        point(t, a.x + a.width - 1, a.y + a.height - 1);
        point(t, a.x + a.width, a.y);
        point(t, a.x, a.y + a.height);
        point(t, a.x - 1, a.y);
      }
    }
  }
  GtkWidget *widget = GTK_WIDGET(icons);
  gtk_widget_set_sensitive(widget, FALSE);
  gtk_widget_set_size_request(widget, 0, 31);
  int w, h;
  gtk_widget_get_size_request(widget, &w, &h);
  printf("m.gtk_widget_show(i);m.gtk_widget_set_sensitive(i,false);m.gtk_widget_set_"
         "size_request(i,0,31);if(m.gtk_widget_get_visible(i)!==%s||m.gtk_widget_get_"
         "sensitive(i)!==%s||m.gtk_widget_get_size_request(i).width!==%d||m.gtk_widget_"
         "get_size_request(i).height!==%d)throw new Error('widget');\n",
         gtk_widget_get_visible(widget) ? "true" : "false",
         gtk_widget_get_sensitive(widget) ? "true" : "false", w, h);
  int modes[] = {0, 1, 2, 3, 1};
  for (int m = 0; m < 5; m++) {
    gtk_icon_view_set_selection_mode(icons, modes[m]);
    gtk_tree_selection_set_mode(selection, modes[m]);
    printf("m.gtk_icon_view_set_selection_mode(i,%d);m.gtk_tree_selection_set_mode(s,%"
           "d);\n",
           modes[m], modes[m]);
    check(10 * m);
    for (int k = 0; k < 2; k++) {
      gtk_icon_view_select_path(icons, paths[k]);
      gtk_tree_selection_select_path(selection, paths[k]);
      printf(
          "m.gtk_icon_view_select_path(i,%d);m.gtk_tree_selection_select_path(s,%d);\n",
          k, k);
      check(10 * m + k + 1);
    }
    if (m != 3) {
      gtk_icon_view_unselect_path(icons, paths[1]);
      gtk_tree_selection_unselect_path(selection, paths[1]);
      puts("m.gtk_icon_view_unselect_path(i,1);m.gtk_tree_selection_unselect_path(s,1)"
           ";");
      check(10 * m + 3);
    }
  }
  gtk_tree_selection_set_mode(selection, GTK_SELECTION_MULTIPLE);
  gtk_tree_selection_select_range(selection, paths[1], paths[0]);
  puts("m.gtk_tree_selection_set_mode(s,3);m.gtk_tree_selection_select_range(s,1,0);");
  check(50);
  gtk_tree_selection_unselect_range(selection, paths[0], paths[0]);
  puts("m.gtk_tree_selection_unselect_range(s,0,0);");
  check(51);
  gtk_tree_selection_set_mode(selection, GTK_SELECTION_SINGLE);
  puts("m.gtk_tree_selection_set_mode(s,1);");
  check(52);
  GdkRectangle a = {-2, -1, 6, 3}, b = {2, 0, 8, 4}, clip, bounds;
  g_assert(gdk_rectangle_intersect(&a, &b, &clip));
  gdk_rectangle_union(&a, &b, &bounds);
  puts("const a=m.gtk3_rectangle(-2,-1,6,3),b=m.gtk3_rectangle(2,0,8,4);");
  printf("if(!m.gdk_rectangle_equal(m.gdk_rectangle_intersect(a,b),m.gtk3_rectangle(%d,"
         "%d,%d,%d)))throw new Error('clip');\n",
         clip.x, clip.y, clip.width, clip.height);
  printf("if(!m.gdk_rectangle_equal(m.gdk_rectangle_union(a,b),m.gtk3_rectangle(%d,%d,%"
         "d,%d)))throw new Error('bounds');\n",
         bounds.x, bounds.y, bounds.width, bounds.height);
  int bx, by;
  gtk_tree_view_convert_widget_to_bin_window_coords(tree, 0, 0, &bx, &by);
  printf("m.gtk3_set_scroll_offsets(t,%d,0,%d);\n", bx, -by);
  gtk_tree_view_convert_widget_to_tree_coords(tree, 23, 71, &bx, &by);
  printf("h=m.gtk_tree_view_convert_widget_to_tree_coords(t,23,71);if(h.x!==%d||h.y!==%"
         "d)throw new Error('tree coordinates');\n",
         bx, by);
  controls();
  models();
  check_columns();
  check_sortable();
  check_signals();
  check_layout();
  check_paint();
  navigation_check();
  check_editor(0);
  check_editor(1);
  gtk_widget_destroy(win);
  check_accessible();
  check_branches();
  check_controls();
  check_lifecycle();
  check_paths();
  check_dialogs();
  check_interaction();
  check_extras();
  puts("print('GTK differential passed');}");
  g_list_free(cells);
  g_object_unref(pix);
  g_object_unref(store);
  for (int k = 0; k < 2; k++) {
    gtk_tree_path_free(paths[k]);
  }
  return 0;
}
