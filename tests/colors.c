#include <gtk/gtk.h>
#include <math.h>

static void palette_hook(GdkScreen *screen, const GdkColor *colors, int n) {
  gtk_settings_set_string_property(
      gtk_settings_get_for_screen(screen), "gtk-color-palette",
      gtk_color_selection_palette_to_string(colors, n), "test");
}

static void rgba(GdkRGBA c) {
  printf("%ld %ld %ld %ld\n", lround(c.red * 65535), lround(c.green * 65535),
         lround(c.blue * 65535), lround(c.alpha * 65535));
}

static void selection(GtkColorSelection *s) {
  GdkRGBA a, b;
  gtk_color_selection_get_current_rgba(s, &a);
  gtk_color_selection_get_previous_rgba(s, &b);
  printf(
      "%d %d %d %d %d\n", gtk_color_selection_get_has_opacity_control(s),
      gtk_color_selection_get_has_palette(s), gtk_color_selection_get_current_alpha(s),
      gtk_color_selection_get_previous_alpha(s), gtk_color_selection_is_adjusting(s));
  rgba(a);
  rgba(b);
  GdkColor old, now;
  gtk_color_selection_get_current_color(s, &now);
  gtk_color_selection_get_previous_color(s, &old);
  printf("%d %d %d %d\n", now.red, now.green, old.green, old.blue);
}

static void chooser(GtkColorChooser *b) {
  GdkRGBA a;
  gtk_color_chooser_get_rgba(b, &a);
  printf("chooser %d\n", gtk_color_chooser_get_use_alpha(b));
  rgba(a);
}

static void button(GtkColorButton *b) {
  GdkRGBA a;
  GdkColor k;
  gtk_color_button_get_rgba(b, &a);
  gtk_color_button_get_color(b, &k);
  printf("%s %d %d %d %d %d\n", gtk_color_button_get_title(b),
         gtk_color_button_get_use_alpha(b), gtk_color_button_get_alpha(b), k.red,
         k.green, k.blue);
  rgba(a);
  chooser(GTK_COLOR_CHOOSER(b));
}

int main(int argc, char **argv) {
  gtk_init(&argc, &argv);
  GdkRGBA c = {.1, .5, .9, .25};
  GdkColor k = {0, 123, 30000, 60000};
  GtkColorButton *b = GTK_COLOR_BUTTON(gtk_color_button_new());
  button(b);
  b = GTK_COLOR_BUTTON(gtk_color_button_new_with_rgba(&c));
  button(b);
  gtk_color_button_set_color(b, &k);
  button(b);
  gtk_color_button_set_alpha(b, 1234);
  gtk_color_button_set_use_alpha(b, 1);
  gtk_color_button_set_title(b, "Sky");
  button(b);
  GtkColorButton *other = GTK_COLOR_BUTTON(gtk_color_button_new_with_color(&k));
  button(other);
  gtk_color_button_set_rgba(other, &c);
  button(other);
  GtkColorChooser *d = GTK_COLOR_CHOOSER(gtk_color_chooser_dialog_new("pick", NULL));
  gtk_color_chooser_set_rgba(d, &c);
  chooser(d);
  GtkColorSelectionChangePaletteWithScreenFunc prev =
      gtk_color_selection_set_change_palette_with_screen_hook(palette_hook);
  printf("hook %d %d\n", prev != NULL,
         gtk_color_selection_set_change_palette_with_screen_hook(prev) == palette_hook);
  GtkColorChooser *w = GTK_COLOR_CHOOSER(gtk_color_chooser_widget_new());
  chooser(w);
  gtk_color_chooser_add_palette(w, GTK_ORIENTATION_HORIZONTAL, 1, 1, &c);
  gtk_color_chooser_set_rgba(w, &c);
  gtk_color_chooser_set_use_alpha(w, 0);
  chooser(w);
  gtk_color_chooser_set_use_alpha(w, 1);
  chooser(w);
  GtkColorSelection *s = GTK_COLOR_SELECTION(gtk_color_selection_new());
  selection(s);
  gtk_color_selection_set_current_rgba(s, &c);
  selection(s);
  gtk_color_selection_set_current_alpha(s, 2345);
  selection(s);
  gtk_color_selection_set_has_opacity_control(s, 1);
  selection(s);
  gtk_color_selection_set_previous_alpha(s, 4321);
  gtk_color_selection_set_current_color(s, &k);
  selection(s);
  gtk_color_selection_set_previous_rgba(s, &c);
  gtk_color_selection_set_has_opacity_control(s, 0);
  selection(s);
  selection(GTK_COLOR_SELECTION(gtk_color_selection_dialog_get_color_selection(
      GTK_COLOR_SELECTION_DIALOG(gtk_color_selection_dialog_new("pick")))));
  s = GTK_COLOR_SELECTION(gtk_color_selection_new());
  gtk_color_selection_set_current_alpha(s, 123);
  gtk_color_selection_set_current_color(s, &k);
  selection(s);
  gtk_color_selection_set_current_rgba(s, &c);
  selection(s);
  gtk_color_selection_set_previous_color(s, &k);
  gtk_color_selection_set_current_alpha(s, 333);
  selection(s);
  gtk_color_selection_set_has_palette(s, 1);
  gtk_color_selection_set_has_opacity_control(s, 0);
  gtk_color_selection_set_current_alpha(s, 555);
  gtk_color_selection_set_has_opacity_control(s, 1);
  selection(s);
  GdkColor *colors;
  int n;
  const char *cases[] = {"#abc:red:#abcd67893456:Light Blue",
                         "#123456:#123456789",
                         "green:gray:purple",
                         "#123456789",
                         "rgb(255,0,0)",
                         "gray50",
                         "bad",
                         "red:",
                         ""};
  for (unsigned i = 0; i < G_N_ELEMENTS(cases); i++) {
    if (gtk_color_selection_palette_from_string(cases[i], &colors, &n)) {
      printf("%d %s %d\n", n, gtk_color_selection_palette_to_string(colors, n),
             colors[0].red);
      g_free(colors);
    } else {
      puts("invalid");
    }
  }
  GtkHSV *h = GTK_HSV(gtk_hsv_new());
  int size, ring;
  double x, y, z;
  gtk_hsv_get_metrics(h, &size, &ring);
  gtk_hsv_get_color(h, &x, &y, &z);
  printf("%d %d %g %g %g %d\n", size, ring, x, y, z, gtk_hsv_is_adjusting(h));
  gtk_hsv_set_color(h, .75, .5, .8);
  gtk_hsv_set_metrics(h, 120, 12);
  gtk_hsv_get_metrics(h, &size, &ring);
  gtk_hsv_get_color(h, &x, &y, &z);
  printf("%d %d %g %g %g\n", size, ring, x, y, z);
  gtk_hsv_to_rgb(x, y, z, &x, &y, &z);
  printf("%ld %ld %ld\n", lround(x * 1e9), lround(y * 1e9), lround(z * 1e9));
  gtk_rgb_to_hsv(x, y, z, &x, &y, &z);
  printf("%ld %ld %ld\n", lround(x * 1e9), lround(y * 1e9), lround(z * 1e9));
  GtkGradient *g = gtk_gradient_new_linear(0, 0, 1, 1);
  GtkSymbolicColor *l = gtk_symbolic_color_new_literal(&c);
  gtk_gradient_add_color_stop(g, 0, l);
  gtk_gradient_add_color_stop(g, .375, l);
  gtk_gradient_add_color_stop(g, 1, l);
  puts(gtk_gradient_to_string(g));
  GtkStyleProperties *p = gtk_style_properties_new();
  cairo_pattern_t *pattern;
  gtk_gradient_resolve(g, p, &pattern);
  cairo_pattern_get_color_stop_count(pattern, &n);
  printf("%d\n", n);
  cairo_pattern_destroy(pattern);
  g = gtk_gradient_new_radial(.5, .5, 0, .25, 1, .75);
  puts(gtk_gradient_to_string(g));
  gtk_gradient_add_color_stop(g, .5, gtk_symbolic_color_new_name("test"));
  puts(gtk_gradient_to_string(g));
  printf("%d\n", gtk_gradient_resolve(g, p, &pattern));
  GtkStyleContext *ctx = gtk_widget_get_style_context(GTK_WIDGET(b));
  pattern = gtk_gradient_resolve_for_context(g, ctx);
  cairo_pattern_get_color_stop_count(pattern, &n);
  double pos;
  cairo_pattern_get_color_stop_rgba(pattern, 0, &pos, &c.red, &c.green, &c.blue,
                                    &c.alpha);
  printf("%d %g\n", n, pos);
  rgba(c);
  return 0;
}
