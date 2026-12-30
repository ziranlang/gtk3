#include <ziran_value.h>
#include <zx.h>

static int overlaps(double x, double y, double w, double h, double a, double b,
                    double u, double v) {
  return w > 0 && h > 0 && u > 0 && v > 0 && x < a + u && a < x + w && y < b + v &&
         b < y + h;
}

static double gtk3_cell_intersects(double x, double y, double width, double height,
                                   double ax, double ay, double aw, double ah,
                                   double nx, double ny, double nw, double nh) {
  return overlaps(x, y, width, height, ax, ay, aw, ah) ||
         overlaps(x, y, width, height, nx, ny, nw, nh);
}

static void zx_module_init(void) {
  zxv_export("gtk3_cell_intersects", zxv_callback(gtk3_cell_intersects));
}
