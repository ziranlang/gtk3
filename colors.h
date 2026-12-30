// GTK 3.24 color records have value semantics. Keep normalized RGBA internally
// and convert only at the legacy GdkColor boundaries.
#include "../color/ziran_color.h"
#include "../color/names.h"
#include <stdio.h>
#include <stdlib.h>

static Value colors_rgba(double r, double g, double b, double a) {
  return zx_props("red", r, "green", g, "blue", b, "alpha", a);
}

static Value colors_rgb16(Value c, double bias) {
  return zx_props("pixel", 0, "red", floor(zx_number(zx_get(c, "red")) * 65535 + bias),
                  "green", floor(zx_number(zx_get(c, "green")) * 65535 + bias), "blue",
                  floor(zx_number(zx_get(c, "blue")) * 65535 + bias));
}

static Value colors_from16(Value c, Value old) {
  return colors_rgba(
      zx_number(zx_get(c, "red")) / 65535, zx_number(zx_get(c, "green")) / 65535,
      zx_number(zx_get(c, "blue")) / 65535, zx_number(zx_get(old, "alpha")));
}

static Value colors_init(Value v, Value type, int button) {
  zx_set(v, "gtkClass", type);
  control_init(v);
  zx_set(v, "gtk_rgba", colors_rgba(!button, !button, !button, 1));
  zx_set(v, "gtk_use_alpha", zx_bool(!button));
  return v;
}

static Value api_color_button_new(void) {
  return colors_init(button_new(), zx("GtkColorButton"), 1);
}

static Value api_color_button_get_title(Value v) {
  return control_get(v, zx("gtk_title"), zx("Pick a Color"));
}

static void api_color_button_set_title(Value v, Value title) {
  control_set(v, zx("gtk_title"), title);
}

static Value api_color_chooser_widget_new(void) {
  Value v = colors_init(box_new(1, 0), zx("GtkColorChooserWidget"), 0);
  Value last = zx_get(environment(), "selectedColor");
  if (zxv_truth(last)) {
    zx_set(v, "gtk_rgba", record_copy(last));
  }
  return v;
}

static Value api_color_chooser_dialog_new(Value title, Value parent) {
  Value v = api_dialog_new_with_buttons(title, parent, 0,
                                        zx_list("Cancel", -6, "Select", -5));
  zx_set(v, "gtkClass", "GtkColorChooserDialog");
  Value child = api_color_chooser_widget_new();
  add_child(api_dialog_get_content_area(v), child);
  zx_set(v, "chooser", child);
  return v;
}

static Value api_color_chooser_get_use_alpha(Value v) {
  v = control_get(v, zx("chooser"), v);
  return zx_get(v, "gtk_use_alpha");
}

static void api_color_chooser_set_use_alpha(Value v, Value enabled) {
  v = control_get(v, zx("chooser"), v);
  control_set(v, zx("gtk_use_alpha"), zx_bool(zxv_truth(enabled)));
}

static Value api_color_button_get_use_alpha(Value v) {
  return api_color_chooser_get_use_alpha(v);
}

static void api_color_button_set_use_alpha(Value v, Value enabled) {
  api_color_chooser_set_use_alpha(v, enabled);
}

static Value api_color_chooser_get_rgba(Value v) {
  v = control_get(v, zx("chooser"), v);
  Value c = record_copy(zx_get(v, "gtk_rgba"));
  if (!zxv_truth(api_color_chooser_get_use_alpha(v)) &&
      !zx_equal(zx_get(v, "gtkClass"), "GtkColorButton")) {
    zx_set(c, "alpha", 1);
  }
  return c;
}

static void api_color_chooser_set_rgba(Value v, Value c) {
  v = control_get(v, zx("chooser"), v);
  if (zx_equal(zx_get(v, "gtkClass"), "GtkColorChooserWidget")) {
    zx_set(environment(), "selectedColor", record_copy(c));
  }
  control_set(v, zx("gtk_rgba"), record_copy(c));
}

static void api_color_chooser_add_palette(Value v, double orientation, double per_line,
                                          double count, Value colors) {
  v = control_get(v, zx("chooser"), v);
  Value palettes = zx_get(v, "palettes");
  if (!zxv_truth(palettes) || !zxv_truth(colors)) {
    palettes = zx_array();
    zx_set(v, "palettes", palettes);
  }
  if (!zxv_truth(colors)) {
    return;
  }
  Value entries = zx_array();
  for (int i = 0; i < count && i < zxv_length(colors); i++) {
    zxv_append(entries, record_copy(zx_get(colors, i)));
  }
  zxv_append(palettes, zx_props("orientation", orientation, "colors_per_line", per_line,
                                "colors", entries));
  invalidate_paint(v);
}

static Value api_color_button_get_rgba(Value v) {
  return api_color_chooser_get_rgba(v);
}

static void api_color_button_set_rgba(Value v, Value c) {
  api_color_chooser_set_rgba(v, c);
}

static Value api_color_button_get_color(Value v) {
  return colors_rgb16(zx_get(v, "gtk_rgba"), 0);
}

static void api_color_button_set_color(Value v, Value c) {
  api_color_button_set_rgba(v, colors_from16(c, zx_get(v, "gtk_rgba")));
}

static double api_color_button_get_alpha(Value v) {
  return floor(zx_number(zx_get(zx_get(v, "gtk_rgba"), "alpha")) * 65535);
}

static void api_color_button_set_alpha(Value v, double a) {
  Value c = api_color_button_get_rgba(v);
  zx_set(c, "alpha", a / 65535);
  api_color_button_set_rgba(v, c);
}

static Value api_color_button_new_with_color(Value c) {
  Value v = api_color_button_new();
  api_color_button_set_color(v, c);
  return v;
}

static Value api_color_button_new_with_rgba(Value c) {
  Value v = api_color_button_new();
  api_color_button_set_rgba(v, c);
  return v;
}

static Value api_color_selection_new(void) {
  Value v = colors_init(box_new(1, 0), zx("GtkColorSelection"), 0);
  zx_set(v, "previous", colors_rgba(1, 1, 1, 1));
  zx_set(v, "gtk_has_opacity_control", zx_bool(1));
  return v;
}

static Value api_color_selection_get_has_palette(Value v) {
  return control_get(v, zx("gtk_has_palette"), zx_bool(0));
}

static void api_color_selection_set_has_palette(Value v, Value on) {
  control_set(v, zx("gtk_has_palette"), zx_bool(zxv_truth(on)));
}

static Value api_color_selection_get_has_opacity_control(Value v) {
  return zx_get(v, "gtk_has_opacity_control");
}

static void api_color_selection_set_has_opacity_control(Value v, Value on) {
  control_set(v, zx("gtk_has_opacity_control"), zx_bool(zxv_truth(on)));
}

static Value api_color_selection_dialog_new(Value title) {
  Value v = api_dialog_new_with_buttons(title, zx_null(), 0,
                                        zx_list("Cancel", -6, "OK", -5, "Help", -11)),
        s = api_color_selection_new();
  zx_set(v, "gtkClass", "GtkColorSelectionDialog");
  api_color_selection_set_has_opacity_control(s, zx_bool(0));
  zx_set(v, "selection", s);
  add_child(api_dialog_get_content_area(v), s);
  return v;
}

static Value api_color_selection_dialog_get_color_selection(Value v) {
  return zx_get(v, "selection");
}

static Value api_color_selection_is_adjusting(Value v) {
  return control_get(v, zx("adjusting"), zx_bool(0));
}

static Value colors_selection_get(Value v, Value key) {
  Value c = record_copy(zx_get(v, key));
  if (!zxv_truth(api_color_selection_get_has_opacity_control(v))) {
    zx_set(c, "alpha", 1);
  }
  return c;
}

static Value api_color_selection_get_current_rgba(Value v) {
  return colors_selection_get(v, zx("gtk_rgba"));
}

static Value api_color_selection_get_previous_rgba(Value v) {
  return colors_selection_get(v, zx("previous"));
}

static Value api_color_selection_get_current_color(Value v) {
  return colors_rgb16(zx_get(v, "gtk_rgba"), .5);
}

static Value api_color_selection_get_previous_color(Value v) {
  return colors_rgb16(zx_get(v, "previous"), .5);
}

static double api_color_selection_get_current_alpha(Value v) {
  return floor(
      zx_number(zx_get(api_color_selection_get_current_rgba(v), "alpha")) * 65535 + .5);
}

static double api_color_selection_get_previous_alpha(Value v) {
  return floor(zx_number(zx_get(api_color_selection_get_previous_rgba(v), "alpha")) *
                   65535 +
               .5);
}

// The first color and first explicit alpha independently seed the old swatch.
static void colors_current(Value v, Value c, Value flag) {
  zx_set(v, "gtk_rgba", c);
  if (!zxv_truth(zx_get(v, flag))) {
    zx_set(v, "previous", record_copy(c));
    zx_set(v, flag, zx_bool(1));
  }
  invalidate_paint(v);
  dispatch(v, zx("color-changed"), 0, zx_null(), zx_null(), zx_null());
}

static void api_color_selection_set_current_rgba(Value v, Value c) {
  colors_current(v, record_copy(c), zx("hasColor"));
}

static void api_color_selection_set_current_color(Value v, Value c) {
  colors_current(v, colors_from16(c, zx_get(v, "gtk_rgba")), zx("hasColor"));
}

static void api_color_selection_set_current_alpha(Value v, double a) {
  Value c = record_copy(zx_get(v, "gtk_rgba"));
  zx_set(c, "alpha", a / 65535);
  colors_current(v, c, zx("hasAlpha"));
}

static void api_color_selection_set_previous_rgba(Value v, Value c) {
  zx_set(v, "hasColor", zx_bool(1));
  control_set(v, zx("previous"), record_copy(c));
}

static void api_color_selection_set_previous_color(Value v, Value c) {
  api_color_selection_set_previous_rgba(v, colors_from16(c, zx_get(v, "previous")));
}

static void api_color_selection_set_previous_alpha(Value v, double a) {
  zx_set(v, "hasAlpha", zx_bool(1));
  zx_set(zx_get(v, "previous"), "alpha", a / 65535);
  invalidate_paint(v);
}

// GdkColor palettes accept 4, 8, 12 or 16 bits per component. Pango
// replicates the high bits rather than rounding a normalized channel.
static Value colors_parse(const char *s) {
  if (*s != '#') {
    int rgb = zx_color_named(s, 1);
    return rgb < 0 ? zx_null() : colors_rgb16(css_rgb(rgb), .5);
  }
  size_t n = strlen(++s);
  if (!n || n > 12 || n % 3) {
    return zx_null();
  }
  int bits = n / 3 * 4, channels[3];
  for (int i = 0; i < 3; i++) {
    int v = 0;
    for (int j = 0; j < bits; j += 4) {
      int digit = css_hex(*s++);
      if (digit < 0) {
        return zx_null();
      }
      v = v * 16 + digit;
    }
    int x = v << (16 - bits);
    for (int shift = bits; shift < 16; shift *= 2) {
      x |= x >> shift;
    }
    channels[i] = x;
  }
  return zx_props("pixel", 0, "red", channels[0], "green", channels[1], "blue",
                  channels[2]);
}

static Value api_color_selection_palette_from_string(Value text) {
  char *buf = zxv_utf8(text), *s = buf;
  Value out = zx_array();
  while (s) {
    char *end = strchr(s, ':');
    if (end) {
      *end++ = 0;
    }
    Value c = colors_parse(s);
    if (!zxv_truth(c)) {
      out = zx_null();
      break;
    }
    zxv_append(out, c);
    s = end;
  }
  free(buf);
  return out;
}

static Value api_color_selection_palette_to_string(Value colors, double n) {
  Value out = zx("");
  for (int i = 0; i < n && i < zxv_length(colors); i++) {
    Value c = zx_get(colors, i);
    char buf[9];
    snprintf(buf, sizeof buf, "%s#%02X%02X%02X", i ? ":" : "",
             ((unsigned)metric(c, zx("red")) >> 8) & 255,
             ((unsigned)metric(c, zx("green")) >> 8) & 255,
             ((unsigned)metric(c, zx("blue")) >> 8) & 255);
    out = zx_join(out, zxv_string(buf));
  }
  return out;
}

static void colors_default_palette(Value screen, Value colors, double n) {
  api_settings_set_string_property(
      api_settings_get_for_screen(screen), zx("gtk-color-palette"),
      api_color_selection_palette_to_string(colors, n), zx("GtkColorSelection"));
}

static Value api_color_selection_set_change_palette_with_screen_hook(Value hook) {
  Value env = environment(),
        old = control_get(env, zx("paletteHook"), zxv_callback(colors_default_palette));
  zx_set(env, "paletteHook", hook);
  return old;
}

static Value colors_hsv(double h, double s, double v) {
  return zx_props("h", h, "s", s, "v", v);
}

static Value api_hsv_new(void) {
  Value v = widget();
  zx_set(v, "gtkClass", "GtkHSV");
  zx_set(v, "hsv", colors_hsv(0, 0, 0));
  zx_set(v, "size", 100);
  zx_set(v, "ring_width", 10);
  return v;
}

static Value api_hsv_get_color(Value v) {
  return record_copy(zx_get(v, "hsv"));
}

static void api_hsv_set_color(Value v, double h, double s, double b) {
  if (h >= 0 && h <= 1 && s >= 0 && s <= 1 && b >= 0 && b <= 1) {
    zx_set(v, "hsv", colors_hsv(h, s, b));
    invalidate_paint(v);
    dispatch(v, zx("changed"), 0, zx_null(), zx_null(), zx_null());
  }
}

static Value api_hsv_get_metrics(Value v) {
  return zx_props("size", zx_get(v, "size"), "ring_width", zx_get(v, "ring_width"));
}

static void api_hsv_set_metrics(Value v, double size, double width) {
  if (width > 0 && size > 2 * width) {
    zx_set(v, "size", size);
    zx_set(v, "ring_width", width);
    invalidate_paint(v);
  }
}

static Value api_hsv_is_adjusting(Value v) {
  return control_get(v, zx("adjusting"), zx_bool(0));
}

static Value api_rgb_to_hsv(double r, double g, double b) {
  double c[3] = {r, g, b}, out[3];
  zx_color_convert(ZX_RGB_TO_HSV, c, out);
  return colors_hsv(out[0], out[1], out[2]);
}

static Value api_hsv_to_rgb(double h, double s, double v) {
  double c[3] = {h, s, v}, out[3];
  if (!zx_color_convert(ZX_HSV_TO_RGB, c, out)) {
    return zx_null();
  }
  return zx_props("r", out[0], "g", out[1], "b", out[2]);
}

static Value api_gradient_new_linear(double x0, double y0, double x1, double y1) {
  return zx_props("type", "linear", "x0", x0, "y0", y0, "x1", x1, "y1", y1, "stops",
                  zx_array());
}

static Value api_gradient_new_radial(double x0, double y0, double r0, double x1,
                                     double y1, double r1) {
  Value v = api_gradient_new_linear(x0, y0, x1, y1);
  zx_set(v, "type", "radial");
  zx_set(v, "r0", r0);
  zx_set(v, "r1", r1);
  return v;
}

static void api_gradient_add_color_stop(Value v, double offset, Value color) {
  zxv_append(zx_get(v, "stops"),
             zx_props("offset", offset, "color", record_copy(color)));
}

static Value colors_position(Value n, int vertical) {
  double x = zx_number(n);
  if (x == 0) {
    return vertical ? zx("top") : zx("left");
  }
  if (x == 1) {
    return vertical ? zx("bottom") : zx("right");
  }
  return x == .5 ? zx("center") : zxv_to_string(n);
}

static Value api_gradient_to_string(Value v) {
  Value type = zx_get(v, "type"), s = zx_join("-gtk-gradient (", type),
        stops = zx_get(v, "stops");
  for (int i = 0; i < 2; i++) {
    s = zx_join(s, ", ", colors_position(zx_get(v, i ? zx("x1") : zx("x0")), 0), " ",
                colors_position(zx_get(v, i ? zx("y1") : zx("y0")), 1));
    if (zx_equal(type, "radial")) {
      s = zx_join(s, ", ", zxv_to_string(zx_get(v, i ? zx("r1") : zx("r0"))));
    }
  }
  for (int i = 0; i < zxv_length(stops); i++) {
    Value stop = zx_get(stops, i), offset = zx_get(stop, "offset");
    double x = zx_number(offset);
    Value prefix = x == 0   ? zx("from (")
                   : x == 1 ? zx("to (")
                            : zx_join("color-stop (", zxv_to_string(offset), ", ");
    s = zx_join(s, ", ", prefix, api_symbolic_color_to_string(zx_get(stop, "color")),
                ")");
  }
  return zx_join(s, ")");
}

// Preserve insertion order in the CSS source. Cairo exposes stops sorted by
// clamped offset, including stable ordering when several offsets coincide.
static Value colors_pattern(Value v, Value props, int context) {
  Value pattern = record_copy(v), stops = zx_get(v, "stops"), out = zx_array();
  for (int i = 0; i < zxv_length(stops); i++) {
    Value stop = zx_get(stops, i),
          c = api_symbolic_color_resolve(zx_get(stop, "color"), props);
    if (!zxv_truth(c)) {
      if (!context) {
        return zx_null();
      }
      c = colors_rgba(0, 0, 0, 0);
    }
    double offset = zx_color_clamp(metric(stop, zx("offset")));
    int j = zxv_length(out);
    while (j > 0 && metric(zx_get(out, j - 1), zx("offset")) > offset) {
      j--;
    }
    zxv_splice(out, j, 0, zx_list(zx_props("offset", offset, "color", c)));
  }
  zx_set(pattern, "stops", out);
  return pattern;
}

static Value api_gradient_resolve(Value v, Value props) {
  return colors_pattern(v, props, 0);
}

static Value api_gradient_resolve_for_context(Value v, Value context) {
  return colors_pattern(v, zx_props("colors", css_context_colors(context)), 1);
}
