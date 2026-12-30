#include <ziran_value.h>
#include <zx.h>

static Value test_host(void) {
  return zxv_value_service("host");
}

static Value test_open(void) {
  return zxv_call1(test_host(), zx_list("open", 160, 120, "Display test"));
}

static void zx_module_init(void) {
  zxv_export("test_host", zxv_callback(test_host));
  zxv_export("test_open", zxv_callback(test_open));
}
