#include <gtk/gtk.h>
#include <stdio.h>

static void check(const char *expr, int expected, int offset) {
  printf("if((%s)!==%d) throw new Error(\"%s at %d expected %d got \"+(%s));\n", expr,
         expected, expr, offset, expected, expr);
}

#define MOVE(name)                                                                     \
  do {                                                                                 \
    GtkTextIter j = i;                                                                 \
    int moved = gtk_text_view_##name(v, &j);                                           \
    puts("j=m.gtk_text_iter_copy(i); moved=m.gtk_text_view_" #name "(v,j);");          \
    check("moved?1:0", moved, p);                                                      \
    check("m.gtk_text_iter_get_offset(j)", gtk_text_iter_get_offset(&j), p);           \
  } while (0)

static void compare(GtkTextView *v, const char *text, const char *literal) {
  GtkTextBuffer *b = gtk_text_view_get_buffer(v);
  gtk_text_buffer_set_text(b, text, -1);
  while (gtk_events_pending()) {
    gtk_main_iteration();
  }
  printf("m.gtk_text_buffer_set_text(b,'%s',-1);\n", literal);
  for (int p = 0; p <= gtk_text_buffer_get_char_count(b); p++) {
    GtkTextIter i;
    gtk_text_buffer_get_iter_at_offset(b, &i, p);
    printf("i=m.gtk_text_buffer_get_iter_at_offset(b,%d);\n", p);
    check("m.gtk_text_view_starts_display_line(v,i)?1:0",
          gtk_text_view_starts_display_line(v, &i), p);
    MOVE(forward_display_line);
    MOVE(backward_display_line);
    MOVE(forward_display_line_end);
    MOVE(backward_display_line_start);
    for (int d = -1; d <= 1; d += 2) {
      GtkTextIter j = i;
      int moved = gtk_text_view_move_visually(v, &j, d);
      printf(
          "j=m.gtk_text_iter_copy(i); moved=m.gtk_text_view_move_visually(v,j,%d);\n",
          d);
      check("moved?1:0", moved, p);
      check("m.gtk_text_iter_get_offset(j)", gtk_text_iter_get_offset(&j), p);
    }
    GdkRectangle r, c;
    int y, h;
    gtk_text_view_get_iter_location(v, &i, &r);
    gtk_text_view_get_cursor_locations(v, &i, &c, NULL);
    gtk_text_view_get_line_yrange(v, &i, &y, &h);
    puts("r=m.gtk_text_view_get_iter_location(v,i);c=m.gtk_text_view_get_cursor_"
         "locations(v,i).strong;l=m.gtk_text_view_get_line_yrange(v,i);");
    check("r.x", r.x, p);
    check("r.y", r.y, p);
    check("r.width", r.width, p);
    check("r.height", r.height, p);
    check("c.x", c.x, p);
    check("c.width", c.width, p);
    check("l.y", y, p);
    check("l.height", h, p);
  }
}

int main(int argc, char **argv) {
  gtk_init(&argc, &argv);
  GtkWidget *w = gtk_window_new(GTK_WINDOW_TOPLEVEL), *a = gtk_text_view_new();
  GtkTextView *v = GTK_TEXT_VIEW(a);
  gtk_container_add(GTK_CONTAINER(w), a);
  gtk_text_view_set_monospace(v, TRUE);
  gtk_text_view_set_wrap_mode(v, GTK_WRAP_CHAR);
  gtk_text_view_set_left_margin(v, 3);
  gtk_text_view_set_top_margin(v, 5);
  gtk_text_view_set_pixels_above_lines(v, 2);
  gtk_text_view_set_pixels_below_lines(v, 1);
  gtk_text_view_set_border_window_size(v, GTK_TEXT_WINDOW_LEFT, 4);
  gtk_text_view_set_border_window_size(v, GTK_TEXT_WINDOW_TOP, 6);
  gtk_widget_set_size_request(a, 40, 120);
  gtk_widget_show_all(w);
  while (gtk_events_pending()) {
    gtk_main_iteration();
  }
  puts(
      "import * as m from 'ziran/gtk3/view';import {print} from 'ziran';export "
      "function main(){const "
      "v=m.gtk_text_view_new(),b=m.gtk_text_view_get_buffer(v);let "
      "i:any=null,j:any=null,moved:any=null,r:any=null,c:any=null,l:any=null;"
      "m.gtk_text_view_set_monospace(v,true);m.gtk_text_view_set_wrap_mode(v,1);m.gtk_"
      "text_view_set_left_margin(v,3);m.gtk_text_view_set_top_margin(v,5);m.gtk_text_"
      "view_set_pixels_above_lines(v,2);m.gtk_text_view_set_pixels_below_lines(v,1);m."
      "gtk_text_view_set_border_window_size(v,3,4);m.gtk_text_view_set_border_window_"
      "size(v,5,6);const "
      "win=m.gtk_window_new(0);m.gtk_container_add(win,v);m.gtk_widget_show(v);m.gtk_"
      "widget_realize(v);m.gtk_widget_size_allocate(v,{x:0,y:0,width:40,height:120});");
  GdkRectangle r;
  gtk_text_view_get_visible_rect(v, &r);
  puts("r=m.gtk_text_view_get_visible_rect(v);");
  check("r.width", r.width, 0);
  check("r.height", r.height, 0);
  check("r.y", r.y, 0);
  for (int t = 1; t <= 5; t++) {
    if (t == 4) {
      continue;
    }
    int x, y;
    gtk_text_view_buffer_to_window_coords(v, t, 10, 20, &x, &y);
    printf("r=m.gtk_text_view_buffer_to_window_coords(v,%d,10,20);c=m.gtk_text_view_"
           "window_to_buffer_coords(v,%d,r.x,r.y);\n",
           t, t);
    check("r.x", x, t);
    check("r.y", y, t);
    check("c.x", 10, t);
    check("c.y", 20, t);
    printf("l=m.gtk_text_view_get_window(v,%d);\n", t);
    check("m.gtk_text_view_get_window_type(v,l)",
          gtk_text_view_get_window_type(v, gtk_text_view_get_window(v, t)), t);
  }
  compare(v, "", "");
  compare(v, "é\nβ", "é\\nβ");
  compare(v, "abcdefghijk", "abcdefghijk");
  compare(v, "abc\n\nxyz12\n", "abc\\n\\nxyz12\\n");
  for (int x = -1; x <= 32; x += 4) {
    GtkTextIter i;
    int trailing, inside = gtk_text_view_get_iter_at_position(v, &i, &trailing, x, 4);
    printf("i=m.gtk_text_view_get_iter_at_position(v,%d,4);j=m.gtk_text_view_get_iter_"
           "at_location(v,%d,4);\n",
           x, x);
    check("i.inside?1:0", inside, x);
    check("i.trailing", trailing, x);
    check("i.offset", gtk_text_iter_get_offset(&i), x);
    gtk_text_view_get_iter_at_location(v, &i, x, 4);
    check("j.offset", gtk_text_iter_get_offset(&i), x);
  }
  GtkTextIter i;
  int top;
  gtk_text_view_get_line_at_y(v, &i, 60, &top);
  puts("l=m.gtk_text_view_get_line_at_y(v,60);");
  check("l.iter.offset", gtk_text_iter_get_offset(&i), 60);
  check("l.line_top", top, 60);
  gtk_text_buffer_get_start_iter(gtk_text_view_get_buffer(v), &i);
  check("m.gtk_text_view_scroll_to_iter(v,m.gtk_text_buffer_get_start_iter(b),0,false,"
        "0,0)?1:0",
        gtk_text_view_scroll_to_iter(v, &i, 0, FALSE, 0, 0), 0);
  GtkTextAttributes *attrs = gtk_text_view_get_default_attributes(v);
  check("m.gtk_text_view_get_default_attributes(v).left_margin", attrs->left_margin, 0);
  gtk_text_attributes_unref(attrs);
  check("m.gtk_text_view_get_border_window_size(v,3)",
        gtk_text_view_get_border_window_size(v, GTK_TEXT_WINDOW_LEFT), 0);
  G_GNUC_BEGIN_IGNORE_DEPRECATIONS
  check("m.gtk_text_view_get_hadjustment(v)===m.gtk_scrollable_get_hadjustment(v)?1:0",
        gtk_text_view_get_hadjustment(v) ==
            gtk_scrollable_get_hadjustment(GTK_SCROLLABLE(v)),
        0);
  check("m.gtk_text_view_get_vadjustment(v)===m.gtk_scrollable_get_vadjustment(v)?1:0",
        gtk_text_view_get_vadjustment(v) ==
            gtk_scrollable_get_vadjustment(GTK_SCROLLABLE(v)),
        0);
  G_GNUC_END_IGNORE_DEPRECATIONS
  GtkTextBuffer *b = gtk_text_view_get_buffer(v);
  gtk_text_buffer_place_cursor(b, &i);
  GtkTextMark *mark = gtk_text_buffer_get_insert(b);
  gtk_text_view_scroll_to_mark(v, mark, 0, FALSE, 0, 0);
  gtk_text_view_scroll_mark_onscreen(v, mark);
  puts("m.gtk_text_buffer_place_cursor(b,m.gtk_text_buffer_get_start_iter(b));const "
       "mark=m.gtk_text_buffer_get_insert(b);m.gtk_text_view_scroll_to_mark(v,mark,0,"
       "false,0,0);m.gtk_text_view_scroll_mark_onscreen(v,mark);");
  check("m.gtk_text_view_move_mark_onscreen(v,mark)?1:0",
        gtk_text_view_move_mark_onscreen(v, mark), 0);
  check("m.gtk_text_view_place_cursor_onscreen(v)?1:0",
        gtk_text_view_place_cursor_onscreen(v), 0);
  GtkTextChildAnchor *anchor = gtk_text_buffer_create_child_anchor(b, &i);
  GtkWidget *child = gtk_label_new("a"), *floating = gtk_label_new("b");
  gtk_text_view_add_child_at_anchor(v, child, anchor);
  gtk_text_view_add_child_in_window(v, floating, GTK_TEXT_WINDOW_TEXT, 2, 3);
  gtk_text_view_move_child(v, floating, 8, 9);
  puts("const "
       "anchor=m.gtk_text_buffer_create_child_anchor(b,m.gtk_text_buffer_get_start_"
       "iter(b)),child=m.gtk_label_new('a'),floating=m.gtk_label_new('b');m.gtk_text_"
       "view_add_child_at_anchor(v,child,anchor);m.gtk_text_view_add_child_in_window(v,"
       "floating,2,2,3);m.gtk_text_view_move_child(v,floating,8,9);");
  GList *widgets = gtk_text_child_anchor_get_widgets(anchor);
  check("m.gtk_text_child_anchor_get_widgets(anchor).length", g_list_length(widgets),
        0);
  g_list_free(widgets);
  check("m.gtk_widget_get_parent(floating)===v?1:0",
        gtk_widget_get_parent(floating) == a, 0);
  puts("print('GtkTextView GTK 3.24.49 passed');}");
  gtk_widget_destroy(w);
  return 0;
}
