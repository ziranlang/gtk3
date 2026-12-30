import { write_stylesheet } from "./styles-fixture.c";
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

function section(s: any) {
  while (s) {
    print(
      g.gtk_css_section_get_section_type(s),
      g.gtk_css_section_get_start_line(s),
      g.gtk_css_section_get_start_position(s),
      g.gtk_css_section_get_end_line(s),
      g.gtk_css_section_get_end_position(s),
      g.gtk_css_section_get_file(s) ? 1 : 0
    );
    s = g.gtk_css_section_get_parent(s);
  }
}

const handler = g.g_signal_connect(
  p,
  "parsing-error",
  (_p: any, s: any, error: any) => {
    print(error.code);
    section(s);
  },
  null
);
print(g.gtk_css_provider_load_from_data(p, "button { color: nope; }", -1) ? 1 : 0);
g.g_signal_handler_disconnect(p, handler);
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
section(g.gtk_style_context_get_section(c, "color"));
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
color(g.gtk_symbolic_color_resolve(g.gtk_symbolic_color_new_shade(r, 0.6), x));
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
g.gtk_style_context_remove_provider(c, theme);
g.gtk_style_context_add_provider(c, p, 900);
write_stylesheet();
const path = "styles.css";
print(g.gtk_css_provider_load_from_path(p, path) ? 1 : 0);
print(g.gtk_css_provider_load_from_file(p, { path: path }) ? 1 : 0);
section(g.gtk_style_context_get_section(c, "padding-left"));
const values = g.gtk_style_context_get(c, 0, ["min-height", "color"]);
print(g.gtk_style_context_get_style(c, "focus-line-width"), values["min-height"]);
color(values.color);
g.gtk_style_properties_set(x, 0, { color: red });
color(g.gtk_style_properties_get(x, 0, "color"));
print(g.gtk_widget_style_get(w, "focus-line-width"));
print(
  g.gtk_style_provider_get_style_property(
    p,
    g.gtk_widget_get_path(w),
    0,
    "focus-line-width"
  )
);
g.gtk_widget_reset_style(w);
g.gtk_style_context_invalidate(c);
g.gtk_style_context_reset_widgets(s);
box(g.gtk_style_context_get_padding(c, 0));
g.gtk_widget_show(w);
const style = g.gtk3_render_widget(w).props.style;
if (!style.includes("color:rgb(101,67,33);") || !style.includes("padding-left:9px;")) {
  throw new Error(style);
}
const dark = g.gtk_css_provider_get_named("Adwaita", "dark");
g.gtk_style_context_add_provider(c, dark, 950);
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
const parent = g.gtk_box_new(1, 0),
  label = g.gtk_label_new("Text");
g.gtk_container_add(parent, label);
g.gtk_widget_set_name(parent, "parent");
const child = g.gtk_widget_get_style_context(label);
g.gtk_css_provider_load_from_data(
  q,
  "box#parent {color: #334455;} box > label {padding:2px 3px;}",
  -1
);
g.gtk_style_context_add_provider_for_screen(s, q, 900);
color(g.gtk_style_context_get_color(child, 0));
box(g.gtk_style_context_get_padding(child, 0));
g.gtk_style_context_remove_provider_for_screen(s, q);
g.gtk_css_provider_load_from_data(
  q,
  "@define-color test #806040; label {color:lighter(@test); background-color: darker(@test);}",
  -1
);
g.gtk_style_context_add_provider(child, q, 900);
color(g.gtk_style_context_get_color(child, 0));
color(g.gtk_style_context_get_background_color(child, 0));
