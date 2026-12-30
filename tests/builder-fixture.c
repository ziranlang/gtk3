#include <zx.h>
#include "builder-fixture.h"

static void zx_module_init(void) {
  zxv_export("write_fixture", zxv_callback(write_fixture));
}
