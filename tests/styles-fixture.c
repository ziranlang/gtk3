#include <zx.h>
#include "styles-fixture.h"

static void zx_module_init(void) {
  zxv_export("write_stylesheet", zxv_callback(write_stylesheet));
}
