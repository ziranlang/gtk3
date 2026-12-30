#include <ziran_value.h>
#include <zx.h>

static int overlaps(double x, double y, double w, double h, double a, double b,
                    double u, double v) {
  return w > 0 && h > 0 && u > 0 && v > 0 && x < a + u && a < x + w && y < b + v &&
         b < y + h;
}

static double intersects(double x, double y, double width, double height, double ax,
                         double ay, double aw, double ah, double nx, double ny,
                         double nw, double nh) {
  return overlaps(x, y, width, height, ax, ay, aw, ah) ||
         overlaps(x, y, width, height, nx, ny, nw, nh);
}

// Rows are in model order. Tree columns use full background allocations.
static Value widget(void) {
  return zx_props("visible", zx_bool(0), "sensitive", zx_bool(1), "width", -1, "height",
                  -1);
}

static Value make_view(int tree) {
  Value v = widget();
  zx_set(v, "rows", zx_array());
  zx_set(v, "tree", tree);
  zx_set(v, "anchor", -1);
  zx_set(v, "mode", 1);
  zx_set(v, "drag", zx_bool(0));
  zx_set(v, "scrollX", 0);
  zx_set(v, "scrollY", 0);
  zx_set(v, "header", 0);
  zx_set(v, "padding", 6);
  return v;
}

static Value icon_new(void) {
  return make_view(0);
}

static Value tree_new(void) {
  return make_view(1);
}

static Value selection(Value v) {
  return v;
}

static Value rect(double x, double y, double w, double h) {
  return zx_props("x", x, "y", y, "width", w, "height", h);
}

static int inside(Value r, double x, double y, int last_column, int interior_row) {
  double left = zx_number(zx_get(r, "x")), top = zx_number(zx_get(r, "y"));
  double width = zx_number(zx_get(r, "width")), height = zx_number(zx_get(r, "height"));
  // GTK 3 includes the horizontal adjustment upper bound and can return
  // the preceding row at a shared vertical boundary.
  return width > 0 && height > 0 && x >= left && y >= top &&
         (x < left + width || (last_column && x == left + width)) &&
         (y < top + height || (interior_row && y == top + height));
}

static int count(Value v) {
  return (int)zxv_length(zx_get(v, "rows"));
}

static Value row(Value v, int i) {
  return zx_get(zx_get(v, "rows"), i);
}

static double append(Value v, Value cells) {
  int i = count(v);
  zx_set(zx_get(v, "rows"), i, zx_props("cells", cells, "selected", 0));
  return i;
}

static Value hit(Value v, double x, double y) {
  int tree = zxv_truth(zx_get(v, "tree"));
  if (tree && (x < 0 || y < 0)) {
    return zx_null();
  }
  for (int i = 0; i < count(v); i++) {
    Value cells = zx_get(row(v, i), "cells");
    for (int j = 0; j < zxv_length(cells); j++) {
      Value r = zx_get(cells, j);
      if (inside(r, x, y, tree && j + 1 == zxv_length(cells),
                 tree && i + 1 < count(v))) {
        return zx_props("path", i, "cell", j, "column", j, "cell_x",
                        x - zx_number(zx_get(r, "x")), "cell_y",
                        y - zx_number(zx_get(r, "y")));
      }
    }
  }
  return zx_null();
}

static Value path_at(Value v, double x, double y) {
  Value h = hit(v, x, y);
  if (zxv_truth(h)) {
    return zx_get(h, "path");
  }
  return zx_null();
}

static double mode(Value v) {
  return zx_number(zx_get(v, "mode"));
}

static int valid(Value v, double i) {
  return i >= 0 && i < count(v) && i == (int)i;
}

static Value selected(Value v, double i) {
  return zx_bool(valid(v, i) && zxv_truth(zx_get(row(v, i), "selected")));
}

static void mark_all(Value v, int state) {
  for (int i = 0; i < count(v); i++) {
    zx_set(row(v, i), "selected", state);
  }
}

static void set_mode(Value v, double m) {
  if (m == mode(v) || m < 0 || m > 3 || m != (int)m) {
    return;
  }
  int tree = zxv_truth(zx_get(v, "tree"));
  if (m == 0 || (tree && m != 3) || mode(v) == 3) {
    double anchor = zx_number(zx_get(v, "anchor"));
    int keep = tree && m != 0 && zxv_truth(selected(v, anchor));
    mark_all(v, 0);
    if (keep) {
      zx_set(row(v, anchor), "selected", 1);
    } else {
      zx_set(v, "anchor", -1);
    }
  }
  zx_set(v, "drag", zx_bool(0));
  zx_set(v, "mode", m);
}

static void select_path(Value v, double i) {
  if (!valid(v, i) || mode(v) == 0 || zxv_truth(selected(v, i))) {
    return;
  }
  if (mode(v) != 3) {
    mark_all(v, 0);
  }
  zx_set(row(v, i), "selected", 1);
  zx_set(v, "anchor", i);
}

static void unselect_path(Value v, double i) {
  if (valid(v, i) && (mode(v) != 2 || zxv_truth(zx_get(v, "tree")))) {
    zx_set(row(v, i), "selected", 0);
  }
}

static void select_all(Value v) {
  if (mode(v) == 3) {
    mark_all(v, 1);
  }
}

static void unselect_all(Value v) {
  if (mode(v) != 2 || zxv_truth(zx_get(v, "tree"))) {
    mark_all(v, 0);
  }
}

static Value paths(Value v) {
  Value a = zx_array();
  int reverse = !zxv_truth(zx_get(v, "tree"));
  int n = 0;
  for (int i = 0; i < count(v); i++) {
    int k = reverse ? count(v) - 1 - i : i;
    if (zxv_truth(selected(v, k))) {
      zx_set(a, n++, k);
    }
  }
  return a;
}

static double n_selected(Value v) {
  return zxv_length(paths(v));
}

static void show(Value v) {
  zx_set(v, "visible", zx_bool(1));
}

static void hide(Value v) {
  zx_set(v, "visible", zx_bool(0));
}

static void set_visible(Value v, Value b) {
  zx_set(v, "visible", zx_bool(zxv_truth(b)));
}

static Value visible(Value v) {
  return zx_get(v, "visible");
}

static void set_sensitive(Value v, Value b) {
  zx_set(v, "sensitive", zx_bool(zxv_truth(b)));
}

static Value sensitive(Value v) {
  return zx_get(v, "sensitive");
}

static void set_size(Value v, double w, double h) {
  if (w >= -1 && h >= -1) {
    zx_set(v, "width", w == 0 ? 1 : w);
    zx_set(v, "height", h == 0 ? 1 : h);
  }
}

static Value size(Value v) {
  return zx_props("width", zx_get(v, "width"), "height", zx_get(v, "height"));
}

static void change_range(Value v, double first, double last, int state) {
  if (!valid(v, first) || !valid(v, last) || (state && mode(v) != 3)) {
    return;
  }
  zx_set(v, "anchor", first);
  int low = first < last ? first : last, high = first < last ? last : first;
  for (int i = low; i <= high; i++) {
    zx_set(row(v, i), "selected", state);
  }
}

static void select_range(Value v, double first, double last) {
  change_range(v, first, last, 1);
}

static void unselect_range(Value v, double first, double last) {
  change_range(v, first, last, 0);
}

static Value get_selected(Value v) {
  if (mode(v) != 3) {
    for (int i = 0; i < count(v); i++) {
      if (zxv_truth(selected(v, i))) {
        return zx(i);
      }
    }
  }
  return zx_null();
}

static void replace_cells(Value v, double path, Value cells) {
  if (valid(v, path)) {
    zx_set(row(v, path), "cells", cells);
  }
}

static void clear_rows(Value v) {
  zx_set(v, "rows", zx_array());
  zx_set(v, "anchor", -1);
  zx_set(v, "drag", zx_bool(0));
}

static void begin_band(Value v, double x, double y, Value additive) {
  if (mode(v) != 3) {
    return;
  }
  zx_set(v, "drag", zx_bool(1));
  zx_set(v, "originX", x);
  zx_set(v, "originY", y);
  if (!zxv_truth(additive)) {
    mark_all(v, 0);
  }
  for (int i = 0; i < count(v); i++) {
    zx_set(row(v, i), "before", selected(v, i));
  }
}

static int row_overlaps(Value item, double x, double y, double width, double height) {
  Value cells = zx_get(item, "cells");
  for (int j = 0; j < zxv_length(cells); j++) {
    Value r = zx_get(cells, j);
    if (overlaps(x, y, width, height, zx_number(zx_get(r, "x")),
                 zx_number(zx_get(r, "y")), zx_number(zx_get(r, "width")),
                 zx_number(zx_get(r, "height")))) {
      return 1;
    }
  }
  return 0;
}

static void update_band(Value v, double x, double y) {
  if (!zxv_truth(zx_get(v, "drag"))) {
    return;
  }
  double ox = zx_number(zx_get(v, "originX")), oy = zx_number(zx_get(v, "originY"));
  double left = x < ox ? x : ox, top = y < oy ? y : oy,
         width = x < ox ? ox - x : x - ox, height = y < oy ? oy - y : y - oy;
  // XOR with the snapshot at pointer down, never the preceding motion event.
  for (int i = 0; i < count(v); i++) {
    Value item = row(v, i);
    int before = zxv_truth(zx_get(item, "before"));
    zx_set(item, "selected", before != row_overlaps(item, left, top, width, height));
  }
}

static void end_band(Value v) {
  zx_set(v, "drag", zx_bool(0));
}

static void set_scroll(Value v, double x, double y, double header) {
  zx_set(v, "scrollX", x);
  zx_set(v, "scrollY", y);
  zx_set(v, "header", header);
}

static Value point(double x, double y) {
  return zx_props("x", x, "y", y);
}

static Value widget_to_bin(Value v, double x, double y) {
  return point(x + zx_number(zx_get(v, "scrollX")),
               y + (zxv_truth(zx_get(v, "tree")) ? -zx_number(zx_get(v, "header"))
                                                 : zx_number(zx_get(v, "scrollY"))));
}

static Value bin_to_widget(Value v, double x, double y) {
  return point(x - zx_number(zx_get(v, "scrollX")), y + zx_number(zx_get(v, "header")));
}

static Value tree_to_bin(Value v, double x, double y) {
  return point(x, y - zx_number(zx_get(v, "scrollY")));
}

static Value bin_to_tree(Value v, double x, double y) {
  return point(x, y + zx_number(zx_get(v, "scrollY")));
}

static Value widget_to_tree(Value v, double x, double y) {
  return widget_to_bin(v, x, y + zx_number(zx_get(v, "scrollY")));
}

static Value tree_to_widget(Value v, double x, double y) {
  return bin_to_widget(v, x, y - zx_number(zx_get(v, "scrollY")));
}

static Value allocation(Value v, double path, double cell) {
  if (!valid(v, path)) {
    return zx_null();
  }
  Value cells = zx_get(row(v, path), "cells");
  if (!(cell >= 0 && cell < zxv_length(cells) && cell == (int)cell)) {
    return zx_null();
  }
  Value r = zx_get(cells, cell);
  double x = zx_number(zx_get(r, "x")), y = zx_number(zx_get(r, "y"));
  if (!zxv_truth(zx_get(v, "tree"))) {
    x -= zx_number(zx_get(v, "scrollX"));
    y -= zx_number(zx_get(v, "scrollY"));
  }
  return rect(x, y, zx_number(zx_get(r, "width")), zx_number(zx_get(r, "height")));
}

static Value intersection(Value a, Value b) {
  double x = zx_number(zx_get(a, "x")), y = zx_number(zx_get(a, "y")),
         u = zx_number(zx_get(b, "x")), v = zx_number(zx_get(b, "y"));
  double right = x + zx_number(zx_get(a, "width")),
         bottom = y + zx_number(zx_get(a, "height")),
         r = u + zx_number(zx_get(b, "width")), d = v + zx_number(zx_get(b, "height"));
  double left = x > u ? x : u, top = y > v ? y : v, w = (right < r ? right : r) - left,
         h = (bottom < d ? bottom : d) - top;
  if (w <= 0 || h <= 0) {
    return zx_null();
  }
  return rect(left, top, w, h);
}

static Value rectangle_union(Value a, Value b) {
  double x = zx_number(zx_get(a, "x")), y = zx_number(zx_get(a, "y")),
         u = zx_number(zx_get(b, "x")), v = zx_number(zx_get(b, "y"));
  double right = x + zx_number(zx_get(a, "width")),
         bottom = y + zx_number(zx_get(a, "height")),
         r = u + zx_number(zx_get(b, "width")), d = v + zx_number(zx_get(b, "height"));
  double left = x < u ? x : u, top = y < v ? y : v;
  return rect(left, top, (right > r ? right : r) - left,
              (bottom > d ? bottom : d) - top);
}

static Value rectangle_equal(Value a, Value b) {
  return zx_equal(zx_get(a, "x"), zx_get(b, "x")) &&
                 zx_equal(zx_get(a, "y"), zx_get(b, "y")) &&
                 zx_equal(zx_get(a, "width"), zx_get(b, "width")) &&
                 zx_equal(zx_get(a, "height"), zx_get(b, "height"))
             ? zx_bool(1)
             : zx_bool(0);
}

static Value icon_rect(Value v, double path, Value cell) {
  if (!valid(v, path)) {
    return zx_null();
  }
  if (zxv_is_number(cell)) {
    return allocation(v, path, zx_number(cell));
  }
  Value cells = zx_get(row(v, path), "cells");
  if (!zxv_length(cells)) {
    return zx_null();
  }
  Value area = allocation(v, path, 0);
  for (int j = 1; j < zxv_length(cells); j++) {
    area = rectangle_union(area, allocation(v, path, j));
  }
  double pad = zx_number(zx_get(v, "padding"));
  return rect(zx_number(zx_get(area, "x")) - pad, zx_number(zx_get(area, "y")) - pad,
              zx_number(zx_get(area, "width")) + 2 * pad,
              zx_number(zx_get(area, "height")) + 2 * pad);
}

static double padding(Value v) {
  return zx_number(zx_get(v, "padding"));
}

static void set_padding(Value v, double n) {
  if (n >= 0) {
    zx_set(v, "padding", n);
  }
}

extern double gtk3_cell_intersects(double x, double y, double width, double height,
                                   double ax, double ay, double aw, double ah,
                                   double nx, double ny, double nw, double nh);
extern zx_value gtk3_rectangle(double x, double y, double w, double h);
extern double gtk3_append_row(zx_value v, zx_value cells);
extern zx_value gtk_icon_view_new(void);
extern zx_value gtk_tree_view_new(void);
extern zx_value gtk_tree_view_get_selection(zx_value v);
extern zx_value gtk_icon_view_get_item_at_pos(zx_value v, double x, double y);
extern zx_value gtk_tree_view_get_path_at_pos(zx_value v, double x, double y);
extern zx_value gtk_icon_view_get_path_at_pos(zx_value v, double x, double y);
extern double gtk_tree_selection_count_selected_rows(zx_value v);
extern void gtk_icon_view_select_path(zx_value v, double i);
extern void gtk_icon_view_unselect_path(zx_value v, double i);
extern void gtk_icon_view_select_all(zx_value v);
extern void gtk_icon_view_unselect_all(zx_value v);
extern zx_value gtk_icon_view_get_selected_items(zx_value v);
extern zx_value gtk_icon_view_path_is_selected(zx_value v, double i);
extern double gtk_icon_view_get_selection_mode(zx_value v);
extern void gtk_icon_view_set_selection_mode(zx_value v, double m);
extern void gtk_tree_selection_select_path(zx_value v, double i);
extern void gtk_tree_selection_unselect_path(zx_value v, double i);
extern void gtk_tree_selection_select_all(zx_value v);
extern void gtk_tree_selection_unselect_all(zx_value v);
extern zx_value gtk_tree_selection_get_selected_rows(zx_value v);
extern zx_value gtk_tree_selection_path_is_selected(zx_value v, double i);
extern double gtk_tree_selection_get_mode(zx_value v);
extern void gtk_tree_selection_set_mode(zx_value v, double m);
extern void gtk_widget_show(zx_value v);
extern void gtk_widget_hide(zx_value v);
extern zx_value gtk_widget_get_visible(zx_value v);
extern zx_value gtk_widget_get_sensitive(zx_value v);
extern void gtk_widget_set_visible(zx_value v, zx_value b);
extern void gtk_widget_set_sensitive(zx_value v, zx_value b);
extern void gtk_widget_set_size_request(zx_value v, double w, double h);
extern zx_value gtk_widget_get_size_request(zx_value v);
extern double GTK_SELECTION_NONE;
extern double GTK_SELECTION_SINGLE;
extern double GTK_SELECTION_BROWSE;
extern double GTK_SELECTION_MULTIPLE;

extern void gtk_tree_selection_select_range(zx_value v, double first, double last);
extern void gtk_tree_selection_unselect_range(zx_value v, double first, double last);
extern zx_value gtk_tree_selection_get_selected(zx_value v);
extern zx_value gtk_tree_selection_get_tree_view(zx_value v);
extern void gtk3_set_row_cells(zx_value v, double path, zx_value cells);
extern void gtk3_clear_rows(zx_value v);
extern void gtk3_rubberband_begin(zx_value v, double x, double y, zx_value additive);
extern void gtk3_rubberband_update(zx_value v, double x, double y);
extern void gtk3_rubberband_end(zx_value v);
extern void gtk3_set_scroll_offsets(zx_value v, double x, double y, double header);
extern zx_value gtk_icon_view_convert_widget_to_bin_window_coords(zx_value v, double x,
                                                                  double y);
extern zx_value gtk_tree_view_get_background_area(zx_value v, double path, double cell);
extern zx_value gtk_icon_view_get_cell_rect(zx_value v, double path, zx_value cell);
extern double gtk_icon_view_get_item_padding(zx_value v);
extern void gtk_icon_view_set_item_padding(zx_value v, double n);
extern zx_value gdk_rectangle_intersect(zx_value a, zx_value b);
extern zx_value gdk_rectangle_union(zx_value a, zx_value b);
extern zx_value gdk_rectangle_equal(zx_value a, zx_value b);
extern zx_value gtk_tree_view_convert_widget_to_bin_window_coords(zx_value v, double x,
                                                                  double y);
extern zx_value gtk_tree_view_convert_bin_window_to_widget_coords(zx_value v, double x,
                                                                  double y);
extern zx_value gtk_tree_view_convert_tree_to_bin_window_coords(zx_value v, double x,
                                                                double y);
extern zx_value gtk_tree_view_convert_bin_window_to_tree_coords(zx_value v, double x,
                                                                double y);
extern zx_value gtk_tree_view_convert_widget_to_tree_coords(zx_value v, double x,
                                                            double y);
extern zx_value gtk_tree_view_convert_tree_to_widget_coords(zx_value v, double x,
                                                            double y);

static void zx_module_init(void) {
  zxv_declared_public();
  zxv_export("gtk3_cell_intersects", zxv_callback(intersects));
  zxv_export("gtk3_rectangle", zxv_callback(rect));
  zxv_export("gtk3_append_row", zxv_callback(append));
  zxv_export("gtk_icon_view_new", zxv_callback(icon_new));
  zxv_export("gtk_tree_view_new", zxv_callback(tree_new));
  zxv_export("gtk_tree_view_get_selection", zxv_callback(selection));
  zxv_export("gtk_icon_view_get_item_at_pos", zxv_callback(hit));
  zxv_export("gtk_tree_view_get_path_at_pos", zxv_callback(hit));
  zxv_export("gtk_icon_view_get_path_at_pos", zxv_callback(path_at));
  zxv_export("gtk_tree_selection_count_selected_rows", zxv_callback(n_selected));
  zxv_export("gtk_icon_view_select_path", zxv_callback(select_path));
  zxv_export("gtk_icon_view_unselect_path", zxv_callback(unselect_path));
  zxv_export("gtk_icon_view_select_all", zxv_callback(select_all));
  zxv_export("gtk_icon_view_unselect_all", zxv_callback(unselect_all));
  zxv_export("gtk_icon_view_get_selected_items", zxv_callback(paths));
  zxv_export("gtk_icon_view_path_is_selected", zxv_callback(selected));
  zxv_export("gtk_icon_view_get_selection_mode", zxv_callback(mode));
  zxv_export("gtk_icon_view_set_selection_mode", zxv_callback(set_mode));
  zxv_export("gtk_tree_selection_select_path", zxv_callback(select_path));
  zxv_export("gtk_tree_selection_unselect_path", zxv_callback(unselect_path));
  zxv_export("gtk_tree_selection_select_all", zxv_callback(select_all));
  zxv_export("gtk_tree_selection_unselect_all", zxv_callback(unselect_all));
  zxv_export("gtk_tree_selection_get_selected_rows", zxv_callback(paths));
  zxv_export("gtk_tree_selection_path_is_selected", zxv_callback(selected));
  zxv_export("gtk_tree_selection_get_mode", zxv_callback(mode));
  zxv_export("gtk_tree_selection_set_mode", zxv_callback(set_mode));
  zxv_export("gtk_widget_show", zxv_callback(show));
  zxv_export("gtk_widget_hide", zxv_callback(hide));
  zxv_export("gtk_widget_get_visible", zxv_callback(visible));
  zxv_export("gtk_widget_get_sensitive", zxv_callback(sensitive));
  zxv_export("gtk_widget_set_visible", zxv_callback(set_visible));
  zxv_export("gtk_widget_set_sensitive", zxv_callback(set_sensitive));
  zxv_export("gtk_widget_set_size_request", zxv_callback(set_size));
  zxv_export("gtk_widget_get_size_request", zxv_callback(size));
  zxv_export("GTK_SELECTION_NONE", zxv_number(0));
  zxv_export("GTK_SELECTION_SINGLE", zxv_number(1));
  zxv_export("GTK_SELECTION_BROWSE", zxv_number(2));
  zxv_export("GTK_SELECTION_MULTIPLE", zxv_number(3));
  zxv_export("gtk_tree_selection_select_range", zxv_callback(select_range));
  zxv_export("gtk_tree_selection_unselect_range", zxv_callback(unselect_range));
  zxv_export("gtk_tree_selection_get_selected", zxv_callback(get_selected));
  zxv_export("gtk_tree_selection_get_tree_view", zxv_callback(selection));
  zxv_export("gtk3_set_row_cells", zxv_callback(replace_cells));
  zxv_export("gtk3_clear_rows", zxv_callback(clear_rows));
  zxv_export("gtk3_rubberband_begin", zxv_callback(begin_band));
  zxv_export("gtk3_rubberband_update", zxv_callback(update_band));
  zxv_export("gtk3_rubberband_end", zxv_callback(end_band));
  zxv_export("gtk3_set_scroll_offsets", zxv_callback(set_scroll));
  zxv_export("gtk_icon_view_convert_widget_to_bin_window_coords",
             zxv_callback(widget_to_bin));
  zxv_export("gtk_tree_view_get_background_area", zxv_callback(allocation));
  zxv_export("gtk_icon_view_get_cell_rect", zxv_callback(icon_rect));
  zxv_export("gtk_icon_view_get_item_padding", zxv_callback(padding));
  zxv_export("gtk_icon_view_set_item_padding", zxv_callback(set_padding));
  zxv_export("gdk_rectangle_intersect", zxv_callback(intersection));
  zxv_export("gdk_rectangle_union", zxv_callback(rectangle_union));
  zxv_export("gdk_rectangle_equal", zxv_callback(rectangle_equal));
  zxv_export("gtk_tree_view_convert_widget_to_bin_window_coords",
             zxv_callback(widget_to_bin));
  zxv_export("gtk_tree_view_convert_bin_window_to_widget_coords",
             zxv_callback(bin_to_widget));
  zxv_export("gtk_tree_view_convert_tree_to_bin_window_coords",
             zxv_callback(tree_to_bin));
  zxv_export("gtk_tree_view_convert_bin_window_to_tree_coords",
             zxv_callback(bin_to_tree));
  zxv_export("gtk_tree_view_convert_widget_to_tree_coords",
             zxv_callback(widget_to_tree));
  zxv_export("gtk_tree_view_convert_tree_to_widget_coords",
             zxv_callback(tree_to_widget));
}
