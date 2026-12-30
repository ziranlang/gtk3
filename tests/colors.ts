import * as g from "ziran/gtk3/view";
import { print } from "ziran";

function rgba(c: any) {
  print(
    Math.round(c.red * 65535),
    Math.round(c.green * 65535),
    Math.round(c.blue * 65535),
    Math.round(c.alpha * 65535)
  );
}

function selection(s: any) {
  print(
    g.gtk_color_selection_get_has_opacity_control(s) ? 1 : 0,
    g.gtk_color_selection_get_has_palette(s) ? 1 : 0,
    g.gtk_color_selection_get_current_alpha(s),
    g.gtk_color_selection_get_previous_alpha(s),
    g.gtk_color_selection_is_adjusting(s) ? 1 : 0
  );
  rgba(g.gtk_color_selection_get_current_rgba(s));
  rgba(g.gtk_color_selection_get_previous_rgba(s));
  const now = g.gtk_color_selection_get_current_color(s),
    old = g.gtk_color_selection_get_previous_color(s);
  print(now.red, now.green, old.green, old.blue);
}

function chooser(b: any) {
  print("chooser", g.gtk_color_chooser_get_use_alpha(b) ? 1 : 0);
  rgba(g.gtk_color_chooser_get_rgba(b));
}

function button(b: any) {
  const k = g.gtk_color_button_get_color(b);
  print(
    g.gtk_color_button_get_title(b),
    g.gtk_color_button_get_use_alpha(b) ? 1 : 0,
    g.gtk_color_button_get_alpha(b),
    k.red,
    k.green,
    k.blue
  );
  rgba(g.gtk_color_button_get_rgba(b));
  chooser(b);
}

const c = { red: 0.1, green: 0.5, blue: 0.9, alpha: 0.25 },
  k = { pixel: 0, red: 123, green: 30000, blue: 60000 };
button(g.gtk_color_button_new());
const b = g.gtk_color_button_new_with_rgba(c);
button(b);
g.gtk_color_button_set_color(b, k);
button(b);
g.gtk_color_button_set_alpha(b, 1234);
g.gtk_color_button_set_use_alpha(b, true);
g.gtk_color_button_set_title(b, "Sky");
button(b);
const other = g.gtk_color_button_new_with_color(k);
button(other);
g.gtk_color_button_set_rgba(other, c);
button(other);
const d = g.gtk_color_chooser_dialog_new("pick", null);
g.gtk_color_chooser_set_rgba(d, c);
chooser(d);

function paletteHook(screen: any, colors: any, n: number) {
  g.gtk_settings_set_string_property(
    g.gtk_settings_get_for_screen(screen),
    "gtk-color-palette",
    g.gtk_color_selection_palette_to_string(colors, n),
    "test"
  );
}

const prev = g.gtk_color_selection_set_change_palette_with_screen_hook(paletteHook);
print(
  "hook",
  prev ? 1 : 0,
  g.gtk_color_selection_set_change_palette_with_screen_hook(prev) === paletteHook
    ? 1
    : 0
);
const w = g.gtk_color_chooser_widget_new();
chooser(w);
g.gtk_color_chooser_add_palette(w, 0, 1, 1, [c]);
g.gtk_color_chooser_set_rgba(w, c);
g.gtk_color_chooser_set_use_alpha(w, false);
chooser(w);
g.gtk_color_chooser_set_use_alpha(w, true);
chooser(w);
let s = g.gtk_color_selection_new();
selection(s);
g.gtk_color_selection_set_current_rgba(s, c);
selection(s);
g.gtk_color_selection_set_current_alpha(s, 2345);
selection(s);
g.gtk_color_selection_set_has_opacity_control(s, true);
selection(s);
g.gtk_color_selection_set_previous_alpha(s, 4321);
g.gtk_color_selection_set_current_color(s, k);
selection(s);
g.gtk_color_selection_set_previous_rgba(s, c);
g.gtk_color_selection_set_has_opacity_control(s, false);
selection(s);
selection(
  g.gtk_color_selection_dialog_get_color_selection(
    g.gtk_color_selection_dialog_new("pick")
  )
);
s = g.gtk_color_selection_new();
g.gtk_color_selection_set_current_alpha(s, 123);
g.gtk_color_selection_set_current_color(s, k);
selection(s);
g.gtk_color_selection_set_current_rgba(s, c);
selection(s);
g.gtk_color_selection_set_previous_color(s, k);
g.gtk_color_selection_set_current_alpha(s, 333);
selection(s);
g.gtk_color_selection_set_has_palette(s, true);
g.gtk_color_selection_set_has_opacity_control(s, false);
g.gtk_color_selection_set_current_alpha(s, 555);
g.gtk_color_selection_set_has_opacity_control(s, true);
selection(s);
for (const text of [
  "#abc:red:#abcd67893456:Light Blue",
  "#123456:#123456789",
  "green:gray:purple",
  "#123456789",
  "rgb(255,0,0)",
  "gray50",
  "bad",
  "red:",
  ""
]) {
  const colors = g.gtk_color_selection_palette_from_string(text);
  if (colors) {
    print(
      colors.length,
      g.gtk_color_selection_palette_to_string(colors, colors.length),
      colors[0].red
    );
  } else {
    print("invalid");
  }
}
const h = g.gtk_hsv_new();
let m = g.gtk_hsv_get_metrics(h),
  a = g.gtk_hsv_get_color(h);
print(m.size, m.ring_width, a.h, a.s, a.v, g.gtk_hsv_is_adjusting(h) ? 1 : 0);
g.gtk_hsv_set_color(h, 0.75, 0.5, 0.8);
g.gtk_hsv_set_metrics(h, 120, 12);
m = g.gtk_hsv_get_metrics(h);
a = g.gtk_hsv_get_color(h);
print(m.size, m.ring_width, a.h, a.s, a.v);
const rgb = g.gtk_hsv_to_rgb(a.h, a.s, a.v);
print(Math.round(rgb.r * 1e9), Math.round(rgb.g * 1e9), Math.round(rgb.b * 1e9));
a = g.gtk_rgb_to_hsv(rgb.r, rgb.g, rgb.b);
print(Math.round(a.h * 1e9), Math.round(a.s * 1e9), Math.round(a.v * 1e9));
const grad = g.gtk_gradient_new_linear(0, 0, 1, 1),
  l = g.gtk_symbolic_color_new_literal(c);
g.gtk_gradient_add_color_stop(grad, 0, l);
g.gtk_gradient_add_color_stop(grad, 0.375, l);
g.gtk_gradient_add_color_stop(grad, 1, l);
print(g.gtk_gradient_to_string(grad));
const p = g.gtk_style_properties_new();
print(g.gtk_gradient_resolve(grad, p).stops.length);
const radial = g.gtk_gradient_new_radial(0.5, 0.5, 0, 0.25, 1, 0.75);
print(g.gtk_gradient_to_string(radial));
g.gtk_gradient_add_color_stop(radial, 0.5, g.gtk_symbolic_color_new_name("test"));
print(g.gtk_gradient_to_string(radial));
print(g.gtk_gradient_resolve(radial, p) ? 1 : 0);
const pattern = g.gtk_gradient_resolve_for_context(
  radial,
  g.gtk_widget_get_style_context(b)
);
print(pattern.stops.length, pattern.stops[0].offset);
rgba(pattern.stops[0].color);
