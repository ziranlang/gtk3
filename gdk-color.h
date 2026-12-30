#ifndef ZIRAN_GDK_COLOR_H
#define ZIRAN_GDK_COLOR_H

// Independent ZX record adapter for GTK 3.24.49 gdkrgba.c and deprecated/gdkcolor.c
// (LGPL-2.1+). Reuse the SDK color core and palette (BSD-3-Clause). As in the
// GTK chooser, expand Pango 1.56 RGB digits by repeating their high bits.
#include "../color/names.h"
#include "../color/ziran_color.h"
#include <errno.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <ziran_value.h>
#include <zx.h>

extern zx_value gdk_rgba_parse(zx_value spec);
extern zx_value gdk_color_parse(zx_value spec);
extern zx_value gdk_rgba_to_string(zx_value rgba);
extern zx_value gdk_color_to_string(zx_value color);
extern zx_value gdk_rgba_copy(zx_value rgba);
extern zx_value gdk_color_copy(zx_value color);
extern void gdk_rgba_free(zx_value rgba);
extern void gdk_color_free(zx_value color);
extern double gdk_rgba_hash(zx_value rgba);
extern double gdk_color_hash(zx_value color);
extern zx_value gdk_rgba_equal(zx_value a, zx_value b);
extern zx_value gdk_color_equal(zx_value a, zx_value b);

static int gdkc_rgb16(const char *s, double *channels) {
  if (*s != '#') {
    size_t length = strlen(s);
    if (!length || s[length - 1] == ' ') {
      return 0;
    }
    int rgb = zx_color_named(s, 1);
    if (rgb < 0) {
      return 0;
    }
    for (int i = 0; i < 3; ++i) {
      channels[i] = ((rgb >> (16 - 8 * i)) & 255) * 257;
    }
    return 1;
  }
  size_t n = strlen(++s);
  if (!n || n > 12 || n % 3) {
    return 0;
  }
  int bits = n / 3 * 4;
  for (int i = 0; i < 3; ++i) {
    unsigned x = 0;
    for (int j = 0; j < bits; j += 4) {
      int c = *s++;
      if (c >= '0' && c <= '9') {
        x = x * 16 + c - '0';
      } else if ((c | 32) >= 'a' && (c | 32) <= 'f') {
        x = x * 16 + (c | 32) - 'a' + 10;
      } else {
        return 0;
      }
    }
    x <<= 16 - bits;
    for (int shift = bits; shift < 16; shift *= 2) {
      x |= x >> shift;
    }
    channels[i] = x;
  }
  return 1;
}

static char *gdkc_spaces(char *s) {
  while (*s == ' ') {
    ++s;
  }
  return s;
}

static int gdkc_function(char *s, double *channels) {
  int count = s[3] == 'a' ? 4 : 3;
  s = gdkc_spaces(s + count);
  for (int i = 0; i < count; ++i) {
    if (*s != (i ? ',' : '(')) {
      return 0;
    }
    ++s;
    char *end;
    errno = 0;
    double value = strtod(s, &end);
    if (end == s || errno == ERANGE || !isfinite(value)) {
      return 0;
    }
    s = gdkc_spaces(end);
    if (i < 3) {
      int percent = *s == '%';
      value /= percent ? 100.0 : 255.0;
      if (percent) {
        s = gdkc_spaces(s + 1);
      }
    }
    channels[i] = zx_color_clamp(value);
  }
  return *s == ')' && !*gdkc_spaces(s + 1);
}

// Return the output record on success and null on failure, like other GDK out
// parameters.
static Value gdkc_parse(Value spec, int rgba) {
  char *s = zxv_utf8(spec);
  double c[4] = {0, 0, 0, 1};
  int functional = rgba && !strncmp(s, "rgb", 3);
  int ok = functional ? gdkc_function(s, c) : gdkc_rgb16(s, c);
  free(s);
  if (!ok) {
    return zx_null();
  }
  if (!rgba) {
    return zx_props("pixel", 0, "red", c[0], "green", c[1], "blue", c[2]);
  }
  double divisor = functional ? 1 : 65535;
  return zx_props("red", c[0] / divisor, "green", c[1] / divisor, "blue",
                  c[2] / divisor, "alpha", c[3]);
}

static Value gdkc_parse_color(Value spec) {
  return gdkc_parse(spec, 0);
}

static Value gdkc_parse_rgba(Value spec) {
  return gdkc_parse(spec, 1);
}

static Value gdkc_color_string(Value v) {
  char text[14];
  snprintf(text, sizeof text, "#%04x%04x%04x", (unsigned)zx_number(zx_get(v, "red")),
           (unsigned)zx_number(zx_get(v, "green")),
           (unsigned)zx_number(zx_get(v, "blue")));
  return zxv_string(text);
}

static int gdkc_byte(Value channel) {
  return (int)(zx_color_clamp(zx_number(channel)) * 255 + .5);
}

// ZX printf supports fixed decimal output. GTK uses six significant digits,
// switching to scientific notation below 1e-4 after rounding.
static void gdkc_alpha(char *out, double a) {
  int exponent = 0;
  double mantissa = a;
  while (mantissa > 0 && mantissa < 1) {
    mantissa *= 10;
    --exponent;
  }
  if (exponent < -4) {
    snprintf(out, 32, "%.5f", mantissa);
    if (out[0] == '1' && out[1] == '0') {
      ++exponent;
      strcpy(out, "1.0");
    }
    if (exponent == -4) {
      strcpy(out, "0.0001");
      return;
    }
  } else {
    snprintf(out, 32, "%.*f", 5 - exponent, a);
  }
  size_t n = strlen(out);
  while (n && out[n - 1] == '0') {
    --n;
  }
  if (n && out[n - 1] == '.') {
    --n;
  }
  out[n] = 0;
  if (exponent < -4) {
    snprintf(out + n, 32 - n, "e-%02d", -exponent);
  }
}

static Value gdkc_rgba_string(Value v) {
  char text[64];
  int r = gdkc_byte(zx_get(v, "red")), g = gdkc_byte(zx_get(v, "green")),
      b = gdkc_byte(zx_get(v, "blue"));
  double alpha = zx_number(zx_get(v, "alpha"));
  if (alpha > .999) {
    snprintf(text, sizeof text, "rgb(%d,%d,%d)", r, g, b);
  } else {
    char opacity[32];
    gdkc_alpha(opacity, zx_color_clamp(alpha));
    snprintf(text, sizeof text, "rgba(%d,%d,%d,%s)", r, g, b, opacity);
  }
  return zxv_string(text);
}

static Value gdkc_color_copy(Value v) {
  return zx_props("pixel", zx_get(v, "pixel"), "red", zx_get(v, "red"), "green",
                  zx_get(v, "green"), "blue", zx_get(v, "blue"));
}

static Value gdkc_rgba_copy(Value v) {
  return zx_props("red", zx_get(v, "red"), "green", zx_get(v, "green"), "blue",
                  zx_get(v, "blue"), "alpha", zx_get(v, "alpha"));
}

static void gdkc_release(Value v) {
  Value keys = zxv_property_keys(v);
  for (int i = 0; i < zxv_length(keys); ++i) {
    zx_set(v, zx_get(keys, i), zxv_undefined());
  }
}

static int gdkc_same_rgb(Value a, Value b) {
  return zx_number(zx_get(a, "red")) == zx_number(zx_get(b, "red")) &&
         zx_number(zx_get(a, "green")) == zx_number(zx_get(b, "green")) &&
         zx_number(zx_get(a, "blue")) == zx_number(zx_get(b, "blue"));
}

static Value gdkc_color_equal(Value a, Value b) {
  return zx_bool(gdkc_same_rgb(a, b));
}

static Value gdkc_rgba_equal(Value a, Value b) {
  return zx_bool(gdkc_same_rgb(a, b) &&
                 zx_number(zx_get(a, "alpha")) == zx_number(zx_get(b, "alpha")));
}

static double gdkc_hash(Value v, int rgba) {
  double scale = rgba ? 65535 : 1;
  uint32_t r = zx_number(zx_get(v, "red")) * scale;
  uint32_t g = zx_number(zx_get(v, "green")) * scale;
  uint32_t b = zx_number(zx_get(v, "blue")) * scale;
  uint32_t tail = rgba ? (uint32_t)(zx_number(zx_get(v, "alpha")) * scale) : b;
  uint32_t hash = r + (g << 11) + (b << 22) + (tail >> 6);
  return (double)hash;
}

static double gdkc_color_hash(Value v) {
  return gdkc_hash(v, 0);
}

static double gdkc_rgba_hash(Value v) {
  return gdkc_hash(v, 1);
}

// ZX requires exports directly in zx_module_init. Expand at the call site.
#define register_gdk_color()                                                           \
  zxv_export("gdk_color_parse", zxv_callback(gdkc_parse_color));                       \
  zxv_export("gdk_rgba_parse", zxv_callback(gdkc_parse_rgba));                         \
  zxv_export("gdk_color_to_string", zxv_callback(gdkc_color_string));                  \
  zxv_export("gdk_rgba_to_string", zxv_callback(gdkc_rgba_string));                    \
  zxv_export("gdk_color_copy", zxv_callback(gdkc_color_copy));                         \
  zxv_export("gdk_rgba_copy", zxv_callback(gdkc_rgba_copy));                           \
  zxv_export("gdk_color_free", zxv_callback(gdkc_release));                            \
  zxv_export("gdk_rgba_free", zxv_callback(gdkc_release));                             \
  zxv_export("gdk_color_equal", zxv_callback(gdkc_color_equal));                       \
  zxv_export("gdk_rgba_equal", zxv_callback(gdkc_rgba_equal));                         \
  zxv_export("gdk_color_hash", zxv_callback(gdkc_color_hash));                         \
  zxv_export("gdk_rgba_hash", zxv_callback(gdkc_rgba_hash))
#endif
