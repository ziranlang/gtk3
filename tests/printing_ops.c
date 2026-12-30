#include <gtk/gtk.h>
#include <stdio.h>
typedef GtkPrintOperation Op;
typedef GtkPrintContext Ctx;

static void status(Op *op) {
  printf("status %d %s %d %d\n", gtk_print_operation_get_status(op),
         gtk_print_operation_get_status_string(op), gtk_print_operation_is_finished(op),
         gtk_print_operation_get_n_pages_to_print(op));
}

static void begin(Op *op, Ctx *c) {
  PangoContext *pc = gtk_print_context_create_pango_context(c);
  PangoLayout *layout = gtk_print_context_create_pango_layout(c);
  printf("fonts %d %.0f %.0f %d %d\n",
         gtk_print_context_get_pango_fontmap(c) == pango_context_get_font_map(pc),
         1000 * pango_cairo_context_get_resolution(pc),
         1000 * pango_cairo_context_get_resolution(pango_layout_get_context(layout)),
         pango_layout_get_width(layout), pango_layout_get_wrap(layout));
  g_object_unref(pc);
  g_object_unref(layout);
  double t, b, l, r;
  printf("begin %.0f %.0f %.0f %.0f %d %d\n", gtk_print_context_get_width(c) * 1000,
         gtk_print_context_get_height(c) * 1000, gtk_print_context_get_dpi_x(c),
         gtk_print_context_get_dpi_y(c),
         gtk_print_context_get_hard_margins(c, &t, &b, &l, &r),
         gtk_print_context_get_cairo_context(c) != NULL);
  gtk_print_operation_set_n_pages(op, 4);
}

static gboolean paginate(Op *op, Ctx *c) {
  (void)op;
  (void)c;
  static int pass;
  pass++;
  printf("paginate %d\n", pass);
  return pass % 2 == 0;
}

static void draw(Op *op, Ctx *c, int page, gpointer data) {
  printf("draw %d %.0f\n", page, gtk_print_context_get_width(c) * 1000);
  if (GPOINTER_TO_INT(data) == 2) {
    gtk_print_operation_cancel(op);
  } else {
    gtk_print_operation_set_defer_drawing(op);
    gtk_print_operation_draw_page_finish(op);
  }
}

static void setup(Op *op, Ctx *c, int page, GtkPageSetup *s) {
  (void)op;
  printf("setup %d %d\n", page, s == gtk_print_context_get_page_setup(c));
  gtk_page_setup_set_left_margin(s, 12, GTK_UNIT_MM);
}

static void end(Op *op) {
  puts("end");
  status(op);
}

static void done(Op *op, int result) {
  printf("done %d\n", result);
  status(op);
}

static void ready(GtkPrintOperationPreview *p, Ctx *c) {
  (void)c;
  for (int i = 0; i < 4; i++) {
    if (gtk_print_operation_preview_is_selected(p, i)) {
      gtk_print_operation_preview_render_page(p, i);
    }
  }
  gtk_print_operation_preview_end_preview(p);
}

static gboolean preview(Op *op, GtkPrintOperationPreview *p, Ctx *c,
                        GtkWindow *parent) {
  (void)parent;
  printf("preview %d\n", p == GTK_PRINT_OPERATION_PREVIEW(op));
  cairo_surface_t *s = cairo_image_surface_create(CAIRO_FORMAT_ARGB32, 100, 100);
  cairo_t *cr = cairo_create(s);
  gtk_print_context_set_cairo_context(c, cr, 144, 96);
  cairo_destroy(cr);
  cairo_surface_destroy(s);
  g_signal_connect(p, "ready", G_CALLBACK(ready), NULL);
  return TRUE;
}

int main(int argc, char **argv) {
  gtk_init(&argc, &argv);
  for (int i = 0; i < 4; i++) {
    Op *op = gtk_print_operation_new();
    status(op);
    GtkPrintSettings *s = gtk_print_settings_new();
    GtkPageRange range = {1, 2};
    gtk_print_settings_set_print_pages(s, GTK_PRINT_PAGES_RANGES);
    gtk_print_settings_set_page_ranges(s, &range, 1);
    gtk_print_operation_set_current_page(op, 3);
    if (i == 3) {
      gtk_print_settings_set_print_pages(s, GTK_PRINT_PAGES_CURRENT);
    }
    gtk_print_settings_set_orientation(s, GTK_PAGE_ORIENTATION_LANDSCAPE);
    gtk_print_operation_set_print_settings(op, s);
    gtk_print_operation_set_export_filename(op, argv[1]);
    gtk_print_operation_set_unit(op, i);
    gtk_print_operation_set_use_full_page(op, i == 3);
#define ON(n, f) g_signal_connect(op, n, G_CALLBACK(f), GINT_TO_POINTER(i))
    ON("status-changed", status);
    ON("begin-print", begin);
    ON("draw-page", draw);
    ON("paginate", paginate);
    ON("request-page-setup", setup);
    ON("end-print", end);
    ON("done", done);
    ON("preview", preview);
    int result =
        gtk_print_operation_run(op,
                                i == 0 || i == 3 ? GTK_PRINT_OPERATION_ACTION_PREVIEW
                                                 : GTK_PRINT_OPERATION_ACTION_EXPORT,
                                NULL, NULL);
    printf("result %d\n", result);
    g_object_unref(s);
    g_object_unref(op);
  }
}
