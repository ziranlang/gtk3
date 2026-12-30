#include "../gdk-color.h"

static void zx_module_init(void) {
  zxv_declared_public();
  register_gdk_color();
}
