#include <gdk/gdk.h>
#include <stdio.h>

static void probe(guint key) {
  guint lower, upper;
  gdk_keyval_convert_case(key, &lower, &upper);
  printf("[%u,%u,%u,%u,%u,%d,%d],\n", key, gdk_keyval_to_unicode(key),
         gdk_unicode_to_keyval(key), lower, upper, gdk_keyval_is_lower(key),
         gdk_keyval_is_upper(key));
}

int main(void) {
  puts("import * as g from 'ziran/gtk3/gdk'; import {print} from 'ziran'; export "
       "function "
       "main():void { const cases=[");
  for (guint i = 0; i < 256; i++) {
    probe(i);
  }
  for (guint i = 256; i < 65536; i += 113) {
    probe(i);
  }
  for (guint i = 0; i < 0x110000; i += 2357) {
    probe(0x1000000 | i);
  }
  const guint cases[] = {GDK_KEY_Return,
                         GDK_KEY_Greek_ALPHA,
                         GDK_KEY_Greek_finalsmallsigma,
                         GDK_KEY_Cyrillic_YA,
                         GDK_KEY_Aogonek,
                         GDK_KEY_KP_Add,
                         GDK_KEY_KP_Enter,
                         GDK_KEY_VoidSymbol,
                         GDK_KEY_AudioLowerVolume,
                         0x1000041,
                         0x10000df,
                         0x10003c3,
                         0x101f600,
                         0x101e9e,
                         0x10400,
                         0x1010400,
                         0x1010428,
                         0x10001c5,
                         0x100212a,
                         0x103a,
                         0x03c3,
                         0x1f600,
                         0x10ffff};
  for (guint i = 0; i < G_N_ELEMENTS(cases); i++) {
    probe(cases[i]);
  }
  puts("];for(const row of cases){const k=row[0],c=g.gdk_keyval_convert_case(k);const "
       "actual=[k,g.gdk_keyval_to_unicode(k),g.gdk_unicode_to_keyval(k),g.gdk_keyval_"
       "to_lower(k),g.gdk_keyval_to_upper(k),g.gdk_keyval_is_lower(k)?1:0,g.gdk_keyval_"
       "is_upper(k)?1:0]; "
       "if(JSON.stringify(actual)!==JSON.stringify(row)||c.lower!==row[3]||c.upper!=="
       "row[4])throw new Error(JSON.stringify([row,actual,c]));}print(cases.length);}");
}
