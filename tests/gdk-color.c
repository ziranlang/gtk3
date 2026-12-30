#include <gdk/gdk.h>
#include <stdio.h>
#include <string.h>

static void check(const char *s) {
  GdkRGBA rgba;
  GdkColor color = {0};
  printf("[\"%s\",", s);
  if (gdk_rgba_parse(&rgba, s)) {
    char *text = gdk_rgba_to_string(&rgba);
    printf("[%.17g,%.17g,%.17g,%.17g,\"%s\",%u],", rgba.red, rgba.green, rgba.blue,
           rgba.alpha, text, gdk_rgba_hash(&rgba));
    g_free(text);
  } else {
    printf("null,");
  }
  if (gdk_color_parse(s, &color)) {
    char *text = gdk_color_to_string(&color);
    printf("[%u,%u,%u,0,\"%s\",%u]", color.red, color.green, color.blue, text,
           gdk_color_hash(&color));
    g_free(text);
  } else {
    printf("null");
  }
  puts("],");
}

int main(void) {
  const char *cases[] = {"",
                         "red ",
                         " RED",
                         "L i g h t Blue",
                         "gray0",
                         "gray50",
                         "grey90",
                         "gray100",
                         "grey101",
                         "transparent",
                         "notacolor",
                         "#",
                         "#123",
                         "#abcd",
                         "#ABCDEF",
                         "#12345678",
                         "#012abcDEF",
                         "#123456789abc",
                         "#123456789abcdef0",
                         "#g00",
                         " #fff",
                         "#fff ",
                         "rgb(1,2,3)",
                         "RGB(1,2,3)",
                         "rgb ( 50 % , 2.5, -4 ) ",
                         "rgb(100%,200%,255)",
                         "rgb(1e2,2E+1,.5)",
                         "rgb(0xff,0xap1,0)",
                         "rgba(0,0,0,0)",
                         "rgba(0,0,0,-1)",
                         "rgba(1,2,3,.999)",
                         "rgba(1,2,3,.9991)",
                         "rgba(1,2,3,2)",
                         "rgba(1,2,3,.123456789)",
                         "rgba(1,2,3,1e-5)",
                         "rgba(1,2,3,.00009999999)",
                         "rgba(1,2,3,.000123456789)",
                         "rgba(1,2,3,50%)",
                         "rgb(1,2,3,4)",
                         "rgba(1,2,3)",
                         "rgb(,2,3)",
                         "rgb(1,2,3)x",
                         "rgb(nan,0,0)",
                         "rgb(inf,1,1)",
                         "rgb(1e999,1,1)",
                         "rgba(0,0,0,1e-999)",
                         "rgb(1,2,3",
                         "rgb(1 2 3)"};
  for (size_t i = 0; i < G_N_ELEMENTS(cases); ++i) {
    check(cases[i]);
  }
  char name[64];
  while (fgets(name, sizeof name, stdin)) {
    name[strcspn(name, "\n")] = 0;
    check(name);
  }
  return 0;
}
