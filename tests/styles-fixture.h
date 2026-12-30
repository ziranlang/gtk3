#include <stdio.h>

// Native GTK and the portable ZX image use separate file namespaces.
static void write_stylesheet(void) {
  FILE *f = fopen("styles.css", "w");
  if (f) {
    fputs("/* Local overrides */\nbutton.hot {\n  -GtkWidget-focus-line-width: 5;\n"
          "  padding: 4px 9px;\n  color: #654321;\n  min-height: 15px;\n}\n",
          f);
    fclose(f);
  }
}
