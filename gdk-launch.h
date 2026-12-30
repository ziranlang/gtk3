// GTK 3.24.49 GdkAppLaunchContext and process settings (LGPL-2.1+ reference).
// The display is inherited at construction. Only an explicit screen selects
// the screen-qualified display name. The record retains both icon choices.
static Value gdl_program_class;
static int gdl_show_events;

static Value gdl_display_name(void) {
  Value display = gd_default_display();
  return zxv_truth(display) ? zx_get(display, "name") : zx_null();
}

static Value gdl_new(void) {
  return gd_api_display_get_app_launch_context(gd_default_display());
}

static void gdl_display(Value context, Value display) {
  if (zxv_truth(display) && !zxv_truth(zx_get(display, "closed"))) {
    zx_set(context, "display", display);
  }
}

static void gdl_screen(Value context, Value screen) {
  if (zxv_truth(screen) &&
      zx_equal(zx_get(screen, "display"), zx_get(context, "display"))) {
    zx_set(context, "screen", screen);
  }
}

static void gdl_desktop(Value context, double desktop) {
  zx_set(context, "desktop", (int)desktop);
}

static void gdl_timestamp(Value context, double timestamp) {
  zx_set(context, "timestamp",
         timestamp - 4294967296.0 * floor(timestamp / 4294967296.0));
}

static void gdl_icon(Value context, Value icon) {
  zx_set(context, "icon", icon);
}

static void gdl_icon_name(Value context, Value name) {
  zx_set(context, "icon_name", name);
}

static Value gdl_get_class(void) {
  return zxv_is_string(gdl_program_class) ? gdl_program_class : zx_null();
}

static void gdl_set_class(Value name) {
  gdl_program_class = name;
}

static Value gdl_get_events(void) {
  return zx_bool(gdl_show_events);
}

static void gdl_set_events(Value show) {
  gdl_show_events = zxv_truth(show);
}

static void gdl_double_click(double msec) {
  Value d = gd_default_display();
  if (zxv_truth(d)) {
    gd_api_display_set_double_click_time(d, msec);
  }
}

extern zx_value gdk_get_display(void);
extern zx_value gdk_get_program_class(void);
extern void gdk_set_program_class(zx_value name);
extern zx_value gdk_get_show_events(void);
extern void gdk_set_show_events(zx_value show);
extern void gdk_set_double_click_time(double msec);
extern zx_value gdk_app_launch_context_new(void);
extern void gdk_app_launch_context_set_display(zx_value context, zx_value display);
extern void gdk_app_launch_context_set_screen(zx_value context, zx_value screen);
extern void gdk_app_launch_context_set_desktop(zx_value context, double desktop);
extern void gdk_app_launch_context_set_timestamp(zx_value context, double timestamp);
extern void gdk_app_launch_context_set_icon(zx_value context, zx_value icon);
extern void gdk_app_launch_context_set_icon_name(zx_value context, zx_value icon_name);

#define register_gdk_launch()                                                          \
  zxv_export("gdk_get_display", zxv_callback(gdl_display_name));                       \
  zxv_export("gdk_get_program_class", zxv_callback(gdl_get_class));                    \
  zxv_export("gdk_set_program_class", zxv_callback(gdl_set_class));                    \
  zxv_export("gdk_get_show_events", zxv_callback(gdl_get_events));                     \
  zxv_export("gdk_set_show_events", zxv_callback(gdl_set_events));                     \
  zxv_export("gdk_set_double_click_time", zxv_callback(gdl_double_click));             \
  zxv_export("gdk_app_launch_context_new", zxv_callback(gdl_new));                     \
  zxv_export("gdk_app_launch_context_set_display", zxv_callback(gdl_display));         \
  zxv_export("gdk_app_launch_context_set_screen", zxv_callback(gdl_screen));           \
  zxv_export("gdk_app_launch_context_set_desktop", zxv_callback(gdl_desktop));         \
  zxv_export("gdk_app_launch_context_set_timestamp", zxv_callback(gdl_timestamp));     \
  zxv_export("gdk_app_launch_context_set_icon", zxv_callback(gdl_icon));               \
  zxv_export("gdk_app_launch_context_set_icon_name", zxv_callback(gdl_icon_name))
