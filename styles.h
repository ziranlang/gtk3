// GTK 3.24.49 (LGPL-2.1+) defines the cascade and symbolic color semantics.
// Its GObject parser cannot run inside ZX. Share the BSD Ziran color tables
// and HLS conversion with the other adapters, and use the existing widget path.
#include "../color/names.h"
#include "../color/ziran_color.h"
#include <stdlib.h>

static Value css_rgba(double r, double g, double b, double a) {
  return zx_props("red", zx_color_clamp(r), "green", zx_color_clamp(g), "blue",
                  zx_color_clamp(b), "alpha", zx_color_clamp(a));
}

static Value css_rgb(int rgb) {
  return css_rgba((rgb >> 16) / 255., ((rgb >> 8) & 255) / 255., (rgb & 255) / 255., 1);
}

static Value css_byte(double n) {
  return zxv_to_string(zx((int)(255 * n + .5)));
}

static Value css_color_text(Value v) {
  Value rgb =
      zx_join(css_byte(metric(v, zx("red"))), ",", css_byte(metric(v, zx("green"))),
              ",", css_byte(metric(v, zx("blue"))));
  double a = metric(v, zx("alpha"));
  return a == 1 ? zx_join("rgb(", rgb, ")")
                : zx_join("rgba(", rgb, ",", zxv_to_string(zx(a)), ")");
}

static Value api_symbolic_color_new_literal(Value v) {
  return zx_props("kind", "literal", "value", record_copy(v));
}

static Value api_symbolic_color_new_name(Value n) {
  return zx_props("kind", "name", "value", n);
}

static Value api_symbolic_color_new_alpha(Value v, double f) {
  return zx_props("kind", "alpha", "value", v, "factor", f);
}

static Value api_symbolic_color_new_shade(Value v, double f) {
  return zx_props("kind", "shade", "value", v, "factor", f);
}

static Value api_symbolic_color_new_mix(Value v, Value other, double f) {
  return zx_props("kind", "mix", "value", v, "other", other, "factor", f);
}

static Value api_symbolic_color_to_string(Value c) {
  Value k = zx_get(c, "kind"), v = zx_get(c, "value");
  if (zx_equal(k, "literal")) {
    return css_color_text(v);
  }
  if (zx_equal(k, "name")) {
    return zx_join("@", v);
  }
  Value text = api_symbolic_color_to_string(v);
  if (zx_equal(k, "mix")) {
    text = zx_join(text, ", ", api_symbolic_color_to_string(zx_get(c, "other")));
  }
  return zx_join(k, "(", text, ", ", zxv_to_string(zx_get(c, "factor")), ")");
}

static Value css_resolve(Value c, Value colors, int depth) {
  if (!zxv_truth(c) || depth > 32) {
    return zx_null();
  }
  Value k = zx_get(c, "kind"), v = zx_get(c, "value");
  if (zx_equal(k, "literal")) {
    return record_copy(v);
  }
  if (zx_equal(k, "name")) {
    return css_resolve(zx_get(colors, v), colors, depth + 1);
  }
  if (!zxv_truth(k)) {
    return c;
  }
  Value x = css_resolve(v, colors, depth + 1);
  if (!zxv_truth(x)) {
    return zx_null();
  }
  double f = metric(c, zx("factor")), a = metric(x, zx("alpha"));
  double rgb[3] = {metric(x, zx("red")), metric(x, zx("green")), metric(x, zx("blue"))};
  if (zx_equal(k, "alpha")) {
    a *= f;
  } else if (zx_equal(k, "shade")) {
    double hls[3];
    zx_color_convert(ZX_RGB_TO_HLS, rgb, hls);
    hls[1] = zx_color_clamp(hls[1] * f);
    hls[2] = zx_color_clamp(hls[2] * f);
    zx_color_convert(ZX_HLS_TO_RGB, hls, rgb);
  } else {
    Value y = css_resolve(zx_get(c, "other"), colors, depth + 1);
    if (!zxv_truth(y)) {
      return zx_null();
    }
    rgb[0] += f * (metric(y, zx("red")) - rgb[0]);
    rgb[1] += f * (metric(y, zx("green")) - rgb[1]);
    rgb[2] += f * (metric(y, zx("blue")) - rgb[2]);
    a += f * (metric(y, zx("alpha")) - a);
  }
  return css_rgba(rgb[0], rgb[1], rgb[2], a);
}

static Value api_symbolic_color_resolve(Value c, Value props) {
  return css_resolve(c, zxv_truth(props) ? zx_get(props, "colors") : zx_object(), 0);
}

static Value api_style_properties_new(void) {
  return zx_props("gtkClass", "GtkStyleProperties", "colors", zx_object(), "entries",
                  zx_array());
}

static void api_style_properties_map_color(Value p, Value n, Value c) {
  zx_set(zx_get(p, "colors"), n, c);
  invalidate_paint(p);
}

static Value api_style_properties_lookup_color(Value p, Value n) {
  return control_get(zx_get(p, "colors"), n, zx_null());
}

static int css_entry(Value p, Value n, int state, int exact) {
  Value entries = zx_get(p, "entries");
  int best = -1, index = -1;
  for (int i = 0; i < zxv_length(entries); i++) {
    Value e = zx_get(entries, i);
    int flags = metric(e, zx("state"));
    if (zx_equal(zx_get(e, "name"), n) && flags > best &&
        (flags == state || (!exact && (flags & state) == flags))) {
      index = i;
      best = flags;
    }
  }
  return index;
}

static void api_style_properties_unset_property(Value p, Value n, double state) {
  int i = css_entry(p, n, state, 1);
  if (i >= 0) {
    zxv_splice(zx_get(p, "entries"), i, 1, zxv_undefined());
    invalidate_paint(p);
  }
}

static void api_style_properties_set_property(Value p, Value n, double state, Value v) {
  api_style_properties_unset_property(p, n, state);
  zxv_append(zx_get(p, "entries"), zx_props("name", n, "state", state, "value", v));
  invalidate_paint(p);
}

static Value api_style_properties_get_property(Value p, Value n, double state) {
  int i = css_entry(p, n, state, 0);
  return i < 0 ? zx_null() : zx_get(zx_get(zx_get(p, "entries"), i), "value");
}

static void api_style_properties_clear(Value p) {
  zx_set(p, "entries", zx_array());
  invalidate_paint(p);
}

static void api_style_properties_merge(Value p, Value src, Value replace) {
  if (zx_equal(p, src)) {
    return;
  }
  Value colors = zx_get(src, "colors"), keys = zxv_property_keys(colors);
  for (int i = 0; i < zxv_length(keys); i++) {
    Value n = zx_get(keys, i);
    if (zxv_truth(replace) || !zxv_truth(api_style_properties_lookup_color(p, n))) {
      api_style_properties_map_color(p, n, zx_get(colors, n));
    }
  }
  Value entries = zx_get(src, "entries");
  for (int i = 0; i < zxv_length(entries); i++) {
    Value e = zx_get(entries, i), n = zx_get(e, "name");
    int state = metric(e, zx("state"));
    if (zxv_truth(replace) || css_entry(p, n, state, 1) < 0) {
      if (zxv_truth(replace) && !state) {
        Value a = zx_get(p, "entries");
        for (int j = zxv_length(a) - 1; j >= 0; j--) {
          if (zx_equal(zx_get(zx_get(a, j), "name"), n)) {
            zxv_splice(a, j, 1, zxv_undefined());
          }
        }
      }
      api_style_properties_set_property(p, n, state, zx_get(e, "value"));
    }
  }
}

static int css_space(int c) {
  return c == ' ' || c == '\t' || c == '\n' || c == '\r' || c == '\f';
}

static int css_ident(int c) {
  return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') ||
         c == '-' || c == '_' || c < 0;
}

static Value css_part(char *s, int a, int b) {
  while (a < b && css_space(s[a])) {
    a++;
  }
  while (b > a && css_space(s[b - 1])) {
    b--;
  }
  char end = s[b];
  s[b] = 0;
  Value v = zxv_string(s + a);
  s[b] = end;
  return v;
}

static int css_hex(int c) {
  return c >= '0' && c <= '9'   ? c - '0'
         : c >= 'a' && c <= 'f' ? c - 'a' + 10
         : c >= 'A' && c <= 'F' ? c - 'A' + 10
                                : -1;
}

static Value css_parse_color(char *s, int depth) {
  if (depth > 24) {
    return zx_null();
  }
  int n = strlen(s);
  if (s[0] == '@' && n > 1) {
    return api_symbolic_color_new_name(zxv_string(s + 1));
  }
  if (s[0] == '#' && (n == 4 || n == 7 || n == 10 || n == 13)) {
    int digits = (n - 1) / 3;
    double rgb[3];
    for (int i = 0; i < 3; i++) {
      int x = 0;
      for (int j = 0; j < digits; j++) {
        int h = css_hex(s[1 + i * digits + j]);
        if (h < 0) {
          return zx_null();
        }
        x = x * 16 + h;
      }
      rgb[i] = (double)x / ((1 << (4 * digits)) - 1);
    }
    return api_symbolic_color_new_literal(css_rgba(rgb[0], rgb[1], rgb[2], 1));
  }
  if (!strcmp(s, "transparent")) {
    return api_symbolic_color_new_literal(css_rgba(0, 0, 0, 0));
  }
  int i = 0;
  while (css_ident(s[i])) {
    i++;
  }
  if (!s[i]) {
    int rgb = zx_color_named(s, 1);
    return rgb < 0 ? zx_null() : api_symbolic_color_new_literal(css_rgb(rgb));
  }
  if (s[i] != '(' || s[n - 1] != ')') {
    return zx_null();
  }
  Value fn = css_part(s, 0, i), args = zx_array();
  int start = ++i, level = 0;
  for (; i < n; i++) {
    if (s[i] == '(') {
      level++;
    }
    if ((s[i] == ',' && !level) || i == n - 1) {
      zxv_append(args, css_part(s, start, i));
      start = i + 1;
    }
    if (s[i] == ')') {
      level--;
    }
  }
  int count = zxv_length(args);
  if ((zx_equal(fn, "rgb") && count == 3) || (zx_equal(fn, "rgba") && count == 4)) {
    double channels[4] = {0, 0, 0, 1};
    for (int j = 0; j < count; j++) {
      Value arg = zx_get(args, j);
      int len = zxv_length(arg);
      int percent = len && zxv_char_code(arg, len - 1) == '%';
      if (percent) {
        arg = zxv_units(arg, 0, len - 1);
      }
      double x = zx_number(arg);
      if (!zxv_length(arg) || x != x) {
        return zx_null();
      }
      channels[j] = x / (percent ? 100. : j == 3 ? 1. : 255.);
    }
    return api_symbolic_color_new_literal(
        css_rgba(channels[0], channels[1], channels[2], channels[3]));
  }
  if (count == 1 && (zx_equal(fn, "lighter") || zx_equal(fn, "darker"))) {
    char *operand = zxv_utf8(zx_get(args, 0));
    Value base = css_parse_color(operand, depth + 1);
    free(operand);
    return zxv_truth(base)
               ? api_symbolic_color_new_shade(base, zx_equal(fn, "lighter") ? 1.3 : .7)
               : zx_null();
  }
  int mix = zx_equal(fn, "mix");
  if (count != (mix ? 3 : 2)) {
    return zx_null();
  }
  double f = zx_number(zx_get(args, count - 1));
  if (f != f) {
    return zx_null();
  }
  char *arg = zxv_utf8(zx_get(args, 0));
  Value x = css_parse_color(arg, depth + 1);
  free(arg);
  if (!zxv_truth(x)) {
    return zx_null();
  }
  if (mix) {
    arg = zxv_utf8(zx_get(args, 1));
    Value y = css_parse_color(arg, depth + 1);
    free(arg);
    return zxv_truth(y) ? api_symbolic_color_new_mix(x, y, f) : zx_null();
  }
  return zx_equal(fn, "alpha")   ? api_symbolic_color_new_alpha(x, f)
         : zx_equal(fn, "shade") ? api_symbolic_color_new_shade(x, f)
                                 : zx_null();
}

static Value css_color(Value text) {
  char *s = zxv_utf8(text);
  Value result = css_parse_color(s, 0);
  free(s);
  return result;
}

static Value css_words(char *s) {
  Value a = zx_array();
  int i = 0;
  while (s[i]) {
    while (css_space(s[i])) {
      i++;
    }
    int start = i, depth = 0;
    while (s[i] && (depth || !css_space(s[i]))) {
      if (s[i] == '(') {
        depth++;
      }
      if (s[i] == ')') {
        depth--;
      }
      i++;
    }
    if (i > start) {
      zxv_append(a, css_part(s, start, i));
    }
  }
  return a;
}

static Value css_side(int i) {
  return i == 0 ? zx("top") : i == 1 ? zx("right") : i == 2 ? zx("bottom") : zx("left");
}

static Value css_length(Value text) {
  int n = zxv_length(text);
  if (n > 2 && zx_equal(zxv_units(text, n - 2, n), "px")) {
    text = zxv_units(text, 0, n - 2);
  }
  double d = zx_number(text);
  return d == d && zxv_length(text) ? zx(d) : zx_null();
}

static int css_suffix(Value s, Value suffix) {
  int n = zxv_length(s), m = zxv_length(suffix);
  return n >= m && zx_equal(zxv_units(s, n - m, n), suffix);
}

static int css_declare(Value d, Value k, Value v) {
  if (!zxv_length(v)) {
    return 0;
  }
  if (zx_equal(k, "border") || zx_equal(k, "padding") || zx_equal(k, "margin") ||
      zx_equal(k, "border-width") || zx_equal(k, "border-style") ||
      zx_equal(k, "border-color")) {
    char *s = zxv_utf8(v);
    Value words = css_words(s);
    free(s);
    int n = zxv_length(words);
    if (n < 1 || n > 4) {
      return 0;
    }
    if (zx_equal(k, "border")) {
      for (int j = 0; j < n; j++) {
        Value t = zx_get(words, j);
        Value key = zxv_is_number(css_length(t)) ? zx("border-width")
                    : zxv_truth(css_color(t))    ? zx("border-color")
                                                 : zx("border-style");
        if (!css_declare(d, key, t)) {
          return 0;
        }
      }
      return 1;
    }
    for (int i = 0; i < 4; i++) {
      int j = i < n ? i : i == 3 && n >= 2 ? 1 : 0;
      Value side = css_side(i),
            key = zx_equal(k, "margin") || zx_equal(k, "padding")
                      ? zx_join(k, "-", side)
                      : zx_join("border-", side, zxv_units(k, 6, zxv_length(k)));
      if (!css_declare(d, key, zx_get(words, j))) {
        return 0;
      }
    }
    return 1;
  }
  if (zx_equal(k, "background") && zxv_truth(css_color(v))) {
    k = zx("background-color");
  }
  if (css_suffix(k, zx("color")) && !zx_equal(v, "currentColor")) {
    Value c = css_color(v);
    if (!zxv_truth(c)) {
      return 0;
    }
    v = c;
  } else if (css_suffix(k, zx("width")) || css_suffix(k, zx("height")) ||
             css_suffix(k, zx("left")) || css_suffix(k, zx("right")) ||
             css_suffix(k, zx("top")) || css_suffix(k, zx("bottom"))) {
    if (!zxv_is_number(css_length(v))) {
      return 0;
    }
  } else if (!zx_equal(k, "color") && !css_suffix(k, zx("color")) &&
             !css_suffix(k, zx("style")) && !css_suffix(k, zx("radius")) &&
             !zx_equal(k, "opacity") && !zx_equal(k, "font") &&
             !zx_equal(zxv_units(k, 0, 5), "font-") &&
             !zx_equal(zxv_units(k, 0, 10), "background") &&
             !zx_equal(k, "box-shadow") && !zx_equal(k, "text-shadow") &&
             !zx_equal(k, "transition") && !zx_equal(k, "letter-spacing") &&
             zxv_char_code(k, 0) != '-') {
    return 0;
  }
  zx_set(d, k, v);
  return 1;
}

static Value api_css_provider_new(void) {
  return zx_props("gtkClass", "GtkCssProvider", "rules", zx_array(), "colors",
                  zx_object());
}

// GTK reports zero-based byte offsets within each source line. Keep the
// line starts once per document, even when UTF-8 contains multibyte text.
static Value css_section(Value doc, Value parent, int type, int start, int end) {
  return zx_props("lines", zx_get(doc, "lines"), "file", zx_get(doc, "file"), "parent",
                  parent, "sectionType", type, "start", start, "end", end);
}

static double api_css_section_get_section_type(Value section) {
  return metric(section, zx("sectionType"));
}

static Value api_css_section_get_parent(Value section) {
  return zx_get(section, "parent");
}

static Value api_css_section_get_file(Value section) {
  return zx_get(section, "file");
}

static double css_location(Value section, Value key, int column) {
  Value lines = zx_get(section, "lines");
  int pos = metric(section, key), low = 0, high = zxv_length(lines);
  while (high - low > 1) {
    int mid = low + (high - low) / 2;
    if (zx_number(zx_get(lines, mid)) <= pos) {
      low = mid;
    } else {
      high = mid;
    }
  }
  return column ? pos - zx_number(zx_get(lines, low)) : low;
}

static double api_css_section_get_start_line(Value section) {
  return css_location(section, zx("start"), 0);
}

static double api_css_section_get_end_line(Value section) {
  return css_location(section, zx("end"), 0);
}

static double api_css_section_get_start_position(Value section) {
  return css_location(section, zx("start"), 1);
}

static double api_css_section_get_end_position(Value section) {
  return css_location(section, zx("end"), 1);
}

static int css_sheet(Value p, char *s, Value file) {
  Value lines = zx_list(zx(0));
  for (int j = 0; s[j]; j++) {
    if (s[j] == '\n') {
      zxv_append(lines, zx(j + 1));
    }
  }
  Value doc = zx_props("lines", lines, "file", file, "parent", zx_null(), "sectionType",
                       0, "start", 0, "end", 0);
  int i = 0, ok = 1;
  while (s[i]) {
    if (s[i] == '/' && s[i + 1] == '*') {
      int a = i;
      i += 2;
      while (s[i] && !(s[i] == '*' && s[i + 1] == '/')) {
        i++;
      }
      if (!s[i]) {
        return 0;
      }
      i += 2;
      while (a < i) {
        s[a++] = ' ';
      }
    } else {
      i++;
    }
  }
  i = 0;
  while (s[i]) {
    while (css_space(s[i])) {
      i++;
    }
    if (!s[i]) {
      break;
    }
    if (!strncmp(s + i, "@define-color", 13) && css_space(s[i + 13])) {
      i += 13;
      while (css_space(s[i])) {
        i++;
      }
      int a = i;
      while (css_ident(s[i])) {
        i++;
      }
      Value name = css_part(s, a, i);
      a = i;
      while (s[i] && s[i] != ';') {
        i++;
      }
      Value c = css_color(css_part(s, a, i));
      if (!s[i] || !zxv_truth(c) || !zxv_length(name)) {
        return 0;
      }
      api_style_properties_map_color(p, name, c);
      i++;
      continue;
    }
    Value selectors = zx_array(), rule = css_section(doc, doc, 4, i, i),
          sections = zx_object();
    while (1) {
      int a = i;
      while (s[i] && s[i] != ',' && s[i] != '{') {
        i++;
      }
      Value selector = css_part(s, a, i);
      if (!s[i] || !zxv_length(selector)) {
        return 0;
      }
      zxv_append(selectors, selector);
      if (s[i++] == '{') {
        break;
      }
    }
    Value d = zx_object();
    while (s[i]) {
      while (css_space(s[i]) || s[i] == ';') {
        i++;
      }
      if (s[i] == '}') {
        break;
      }
      int a = i;
      while (css_ident(s[i])) {
        i++;
      }
      int declarationStart = a;
      Value k = css_part(s, a, i);
      while (css_space(s[i])) {
        i++;
      }
      if (s[i] != ':' || !zxv_length(k)) {
        return 0;
      }
      a = ++i;
      int quote = 0, level = 0;
      while (s[i]) {
        if (quote) {
          if (s[i] == quote) {
            quote = 0;
          } else if (s[i] == '\\' && s[i + 1]) {
            i++;
          }
        } else if (s[i] == '\'' || s[i] == '"') {
          quote = s[i];
        } else if (s[i] == '(') {
          level++;
        } else if (s[i] == ')') {
          level--;
        } else if (!level && (s[i] == ';' || s[i] == '}')) {
          break;
        }
        i++;
      }
      while (a < i && css_space(s[a])) {
        a++;
      }
      Value declaration = css_section(doc, rule, 6, declarationStart, i),
            value = css_section(doc, declaration, 7, a, i), parsed = zx_object();
      if (css_declare(parsed, k, css_part(s, a, i))) {
        Value keys = zxv_property_keys(parsed);
        for (int j = 0; j < zxv_length(keys); j++) {
          Value key = zx_get(keys, j);
          zx_set(d, key, zx_get(parsed, key));
          zx_set(sections, key, value);
        }
      } else {
        zx_set(rule, "end", i);
        zx_set(doc, "end", i);
        dispatch(p, zx("parsing-error"), 2, value,
                 zx_props("code", 1, "domain", api_css_provider_error_quark(),
                          "message", zx_join("Invalid CSS value for ", k)),
                 zx_null());
        ok = 0;
      }
    }
    if (s[i] != '}') {
      return 0;
    }
    i++;
    while (css_space(s[i])) {
      i++;
    }
    zx_set(rule, "end", i);
    for (int j = 0; j < zxv_length(selectors); j++) {
      zxv_append(zx_get(p, "rules"), zx_props("selector", zx_get(selectors, j),
                                              "values", d, "sections", sections));
    }
  }
  zx_set(doc, "end", i);
  return ok;
}

static Value css_load(Value p, Value data, double length, Value file) {
  if (!zxv_is_string(data)) {
    return zx_bool(0);
  }
  char *s = zxv_utf8(data);
  if (!s) {
    return zx_bool(0);
  }
  if (length >= 0 && length < strlen(s)) {
    s[(int)length] = 0;
  }
  zx_set(p, "colors", zx_object());
  zx_set(p, "rules", zx_array());
  int ok = css_sheet(p, s, file);
  free(s);
  invalidate_paint(p);
  emit_signal(p, zx("changed"));
  return zx_bool(ok);
}

static Value api_css_provider_load_from_data(Value p, Value data, double length) {
  return css_load(p, data, length, zx_null());
}

static Value api_css_provider_to_string(Value p) {
  Value out = zx(""), colors = zx_get(p, "colors"), names = zxv_property_keys(colors),
        rules = zx_get(p, "rules");
  for (int i = 0; i < zxv_length(names); i++) {
    Value n = zx_get(names, i);
    out = zx_join(out, "@define-color ", n, " ",
                  api_symbolic_color_to_string(zx_get(colors, n)), ";\n");
  }
  for (int i = 0; i < zxv_length(rules); i++) {
    Value rule = zx_get(rules, i), d = zx_get(rule, "values"),
          keys = zxv_property_keys(d);
    out = zx_join(out, zxv_length(out) ? zx("\n") : zx(""), zx_get(rule, "selector"),
                  " {\n");
    for (int j = 0; j < zxv_length(keys); j++) {
      Value k = zx_get(keys, j);
      Value value = zx_get(d, k);
      if (!zxv_is_string(value)) {
        value = api_symbolic_color_to_string(value);
      }
      out = zx_join(out, "  ", k, ": ", value, ";\n");
    }
    out = zx_join(out, "}\n");
  }
  return out;
}

static Value api_css_provider_get_default(void) {
  Value env = environment(), p = zx_get(env, "cssDefault");
  if (!zxv_truth(p)) {
    p = api_css_provider_new();
    zx_set(env, "cssDefault", p);
  }
  return p;
}

// Named colors from GTK 3.24's Adwaita light and dark palettes.
static Value api_css_provider_get_named(Value name, Value variant) {
  Value themes = record_field(environment(), zx("themes"));
  int dark = zx_equal(variant, "dark") || zx_equal(name, "Adwaita-dark");
  Value key = zx_join(name, "/", dark ? zx("dark") : zx("light")),
        p = zx_get(themes, key);
  if (!zxv_truth(p)) {
    p = api_css_provider_new();
    zx_set(themes, key, p);
    Value colors = zx_get(p, "colors");
    zx_set(colors, "theme_fg_color",
           api_symbolic_color_new_literal(css_rgb(dark ? 0xeeeeec : 0x2e3436)));
    zx_set(colors, "theme_bg_color",
           api_symbolic_color_new_literal(css_rgb(dark ? 0x353535 : 0xf6f5f4)));
    zx_set(colors, "theme_base_color",
           api_symbolic_color_new_literal(css_rgb(dark ? 0x2d2d2d : 0xffffff)));
    zx_set(colors, "theme_text_color",
           api_symbolic_color_new_literal(css_rgb(dark ? 0xffffff : 0)));
    zx_set(colors, "theme_selected_bg_color",
           api_symbolic_color_new_literal(css_rgb(dark ? 0x15539e : 0x3584e4)));
    zx_set(colors, "theme_selected_fg_color",
           api_symbolic_color_new_literal(css_rgb(0xffffff)));
  }
  return p;
}

static Value api_style_context_get_screen(Value c) {
  Value w = zx_get(c, "widget");
  return control_get(c, zx("screen"),
                     zxv_truth(w) ? api_widget_get_screen(w)
                                  : zx_get(environment(), "screen"));
}

static void api_style_context_set_screen(Value c, Value s) {
  control_set(c, zx("screen"), s);
}

static void api_style_context_remove_provider(Value c, Value p) {
  Value a = member_list(c, zx("providers"));
  for (int i = 0; i < zxv_length(a); i++) {
    if (zx_equal(zx_get(zx_get(a, i), "provider"), p)) {
      zxv_splice(a, i, 1, zxv_undefined());
      invalidate_paint(c);
      break;
    }
  }
}

static void api_style_context_add_provider(Value c, Value p, double priority) {
  api_style_context_remove_provider(c, p);
  Value a = member_list(c, zx("providers"));
  int i = 0;
  while (i < zxv_length(a) && metric(zx_get(a, i), zx("priority")) <= priority) {
    i++;
  }
  zxv_splice(a, i, 0, zx_list(zx_props("provider", p, "priority", priority)));
  invalidate_paint(c);
}

static void api_style_context_add_provider_for_screen(Value s, Value p,
                                                      double priority) {
  api_style_context_add_provider(s, p, priority);
}

static void api_style_context_remove_provider_for_screen(Value s, Value p) {
  api_style_context_remove_provider(s, p);
}

// Merge ascending priorities, taking the local provider last on ties.
static Value css_providers(Value c) {
  Value local = member_list(c, zx("providers")),
        screen = member_list(api_style_context_get_screen(c), zx("providers")),
        all = zx_array();
  int i = 0, j = 0;
  while (i < zxv_length(local) || j < zxv_length(screen)) {
    int take = j == zxv_length(screen) ||
               (i < zxv_length(local) && metric(zx_get(local, i), zx("priority")) <
                                             metric(zx_get(screen, j), zx("priority")));
    Value e = take ? zx_get(local, i++) : zx_get(screen, j++);
    zxv_append(all, zx_get(e, "provider"));
  }
  return all;
}

static Value css_context_colors(Value c) {
  Value colors = record_copy(
            zx_get(api_css_provider_get_named(zx("Adwaita"), zx_null()), "colors")),
        all = css_providers(c);
  for (int i = 0; i < zxv_length(all); i++) {
    Value names = zx_get(zx_get(all, i), "colors"), keys = zxv_property_keys(names);
    for (int j = 0; j < zxv_length(keys); j++) {
      Value key = zx_get(keys, j);
      zx_set(colors, key, zx_get(names, key));
    }
  }
  return colors;
}

static Value api_style_context_lookup_color(Value c, Value name) {
  Value colors = css_context_colors(c);
  return css_resolve(zx_get(colors, name), colors, 0);
}

static int css_state(Value name) {
  if (zx_equal(name, "active")) {
    return 1;
  }
  if (zx_equal(name, "hover") || zx_equal(name, "prelight")) {
    return 2;
  }
  if (zx_equal(name, "selected")) {
    return 4;
  }
  if (zx_equal(name, "disabled") || zx_equal(name, "insensitive")) {
    return 8;
  }
  if (zx_equal(name, "indeterminate")) {
    return 16;
  }
  if (zx_equal(name, "focus") || zx_equal(name, "focused")) {
    return 32;
  }
  if (zx_equal(name, "backdrop")) {
    return 64;
  }
  if (zx_equal(name, "link")) {
    return 512;
  }
  if (zx_equal(name, "visited")) {
    return 1024;
  }
  if (zx_equal(name, "checked")) {
    return 2048;
  }
  if (zx_equal(name, "drop")) {
    return 4096;
  }
  return 0;
}

static Value css_node_type(Value node) {
  Value type = control_get(node, zx("type"), zx(""));
  if (zxv_truth(zx_get(node, "objectName"))) {
    return zx_get(node, "objectName");
  }
  if (zx_equal(type, "GtkToggleButton") || zx_equal(type, "GtkMenuButton")) {
    return zx("button");
  }
  if (zx_equal(type, "GtkCheckButton")) {
    return zx("checkbutton");
  }
  char *s = zxv_utf8(type);
  int start = !strncmp(s, "Gtk", 3) ? 3 : 0;
  for (int i = start; s[i]; i++) {
    if (s[i] >= 'A' && s[i] <= 'Z') {
      s[i] += 'a' - 'A';
    }
  }
  Value result = zxv_string(s + start);
  free(s);
  return result;
}

static int css_compound(char *s, int start, int end, Value node, Value ctx, int state) {
  int score = 0, i = start;
  while (i < end) {
    int prefix = s[i];
    if (prefix == '*') {
      i++;
      continue;
    }
    if (prefix == '#' || prefix == '.' || prefix == ':') {
      i++;
    }
    int a = i;
    while (i < end && css_ident(s[i])) {
      i++;
    }
    if (i == a) {
      return -1;
    }
    Value token = css_part(s, a, i);
    if (prefix == '#') {
      if (!zx_equal(zx_get(node, "name"), token)) {
        return -1;
      }
      score += 1000000;
    } else if (prefix == '.') {
      if (!zxv_truth(api_style_context_has_class(node, token)) &&
          (!zxv_truth(ctx) || !zxv_truth(api_style_context_has_class(ctx, token)))) {
        return -1;
      }
      score += 1000;
    } else if (prefix == ':') {
      if (!(state & css_state(token))) {
        return -1;
      }
      score += 1000;
    } else {
      if (!zx_equal(css_node_type(node), token)) {
        return -1;
      }
      score++;
    }
  }
  return score;
}

static int css_match(char *s, Value path, Value c, int state) {
  int end = strlen(s), last = api_widget_path_length(path) - 1, index = last, score = 0,
      direct = 1;
  if (last < 0) {
    last = index = 0;
  }
  while (end > 0) {
    int start = end;
    while (start > 0 && !css_space(s[start - 1]) && s[start - 1] != '>') {
      start--;
    }
    if (start == end) {
      return -1;
    }
    int rank = -1;
    while (index >= 0) {
      Value node = path_node(path, index);
      rank = css_compound(s, start, end, node, index == last ? c : zx_null(),
                          index == last ? state : metric(node, zx("state")));
      index--;
      if (rank >= 0 || direct) {
        break;
      }
    }
    if (rank < 0) {
      return -1;
    }
    score += rank;
    end = start;
    while (end && css_space(s[end - 1])) {
      end--;
    }
    direct = end && s[end - 1] == '>';
    if (direct) {
      end--;
      while (end && css_space(s[end - 1])) {
        end--;
      }
    }
  }
  return score;
}

static Value css_cascade_values(Value c, int state, int sections) {
  Value all = css_providers(c), out = zx_object(), path = api_style_context_get_path(c);
  if (!zxv_truth(path)) {
    path = api_widget_path_new();
  }
  for (int i = 0; i < zxv_length(all); i++) {
    Value p = zx_get(all, i), entries = zx_get(p, "entries");
    if (zxv_truth(entries)) {
      for (int j = 0; j < zxv_length(entries); j++) {
        Value k = zx_get(zx_get(entries, j), "name"),
              v = api_style_properties_get_property(p, k, state);
        if (!zx_equal(v, zx_null())) {
          zx_set(out, k, sections ? zx_null() : v);
        }
      }
      continue;
    }
    Value rules = zx_get(p, "rules"), scores = zx_object();
    for (int j = 0; j < zxv_length(rules); j++) {
      Value rule = zx_get(rules, j);
      char *s = zxv_utf8(zx_get(rule, "selector"));
      int rank = css_match(s, path, c, state);
      free(s);
      if (rank < 0) {
        continue;
      }
      Value d = zx_get(rule, "values"), keys = zxv_property_keys(d);
      for (int k = 0; k < zxv_length(keys); k++) {
        Value key = zx_get(keys, k);
        if (rank >= metric(scores, key)) {
          zx_set(scores, key, rank);
          zx_set(out, key, zx_get(sections ? zx_get(rule, "sections") : d, key));
        }
      }
    }
  }
  return out;
}

static Value css_cascade(Value c, int state) {
  return css_cascade_values(c, state, 0);
}

static Value api_style_context_get_section(Value c, Value key) {
  return control_get(css_cascade_values(c, api_style_context_get_state(c), 1), key,
                     zx_null());
}

static Value css_computed_color(Value c, Value d, Value key) {
  Value value = zx_get(d, key);
  if (zx_equal(value, "currentColor") || zx_equal(value, zxv_undefined())) {
    if (zx_equal(key, "background-color")) {
      return css_rgba(0, 0, 0, 0);
    }
    if (!zx_equal(key, "color")) {
      return css_computed_color(c, d, zx("color"));
    }
    // Foreground is inherited. Follow explicit context parents as well as
    // the live widget tree, and reject malformed cyclic parent links.
    Value seen = zx_array();
    while (zxv_truth(c) && zxv_index(seen, c, 0) < 0) {
      zxv_append(seen, c);
      Value w = zx_get(c, "widget"), up = api_style_context_get_parent(c);
      if (!zxv_truth(up) && zxv_truth(w) && zxv_truth(parent(w))) {
        up = api_widget_get_style_context(parent(w));
      }
      if (!zxv_truth(up)) {
        break;
      }
      c = up;
      Value inherited = zx_get(css_cascade(c, api_style_context_get_state(c)), "color");
      if (zxv_truth(inherited) && !zx_equal(inherited, "currentColor")) {
        return css_resolve(zxv_is_string(inherited) ? css_color(inherited) : inherited,
                           css_context_colors(c), 0);
      }
    }
    return api_style_context_lookup_color(c, zx("theme_fg_color"));
  }
  return css_resolve(zxv_is_string(value) ? css_color(value) : value,
                     css_context_colors(c), 0);
}

static Value api_style_context_get_color(Value c, double state) {
  return css_computed_color(c, css_cascade(c, state), zx("color"));
}

static Value api_style_context_get_background_color(Value c, double state) {
  return css_computed_color(c, css_cascade(c, state), zx("background-color"));
}

static Value api_style_context_get_border_color(Value c, double state) {
  return css_computed_color(c, css_cascade(c, state), zx("border-top-color"));
}

static double css_pixels(Value d, Value k) {
  Value v = zx_get(d, k);
  if (zxv_is_number(v)) {
    return zx_number(v);
  }
  if (!zxv_is_string(v)) {
    return 0;
  }
  v = css_length(v);
  return zxv_is_number(v) ? zx_number(v) : 0;
}

static Value css_box(Value d, Value kind) {
  Value result = zx_object();
  for (int i = 0; i < 4; i++) {
    Value side = css_side(i), name = zx_join(kind, "-", side);
    int border = zx_equal(kind, "border");
    double x = css_pixels(d, border ? zx_join(name, "-width") : name);
    if (border) {
      Value style = control_get(d, zx_join(name, "-style"), zx("none"));
      if (zx_equal(style, "none") || zx_equal(style, "hidden")) {
        x = 0;
      }
    }
    zx_set(result, side, (int)(x < 0 ? x - .5 : x + .5));
  }
  return result;
}

static Value api_style_context_get_padding(Value c, double state) {
  return css_box(css_cascade(c, state), zx("padding"));
}

static Value api_style_context_get_margin(Value c, double state) {
  return css_box(css_cascade(c, state), zx("margin"));
}

static Value api_style_context_get_border(Value c, double state) {
  return css_box(css_cascade(c, state), zx("border"));
}

static Value api_style_context_get_font(Value c, double state) {
  Value d = css_cascade(c, state);
  return control_get(d, zx("font"),
                     zx_join(control_get(d, zx("font-family"), zx("Sans")), " ",
                             control_get(d, zx("font-size"), zx("10"))));
}

static Value api_style_context_get_property(Value c, Value k, double state) {
  if (zx_equal(k, "font")) {
    return api_style_context_get_font(c, state);
  }
  Value d = css_cascade(c, state);
  if (css_suffix(k, zx("color"))) {
    return css_computed_color(c, d, k);
  }
  if (zx_equal(k, "margin") || zx_equal(k, "padding") || zx_equal(k, "border")) {
    return css_box(d, k);
  }
  Value v = control_get(d, k, zx_null());
  if (zxv_is_string(v)) {
    Value x = css_length(v);
    if (zxv_is_number(x)) {
      return x;
    }
  }
  return v;
}

static Value gtk_style_apply(Value v, Value style) {
  Value c = api_widget_get_style_context(v);
  observe_paint(api_style_context_get_screen(c));
  observe_paint(c);
  Value providers = css_providers(c);
  if (!zxv_length(providers)) {
    return style;
  }
  for (int i = 0; i < zxv_length(providers); i++) {
    observe_paint(zx_get(providers, i));
  }
  int state =
      zx_number(control_get(c, zx("gtk_state"), zx(api_widget_get_state_flags(v))));
  Value d = css_cascade(c, state), keys = zxv_property_keys(d);
  for (int i = 0; i < zxv_length(keys); i++) {
    Value k = zx_get(keys, i), value = zx_get(d, k);
    if (css_suffix(k, zx("color"))) {
      Value color = css_computed_color(c, d, k);
      if (!zxv_truth(color)) {
        continue;
      }
      value = css_color_text(color);
    } else if (zxv_is_number(value)) {
      value = zx_join(zxv_to_string(value), zx_equal(k, "opacity") ? zx("") : zx("px"));
    }
    if (zxv_is_string(value)) {
      style = zx_join(style, k, ":", value, ";");
    }
  }
  return style;
}

// File access follows the GtkBuilder host bridge. A GFile may carry a URI
// alone, or the path already decoded by GtkFileChooser.
static Value bx_file(Value path);

static Value api_css_provider_load_from_path(Value p, Value path) {
  if (!zxv_is_string(path)) {
    return zx_bool(0);
  }
  Value source = bx_file(path);
  return css_load(p, source, -1, zx_props("path", path));
}

static Value api_css_provider_load_from_file(Value p, Value file) {
  Value path = zx_get(file, "path");
  if (!zxv_is_string(path)) {
    path = chooser_path(chooser_file_uri(file));
  }
  return api_css_provider_load_from_path(p, path);
}

// Varargs are represented by an ordered list of requested names for reads
// and a name/value record for writes. A single name returns its scalar value.
static void api_style_properties_set_valist(Value p, double state, Value values) {
  Value keys = zxv_property_keys(values);
  for (int i = 0; i < zxv_length(keys); i++) {
    Value k = zx_get(keys, i);
    api_style_properties_set_property(p, k, state, zx_get(values, k));
  }
}

static void api_style_properties_set(Value p, double state, Value values) {
  api_style_properties_set_valist(p, state, values);
}

static Value css_style_property(Value c, Value k, double state) {
  Value path = api_style_context_get_path(c);
  Value type = zxv_truth(path) ? zx_get(path_node(path, -1), "type") : zx("GtkWidget");
  Value d = css_cascade(c, state);
  Value value =
      control_get(d, zx_join("-", type, "-", k), zx_get(d, zx_join("-GtkWidget-", k)));
  if (zxv_is_string(value)) {
    if (zx_equal(value, "true") || zx_equal(value, "false")) {
      return zx_bool(zx_equal(value, "true"));
    }
    Value x = css_length(value);
    if (zxv_is_number(x)) {
      return x;
    }
    Value color = css_color(value);
    if (zxv_truth(color)) {
      return css_resolve(color, css_context_colors(c), 0);
    }
    return value;
  }
  if (zx_equal(k, "focus-line-width") || zx_equal(k, "focus-padding")) {
    return zx(1);
  }
  if (zx_equal(k, "interior-focus")) {
    return zx_bool(1);
  }
  return zx_null();
}

static Value api_style_context_get_style_property(Value c, Value name) {
  return css_style_property(c, name, api_style_context_get_state(c));
}

static Value api_style_provider_get_style_property(Value p, Value path, double state,
                                                   Value spec) {
  Value ctx = api_style_context_new();
  api_style_context_set_path(ctx, path);
  api_style_context_set_screen(ctx, zx_object());
  api_style_context_add_provider(ctx, p, 800);
  Value name = zxv_is_string(spec) ? spec : zx_get(spec, "name");
  return css_style_property(ctx, name, state);
}

static Value css_read_many(Value obj, double state, Value keys, int mode) {
  if (!zxv_is_array(keys)) {
    if (mode == 0) {
      return api_style_properties_get_property(obj, keys, state);
    }
    if (mode == 1) {
      return api_style_context_get_property(obj, keys, state);
    }
    return api_style_context_get_style_property(obj, keys);
  }
  Value out = zx_object();
  for (int i = 0; i < zxv_length(keys); i++) {
    Value k = zx_get(keys, i);
    if (zxv_is_string(k)) {
      zx_set(out, k, css_read_many(obj, state, k, mode));
    }
  }
  return out;
}

static Value api_style_context_get_valist(Value c, double state, Value keys) {
  return css_read_many(c, state, keys, 1);
}

static Value api_style_context_get(Value c, double state, Value keys) {
  return api_style_context_get_valist(c, state, keys);
}

static Value api_style_context_get_style_valist(Value c, Value keys) {
  return css_read_many(c, 0, keys, 2);
}

static Value api_style_context_get_style(Value c, Value keys) {
  return api_style_context_get_style_valist(c, keys);
}

static Value api_style_properties_get_valist(Value p, double state, Value keys) {
  return css_read_many(p, state, keys, 0);
}

static Value api_style_properties_get(Value p, double state, Value keys) {
  return api_style_properties_get_valist(p, state, keys);
}

static Value api_widget_style_get_property(Value w, Value key) {
  return api_style_context_get_style_property(api_widget_get_style_context(w), key);
}

static Value api_widget_style_get_valist(Value w, Value keys) {
  return api_style_context_get_style_valist(api_widget_get_style_context(w), keys);
}

static Value api_widget_style_get(Value w, Value keys) {
  return api_widget_style_get_valist(w, keys);
}

static void api_style_context_invalidate(Value c) {
  invalidate_paint(c);
  emit_signal(c, zx("changed"));
  Value w = zx_get(c, "widget");
  if (zxv_truth(w)) {
    invalidate_paint(w);
    redraw(w);
    emit_signal(w, zx("style-updated"));
  }
}

static void api_widget_reset_style(Value w) {
  Value c = zx_get(w, "context");
  if (zxv_truth(c)) {
    api_style_context_invalidate(c);
  } else {
    invalidate_paint(w);
  }
  Value children = box_children(w);
  for (int i = 0; i < zxv_length(children); i++) {
    api_widget_reset_style(zx_get(children, i));
  }
}

static void api_style_context_reset_widgets(Value screen) {
  Value windows = api_window_list_toplevels();
  for (int i = 0; i < zxv_length(windows); i++) {
    Value w = zx_get(windows, i);
    if (zx_equal(screen, api_widget_get_screen(w))) {
      api_widget_reset_style(w);
    }
  }
  invalidate_paint(screen);
}

static void api_style_context_set_background(Value c, Value window) {
  zx_set(window, "background",
         api_style_context_get_background_color(c, api_style_context_get_state(c)));
  invalidate_paint(window);
}
