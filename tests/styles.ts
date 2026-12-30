import * as g from "ziran/gtk3/view";
import { print } from "ziran";

function color(x: any) {
  print(
    Math.round(x.red * 255),
    Math.round(x.green * 255),
    Math.round(x.blue * 255),
    Math.round(x.alpha * 255)
  );
}

function box(b: any) {
  print(b.top, b.right, b.bottom, b.left);
}

const w = g.gtk_button_new(),
  c = g.gtk_widget_get_style_context(w),
  s = g.gtk_style_context_get_screen(c),
  p = g.gtk_css_provider_new(),
  q = g.gtk_css_provider_new();
print(g.gtk_css_provider_load_from_data(p, "button { color: nope; }", -1) ? 1 : 0);
print(
  g.gtk_css_provider_load_from_data(
    p,
    "@define-color ink #123456; button.hot:hover {color: blue;} button.hot {color:@ink; padding:1px 2px 3px 4px; margin:7px 6px; border:3px solid red; background-color:rgba(20,40,60,0.5); min-width: 42px;} button {color:green;}",
    -1
  )
    ? 1
    : 0
);
g.gtk_style_context_add_class(c, "hot");
g.gtk_style_context_add_provider(c, p, 800);
color(g.gtk_style_context_get_color(c, 0));
color(g.gtk_style_context_get_color(c, 2));
color(g.gtk_style_context_get_background_color(c, 0));
color(g.gtk_style_context_get_border_color(c, 0));
box(g.gtk_style_context_get_padding(c, 0));
box(g.gtk_style_context_get_border(c, 0));
box(g.gtk_style_context_get_margin(c, 0));
print(g.gtk_style_context_get_property(c, "min-width", 0));
color(g.gtk_style_context_lookup_color(c, "ink"));
g.gtk_css_provider_load_from_data(q, "* { color: #abcdef; }", -1);
print(g.gtk_css_provider_to_string(q).trimEnd());
g.gtk_style_context_add_provider_for_screen(s, q, 800);
color(g.gtk_style_context_get_color(c, 0));
g.gtk_style_context_add_provider_for_screen(s, q, 900);
color(g.gtk_style_context_get_color(c, 0));
g.gtk_style_context_remove_provider_for_screen(s, q);
color(g.gtk_style_context_get_color(c, 0));
g.gtk_style_context_remove_provider(c, p);
print(g.gtk_style_context_lookup_color(c, "ink") ? 1 : 0);
const x = g.gtk_style_properties_new(),
  y = g.gtk_style_properties_new(),
  red = { red: 1, green: 0, blue: 0, alpha: 1 },
  blue = { red: 0, green: 0, blue: 1, alpha: 1 };
g.gtk_style_properties_set_property(x, "color", 0, red);
g.gtk_style_properties_set_property(y, "color", 0, blue);
g.gtk_style_properties_merge(x, y, false);
color(g.gtk_style_properties_get_property(x, "color", 2));
g.gtk_style_properties_merge(x, y, true);
color(g.gtk_style_properties_get_property(x, "color", 0));
g.gtk_style_properties_unset_property(x, "color", 0);
const r = g.gtk_symbolic_color_new_literal(red),
  t = g.gtk_symbolic_color_new_literal(blue),
  name = g.gtk_symbolic_color_new_name("hot");
g.gtk_style_properties_map_color(x, "hot", r);
const mix = g.gtk_symbolic_color_new_mix(name, t, 0.25),
  alpha = g.gtk_symbolic_color_new_alpha(mix, 0.5);
print(g.gtk_symbolic_color_to_string(alpha));
color(g.gtk_symbolic_color_resolve(alpha, x));
g.gtk_style_properties_clear(x);
print(g.gtk_style_properties_lookup_color(x, "hot") === r ? 1 : 0);
const theme = g.gtk_css_provider_get_named("Adwaita", null);
g.gtk_style_context_add_provider(c, theme, 800);
for (const key of [
  "theme_fg_color",
  "theme_bg_color",
  "theme_selected_bg_color",
  "theme_selected_fg_color",
  "theme_base_color",
  "theme_text_color"
]) {
  color(g.gtk_style_context_lookup_color(c, key));
}
