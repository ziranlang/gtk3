// Independent ZX adapter for the GTK 3.24.49 GDK display API (LGPL-2.1+).
static Value gd_manager;
static Value gw_new(Value parent, Value attributes, double flags);

static Value gd_copy(Value object) {
  if (!zxv_truth(object)) {
    return zx_null();
  }
  Value result = zx_object(), keys = zxv_property_keys(object);
  for (int i = 0; i < zxv_length(keys); i++) {
    Value key = zx_get(keys, i);
    zx_set(result, key, zx_get(object, key));
  }
  return result;
}

static Value gd_list(Value items) {
  Value result = zx_array();
  for (int i = 0; i < zxv_length(items); i++) {
    zxv_append(result, zx_get(items, i));
  }
  return result;
}

static Value gd_visual(Value screen, double depth, double type) {
  Value v = zx_props("screen", screen, "depth", depth, "visual_type", type,
                     "bits_per_rgb", 8, "byte_order", 0, "colormap_size", 256);
  zx_set(v, "red_mask", 16711680);
  zx_set(v, "green_mask", 65280);
  zx_set(v, "blue_mask", 255);
  return v;
}

static Value gd_pixels(double mask) {
  int shift = 0, precision = 0;
  double n = mask;
  while (n > 0 && n == 2 * floor(n / 2)) {
    shift++;
    n = n / 2;
  }
  while (n > 0 && n != 2 * floor(n / 2)) {
    precision++;
    n = floor(n / 2);
  }
  return zx_props("mask", mask, "shift", shift, "precision", precision);
}

// Host requests only inspect an existing window. Opening a display must never
// create or replace the application's window as a side effect.
static Value gd_query(Value host, Value op, int index) {
  return zxv_call1(host, zx_list(op, index, 0, zx_null()));
}

static double gd_number(Value v, Value key) {
  Value n = zx_get(v, key);
  return zxv_is_number(n) ? zx_number(n) : 0;
}

static Value gd_outputs(Value host) {
  Value items = zx_array(), count = gd_query(host, zx("monitorCount"), 0);
  if (!zxv_is_number(count) || zx_number(count) <= 0) {
    return items;
  }
  Value scale = gd_query(host, zx("scale"), 0);
  double factor = zxv_is_array(scale) ? floor(zx_number(zx_get(scale, 0)) + .5) : 1;
  for (int i = 0; i < zx_number(count); i++) {
    Value info = gd_query(host, zx("monitor"), i);
    if (!zxv_is_array(info) || zxv_length(info) < 8) {
      continue;
    }
    Value m = zx_props("x", zx_get(info, 0), "y", zx_get(info, 1), "width",
                       zx_get(info, 2), "height", zx_get(info, 3));
    zx_set(m, "width_mm", zx_get(info, 4));
    zx_set(m, "height_mm", zx_get(info, 5));
    zx_set(m, "refresh_rate", zx_number(zx_get(info, 6)) * 1000);
    zx_set(m, "model", zx_get(info, 7));
    zx_set(m, "scale_factor", factor > 0 ? factor : 1);
    zxv_append(items, m);
  }
  return items;
}

// A virtual display is opened with a caller-owned rectangle or a descriptor
// containing a monitors array. Geometry is in logical units, rate in mHz.
static Value gd_connect(Value manager, Value name) {
  int custom = zxv_truth(name) && !zxv_is_string(name);
  if (!custom && !zx_equal(name, zx_null()) && !zx_equal(name, "zx") &&
      !zx_equal(name, "zx.0")) {
    return zx_null();
  }
  Value current = zx_get(manager, "default_display");
  if (!custom && zxv_truth(current) && zxv_truth(zx_get(current, "surface"))) {
    name = zx_get(current, "surface");
    custom = 1;
  }
  if (!custom) {
    return zx_null();
  }
  Value host = zx_get(name, "host");
  Value outputs = zxv_truth(host) ? gd_outputs(host) : zx_get(name, "monitors");
  if (!zxv_is_array(outputs)) {
    outputs = zx_list(name);
  }
  if (!zxv_length(outputs)) {
    return zx_null();
  }
  Value d = zx_props("name", "zx", "closed", zx_bool(0), "double_click_time", 250,
                     "double_click_distance", 5, "monitors", zx_array());
  zx_set(d, "surface", name);
  zx_set(d, "devices", zx_get(name, "devices"));
  zx_set(d, "primary", zx_null());
  double left = 0, top = 0, right = 0, bottom = 0, scale = 1;
  for (int i = 0; i < zxv_length(outputs); i++) {
    Value item = zx_get(outputs, i);
    if (!zxv_truth(item)) {
      return zx_null();
    }
    double x = gd_number(item, zx("x")), y = gd_number(item, zx("y"));
    double w = gd_number(item, zx("width")), h = gd_number(item, zx("height"));
    if (!(w > 0 && h > 0)) {
      return zx_null();
    }
    if (i == 0 || x < left) {
      left = x;
    }
    if (i == 0 || y < top) {
      top = y;
    }
    if (i == 0 || x + w > right) {
      right = x + w;
    }
    if (i == 0 || y + h > bottom) {
      bottom = y + h;
    }
    double factor = gd_number(item, zx("scale_factor"));
    if (factor < 1) {
      factor = 1;
    }
    if (factor > scale) {
      scale = factor;
    }
    Value bounds = zx_props("x", x, "y", y, "width", w, "height", h);
    Value work = zx_get(item, "workarea");
    Value m = zx_props("display", d, "geometry", bounds, "workarea",
                       zxv_truth(work) ? gd_copy(work) : gd_copy(bounds),
                       "scale_factor", factor);
    Value model = zx_get(item, "model"), manufacturer = zx_get(item, "manufacturer");
    zx_set(m, "model", zxv_truth(model) ? model : zx_null());
    zx_set(m, "manufacturer", zxv_truth(manufacturer) ? manufacturer : zx_null());
    zx_set(m, "width_mm", gd_number(item, zx("width_mm")));
    zx_set(m, "height_mm", gd_number(item, zx("height_mm")));
    zx_set(m, "refresh_rate", gd_number(item, zx("refresh_rate")));
    zx_set(m, "subpixel_layout", gd_number(item, zx("subpixel_layout")));
    zxv_append(zx_get(d, "monitors"), m);
    if (!i || zxv_truth(zx_get(item, "primary"))) {
      zx_set(d, "primary", m);
    }
  }
  double width = right - left, height = bottom - top;
  Value primary = zx_get(d, "primary");
  double mmw = zxv_length(outputs) == 1 ? gd_number(primary, zx("width_mm")) : 0;
  double mmh = zxv_length(outputs) == 1 ? gd_number(primary, zx("height_mm")) : 0;
  double dpi = gd_number(name, zx("resolution"));
  if (zxv_is_array(zx_get(name, "monitors"))) {
    mmw = gd_number(name, zx("width_mm"));
    mmh = gd_number(name, zx("height_mm"));
  }
  Value s = zx_props("display", d, "number", 0, "width", width, "height", height,
                     "width_mm", mmw, "height_mm", mmh);
  zx_set(d, "screen", s);
  zx_set(s, "resolution", dpi > 0 ? dpi : -1);
  zx_set(s, "active_window", zx_null());
  zx_set(s, "font_options", zx_null());
  Value settings =
      zx_props("gtk-double-click-time", 250, "gtk-double-click-distance", 5);
  if (dpi > 0) {
    zx_set(settings, "gtk-xft-dpi", dpi * 1024);
  }
  zx_set(s, "settings", settings);
  Value rect = zx_props("x", left, "y", top, "width", width, "height", height);
  Value visuals = zx_array(), rgba = gd_visual(s, 32, 4), system = gd_visual(s, 24, 4);
  zxv_append(visuals, rgba);
  zxv_append(visuals, gd_visual(s, 24, 5));
  zxv_append(visuals, system);
  zx_set(s, "visuals", visuals);
  zx_set(s, "system_visual", system);
  zx_set(s, "rgba_visual", rgba);
  Value root = gd_copy(rect);
  zx_set(root, "screen", s);
  zx_set(root, "display", d);
  zx_set(root, "visual", system);
  zx_set(root, "scale_factor", scale);
  zx_set(root, "window_type", 0);
  zx_set(root, "children", zx_array());
  zx_set(root, "parent", zx_null());
  zx_set(root, "state", 1);
  zx_set(root, "events", 32768);
  zx_set(root, "native", zx_bool(1));
  zx_set(root, "accept_focus", zx_bool(0));
  zx_set(root, "focus_on_map", zx_bool(0));
  zx_set(root, "event_compression", zx_bool(0));
  zx_set(s, "root", root);
  // GDK's group leader is a withdrawn temporary window on the root.
  Value leader = gw_new(
      root, zx_props("x", 10, "y", 10, "width", 10, "height", 10, "window_type", 3),
      12);
  zx_set(d, "default_group", leader);
  Value displays = zx_get(manager, "displays");
  zxv_splice(displays, 0, 0, zx_list(d));
  if (!zxv_truth(zx_get(manager, "default_display"))) {
    zx_set(manager, "default_display", d);
  }
  return d;
}

static Value gd_manager_get(void) {
  if (!zxv_truth(gd_manager)) {
    gd_manager = zx_props("displays", zx_array(), "default_display", zx_null());
  }
  return gd_manager;
}

static Value gd_default_display(void) {
  return zx_get(gd_manager_get(), "default_display");
}

static Value gd_default_screen(void) {
  Value d = gd_default_display();
  return zxv_truth(d) ? zx_get(d, "screen") : zx_null();
}

static Value gd_default_root(void) {
  Value s = gd_default_screen();
  return zxv_truth(s) ? zx_get(s, "root") : zx_null();
}

static void gd_close(Value d) {
  Value manager = gd_manager_get(), list = zx_get(manager, "displays");
  int index = zxv_index(list, d, 0);
  if (index < 0) {
    return;
  }
  zx_set(d, "closed", zx_bool(1));
  zxv_splice(list, index, 1, zxv_undefined());
  if (zx_equal(gd_default_display(), d)) {
    zx_set(manager, "default_display", zxv_length(list) ? zx_get(list, 0) : zx_null());
  }
}

static Value gd_monitor(Value d, double index) {
  Value a = zx_get(d, "monitors");
  return index >= 0 && index < zxv_length(a) ? zx_get(a, (int)index) : zx_null();
}

// Half-open monitor rectangles. GDK chooses greatest overlap for windows,
// then the nearest monitor to the centre if the window is completely outside.
static double gd_gap(double x, double start, double size) {
  return x < start ? start - x : x >= start + size ? x - start - size + 1 : 0;
}

static double gd_overlap(double a, double w, double b, double v) {
  double length = (a + w < b + v ? a + w : b + v) - (a > b ? a : b);
  return length > 0 ? length : 0;
}

static double gd_pick(Value d, double x, double y, double width, double height) {
  Value a = zx_get(d, "monitors");
  double best = -1, area = 0, distance = -1;
  for (int i = 0; i < zxv_length(a); i++) {
    Value r = zx_get(zx_get(a, i), "geometry");
    double left = zx_number(zx_get(r, "x")), top = zx_number(zx_get(r, "y"));
    double w = zx_number(zx_get(r, "width")), h = zx_number(zx_get(r, "height"));
    double overlap = gd_overlap(left, w, x, width) * gd_overlap(top, h, y, height);
    double gap =
        gd_gap(x + floor(width / 2), left, w) + gd_gap(y + floor(height / 2), top, h);
    if (overlap > area || (area == 0 && (distance < 0 || gap < distance))) {
      best = i;
      area = overlap;
      distance = gap;
    }
  }
  return best;
}

static double gd_pick_window(Value d, Value window) {
  double x = 0, y = 0;
  for (Value p = window; zxv_truth(p); p = zx_get(p, "parent")) {
    x += zx_number(zx_get(p, "x"));
    y += zx_number(zx_get(p, "y"));
  }
  return gd_pick(d, x, y, zx_number(zx_get(window, "width")),
                 zx_number(zx_get(window, "height")));
}

static Value gd_windows(Value s, int stack) {
  Value a = zx_get(zx_get(s, "root"), "children"), result = zx_array();
  for (int i = 0; i < zxv_length(a); i++) {
    Value w = zx_get(a, stack ? zxv_length(a) - i - 1 : i);
    if (!zxv_truth(zx_get(w, "destroyed")) &&
        (!stack || !((int)zx_number(zx_get(w, "state")) & 1))) {
      zxv_append(result, w);
    }
  }
  return result;
}

static Value gd_choose(double depth, double type) {
  Value s = gd_default_screen();
  if (!zxv_truth(s)) {
    return zx_null();
  }
  Value a = zx_get(s, "visuals");
  for (int i = 0; i < zxv_length(a); i++) {
    Value v = zx_get(a, i);
    if ((depth < 0 || depth == zx_number(zx_get(v, "depth"))) &&
        (type < 0 || type == zx_number(zx_get(v, "visual_type")))) {
      return v;
    }
  }
  return zx_null();
}

static Value gd_distinct(Value key) {
  Value a = zx_get(gd_default_screen(), "visuals"), result = zx_array();
  for (int i = 0; i < zxv_length(a); i++) {
    Value n = zx_get(zx_get(a, i), key);
    if (zxv_index(result, n, 0) >= 0) {
      continue;
    }
    int j = 0;
    while (j < zxv_length(result) && zx_number(zx_get(result, j)) > zx_number(n)) {
      j++;
    }
    zxv_splice(result, j, 0, zx_list(n));
  }
  return result;
}

// Public accessors
static Value gd_api_display_manager_get_default_display(Value manager) {
  return zx_get(manager, "default_display");
}

static void gd_api_display_manager_set_default_display(Value manager, Value d) {
  if (!zxv_truth(d) || zxv_index(zx_get(manager, "displays"), d, 0) >= 0) {
    zx_set(manager, "default_display", d);
  }
}

static Value gd_api_display_manager_list_displays(Value manager) {
  return gd_list(zx_get(manager, "displays"));
}

static Value gd_api_display_open(Value name) {
  return gd_connect(gd_manager_get(), name);
}

static Value gd_api_display_open_default_libgtk_only(void) {
  return zxv_truth(gd_default_display()) ? gd_default_display()
                                         : gd_connect(gd_manager_get(), zx_null());
}

static Value gd_api_display_is_closed(Value d) {
  return zx_get(d, "closed");
}

static double gd_api_display_get_n_screens(Value d) {
  return zxv_truth(zx_get(d, "screen")) ? 1 : 0;
}

static Value gd_api_display_get_screen(Value d, double index) {
  return index == 0 ? zx_get(d, "screen") : zx_null();
}

static Value gd_api_display_get_default_screen(Value d) {
  return zx_get(d, "screen");
}

static Value gd_api_display_get_primary_monitor(Value d) {
  return zx_get(d, "primary");
}

static Value gd_api_display_get_app_launch_context(Value d) {
  return zx_props("display", d, "screen", zx_null(), "desktop", -1, "timestamp", 0,
                  "icon", zx_null(), "icon_name", zx_null());
}

static void gd_api_display_set_double_click_time(Value d, double value) {
  zx_set(d, "double_click_time", value);
}

static void gd_api_display_set_double_click_distance(Value d, double value) {
  zx_set(d, "double_click_distance", value);
}

static Value gd_api_display_get_name(Value d) {
  return zx_get(d, "name");
}

static Value gd_api_screen_get_display(Value s) {
  return zx_get(s, "display");
}

static Value gd_api_screen_get_system_visual(Value s) {
  return zx_get(s, "system_visual");
}

static Value gd_api_screen_get_rgba_visual(Value s) {
  return zx_get(s, "rgba_visual");
}

static Value gd_api_screen_get_font_options(Value s) {
  return zx_get(s, "font_options");
}

static Value gd_api_screen_get_active_window(Value s) {
  return zx_get(s, "active_window");
}

static double gd_api_screen_get_number(Value s) {
  return zx_number(zx_get(s, "number"));
}

static double gd_api_screen_get_width(Value s) {
  return zx_number(zx_get(s, "width"));
}

static double gd_api_screen_get_height(Value s) {
  return zx_number(zx_get(s, "height"));
}

static double gd_api_screen_get_width_mm(Value s) {
  return zx_number(zx_get(s, "width_mm"));
}

static double gd_api_screen_get_height_mm(Value s) {
  return zx_number(zx_get(s, "height_mm"));
}

static double gd_api_screen_get_resolution(Value s) {
  return zx_number(zx_get(s, "resolution"));
}

static Value gd_api_monitor_get_display(Value m) {
  return zx_get(m, "display");
}

static Value gd_api_monitor_get_model(Value m) {
  return zx_get(m, "model");
}

static Value gd_api_monitor_get_manufacturer(Value m) {
  return zx_get(m, "manufacturer");
}

static double gd_api_monitor_get_width_mm(Value m) {
  return zx_number(zx_get(m, "width_mm"));
}

static double gd_api_monitor_get_height_mm(Value m) {
  return zx_number(zx_get(m, "height_mm"));
}

static double gd_api_monitor_get_scale_factor(Value m) {
  return zx_number(zx_get(m, "scale_factor"));
}

static double gd_api_monitor_get_refresh_rate(Value m) {
  return zx_number(zx_get(m, "refresh_rate"));
}

static double gd_api_monitor_get_subpixel_layout(Value m) {
  return zx_number(zx_get(m, "subpixel_layout"));
}

static Value gd_api_visual_get_screen(Value v) {
  return zx_get(v, "screen");
}

static double gd_api_visual_get_visual_type(Value v) {
  return zx_number(zx_get(v, "visual_type"));
}

static double gd_api_visual_get_depth(Value v) {
  return zx_number(zx_get(v, "depth"));
}

static double gd_api_visual_get_byte_order(Value v) {
  return zx_number(zx_get(v, "byte_order"));
}

static double gd_api_visual_get_bits_per_rgb(Value v) {
  return zx_number(zx_get(v, "bits_per_rgb"));
}

static double gd_api_visual_get_colormap_size(Value v) {
  return zx_number(zx_get(v, "colormap_size"));
}

static double gd_api_display_get_n_monitors(Value d) {
  return zxv_length(zx_get(d, "monitors"));
}

static Value gd_api_display_get_monitor_at_point(Value d, double x, double y) {
  return gd_monitor(d, gd_pick(d, x, y, 0, 0));
}

static Value gd_api_display_get_monitor_at_window(Value d, Value window) {
  return gd_monitor(d, gd_pick_window(d, window));
}

static double gd_api_screen_get_n_monitors(Value s) {
  return zxv_length(zx_get(zx_get(s, "display"), "monitors"));
}

static double gd_api_screen_get_monitor_at_point(Value s, double x, double y) {
  return gd_pick(zx_get(s, "display"), x, y, 0, 0);
}

static double gd_api_screen_get_monitor_at_window(Value s, Value window) {
  return gd_pick_window(zx_get(s, "display"), window);
}

static Value gd_api_monitor_is_primary(Value m) {
  return zx_bool(zx_equal(m, zx_get(zx_get(m, "display"), "primary")));
}

static double gd_api_screen_get_primary_monitor(Value s) {
  return zxv_index(zx_get(zx_get(s, "display"), "monitors"),
                   zx_get(zx_get(s, "display"), "primary"), 0);
}

static Value gd_api_monitor_get_geometry(Value m) {
  return gd_copy(zx_get(m, "geometry"));
}

static Value gd_api_screen_get_monitor_geometry(Value s, double index) {
  Value m = gd_monitor(zx_get(s, "display"), index);
  return zxv_truth(m) ? gd_copy(zx_get(m, "geometry")) : zx_null();
}

static Value gd_api_monitor_get_workarea(Value m) {
  return gd_copy(zx_get(m, "workarea"));
}

static Value gd_api_screen_get_monitor_workarea(Value s, double index) {
  Value m = gd_monitor(zx_get(s, "display"), index);
  return zxv_truth(m) ? gd_copy(zx_get(m, "workarea")) : zx_null();
}

static double gd_api_screen_get_monitor_width_mm(Value s, double index) {
  Value m = gd_monitor(zx_get(s, "display"), index);
  return zxv_truth(m) ? zx_number(zx_get(m, "width_mm")) : -1;
}

static double gd_api_screen_get_monitor_height_mm(Value s, double index) {
  Value m = gd_monitor(zx_get(s, "display"), index);
  return zxv_truth(m) ? zx_number(zx_get(m, "height_mm")) : -1;
}

static double gd_api_screen_get_monitor_scale_factor(Value s, double index) {
  Value m = gd_monitor(zx_get(s, "display"), index);
  return zxv_truth(m) ? zx_number(zx_get(m, "scale_factor")) : -1;
}

static Value gd_api_screen_get_monitor_plug_name(Value s, double index) {
  Value m = gd_monitor(zx_get(s, "display"), index);
  return zxv_truth(m) ? zx_get(m, "model") : zx_null();
}

static double gd_api_screen_width(void) {
  return zx_number(zx_get(gd_default_screen(), "width"));
}

static double gd_api_screen_height(void) {
  return zx_number(zx_get(gd_default_screen(), "height"));
}

static double gd_api_screen_width_mm(void) {
  return zx_number(zx_get(gd_default_screen(), "width_mm"));
}

static double gd_api_screen_height_mm(void) {
  return zx_number(zx_get(gd_default_screen(), "height_mm"));
}

static Value gd_api_screen_get_root_window(Value s) {
  return zx_get(s, "root");
}

static void gd_api_screen_set_resolution(Value s, double dpi) {
  zx_set(s, "resolution", dpi < 0 ? -1 : dpi);
}

static void gd_api_screen_set_font_options(Value s, Value options) {
  zx_set(s, "font_options", gd_copy(options));
}

static Value gd_api_screen_get_setting(Value s, Value name) {
  Value v = zx_get(zx_get(s, "settings"), name);
  return zx_equal(v, zxv_undefined()) ? zx_null() : v;
}

static Value gd_api_screen_make_display_name(Value s) {
  return zx_join(zx_get(zx_get(s, "display"), "name"), zx(".0"));
}

static Value gd_api_screen_get_toplevel_windows(Value s) {
  return gd_windows(s, 0);
}

static Value gd_api_screen_get_window_stack(Value s) {
  return gd_windows(s, 1);
}

static Value gd_api_screen_list_visuals(Value s) {
  return gd_list(zx_get(s, "visuals"));
}

static Value gd_api_list_visuals(void) {
  return gd_list(zx_get(gd_default_screen(), "visuals"));
}

static Value gd_api_visual_get_system(void) {
  return zx_get(gd_default_screen(), "system_visual");
}

static Value gd_api_visual_get_best(void) {
  return gd_choose(-1, -1);
}

static Value gd_api_query_depths(void) {
  return gd_distinct(zx("depth"));
}

static double gd_api_visual_get_best_depth(void) {
  return zx_number(zx_get(gd_distinct(zx("depth")), 0));
}

static Value gd_api_query_visual_types(void) {
  return gd_distinct(zx("visual_type"));
}

static double gd_api_visual_get_best_type(void) {
  return zx_number(zx_get(gd_distinct(zx("visual_type")), 0));
}

static Value gd_api_visual_get_best_with_depth(double depth) {
  return depth < 0 ? zx_null() : gd_choose(depth, -1);
}

static Value gd_api_visual_get_best_with_type(double type) {
  return type < 0 ? zx_null() : gd_choose(-1, type);
}

static Value gd_api_visual_get_best_with_both(double depth, double type) {
  return depth < 0 || type < 0 ? zx_null() : gd_choose(depth, type);
}

static Value gd_api_visual_get_red_pixel_details(Value v) {
  return gd_pixels(zx_number(zx_get(v, "red_mask")));
}

static Value gd_api_visual_get_green_pixel_details(Value v) {
  return gd_pixels(zx_number(zx_get(v, "green_mask")));
}

static Value gd_api_visual_get_blue_pixel_details(Value v) {
  return gd_pixels(zx_number(zx_get(v, "blue_mask")));
}

static Value gd_api_display_get_default_group(Value d) {
  return zx_get(d, "default_group");
}

static Value gd_api_screen_is_composited(Value d) {
  return zx_bool(
      zxv_truth(zx_get(zx_get(zx_get(d, "display"), "surface"), "composited")));
}

static double gd_api_display_get_default_cursor_size(Value d) {
  return gd_number(zx_get(d, "surface"), zx("default_cursor_size"));
}

static Value gd_api_display_get_maximal_cursor_size(Value d) {
  return gd_copy(zx_get(zx_get(d, "surface"), "maximal_cursor_size"));
}

static Value gd_api_display_supports_shapes(Value d) {
  return zx_bool(zxv_truth(zx_get(zx_get(d, "surface"), "supports_shapes")));
}

static Value gd_api_display_supports_input_shapes(Value d) {
  return zx_bool(zxv_truth(zx_get(zx_get(d, "surface"), "supports_input_shapes")));
}

static Value gd_api_display_supports_composite(Value d) {
  return zx_bool(zxv_truth(zx_get(zx_get(d, "surface"), "supports_composite")));
}

static Value gd_api_display_supports_cursor_alpha(Value d) {
  return zx_bool(zxv_truth(zx_get(zx_get(d, "surface"), "supports_cursor_alpha")));
}

static Value gd_api_display_supports_cursor_color(Value d) {
  return zx_bool(zxv_truth(zx_get(zx_get(d, "surface"), "supports_cursor_color")));
}

static Value gd_api_display_supports_selection_notification(Value d) {
  return zx_bool(
      zxv_truth(zx_get(zx_get(d, "surface"), "supports_selection_notification")));
}

static Value gd_api_display_supports_clipboard_persistence(Value d) {
  return zx_bool(
      zxv_truth(zx_get(zx_get(d, "surface"), "supports_clipboard_persistence")));
}

extern zx_value gdk_display_get_default_group(zx_value d);
extern zx_value gdk_screen_is_composited(zx_value d);
extern double gdk_display_get_default_cursor_size(zx_value d);
extern zx_value gdk_display_get_maximal_cursor_size(zx_value d);
extern zx_value gdk_display_supports_shapes(zx_value d);
extern zx_value gdk_display_supports_input_shapes(zx_value d);
extern zx_value gdk_display_supports_composite(zx_value d);
extern zx_value gdk_display_supports_cursor_alpha(zx_value d);
extern zx_value gdk_display_supports_cursor_color(zx_value d);
extern zx_value gdk_display_supports_selection_notification(zx_value d);
extern zx_value gdk_display_supports_clipboard_persistence(zx_value d);
extern zx_value gdk_display_manager_get(void);
extern zx_value gdk_display_get_default(void);
extern zx_value gdk_screen_get_default(void);
extern zx_value gdk_get_default_root_window(void);
extern void gdk_display_close(zx_value d);
extern zx_value gdk_display_manager_open_display(zx_value manager, zx_value name);
extern zx_value gdk_display_get_monitor(zx_value d, double index);
extern zx_value gdk_display_manager_get_default_display(zx_value manager);
extern void gdk_display_manager_set_default_display(zx_value manager, zx_value d);
extern zx_value gdk_display_manager_list_displays(zx_value manager);
extern zx_value gdk_display_open(zx_value name);
extern zx_value gdk_display_open_default_libgtk_only(void);
extern zx_value gdk_display_is_closed(zx_value d);
extern double gdk_display_get_n_screens(zx_value d);
extern zx_value gdk_display_get_screen(zx_value d, double index);
extern zx_value gdk_display_get_default_screen(zx_value d);
extern zx_value gdk_display_get_primary_monitor(zx_value d);
extern zx_value gdk_display_get_app_launch_context(zx_value d);
extern void gdk_display_set_double_click_time(zx_value d, double value);
extern void gdk_display_set_double_click_distance(zx_value d, double value);
extern zx_value gdk_display_get_name(zx_value d);
extern zx_value gdk_screen_get_display(zx_value s);
extern zx_value gdk_screen_get_system_visual(zx_value s);
extern zx_value gdk_screen_get_rgba_visual(zx_value s);
extern zx_value gdk_screen_get_font_options(zx_value s);
extern zx_value gdk_screen_get_active_window(zx_value s);
extern double gdk_screen_get_number(zx_value s);
extern double gdk_screen_get_width(zx_value s);
extern double gdk_screen_get_height(zx_value s);
extern double gdk_screen_get_width_mm(zx_value s);
extern double gdk_screen_get_height_mm(zx_value s);
extern double gdk_screen_get_resolution(zx_value s);
extern zx_value gdk_monitor_get_display(zx_value m);
extern zx_value gdk_monitor_get_model(zx_value m);
extern zx_value gdk_monitor_get_manufacturer(zx_value m);
extern double gdk_monitor_get_width_mm(zx_value m);
extern double gdk_monitor_get_height_mm(zx_value m);
extern double gdk_monitor_get_scale_factor(zx_value m);
extern double gdk_monitor_get_refresh_rate(zx_value m);
extern double gdk_monitor_get_subpixel_layout(zx_value m);
extern zx_value gdk_visual_get_screen(zx_value v);
extern double gdk_visual_get_visual_type(zx_value v);
extern double gdk_visual_get_depth(zx_value v);
extern double gdk_visual_get_byte_order(zx_value v);
extern double gdk_visual_get_bits_per_rgb(zx_value v);
extern double gdk_visual_get_colormap_size(zx_value v);
extern double gdk_display_get_n_monitors(zx_value d);
extern zx_value gdk_display_get_monitor_at_point(zx_value d, double x, double y);
extern zx_value gdk_display_get_monitor_at_window(zx_value d, zx_value window);
extern double gdk_screen_get_n_monitors(zx_value s);
extern double gdk_screen_get_monitor_at_point(zx_value s, double x, double y);
extern double gdk_screen_get_monitor_at_window(zx_value s, zx_value window);
extern zx_value gdk_monitor_is_primary(zx_value m);
extern double gdk_screen_get_primary_monitor(zx_value s);
extern zx_value gdk_monitor_get_geometry(zx_value m);
extern zx_value gdk_screen_get_monitor_geometry(zx_value s, double index);
extern zx_value gdk_monitor_get_workarea(zx_value m);
extern zx_value gdk_screen_get_monitor_workarea(zx_value s, double index);
extern double gdk_screen_get_monitor_width_mm(zx_value s, double index);
extern double gdk_screen_get_monitor_height_mm(zx_value s, double index);
extern double gdk_screen_get_monitor_scale_factor(zx_value s, double index);
extern zx_value gdk_screen_get_monitor_plug_name(zx_value s, double index);
extern double gdk_screen_width(void);
extern double gdk_screen_height(void);
extern double gdk_screen_width_mm(void);
extern double gdk_screen_height_mm(void);
extern zx_value gdk_screen_get_root_window(zx_value s);
extern void gdk_screen_set_resolution(zx_value s, double dpi);
extern void gdk_screen_set_font_options(zx_value s, zx_value options);
extern zx_value gdk_screen_get_setting(zx_value s, zx_value name);
extern zx_value gdk_screen_make_display_name(zx_value s);
extern zx_value gdk_screen_get_toplevel_windows(zx_value s);
extern zx_value gdk_screen_get_window_stack(zx_value s);
extern zx_value gdk_screen_list_visuals(zx_value s);
extern zx_value gdk_list_visuals(void);
extern zx_value gdk_visual_get_system(void);
extern zx_value gdk_visual_get_best(void);
extern zx_value gdk_query_depths(void);
extern double gdk_visual_get_best_depth(void);
extern zx_value gdk_query_visual_types(void);
extern double gdk_visual_get_best_type(void);
extern zx_value gdk_visual_get_best_with_depth(double depth);
extern zx_value gdk_visual_get_best_with_type(double type);
extern zx_value gdk_visual_get_best_with_both(double depth, double type);
extern zx_value gdk_visual_get_red_pixel_details(zx_value v);
extern zx_value gdk_visual_get_green_pixel_details(zx_value v);
extern zx_value gdk_visual_get_blue_pixel_details(zx_value v);
extern double GDK_VISUAL_STATIC_GRAY;
extern double GDK_VISUAL_GRAYSCALE;
extern double GDK_VISUAL_STATIC_COLOR;
extern double GDK_VISUAL_PSEUDO_COLOR;
extern double GDK_VISUAL_TRUE_COLOR;
extern double GDK_VISUAL_DIRECT_COLOR;
extern double GDK_LSB_FIRST;
extern double GDK_MSB_FIRST;
extern double GDK_SUBPIXEL_LAYOUT_UNKNOWN;
extern double GDK_SUBPIXEL_LAYOUT_NONE;
extern double GDK_SUBPIXEL_LAYOUT_HORIZONTAL_RGB;
extern double GDK_SUBPIXEL_LAYOUT_HORIZONTAL_BGR;
extern double GDK_SUBPIXEL_LAYOUT_VERTICAL_RGB;
extern double GDK_SUBPIXEL_LAYOUT_VERTICAL_BGR;

#define register_gdk_display()                                                         \
  zxv_export("gdk_display_get_default_group",                                          \
             zxv_callback(gd_api_display_get_default_group));                          \
  zxv_export("gdk_screen_is_composited", zxv_callback(gd_api_screen_is_composited));   \
  zxv_export("gdk_display_get_default_cursor_size",                                    \
             zxv_callback(gd_api_display_get_default_cursor_size));                    \
  zxv_export("gdk_display_get_maximal_cursor_size",                                    \
             zxv_callback(gd_api_display_get_maximal_cursor_size));                    \
  zxv_export("gdk_display_supports_shapes",                                            \
             zxv_callback(gd_api_display_supports_shapes));                            \
  zxv_export("gdk_display_supports_input_shapes",                                      \
             zxv_callback(gd_api_display_supports_input_shapes));                      \
  zxv_export("gdk_display_supports_composite",                                         \
             zxv_callback(gd_api_display_supports_composite));                         \
  zxv_export("gdk_display_supports_cursor_alpha",                                      \
             zxv_callback(gd_api_display_supports_cursor_alpha));                      \
  zxv_export("gdk_display_supports_cursor_color",                                      \
             zxv_callback(gd_api_display_supports_cursor_color));                      \
  zxv_export("gdk_display_supports_selection_notification",                            \
             zxv_callback(gd_api_display_supports_selection_notification));            \
  zxv_export("gdk_display_supports_clipboard_persistence",                             \
             zxv_callback(gd_api_display_supports_clipboard_persistence));             \
  zxv_export("gdk_display_manager_get", zxv_callback(gd_manager_get));                 \
  zxv_export("gdk_display_get_default", zxv_callback(gd_default_display));             \
  zxv_export("gdk_screen_get_default", zxv_callback(gd_default_screen));               \
  zxv_export("gdk_get_default_root_window", zxv_callback(gd_default_root));            \
  zxv_export("gdk_display_close", zxv_callback(gd_close));                             \
  zxv_export("gdk_display_manager_open_display", zxv_callback(gd_connect));            \
  zxv_export("gdk_display_get_monitor", zxv_callback(gd_monitor));                     \
  zxv_export("gdk_display_manager_get_default_display",                                \
             zxv_callback(gd_api_display_manager_get_default_display));                \
  zxv_export("gdk_display_manager_set_default_display",                                \
             zxv_callback(gd_api_display_manager_set_default_display));                \
  zxv_export("gdk_display_manager_list_displays",                                      \
             zxv_callback(gd_api_display_manager_list_displays));                      \
  zxv_export("gdk_display_open", zxv_callback(gd_api_display_open));                   \
  zxv_export("gdk_display_open_default_libgtk_only",                                   \
             zxv_callback(gd_api_display_open_default_libgtk_only));                   \
  zxv_export("gdk_display_is_closed", zxv_callback(gd_api_display_is_closed));         \
  zxv_export("gdk_display_get_n_screens", zxv_callback(gd_api_display_get_n_screens)); \
  zxv_export("gdk_display_get_screen", zxv_callback(gd_api_display_get_screen));       \
  zxv_export("gdk_display_get_default_screen",                                         \
             zxv_callback(gd_api_display_get_default_screen));                         \
  zxv_export("gdk_display_get_primary_monitor",                                        \
             zxv_callback(gd_api_display_get_primary_monitor));                        \
  zxv_export("gdk_display_get_app_launch_context",                                     \
             zxv_callback(gd_api_display_get_app_launch_context));                     \
  zxv_export("gdk_display_set_double_click_time",                                      \
             zxv_callback(gd_api_display_set_double_click_time));                      \
  zxv_export("gdk_display_set_double_click_distance",                                  \
             zxv_callback(gd_api_display_set_double_click_distance));                  \
  zxv_export("gdk_display_get_name", zxv_callback(gd_api_display_get_name));           \
  zxv_export("gdk_screen_get_display", zxv_callback(gd_api_screen_get_display));       \
  zxv_export("gdk_screen_get_system_visual",                                           \
             zxv_callback(gd_api_screen_get_system_visual));                           \
  zxv_export("gdk_screen_get_rgba_visual",                                             \
             zxv_callback(gd_api_screen_get_rgba_visual));                             \
  zxv_export("gdk_screen_get_font_options",                                            \
             zxv_callback(gd_api_screen_get_font_options));                            \
  zxv_export("gdk_screen_get_active_window",                                           \
             zxv_callback(gd_api_screen_get_active_window));                           \
  zxv_export("gdk_screen_get_number", zxv_callback(gd_api_screen_get_number));         \
  zxv_export("gdk_screen_get_width", zxv_callback(gd_api_screen_get_width));           \
  zxv_export("gdk_screen_get_height", zxv_callback(gd_api_screen_get_height));         \
  zxv_export("gdk_screen_get_width_mm", zxv_callback(gd_api_screen_get_width_mm));     \
  zxv_export("gdk_screen_get_height_mm", zxv_callback(gd_api_screen_get_height_mm));   \
  zxv_export("gdk_screen_get_resolution", zxv_callback(gd_api_screen_get_resolution)); \
  zxv_export("gdk_monitor_get_display", zxv_callback(gd_api_monitor_get_display));     \
  zxv_export("gdk_monitor_get_model", zxv_callback(gd_api_monitor_get_model));         \
  zxv_export("gdk_monitor_get_manufacturer",                                           \
             zxv_callback(gd_api_monitor_get_manufacturer));                           \
  zxv_export("gdk_monitor_get_width_mm", zxv_callback(gd_api_monitor_get_width_mm));   \
  zxv_export("gdk_monitor_get_height_mm", zxv_callback(gd_api_monitor_get_height_mm)); \
  zxv_export("gdk_monitor_get_scale_factor",                                           \
             zxv_callback(gd_api_monitor_get_scale_factor));                           \
  zxv_export("gdk_monitor_get_refresh_rate",                                           \
             zxv_callback(gd_api_monitor_get_refresh_rate));                           \
  zxv_export("gdk_monitor_get_subpixel_layout",                                        \
             zxv_callback(gd_api_monitor_get_subpixel_layout));                        \
  zxv_export("gdk_visual_get_screen", zxv_callback(gd_api_visual_get_screen));         \
  zxv_export("gdk_visual_get_visual_type",                                             \
             zxv_callback(gd_api_visual_get_visual_type));                             \
  zxv_export("gdk_visual_get_depth", zxv_callback(gd_api_visual_get_depth));           \
  zxv_export("gdk_visual_get_byte_order", zxv_callback(gd_api_visual_get_byte_order)); \
  zxv_export("gdk_visual_get_bits_per_rgb",                                            \
             zxv_callback(gd_api_visual_get_bits_per_rgb));                            \
  zxv_export("gdk_visual_get_colormap_size",                                           \
             zxv_callback(gd_api_visual_get_colormap_size));                           \
  zxv_export("gdk_display_get_n_monitors",                                             \
             zxv_callback(gd_api_display_get_n_monitors));                             \
  zxv_export("gdk_display_get_monitor_at_point",                                       \
             zxv_callback(gd_api_display_get_monitor_at_point));                       \
  zxv_export("gdk_display_get_monitor_at_window",                                      \
             zxv_callback(gd_api_display_get_monitor_at_window));                      \
  zxv_export("gdk_screen_get_n_monitors", zxv_callback(gd_api_screen_get_n_monitors)); \
  zxv_export("gdk_screen_get_monitor_at_point",                                        \
             zxv_callback(gd_api_screen_get_monitor_at_point));                        \
  zxv_export("gdk_screen_get_monitor_at_window",                                       \
             zxv_callback(gd_api_screen_get_monitor_at_window));                       \
  zxv_export("gdk_monitor_is_primary", zxv_callback(gd_api_monitor_is_primary));       \
  zxv_export("gdk_screen_get_primary_monitor",                                         \
             zxv_callback(gd_api_screen_get_primary_monitor));                         \
  zxv_export("gdk_monitor_get_geometry", zxv_callback(gd_api_monitor_get_geometry));   \
  zxv_export("gdk_screen_get_monitor_geometry",                                        \
             zxv_callback(gd_api_screen_get_monitor_geometry));                        \
  zxv_export("gdk_monitor_get_workarea", zxv_callback(gd_api_monitor_get_workarea));   \
  zxv_export("gdk_screen_get_monitor_workarea",                                        \
             zxv_callback(gd_api_screen_get_monitor_workarea));                        \
  zxv_export("gdk_screen_get_monitor_width_mm",                                        \
             zxv_callback(gd_api_screen_get_monitor_width_mm));                        \
  zxv_export("gdk_screen_get_monitor_height_mm",                                       \
             zxv_callback(gd_api_screen_get_monitor_height_mm));                       \
  zxv_export("gdk_screen_get_monitor_scale_factor",                                    \
             zxv_callback(gd_api_screen_get_monitor_scale_factor));                    \
  zxv_export("gdk_screen_get_monitor_plug_name",                                       \
             zxv_callback(gd_api_screen_get_monitor_plug_name));                       \
  zxv_export("gdk_screen_width", zxv_callback(gd_api_screen_width));                   \
  zxv_export("gdk_screen_height", zxv_callback(gd_api_screen_height));                 \
  zxv_export("gdk_screen_width_mm", zxv_callback(gd_api_screen_width_mm));             \
  zxv_export("gdk_screen_height_mm", zxv_callback(gd_api_screen_height_mm));           \
  zxv_export("gdk_screen_get_root_window",                                             \
             zxv_callback(gd_api_screen_get_root_window));                             \
  zxv_export("gdk_screen_set_resolution", zxv_callback(gd_api_screen_set_resolution)); \
  zxv_export("gdk_screen_set_font_options",                                            \
             zxv_callback(gd_api_screen_set_font_options));                            \
  zxv_export("gdk_screen_get_setting", zxv_callback(gd_api_screen_get_setting));       \
  zxv_export("gdk_screen_make_display_name",                                           \
             zxv_callback(gd_api_screen_make_display_name));                           \
  zxv_export("gdk_screen_get_toplevel_windows",                                        \
             zxv_callback(gd_api_screen_get_toplevel_windows));                        \
  zxv_export("gdk_screen_get_window_stack",                                            \
             zxv_callback(gd_api_screen_get_window_stack));                            \
  zxv_export("gdk_screen_list_visuals", zxv_callback(gd_api_screen_list_visuals));     \
  zxv_export("gdk_list_visuals", zxv_callback(gd_api_list_visuals));                   \
  zxv_export("gdk_visual_get_system", zxv_callback(gd_api_visual_get_system));         \
  zxv_export("gdk_visual_get_best", zxv_callback(gd_api_visual_get_best));             \
  zxv_export("gdk_query_depths", zxv_callback(gd_api_query_depths));                   \
  zxv_export("gdk_visual_get_best_depth", zxv_callback(gd_api_visual_get_best_depth)); \
  zxv_export("gdk_query_visual_types", zxv_callback(gd_api_query_visual_types));       \
  zxv_export("gdk_visual_get_best_type", zxv_callback(gd_api_visual_get_best_type));   \
  zxv_export("gdk_visual_get_best_with_depth",                                         \
             zxv_callback(gd_api_visual_get_best_with_depth));                         \
  zxv_export("gdk_visual_get_best_with_type",                                          \
             zxv_callback(gd_api_visual_get_best_with_type));                          \
  zxv_export("gdk_visual_get_best_with_both",                                          \
             zxv_callback(gd_api_visual_get_best_with_both));                          \
  zxv_export("gdk_visual_get_red_pixel_details",                                       \
             zxv_callback(gd_api_visual_get_red_pixel_details));                       \
  zxv_export("gdk_visual_get_green_pixel_details",                                     \
             zxv_callback(gd_api_visual_get_green_pixel_details));                     \
  zxv_export("gdk_visual_get_blue_pixel_details",                                      \
             zxv_callback(gd_api_visual_get_blue_pixel_details));                      \
  zxv_export("GDK_VISUAL_STATIC_GRAY", zxv_number(0));                                 \
  zxv_export("GDK_VISUAL_GRAYSCALE", zxv_number(1));                                   \
  zxv_export("GDK_VISUAL_STATIC_COLOR", zxv_number(2));                                \
  zxv_export("GDK_VISUAL_PSEUDO_COLOR", zxv_number(3));                                \
  zxv_export("GDK_VISUAL_TRUE_COLOR", zxv_number(4));                                  \
  zxv_export("GDK_VISUAL_DIRECT_COLOR", zxv_number(5));                                \
  zxv_export("GDK_LSB_FIRST", zxv_number(0));                                          \
  zxv_export("GDK_MSB_FIRST", zxv_number(1));                                          \
  zxv_export("GDK_SUBPIXEL_LAYOUT_UNKNOWN", zxv_number(0));                            \
  zxv_export("GDK_SUBPIXEL_LAYOUT_NONE", zxv_number(1));                               \
  zxv_export("GDK_SUBPIXEL_LAYOUT_HORIZONTAL_RGB", zxv_number(2));                     \
  zxv_export("GDK_SUBPIXEL_LAYOUT_HORIZONTAL_BGR", zxv_number(3));                     \
  zxv_export("GDK_SUBPIXEL_LAYOUT_VERTICAL_RGB", zxv_number(4));                       \
  zxv_export("GDK_SUBPIXEL_LAYOUT_VERTICAL_BGR", zxv_number(5))
