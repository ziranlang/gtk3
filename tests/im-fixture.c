#include <stdio.h>
#ifndef NATIVE_IM
#include <zx.h>
#endif
static void write_compose(void) {
  FILE *f = fopen("im.compose", "w");
  if (f) {
    fputs("<Multi_key> <q> <q> : \"Ω!\"\n", f);
    fclose(f);
  }
}
#ifndef NATIVE_IM
static void zx_module_init(void) {
  zxv_export("write_compose", zxv_callback(write_compose));
}
#endif
