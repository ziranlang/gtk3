// Independent adapter for GTK 3.24.49 GDK (LGPL-2.1+). Reuse ZX display,
// window and event records and the BSD-3-Clause text core. Atoms are shared
// across displays. Property elements are unsigned numbers. Report storage
// lengths using GTK's LP64 ABI (format 32 occupies a long per element).
// Ownership and events are local to the ZX display. External client transfers,
// server timestamp arbitration and COMPOUND_TEXT need a host provider. Only
// STRING (Latin-1 code units) and UTF8_STRING are decoded here.
#include "../text/encoding.h"
static Value gdksel_names;

static void gdksel_init(void) {
  if (zxv_truth(gdksel_names)) {
    return;
  }
  gdksel_names = zx_array();
  zxv_append(gdksel_names, zx("NONE"));
  zxv_append(gdksel_names, zx("PRIMARY"));
  zxv_append(gdksel_names, zx("SECONDARY"));
  zxv_append(gdksel_names, zx("ARC"));
  zxv_append(gdksel_names, zx("ATOM"));
  zxv_append(gdksel_names, zx("BITMAP"));
  zxv_append(gdksel_names, zx("CARDINAL"));
  zxv_append(gdksel_names, zx("COLORMAP"));
  zxv_append(gdksel_names, zx("CURSOR"));
  zxv_append(gdksel_names, zx("CUT_BUFFER0"));
  zxv_append(gdksel_names, zx("CUT_BUFFER1"));
  zxv_append(gdksel_names, zx("CUT_BUFFER2"));
  zxv_append(gdksel_names, zx("CUT_BUFFER3"));
  zxv_append(gdksel_names, zx("CUT_BUFFER4"));
  zxv_append(gdksel_names, zx("CUT_BUFFER5"));
  zxv_append(gdksel_names, zx("CUT_BUFFER6"));
  zxv_append(gdksel_names, zx("CUT_BUFFER7"));
  zxv_append(gdksel_names, zx("DRAWABLE"));
  zxv_append(gdksel_names, zx("FONT"));
  zxv_append(gdksel_names, zx("INTEGER"));
  zxv_append(gdksel_names, zx("PIXMAP"));
  zxv_append(gdksel_names, zx("POINT"));
  zxv_append(gdksel_names, zx("RECTANGLE"));
  zxv_append(gdksel_names, zx("RESOURCE_MANAGER"));
  zxv_append(gdksel_names, zx("RGB_COLOR_MAP"));
  zxv_append(gdksel_names, zx("RGB_BEST_MAP"));
  zxv_append(gdksel_names, zx("RGB_BLUE_MAP"));
  zxv_append(gdksel_names, zx("RGB_DEFAULT_MAP"));
  zxv_append(gdksel_names, zx("RGB_GRAY_MAP"));
  zxv_append(gdksel_names, zx("RGB_GREEN_MAP"));
  zxv_append(gdksel_names, zx("RGB_RED_MAP"));
  zxv_append(gdksel_names, zx("STRING"));
  zxv_append(gdksel_names, zx("VISUALID"));
  zxv_append(gdksel_names, zx("WINDOW"));
  zxv_append(gdksel_names, zx("WM_COMMAND"));
  zxv_append(gdksel_names, zx("WM_HINTS"));
  zxv_append(gdksel_names, zx("WM_CLIENT_MACHINE"));
  zxv_append(gdksel_names, zx("WM_ICON_NAME"));
  zxv_append(gdksel_names, zx("WM_ICON_SIZE"));
  zxv_append(gdksel_names, zx("WM_NAME"));
  zxv_append(gdksel_names, zx("WM_NORMAL_HINTS"));
  zxv_append(gdksel_names, zx("WM_SIZE_HINTS"));
  zxv_append(gdksel_names, zx("WM_ZOOM_HINTS"));
  zxv_append(gdksel_names, zx("MIN_SPACE"));
  zxv_append(gdksel_names, zx("NORM_SPACE"));
  zxv_append(gdksel_names, zx("MAX_SPACE"));
  zxv_append(gdksel_names, zx("END_SPACE"));
  zxv_append(gdksel_names, zx("SUPERSCRIPT_X"));
  zxv_append(gdksel_names, zx("SUPERSCRIPT_Y"));
  zxv_append(gdksel_names, zx("SUBSCRIPT_X"));
  zxv_append(gdksel_names, zx("SUBSCRIPT_Y"));
  zxv_append(gdksel_names, zx("UNDERLINE_POSITION"));
  zxv_append(gdksel_names, zx("UNDERLINE_THICKNESS"));
  zxv_append(gdksel_names, zx("STRIKEOUT_ASCENT"));
  zxv_append(gdksel_names, zx("STRIKEOUT_DESCENT"));
  zxv_append(gdksel_names, zx("ITALIC_ANGLE"));
  zxv_append(gdksel_names, zx("X_HEIGHT"));
  zxv_append(gdksel_names, zx("QUAD_WIDTH"));
  zxv_append(gdksel_names, zx("WEIGHT"));
  zxv_append(gdksel_names, zx("POINT_SIZE"));
  zxv_append(gdksel_names, zx("RESOLUTION"));
  zxv_append(gdksel_names, zx("COPYRIGHT"));
  zxv_append(gdksel_names, zx("NOTICE"));
  zxv_append(gdksel_names, zx("FONT_NAME"));
  zxv_append(gdksel_names, zx("FAMILY_NAME"));
  zxv_append(gdksel_names, zx("FULL_NAME"));
  zxv_append(gdksel_names, zx("CAP_HEIGHT"));
  zxv_append(gdksel_names, zx("WM_CLASS"));
  zxv_append(gdksel_names, zx("WM_TRANSIENT_FOR"));
  zxv_append(gdksel_names, zx("CLIPBOARD"));
}

static double gdksel_atom(Value name) {
  gdksel_init();
  int i = zxv_index(gdksel_names, name, 0);
  if (i >= 0) {
    return i;
  }
  i = zxv_length(gdksel_names);
  zxv_append(gdksel_names, name);
  return i;
}

// GDK interns locally even if only_if_exists is true.
static double gdksel_intern(Value name, Value only_if_exists) {
  return gdksel_atom(name);
}

static Value gdksel_name(double id) {
  gdksel_init();
  return id >= 0 && id < zxv_length(gdksel_names) ? zx_get(gdksel_names, id)
                                                  : zx_null();
}

static Value gdksel_map(Value object, Value key) {
  Value m = zx_get(object, key);
  if (!zxv_truth(m)) {
    m = zx_object();
    zx_set(object, key, m);
  }
  return m;
}

static Value gdksel_window(Value w) {
  return zxv_truth(w) ? w : gd_default_root();
}

static void gdksel_property_event(Value w, double atom, int state) {
  if (gw_num(w, zx("events")) & 65536) {
    Value e = zx_props("type", PROPERTY_NOTIFY_EVENT, "window", w, "atom", atom,
                       "state", state, "time", 0);
    display_put_event(gw_get_display(w), e);
  }
}

static void gdksel_delete(Value window, double property) {
  Value w = gdksel_window(window);
  if (gw_dead(w)) {
    return;
  }
  Value m = gdksel_map(w, zx("_properties"));
  if (zxv_truth(zx_get(m, property))) {
    zxv_delete_property(m, zxv_to_string(zxv_number(property)));
    gdksel_property_event(w, property, 1);
  }
}

static void gdksel_change(Value window, double property, double type, double format,
                          double mode, Value data, double nelements) {
  Value w = gdksel_window(window);
  if (gw_dead(w) || !property || !type ||
      (format != 8 && format != 16 && format != 32) || mode < 0 || mode > 2 ||
      nelements < 0 || nelements > zxv_length(data)) {
    return;
  }
  Value m = gdksel_map(w, zx("_properties")), old = zx_get(m, property),
        before = zx_array();
  if (mode && zxv_truth(old)) {
    if (gd_number(old, zx("type")) != type || gd_number(old, zx("format")) != format) {
      return;
    }
    before = zx_get(old, "data");
  }
  Value out = mode == 2 ? gd_list(before) : zx_array();
  for (int i = 0; i < nelements; i++) {
    double n = zx_number(zx_get(data, i));
    double range = format == 8 ? 256 : format == 16 ? 65536 : 4294967296.0;
    zxv_append(out, zxv_number(n - floor(n / range) * range));
  }
  if (mode == 1) {
    for (int i = 0; i < zxv_length(before); i++) {
      zxv_append(out, zx_get(before, i));
    }
  }
  zx_set(m, property, zx_props("type", type, "format", format, "data", out));
  gdksel_property_event(w, property, 0);
}

static Value gdksel_get(Value window, double property, double type, double offset,
                        double length, Value remove) {
  Value w = gdksel_window(window);
  if (gw_dead(w) || offset < 0 || length < 0) {
    return zx_null();
  }
  Value p = zx_get(gdksel_map(w, zx("_properties")), property);
  if (!zxv_truth(p)) {
    return zx_null();
  }
  double actual = gd_number(p, zx("type")), format = gd_number(p, zx("format"));
  if (type && type != actual) {
    return zx_null();
  }
  // XGetWindowProperty offsets are words, GDK lengths are bytes rounded up.
  Value data = zx_get(p, "data"), result = zx_array();
  double first = offset * 32 / format,
         end = first + floor((length + 3) / 4) * 32 / format, n = zxv_length(data);
  if (first > n) {
    return zx_null();
  }
  for (double i = first; i < end && i < n; i++) {
    zxv_append(result, zx_get(data, i));
  }
  if (zxv_truth(remove) && end >= n) {
    gdksel_delete(w, property);
  }
  return zx_props("actual_property_type", actual, "actual_format", format,
                  "actual_length", zxv_length(result) * (format == 32 ? 8 : format / 8),
                  "data", result);
}

static Value gdksel_owner(Value display, double selection) {
  if (!zxv_truth(display) || zxv_truth(zx_get(display, "closed"))) {
    return zx_null();
  }
  Value w = zx_get(gdksel_map(display, zx("_owners")), selection);
  return gw_dead(w) ? zx_null() : w;
}

static Value gdksel_default_owner(double selection) {
  return gdksel_owner(gd_default_display(), selection);
}

static Value gdksel_set(Value display, Value owner, double selection, double time,
                        Value send_event) {
  if (!selection || !zxv_truth(display) || zxv_truth(zx_get(display, "closed")) ||
      (zxv_truth(owner) &&
       (gw_dead(owner) || !zx_equal(gw_get_display(owner), display)))) {
    return zx_bool(0);
  }
  Value old = gdksel_owner(display, selection);
  zx_set(gdksel_map(display, zx("_owners")), selection, owner);
  if (zxv_truth(send_event) && zxv_truth(old) && !zx_equal(old, owner)) {
    display_put_event(display, zx_props("type", SELECTION_CLEAR_EVENT, "window", old,
                                        "selection", selection, "time", time));
  }
  return zx_bool(1);
}

static Value gdksel_default_set(Value owner, double selection, double time,
                                Value send_event) {
  return gdksel_set(gd_default_display(), owner, selection, time, send_event);
}

static void gdksel_notify(Value display, Value requestor, double selection,
                          double target, double property, double time) {
  if (gw_dead(requestor) || !zx_equal(display, gw_get_display(requestor))) {
    return;
  }
  // GTK 3.24.49 X11 exposes the target atom for a None property.
  if (!property) {
    property = target;
  }
  Value e = zx_props("type", SELECTION_NOTIFY_EVENT, "window", requestor, "requestor",
                     requestor, "selection", selection, "target", target, "property",
                     property);
  zx_set(e, "time", time);
  display_put_event(display, e);
}

static void gdksel_default_notify(Value requestor, double selection, double target,
                                  double property, double time) {
  gdksel_notify(gd_default_display(), requestor, selection, target, property, time);
}

static void gdksel_convert(Value requestor, double selection, double target,
                           double time) {
  if (gw_dead(requestor)) {
    return;
  }
  Value d = gw_get_display(requestor), owner = gdksel_owner(d, selection);
  if (!zxv_truth(owner)) {
    gdksel_notify(d, requestor, selection, target, 0, time);
    return;
  }
  Value e = zx_props("type", SELECTION_REQUEST_EVENT, "window", owner, "requestor",
                     requestor, "selection", selection, "target", target, "property",
                     gdksel_atom(zx("GDK_SELECTION")));
  zx_set(e, "time", time);
  display_put_event(d, e);
}

static Value gdksel_read(Value requestor) {
  if (gw_dead(requestor)) {
    return zx_null();
  }
  Value p = gdksel_get(requestor, gdksel_atom(zx("GDK_SELECTION")), 0, 0, 2147483647,
                       zx_bool(0));
  if (!zxv_truth(p)) {
    return zx_null();
  }
  return zx_props("type", zx_get(p, "actual_property_type"), "format",
                  zx_get(p, "actual_format"), "length", zx_get(p, "actual_length"),
                  "data", zx_get(p, "data"));
}

// STRING is represented by Latin-1 code units. Escape non-Latin scalars
// and normalize CR and CRLF, as in GDK's X11 selection conversion.
static Value gdksel_target(Value text) {
  double n = zxv_length(text);
  if (n > 214748364) {
    return zx_null();
  }
  char *s = malloc((size_t)n * 10 + 1);
  if (!s) {
    return zx_null();
  }
  size_t j = 0;
  for (double i = 0; i < n;) {
    unsigned c = zx_text_scalar(text, &i, n);
    if (!c) {
      break;
    }
    if (c == 13) {
      if (i < n && zxv_char_code(text, i) == 10) {
        i++;
      }
      c = 10;
    }
    if ((c < 32 && c != 9 && c != 10) || (c >= 127 && c < 160)) {
      continue;
    }
    if (c > 255) {
      j += snprintf(s + j, 11, c > 65535 ? "\\U%08x" : "\\u%04x", c);
    } else {
      j += zx_text_utf8_sequence(c, (unsigned char *)s + j);
    }
  }
  s[j] = 0;
  Value out = zxv_string(s);
  free(s);
  return out;
}

static Value gdksel_text(Value display, double encoding, double format, Value text,
                         double length) {
  if (!zxv_truth(display) || format != 8 || length < 0 || length > zxv_length(text) ||
      length > 1073741823 ||
      (encoding != 31 && encoding != gdksel_atom(zx("UTF8_STRING")))) {
    return zx_null();
  }
  Value out = zx_array();
  unsigned char *s = malloc((size_t)length * 2 + 1);
  if (!s) {
    return zx_null();
  }
  size_t j = 0;
  for (int i = 0; i < length; i++) {
    unsigned char c = (unsigned char)zx_number(zx_get(text, i));
    if (c) {
      if (encoding == 31) {
        j += zx_text_utf8_sequence(c, s + j);
      } else {
        s[j++] = c;
      }
    }
    if (!c || i + 1 == length) {
      s[j] = 0;
      if (zx_text_utf8_valid(s, j)) {
        zxv_append(out, zxv_string((char *)s));
      }
      j = 0;
    }
  }
  free(s);
  return out;
}

extern double gdk_atom_intern(zx_value name, zx_value only_if_exists);
extern double gdk_atom_intern_static_string(zx_value name);
extern zx_value gdk_atom_name(double id);
extern void gdk_property_change(zx_value window, double property, double type,
                                double format, double mode, zx_value data,
                                double nelements);
extern zx_value gdk_property_get(zx_value window, double property, double type,
                                 double offset, double length, zx_value remove);
extern void gdk_property_delete(zx_value window, double property);
extern zx_value gdk_selection_owner_get(double selection);
extern zx_value gdk_selection_owner_get_for_display(zx_value display, double selection);
extern zx_value gdk_selection_owner_set(zx_value owner, double selection, double time,
                                        zx_value send_event);
extern zx_value gdk_selection_owner_set_for_display(zx_value display, zx_value owner,
                                                    double selection, double time,
                                                    zx_value send_event);
extern void gdk_selection_convert(zx_value requestor, double selection, double target,
                                  double time);
extern zx_value gdk_selection_property_get(zx_value requestor);
extern void gdk_selection_send_notify(zx_value requestor, double selection,
                                      double target, double property, double time);
extern void gdk_selection_send_notify_for_display(zx_value display, zx_value requestor,
                                                  double selection, double target,
                                                  double property, double time);
extern zx_value gdk_utf8_to_string_target(zx_value text);
extern zx_value gdk_text_property_to_utf8_list_for_display(zx_value display,
                                                           double encoding,
                                                           double format, zx_value text,
                                                           double length);
#define register_gdk_selection()                                                       \
  zxv_export("GDK_NONE", zxv_number(0));                                               \
  zxv_export("GDK_PROP_MODE_REPLACE", zxv_number(0));                                  \
  zxv_export("GDK_PROP_MODE_PREPEND", zxv_number(1));                                  \
  zxv_export("GDK_PROP_MODE_APPEND", zxv_number(2));                                   \
  zxv_export("GDK_SELECTION_PRIMARY", zxv_number(1));                                  \
  zxv_export("GDK_SELECTION_SECONDARY", zxv_number(2));                                \
  zxv_export("GDK_SELECTION_CLIPBOARD", zxv_number(69));                               \
  zxv_export("GDK_TARGET_BITMAP", zxv_number(5));                                      \
  zxv_export("GDK_TARGET_COLORMAP", zxv_number(7));                                    \
  zxv_export("GDK_TARGET_DRAWABLE", zxv_number(17));                                   \
  zxv_export("GDK_TARGET_PIXMAP", zxv_number(20));                                     \
  zxv_export("GDK_TARGET_STRING", zxv_number(31));                                     \
  zxv_export("GDK_SELECTION_TYPE_ATOM", zxv_number(4));                                \
  zxv_export("GDK_SELECTION_TYPE_BITMAP", zxv_number(5));                              \
  zxv_export("GDK_SELECTION_TYPE_COLORMAP", zxv_number(7));                            \
  zxv_export("GDK_SELECTION_TYPE_DRAWABLE", zxv_number(17));                           \
  zxv_export("GDK_SELECTION_TYPE_INTEGER", zxv_number(19));                            \
  zxv_export("GDK_SELECTION_TYPE_PIXMAP", zxv_number(20));                             \
  zxv_export("GDK_SELECTION_TYPE_WINDOW", zxv_number(33));                             \
  zxv_export("GDK_SELECTION_TYPE_STRING", zxv_number(31));                             \
  zxv_export("gdk_atom_intern", zxv_callback(gdksel_intern));                          \
  zxv_export("gdk_atom_intern_static_string", zxv_callback(gdksel_atom));              \
  zxv_export("gdk_atom_name", zxv_callback(gdksel_name));                              \
  zxv_export("gdk_property_change", zxv_callback(gdksel_change));                      \
  zxv_export("gdk_property_get", zxv_callback(gdksel_get));                            \
  zxv_export("gdk_property_delete", zxv_callback(gdksel_delete));                      \
  zxv_export("gdk_selection_owner_get", zxv_callback(gdksel_default_owner));           \
  zxv_export("gdk_selection_owner_get_for_display", zxv_callback(gdksel_owner));       \
  zxv_export("gdk_selection_owner_set", zxv_callback(gdksel_default_set));             \
  zxv_export("gdk_selection_owner_set_for_display", zxv_callback(gdksel_set));         \
  zxv_export("gdk_selection_convert", zxv_callback(gdksel_convert));                   \
  zxv_export("gdk_selection_property_get", zxv_callback(gdksel_read));                 \
  zxv_export("gdk_selection_send_notify", zxv_callback(gdksel_default_notify));        \
  zxv_export("gdk_selection_send_notify_for_display", zxv_callback(gdksel_notify));    \
  zxv_export("gdk_utf8_to_string_target", zxv_callback(gdksel_target));                \
  zxv_export("gdk_text_property_to_utf8_list_for_display", zxv_callback(gdksel_text))
