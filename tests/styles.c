#include <gtk/gtk.h>
#include "styles-fixture.h"

static void color(GdkRGBA c) {
  g_print("%d %d %d %d\n", (int)(c.red * 255 + .5), (int)(c.green * 255 + .5),
          (int)(c.blue * 255 + .5), (int)(c.alpha * 255 + .5));
}

static void box(GtkBorder b) {
  g_print("%d %d %d %d\n", b.top, b.right, b.bottom, b.left);
}

static void section(GtkCssSection *s) {
  while (s) {
    g_print("%d %d %d %d %d %d\n", gtk_css_section_get_section_type(s),
            gtk_css_section_get_start_line(s), gtk_css_section_get_start_position(s),
            gtk_css_section_get_end_line(s), gtk_css_section_get_end_position(s),
            gtk_css_section_get_file(s) != NULL);
    s = gtk_css_section_get_parent(s);
  }
}

static void on_error(GtkCssProvider *p, GtkCssSection *s, GError *error,
                     gpointer data) {
  (void)p;
  (void)data;
  g_print("%d\n", error->code);
  section(s);
}

int main(void) {
  gtk_init(NULL, NULL);
  GtkWidget *w = gtk_button_new();
  GtkStyleContext *c = gtk_widget_get_style_context(w);
  GdkScreen *s = gtk_style_context_get_screen(c);
  GtkCssProvider *p = gtk_css_provider_new(), *q = gtk_css_provider_new();
  GdkRGBA a;
  GtkBorder b;
  GValue v = G_VALUE_INIT;
  GError *err = NULL;
  gulong handler = g_signal_connect(p, "parsing-error", G_CALLBACK(on_error), NULL);
  g_print("%d\n",
          gtk_css_provider_load_from_data(p, "button { color: nope; }", -1, &err));
  g_clear_error(&err);
  g_signal_handler_disconnect(p, handler);
  g_print("%d\n", gtk_css_provider_load_from_data(
                      p,
                      "@define-color ink #123456; button.hot:hover {color: blue;} "
                      "button.hot {color:@ink; padding:1px 2px 3px 4px; margin:7px "
                      "6px; border:3px solid red; background-color:rgba(20,40,60,0.5); "
                      "min-width: 42px;} button {color:green;}",
                      -1, NULL));
  gtk_style_context_add_class(c, "hot");
  gtk_style_context_add_provider(c, GTK_STYLE_PROVIDER(p), 800);
  section(gtk_style_context_get_section(c, "color"));
  gtk_style_context_get_color(c, 0, &a);
  color(a);
  gtk_style_context_get_color(c, 2, &a);
  color(a);
  gtk_style_context_get_background_color(c, 0, &a);
  color(a);
  gtk_style_context_get_border_color(c, 0, &a);
  color(a);
  gtk_style_context_get_padding(c, 0, &b);
  box(b);
  gtk_style_context_get_border(c, 0, &b);
  box(b);
  gtk_style_context_get_margin(c, 0, &b);
  box(b);
  gtk_style_context_get_property(c, "min-width", 0, &v);
  g_print("%d\n", g_value_get_int(&v));
  g_value_unset(&v);
  gtk_style_context_lookup_color(c, "ink", &a);
  color(a);
  gtk_css_provider_load_from_data(q, "* { color: #abcdef; }", -1, NULL);
  g_print("%s", gtk_css_provider_to_string(q));
  gtk_style_context_add_provider_for_screen(s, GTK_STYLE_PROVIDER(q), 800);
  gtk_style_context_get_color(c, 0, &a);
  color(a);
  gtk_style_context_add_provider_for_screen(s, GTK_STYLE_PROVIDER(q), 900);
  gtk_style_context_get_color(c, 0, &a);
  color(a);
  gtk_style_context_remove_provider_for_screen(s, GTK_STYLE_PROVIDER(q));
  gtk_style_context_get_color(c, 0, &a);
  color(a);
  gtk_style_context_remove_provider(c, GTK_STYLE_PROVIDER(p));
  g_print("%d\n", gtk_style_context_lookup_color(c, "ink", &a));
  GdkRGBA red = {1, 0, 0, 1}, blue = {0, 0, 1, 1};
  GtkStyleProperties *x = gtk_style_properties_new(), *y = gtk_style_properties_new();
  g_value_init(&v, GDK_TYPE_RGBA);
  g_value_set_boxed(&v, &red);
  gtk_style_properties_set_property(x, "color", 0, &v);
  g_value_set_boxed(&v, &blue);
  gtk_style_properties_set_property(y, "color", 0, &v);
  g_value_unset(&v);
  gtk_style_properties_merge(x, y, FALSE);
  gtk_style_properties_get_property(x, "color", 2, &v);
  color(*(GdkRGBA *)g_value_get_boxed(&v));
  g_value_unset(&v);
  gtk_style_properties_merge(x, y, TRUE);
  gtk_style_properties_get_property(x, "color", 0, &v);
  color(*(GdkRGBA *)g_value_get_boxed(&v));
  g_value_unset(&v);
  gtk_style_properties_unset_property(x, "color", 0);
  GtkSymbolicColor *r = gtk_symbolic_color_new_literal(&red),
                   *t = gtk_symbolic_color_new_literal(&blue),
                   *name = gtk_symbolic_color_new_name("hot");
  gtk_style_properties_map_color(x, "hot", r);
  GtkSymbolicColor *mix = gtk_symbolic_color_new_mix(name, t, .25);
  GtkSymbolicColor *alpha = gtk_symbolic_color_new_alpha(mix, .5);
  g_print("%s\n", gtk_symbolic_color_to_string(alpha));
  gtk_symbolic_color_resolve(alpha, x, &a);
  color(a);
  GtkSymbolicColor *shade = gtk_symbolic_color_new_shade(r, 0.6);
  gtk_symbolic_color_resolve(shade, x, &a);
  color(a);
  gtk_style_properties_clear(x);
  g_print("%d\n", gtk_style_properties_lookup_color(x, "hot") == r);
  GtkCssProvider *theme = gtk_css_provider_get_named("Adwaita", NULL);
  gtk_style_context_add_provider(c, GTK_STYLE_PROVIDER(theme), 800);
  const char *names[] = {"theme_fg_color",          "theme_bg_color",
                         "theme_selected_bg_color", "theme_selected_fg_color",
                         "theme_base_color",        "theme_text_color"};
  for (int i = 0; i < 6; i++) {
    gtk_style_context_lookup_color(c, names[i], &a);
    color(a);
  }
  gtk_style_context_remove_provider(c, GTK_STYLE_PROVIDER(theme));
  gtk_style_context_add_provider(c, GTK_STYLE_PROVIDER(p), 900);
  write_stylesheet();
  const char *path = "styles.css";
  g_print("%d\n", gtk_css_provider_load_from_path(p, path, NULL));
  GFile *file = g_file_new_for_path(path);
  g_print("%d\n", gtk_css_provider_load_from_file(p, file, NULL));
  g_object_unref(file);
  section(gtk_style_context_get_section(c, "padding-left"));
  int width = 0, height = 0;
  GdkRGBA *fg = NULL;
  gtk_style_context_get_style(c, "focus-line-width", &width, NULL);
  gtk_style_context_get(c, 0, "min-height", &height, "color", &fg, NULL);
  g_print("%d %d\n", width, height);
  color(*fg);
  gdk_rgba_free(fg);
  gtk_style_properties_set(x, 0, "color", &red, NULL);
  gtk_style_properties_get(x, 0, "color", &fg, NULL);
  color(*fg);
  gdk_rgba_free(fg);
  gtk_widget_style_get(w, "focus-line-width", &width, NULL);
  g_print("%d\n", width);
  GParamSpec *spec =
      gtk_widget_class_find_style_property(GTK_WIDGET_GET_CLASS(w), "focus-line-width");
  g_value_init(&v, G_TYPE_INT);
  if (gtk_style_provider_get_style_property(GTK_STYLE_PROVIDER(p),
                                            gtk_widget_get_path(w), 0, spec, &v)) {
    g_print("%d\n", g_value_get_int(&v));
  }
  g_value_unset(&v);
  gtk_widget_reset_style(w);
  gtk_style_context_invalidate(c);
  gtk_style_context_reset_widgets(s);
  gtk_style_context_get_padding(c, 0, &b);
  box(b);
  for (int i = 0; i < 6; i++) {
    gtk_style_context_add_provider(
        c, GTK_STYLE_PROVIDER(gtk_css_provider_get_named("Adwaita", "dark")), 950);
    gtk_style_context_lookup_color(c, names[i], &a);
    color(a);
  }
  GtkWidget *parent = gtk_box_new(GTK_ORIENTATION_VERTICAL, 0),
            *label = gtk_label_new("Text");
  gtk_container_add(GTK_CONTAINER(parent), label);
  gtk_widget_set_name(parent, "parent");
  GtkStyleContext *child = gtk_widget_get_style_context(label);
  gtk_css_provider_load_from_data(
      q, "box#parent {color: #334455;} box > label {padding:2px 3px;}", -1, NULL);
  gtk_style_context_add_provider_for_screen(s, GTK_STYLE_PROVIDER(q), 900);
  gtk_style_context_get_color(child, 0, &a);
  color(a);
  gtk_style_context_get_padding(child, 0, &b);
  box(b);
  gtk_style_context_remove_provider_for_screen(s, GTK_STYLE_PROVIDER(q));
  gtk_css_provider_load_from_data(
      q,
      "@define-color test #806040; label {color:lighter(@test); background-color: "
      "darker(@test);}",
      -1, NULL);
  gtk_style_context_add_provider(child, GTK_STYLE_PROVIDER(q), 900);
  gtk_style_context_get_color(child, 0, &a);
  color(a);
  gtk_style_context_get_background_color(child, 0, &a);
  color(a);
  return 0;
}
