#include <gdk/gdk.h>
#include <stdio.h>

int main(void) {
  GdkGeometry g = {.min_width = 320,
                   .min_height = 240,
                   .max_width = 900,
                   .max_height = 720,
                   .base_width = 343,
                   .base_height = 261,
                   .width_inc = 13,
                   .height_inc = 17,
                   .min_aspect = 1.25,
                   .max_aspect = 1.75};
  int sizes[][2] = {{-31, 0},   {319, 239}, {320, 240},  {640, 480}, {321, 700},
                    {342, 260}, {900, 101}, {1240, 830}, {51, 233},  {642, 367}};
  puts("import * as gdk from 'ziran/gtk3/gdk';import {print} from 'ziran';"
       "export function main(){let index=0; const cases=[");
  for (int variant = 0; variant < 3; ++variant) {
    if (variant == 1) {
      g.width_inc = -2;
      g.height_inc = 0;
      g.min_width = 500;
      g.min_height = 480;
    } else if (variant == 2) {
      g.min_aspect = 0;
    }
    for (int mask = 0; mask < 64; mask += 2) {
      for (unsigned i = 0; i < G_N_ELEMENTS(sizes); ++i) {
        int w, h;
        gdk_window_constrain_size(&g, mask, sizes[i][0], sizes[i][1], &w, &h);
        printf("[%d,%d,%d,%d,%d,%d],\n", variant, mask, sizes[i][0], sizes[i][1], w, h);
      }
    }
  }
  puts("];for(const c of cases){const v=c[0];const hints={min_width:v?500:320,"
       "min_height:v?480:240,max_width:900,max_height:720,base_width:343,base_height:"
       "261,"
       "width_inc:v?-2:13,height_inc:v?0:17,min_aspect:v===2?0:1.25,max_aspect:1.75};"
       "const size=gdk.gdk_window_constrain_size(hints,c[1],c[2],c[3]);"
       "if(size.width!==c[4]||size.height!==c[5])throw new "
       "Error(JSON.stringify([c,size]));"
       "index++;}print(index);}");
  return 0;
}
