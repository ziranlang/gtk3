#include <stdio.h>
#include <zx.h>

// Read back the image filesystem output for an independent PDF parser.
static Value exported_pdf(void) {
  FILE *f = fopen("test.pdf", "r");
  if (!f) {
    return zx_null();
  }
  char bytes[8192];
  int n = 0, c;
  while (n < 8191 && (c = fgetc(f)) != EOF) {
    bytes[n++] = c;
  }
  fclose(f);
  bytes[n] = 0;
  return zxv_string(bytes);
}

static void zx_module_init(void) {
  zxv_export("exported_pdf", zxv_callback(exported_pdf));
}
