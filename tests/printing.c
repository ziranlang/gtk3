// Emit a portable consumer using the installed GTK library as the oracle.
#include <gtk/gtk.h>
#include <stdio.h>

static void paper(GtkPaperSize *p) {
  const char *ppd = gtk_paper_size_get_ppd_name(p);
  printf("paper(p,\"%s\",\"%s\",%s%s%s,%.17g,%.17g,%d,%d);\n",
         gtk_paper_size_get_name(p), gtk_paper_size_get_display_name(p),
         ppd ? "\"" : "", ppd ? ppd : "null", ppd ? "\"" : "",
         gtk_paper_size_get_width(p, GTK_UNIT_MM),
         gtk_paper_size_get_height(p, GTK_UNIT_MM), gtk_paper_size_is_custom(p),
         gtk_paper_size_is_ipp(p));
}

#define GET(k)                                                                         \
  printf("eq(m.gtk_print_settings_get_" #k "(s),%.17g);\n",                            \
         (double)gtk_print_settings_get_##k(s))
#define SET(k, v)                                                                      \
  do {                                                                                 \
    gtk_print_settings_set_##k(s, v);                                                  \
    printf("m.gtk_print_settings_set_" #k "(s,%.17g);\n", (double)(v));                \
    GET(k);                                                                            \
  } while (0)

static void setting(const char *key, const char *value, gpointer data) {
  (void)data;
  printf("eq(m.gtk_print_settings_get(s,'%s'),'%s');\n", key, value);
}

int main(void) {
  puts("import * as m from 'ziran/gtk3/view';import {print} from 'ziran';\n"
       "function eq(a:any,b:any){if(a!==b && !(typeof a==='number' && "
       "Math.abs(a-b)<1e-7))throw new Error('got '+a+' expected '+b);}\n"
       "function "
       "paper(p:any,n:any,d:any,ppd:any,w:any,h:any,c:any,i:any){eq(m.gtk_paper_size_"
       "get_name(p),n);eq(m.gtk_paper_"
       "size_get_display_name(p),d);eq(m.gtk_paper_size_get_ppd_name(p),ppd);eq(m.gtk_"
       "paper_size_get_width(p,3),w);eq(m.gtk_paper_size_get_height(p,3),h);eq(m.gtk_"
       "paper_size_is_custom(p),c);eq(m.gtk_paper_size_is_ipp(p),i);}\n"
       "export function main(){let list=m.gtk_paper_size_get_paper_sizes(0);let p; ");
  GList *media = gtk_paper_size_get_paper_sizes(FALSE);
  int i = 0;
  for (GList *l = media; l; l = l->next) {
    printf("p=list[%d];", i++);
    paper(l->data);
  }
  printf("eq(list.length,%d);\n", i);
  g_list_free_full(media, (GDestroyNotify)gtk_paper_size_free);
  puts("p=m.gtk_paper_size_new('iso_a4_210x297mm');");
  paper(gtk_paper_size_new("iso_a4_210x297mm"));
  puts("p=m.gtk_paper_size_new_from_ppd('Letter','Label',10,20);");
  paper(gtk_paper_size_new_from_ppd("Letter", "Label", 10, 20));
  puts("p=m.gtk_paper_size_new_from_ipp('iso_a4_210x297mm',595,842);");
  paper(gtk_paper_size_new_from_ipp("iso_a4_210x297mm", 595, 842));
  GtkPaperSize *p = gtk_paper_size_new_custom("card", "Card", 4, 6, GTK_UNIT_INCH);
  puts("p=m.gtk_paper_size_new_custom('card','Card',4,6,2);let "
       "t=m.gtk_page_setup_new();m.gtk_page_setup_set_paper_size_and_default_margins(t,"
       "p);m.gtk_paper_size_set_size(p,40,80,3);p=m.gtk_page_setup_get_paper_size(t);");
  paper(p);
  GtkPageSetup *t = gtk_page_setup_new();
  gtk_page_setup_set_paper_size_and_default_margins(t, p);
  gtk_page_setup_set_left_margin(t, 9, GTK_UNIT_MM);
  gtk_page_setup_set_top_margin(t, 12, GTK_UNIT_POINTS);
  puts("m.gtk_page_setup_set_left_margin(t,9,3);m.gtk_page_setup_set_top_margin(t,12,1)"
       ";t=m.gtk_page_setup_new_from_gvariant(m.gtk_page_setup_to_gvariant(m.gtk_page_"
       "setup_copy(t)));");
  for (int o = 0; o < 4; o++) {
    gtk_page_setup_set_orientation(t, o);
    printf("m.gtk_page_setup_set_orientation(t,%d);\n", o);
    for (int u = 1; u <= 3; u++) {
#define EXTENT(k)                                                                      \
  printf("eq(m.gtk_page_setup_get_" #k "(t,%d),%.17g);\n", u,                          \
         gtk_page_setup_get_##k(t, u))
      EXTENT(page_width);
      EXTENT(page_height);
      EXTENT(paper_width);
      EXTENT(paper_height);
    }
  }
  GtkPrintSettings *s = gtk_print_settings_new();
  puts("let s=m.gtk_print_settings_new();");
  GET(quality);
  GET(resolution);
  GET(printer_lpi);
  GET(scale);
  GET(n_copies);
  GET(number_up);
  GET(use_color);
  SET(orientation, 3);
  SET(quality, 2);
  SET(duplex, 1);
  SET(page_set, 2);
  SET(print_pages, 2);
  SET(number_up_layout, 7);
  SET(number_up, 4);
  SET(collate, 1);
  SET(reverse, 1);
  SET(use_color, 0);
  SET(scale, 25.4);
  SET(printer_lpi, 120);
  SET(n_copies, 3);
  GtkPageRange ranges[] = {{0, 0}, {2, 5}};
  gtk_print_settings_set_page_ranges(s, ranges, 2);
  gtk_print_settings_set_resolution_xy(s, 300, 600);
  gtk_print_settings_set_paper_size(s, p);
  puts("m.gtk_print_settings_set_page_ranges(s,[{start:0,end:0},{start:2,end:5}],2);m."
       "gtk_print_settings_set_resolution_xy(s,300,600);m.gtk_print_settings_set_paper_"
       "size(s,p);let "
       "copy=m.gtk_print_settings_copy(s);m.gtk_print_settings_unset(s,'scale');eq(m."
       "gtk_print_settings_has_key(s,'scale'),0);s=m.gtk_print_settings_new_from_"
       "gvariant(m.gtk_print_settings_to_gvariant(copy));eq(m.gtk_print_settings_get_"
       "page_ranges(s)[1].end,5);p=m.gtk_print_settings_get_paper_size(s);");
  paper(gtk_print_settings_get_paper_size(s));
  gtk_print_settings_foreach(s, setting, NULL);
  GET(resolution_x);
  GET(resolution_y);
  GKeyFile *file = g_key_file_new();
  gtk_page_setup_to_key_file(t, file, NULL);
  gtk_print_settings_to_key_file(s, file, NULL);
  gtk_paper_size_to_key_file(p, file, "Media");
  puts("p=m.gtk_page_setup_get_paper_size(t);let "
       "file:any={};m.gtk_page_setup_to_key_file(t,file,null);m.gtk_print_settings_to_"
       "key_file(s,file,null);m.gtk_paper_size_to_key_file(p,file,'Media');");
  printf("eq(file['Page Setup'].Orientation,'%s');eq(file['Print "
         "Settings'].quality,'%s');eq(file.Media.Width,'%s');\n",
         g_key_file_get_string(file, "Page Setup", "Orientation", NULL),
         g_key_file_get_string(file, "Print Settings", "quality", NULL),
         g_key_file_get_string(file, "Media", "Width", NULL));
  puts("p=m.gtk_paper_size_new_from_key_file(file,'Media');");
  paper(gtk_paper_size_new_from_key_file(file, "Media", NULL));
  puts("t=m.gtk_page_setup_new_from_key_file(file,null);s=m.gtk_print_settings_new_"
       "from_key_file(file,null);eq(m.gtk_page_setup_load_key_file(t,file,'missing'),0)"
       ";eq(m.gtk_print_settings_load_key_file(s,file,'missing'),0);");
  gtk_print_settings_set_printer(s, " Desk\\jet\nA");
  puts("m.gtk_print_settings_set_printer(s,' "
       "Desk\\\\jet\\nA');eq(m.gtk_print_settings_to_file(s,'settings.ini'),1);eq(m."
       "gtk_page_setup_to_file(t,'page.ini'),1);s=m.gtk_print_settings_new_from_file('"
       "settings.ini');t=m.gtk_page_setup_new_from_file('page.ini');eq(m.gtk_print_"
       "settings_get_printer(s),' "
       "Desk\\\\jet\\nA');eq(m.gtk_print_settings_load_file(s,'settings.ini'),1);eq(m."
       "gtk_page_setup_load_file(t,'page.ini'),1);eq(m.gtk_print_settings_new_from_"
       "file('missing.ini'),null);");
  printf("eq(m.gtk_page_setup_get_page_width(t,3),%.17g);\n",
         gtk_page_setup_get_page_width(t, GTK_UNIT_MM));
  GET(scale);
  puts("print('GTK 3.24.49 printing passed');}");
  return 0;
}
