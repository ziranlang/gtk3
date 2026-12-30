#include <gtk/gtk.h>

static void context(GtkCellAreaContext *c) {
  int x, y, w, h, u, v;
  gtk_cell_area_context_get_allocation(c, &x, &y);
  gtk_cell_area_context_get_preferred_width(c, &w, &u);
  gtk_cell_area_context_get_preferred_height(c, &h, &v);
  printf("ctx %d %d %d %d %d %d\n", x, y, w, u, h, v);
}

static void packing(GtkCellArea *a, GtkCellRenderer *c) {
  int e, p, l, f;
  gtk_cell_area_cell_get(a, c, "expand", &e, "pack-type", &p, "align", &l, "fixed-size",
                         &f, NULL);
  printf("pack %d %d %d %d\n", e, p, l, f);
}

static gboolean alloc(GtkCellRenderer *c, const GdkRectangle *r, const GdkRectangle *b,
                      gpointer data) {
  printf("rect %d %d %d %d %d %d %d\n", c == data, r->x, r->y, r->width, r->height,
         b->x, b->width);
  return FALSE;
}

int main(int argc, char **argv) {
  gtk_init(&argc, &argv);
  GtkWidget *w = gtk_label_new("");
  GtkCellArea *a = gtk_cell_area_box_new();
  GtkCellAreaContext *c = gtk_cell_area_create_context(a);
  GtkCellRenderer *t = gtk_cell_renderer_text_new(),
                  *b = gtk_cell_renderer_toggle_new();
  context(c);
  gtk_cell_area_context_push_preferred_width(c, 7, 12);
  gtk_cell_area_context_push_preferred_width(c, 9, 10);
  gtk_cell_area_context_allocate(c, 30, 40);
  context(c);
  context(gtk_cell_area_copy_context(a, c));
  gtk_cell_area_context_reset(c);
  context(c);
  gtk_cell_area_add(a, t);
  gtk_cell_area_box_pack_end(GTK_CELL_AREA_BOX(a), b, 1, 1, 1);
  c = gtk_cell_area_create_context(a);
  packing(a, t);
  packing(a, b);
  gtk_cell_area_box_set_spacing(GTK_CELL_AREA_BOX(a), 4);
  GtkCellRenderer *cells[] = {t, b, gtk_cell_renderer_pixbuf_new(),
                              gtk_cell_renderer_spinner_new(),
                              gtk_cell_renderer_progress_new()};
  for (int i = 0; i < 5; i++) {
    float x, y;
    int m, n;
    gtk_cell_renderer_get_alignment(cells[i], &x, &y);
    gtk_cell_renderer_get_preferred_width(cells[i], w, &m, NULL);
    gtk_cell_renderer_get_preferred_height(cells[i], w, &n, NULL);
    printf("cell %g %g %d %d %d\n", x, y, gtk_cell_renderer_get_request_mode(cells[i]),
           m, n);
  }
  for (int i = 0; i < 32; i += 1) {
    if (!i || !(i & (i - 1))) {
      printf("state %d %d\n", i, gtk_cell_renderer_get_state(b, w, i));
    }
  }
  gtk_cell_renderer_set_fixed_size(t, 30, 18);
  gtk_cell_renderer_set_fixed_size(b, 22, 20);
  GtkListStore *store = gtk_list_store_new(1, G_TYPE_STRING);
  GtkTreeIter iter;
  gtk_list_store_append(store, &iter);
  gtk_cell_area_apply_attributes(a, GTK_TREE_MODEL(store), &iter, 0, 0);
  int x, y;
  gtk_cell_area_get_preferred_width(a, c, w, &x, &y);
  printf("width %d %d %d\n", x, y, gtk_cell_area_get_request_mode(a));
  gtk_cell_area_get_preferred_height(a, c, w, &x, &y);
  context(c);
  context(gtk_cell_area_copy_context(a, c));
  gtk_cell_area_context_allocate(c, 80, 26);
  GdkRectangle r = {4, 2, 80, 26}, bg = {0, 0, 88, 30};
  gtk_cell_area_foreach_alloc(a, c, w, &r, &bg, alloc, t);
  gtk_cell_renderer_get_aligned_area(b, w, 0, &r, &bg);
  printf("aligned %d %d %d %d\n", bg.x, bg.y, bg.width, bg.height);
  gtk_cell_area_add_focus_sibling(a, b, t);
  int focused = gtk_cell_area_focus(a, GTK_DIR_TAB_FORWARD);
  printf("focus %d %d %d %d\n", focused, gtk_cell_area_get_focus_cell(a) == b,
         gtk_cell_area_get_focus_from_sibling(a, t) == b,
         gtk_cell_area_is_activatable(a));
  gtk_cell_area_remove_focus_sibling(a, b, t);
  gtk_cell_area_attribute_connect(a, t, "text", 2);
  printf("attr %d\n", gtk_cell_area_attribute_get_column(a, t, "text"));
  gtk_cell_area_attribute_disconnect(a, t, "text");
  printf("attr %d\n", gtk_cell_area_attribute_get_column(a, t, "text"));
  printf("path %s %d %d\n", gtk_cell_area_get_current_path_string(a),
         gtk_cell_layout_get_area(GTK_CELL_LAYOUT(a)) == a,
         gtk_cell_area_context_get_area(c) == a);
  gtk_cell_area_context_allocate(c, -1, 42);
  context(c);
  GtkRequisition min, nat;
  gtk_cell_renderer_get_preferred_size(t, w, &min, &nat);
  printf("size %d %d %d %d\n", min.width, min.height, nat.width, nat.height);
  gtk_cell_renderer_set_alignment(b, 0.25, 1);
  gtk_cell_renderer_get_aligned_area(b, w, 0, &r, &bg);
  printf("aligned %d %d %d %d\n", bg.x, bg.y, bg.width, bg.height);
  GtkCellRenderer *hit = gtk_cell_area_get_cell_at_position(a, c, w, &r, 45, 10, &bg);
  printf("hit %d %d %d\n", hit == b, bg.x, bg.width);
  printf("activate %d %d\n", gtk_cell_renderer_activate(b, NULL, w, "0", &r, &r, 0),
         gtk_cell_renderer_toggle_get_active(GTK_CELL_RENDERER_TOGGLE(b)));
  gtk_cell_area_cell_set(a, t, "expand", TRUE, "align", TRUE, NULL);
  packing(a, t);
  gtk_cell_layout_set_attributes(GTK_CELL_LAYOUT(a), t, "text", 0, NULL);
  gtk_list_store_set(store, &iter, 0, "example", -1);
  gtk_cell_area_apply_attributes(a, GTK_TREE_MODEL(store), &iter, 0, 0);
  char *text = NULL;
  g_object_get(t, "text", &text, NULL);
  printf("model %s %d\n", text, gtk_cell_area_attribute_get_column(a, t, "text"));
  g_free(text);
  g_object_ref(t);
  gtk_cell_area_remove(a, t);
  printf("remove %d %d\n", gtk_cell_area_has_renderer(a, t),
         gtk_cell_area_has_renderer(a, b));
  g_object_unref(t);
  return 0;
}
