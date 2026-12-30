#include <math.h>
#include <ziran_value.h>
#include <zx.h>

// Independent implementation of GTK 3.24.49 GdkGeometry size negotiation.
// GDK credits FVWM's sizing rules to Robert Nation, copyright 1993.
static double snap(double requested, double lower, double upper, double base,
                   double step) {
  double bounded = requested < lower ? lower : requested > upper ? upper : requested;
  double units = (bounded - base) / step;
  return base + (units < 0 ? -floor(-units) : floor(units)) * step;
}

static Value constrain(Value hints, double flags, double width, double height) {
  int mask = (int)flags;
  double bx = mask & 8 ? zx_number(zx_get(hints, "base_width")) : 0;
  double by = mask & 8 ? zx_number(zx_get(hints, "base_height")) : 0;
  double left = mask & 2 ? zx_number(zx_get(hints, "min_width")) : bx;
  double top = mask & 2 ? zx_number(zx_get(hints, "min_height")) : by;
  double right = mask & 4 ? zx_number(zx_get(hints, "max_width")) : 2147483647;
  double bottom = mask & 4 ? zx_number(zx_get(hints, "max_height")) : 2147483647;
  double dx = mask & 32 ? zx_number(zx_get(hints, "width_inc")) : 1;
  double dy = mask & 32 ? zx_number(zx_get(hints, "height_inc")) : 1;
  if (dx < 1) {
    dx = 1;
  }
  if (dy < 1) {
    dy = 1;
  }
  double w = snap(width, left, right, mask & 8 ? bx : left, dx);
  double h = snap(height, top, bottom, mask & 8 ? by : top, dy);
  double low = mask & 16 ? zx_number(zx_get(hints, "min_aspect")) : 0;
  double high = mask & 16 ? zx_number(zx_get(hints, "max_aspect")) : 0;
  if (low > 0 && high > 0) {
    // Preserve the resize grid. Prefer shrinking over growing the opposite axis.
    if (w < h * low) {
      double shorter = h - dy * floor((h - w / low) / dy);
      double wider = w + dx * floor((h * low - w) / dx);
      if (shorter >= top) {
        h = shorter;
      } else if (wider <= right) {
        w = wider;
      }
    }
    if (w > h * high) {
      double narrower = w - dx * floor((w - h * high) / dx);
      double taller = h + dy * floor((w / high - h) / dy);
      if (narrower >= left) {
        w = narrower;
      } else if (taller <= bottom) {
        h = taller;
      }
    }
  }
  return zx_props("width", w, "height", h);
}

extern zx_value gdk_window_constrain_size(zx_value geometry, double flags, double width,
                                          double height);
extern double GDK_HINT_POS;
extern double GDK_HINT_MIN_SIZE;
extern double GDK_HINT_MAX_SIZE;
extern double GDK_HINT_BASE_SIZE;
extern double GDK_HINT_ASPECT;
extern double GDK_HINT_RESIZE_INC;
extern double GDK_HINT_WIN_GRAVITY;
extern double GDK_HINT_USER_POS;
extern double GDK_HINT_USER_SIZE;

static void zx_module_init(void) {
  zxv_declared_public();
  zxv_export("gdk_window_constrain_size", zxv_callback(constrain));
  zxv_export("GDK_HINT_POS", zxv_number(1));
  zxv_export("GDK_HINT_MIN_SIZE", zxv_number(2));
  zxv_export("GDK_HINT_MAX_SIZE", zxv_number(4));
  zxv_export("GDK_HINT_BASE_SIZE", zxv_number(8));
  zxv_export("GDK_HINT_ASPECT", zxv_number(16));
  zxv_export("GDK_HINT_RESIZE_INC", zxv_number(32));
  zxv_export("GDK_HINT_WIN_GRAVITY", zxv_number(64));
  zxv_export("GDK_HINT_USER_POS", zxv_number(128));
  zxv_export("GDK_HINT_USER_SIZE", zxv_number(256));
}
