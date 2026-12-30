#include <fcntl.h>
#include <unistd.h>
#include <zx.h>

// Keep ownership of the descriptor in the calling module.
static double open_map(void) {
  return open("shortcuts.map", O_RDWR | O_CREAT | O_TRUNC, 0600);
}

static double rewind_map(double fd) {
  return lseek(fd, 0, SEEK_SET);
}

static double close_map(double fd) {
  return close(fd);
}

static void zx_module_init(void) {
  zxv_export("open_map", zxv_callback(open_map));
  zxv_export("rewind_map", zxv_callback(rewind_map));
  zxv_export("close_map", zxv_callback(close_map));
}
