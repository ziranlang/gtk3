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
}
