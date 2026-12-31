#include <ziran_value.h>
#include <zx.h>
#include "signals.h"
#include "model.h"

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
                  -1, "parent", zx_null(), "children", zx_array(), "noShow", zx_bool(0),
                  "opacity", 1);
}

static Value make_view(int tree) {
  Value v = widget();
  zx_set(v, "gtkClass", tree ? zx("GtkTreeView") : zx("GtkIconView"));
  zx_set(v, "textColumn", -1);
  zx_set(v, "pixbufColumn", -1);
  zx_set(v, "iconColumns", -1);
  zx_set(v, "itemWidth", -1);
  zx_set(v, "iconMargin", 6);
  zx_set(v, "rowGap", 6);
  zx_set(v, "columnGap", 6);
  zx_set(v, "cellGap", 0);
  zx_set(v, "columns", zx_array());
  zx_set(v, "headers", zx_bool(1));
  zx_set(v, "model", zx_null());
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

static void cancel_view_edit(Value v);
static int edit_cursor(Value v);
#include "binding.h"

static int count(Value v) {
  refresh(v);
  return (int)zxv_length(zx_get(v, "rows"));
}

static Value row(Value v, int i) {
  return zx_get(zx_get(v, "rows"), i);
}

static double append(Value v, Value cells) {
  if (zxv_truth(view_model(v))) {
    return -1;
  }
  int i = count(v);
  zx_set(zx_get(v, "rows"), i, zx_props("cells", cells, "selected", 0, "pos", i));
  return i;
}

// Allocations are supplied in display order, omitting hidden columns.
static Value display_column(Value v, int index) {
  Value cols = zx_get(v, "columns");
  if (!zxv_length(cols)) {
    return zxv_number(index);
  }
  for (int i = 0; i < zxv_length(cols); i++) {
    Value c = zx_get(cols, i);
    if (zxv_truth(zx_get(c, "visible")) && index-- == 0) {
      return c;
    }
  }
  return zx_null();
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
        Value col = display_column(v, j);
        if (zx_equal(col, zx_null())) {
          continue;
        }
        Value renderer = zx_get(r, "renderer");
        if (!zxv_truth(renderer)) {
          renderer = zx(j);
        }
        return zx_props("path", visible_path(v, i), "cell", renderer, "column", col,
                        "cell_x", x - zx_number(zx_get(r, "x")), "cell_y",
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

static int can_mark(Value v, int i) {
  Value filter = zx_get(v, "selectFn"), sep = zx_get(v, "separatorFn");
  if (zxv_truth(sep) && zxv_truth(zx_get(sep, "fn")) && zxv_truth(view_model(v)) &&
      zxv_truth(zx_call(zx_get(sep, "fn"), view_model(v),
                        model_iter(view_model(v), visible_path(v, i)),
                        zx_get(sep, "data")))) {
    return 0;
  }
  return !zxv_truth(filter) || !zxv_truth(zx_get(filter, "fn")) ||
         zxv_truth(zx_call(zx_get(filter, "fn"), v, view_model(v), visible_path(v, i),
                           selected(v, i), zx_get(filter, "data")));
}

static int mark_all(Value v, int state) {
  int changed = 0;
  for (int i = 0; i < count(v); i++) {
    if (zxv_truth(selected(v, i)) != state && can_mark(v, i)) {
      changed = 1;
      zx_set(row(v, i), "selected", state);
    }
  }
  return changed;
}

static void set_mode(Value v, double m) {
  refresh(v);
  if (m == mode(v) || m < 0 || m > 3 || m != (int)m) {
    return;
  }
  int changed = 0;
  int tree = zxv_truth(zx_get(v, "tree"));
  if (m == 0 || (tree && m != 3) || mode(v) == 3) {
    double anchor = zx_number(zx_get(v, "anchor"));
    int keep = tree && m != 0 && zxv_truth(selected(v, anchor));
    for (int j = 0; j < count(v); j++) {
      if (zxv_truth(selected(v, j)) && (!keep || anchor != j)) {
        changed = 1;
      }
    }
    mark_all(v, 0);
    if (keep) {
      zx_set(row(v, anchor), "selected", 1);
    } else {
      zx_set(v, "anchor", -1);
    }
  }
  zx_set(v, "drag", zx_bool(0));
  zx_set(v, "mode", m);
  if (changed) {
    selection_changed(v);
  }
}

static void select_path(Value v, double i) {
  if (!valid(v, i) || mode(v) == 0 || zxv_truth(selected(v, i)) || !can_mark(v, i)) {
    return;
  }
  if (mode(v) != 3) {
    mark_all(v, 0);
  }
  zx_set(row(v, i), "selected", 1);
  zx_set(v, "anchor", i);
  selection_changed(v);
}

static void unselect_path(Value v, double i) {
  if (zxv_truth(selected(v, i)) && can_mark(v, i) &&
      (mode(v) != 2 || zxv_truth(zx_get(v, "tree")))) {
    zx_set(row(v, i), "selected", 0);
    selection_changed(v);
  }
}

static void select_all(Value v) {
  if (mode(v) == 3) {
    if (mark_all(v, 1)) {
      selection_changed(v);
    }
  }
}

static void unselect_all(Value v) {
  if (mode(v) != 2 || zxv_truth(zx_get(v, "tree"))) {
    if (mark_all(v, 0)) {
      selection_changed(v);
    }
  }
}

static Value paths(Value v) {
  Value a = zx_array();
  int reverse = !zxv_truth(zx_get(v, "tree"));
  int n = 0;
  for (int i = 0; i < count(v); i++) {
    int k = reverse ? count(v) - 1 - i : i;
    if (zxv_truth(selected(v, k))) {
      zx_set(a, n++, visible_path(v, k));
    }
  }
  return a;
}

static double n_selected(Value v) {
  return zxv_length(paths(v));
}

static void api_widget_map(Value v);
static void api_widget_unmap(Value v);
static void list_refresh(Value v);
static void list_dispose(Value v);
static void track_window(Value v);
static void tools_changed(Value v);

static void show(Value v) {
  if (!zxv_truth(zx_get(v, "visible"))) {
    zx_set(v, "visible", zx_bool(1));
    emit_signal(v, zx("show"));
    if (zxv_truth(zx_get(v, "window")) ||
        (zxv_truth(zx_get(v, "parent")) &&
         zxv_truth(zx_get(zx_get(v, "parent"), "mapped")))) {
      api_widget_map(v);
    }
    Value owner = zx_get(v, "parent");
    if (zxv_truth(owner) && zxv_truth(zx_get(owner, "headerRows"))) {
      list_refresh(owner);
    }
    if (zxv_truth(owner) && zxv_truth(zx_get(owner, "pages")) &&
        !zxv_truth(zx_get(owner, "currentPage"))) {
      zx_set(owner, "currentPage", v);
    }
  }
}

static void hide(Value v) {
  if (zxv_truth(zx_get(v, "visible"))) {
    zx_set(v, "visible", zx_bool(0));
    api_widget_unmap(v);
    emit_signal(v, zx("hide"));
    Value owner = zx_get(v, "parent");
    if (zxv_truth(owner) && zxv_truth(zx_get(owner, "headerRows"))) {
      list_refresh(owner);
    }
  }
}

static void set_visible(Value v, Value b) {
  if (zxv_truth(b)) {
    show(v);
  } else {
    hide(v);
  }
}

static Value visible(Value v) {
  return zx_get(v, "visible");
}

// GTK merges inherited insensitive flags on attachment. Detaching leaves
// the effective flag intact until a sensitivity transition clears it.
static Value is_sensitive(Value v) {
  return zx_bool(!zxv_truth(zx_get(v, "insensitive")));
}

static void propagate_sensitive(Value v, int enabled) {
  enabled = enabled && zxv_truth(zx_get(v, "sensitive"));
  if (enabled == zxv_truth(is_sensitive(v))) {
    return;
  }
  zx_set(v, "insensitive", zx_bool(!enabled));
  Value items = zx_get(v, "children");
  for (int i = 0; i < zxv_length(items); i++) {
    propagate_sensitive(zx_get(items, i), enabled);
  }
}

static void set_sensitive(Value v, Value b) {
  int enabled = zxv_truth(b);
  if (enabled == zxv_truth(zx_get(v, "sensitive"))) {
    return;
  }
  zx_set(v, "sensitive", zx_bool(enabled));
  Value owner = zx_get(v, "parent");
  if (!zxv_truth(owner) || zxv_truth(is_sensitive(owner))) {
    propagate_sensitive(v, enabled);
  }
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
  int changed = 0;
  for (int i = low; i <= high; i++) {
    if (zxv_truth(selected(v, i)) != state && can_mark(v, i)) {
      zx_set(row(v, i), "selected", state);
      changed = 1;
    }
  }
  if (changed) {
    selection_changed(v);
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
        if (zxv_truth(view_model(v))) {
          return model_iter(view_model(v), visible_path(v, i));
        }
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
  bind_model(v, zx_null());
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
    if (mark_all(v, 0)) {
      selection_changed(v);
    }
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
  int changed = 0;
  // XOR with the snapshot at pointer down, never the preceding motion event.
  for (int i = 0; i < count(v); i++) {
    Value item = row(v, i);
    int before = zxv_truth(zx_get(item, "before"));
    int next = before != row_overlaps(item, left, top, width, height);
    if (next != zxv_truth(selected(v, i))) {
      zx_set(item, "selected", next);
      changed = 1;
    }
  }
  if (changed) {
    selection_changed(v);
  }
}

static void end_band(Value v) {
  zx_set(v, "drag", zx_bool(0));
}

static void set_scroll(Value v, double x, double y, double header) {
  zx_set(v, "scrollX", x);
  zx_set(v, "scrollY", y);
  zx_set(v, "header", header);
  invalidate_paint(v);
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

// Container ownership and effective state are independent of realization.
static Value parent(Value v) {
  return zx_get(v, "parent");
}

static Value top_level(Value v) {
  while (zxv_truth(parent(v))) {
    v = parent(v);
  }
  return v;
}

static Value ancestor(Value v, Value candidate) {
  for (Value a = parent(v); zxv_truth(a); a = parent(a)) {
    if (zx_equal(a, candidate)) {
      return zx_bool(1);
    }
  }
  return zx_bool(0);
}

static Value is_visible(Value v) {
  while (zxv_truth(v)) {
    if (!zxv_truth(visible(v))) {
      return zx_bool(0);
    }
    v = parent(v);
  }
  return zx_bool(1);
}

static Value children(Value v) {
  Value a = zx_array(), items = zx_get(v, "children");
  for (int i = 0; i < zxv_length(items); i++) {
    zx_set(a, i, zx_get(items, i));
  }
  return a;
}

static void list_insert_child(Value v, Value child, double pos);

static void add_child(Value v, Value child) {
  if ((zx_equal(zx_get(v, "gtkClass"), "GtkListBox") &&
       !zx_equal(zx_get(child, "gtkClass"), "GtkListBoxRow")) ||
      (zx_equal(zx_get(v, "gtkClass"), "GtkFlowBox") &&
       !zx_equal(zx_get(child, "gtkClass"), "GtkFlowBoxChild"))) {
    list_insert_child(v, child, -1);
    return;
  }
  if (zx_equal(v, child) || zxv_truth(parent(child)) || zxv_truth(ancestor(v, child))) {
    return;
  }
  Value items = zx_get(v, "children");
  if (((zxv_truth(zx_get(v, "window")) &&
        !zx_equal(zx_get(v, "gtkClass"), "GtkAssistant")) ||
       zxv_truth(zx_get(v, "button"))) &&
      zxv_length(items)) {
    return;
  }
  zx_set(child, "packExpand", 0);
  zx_set(child, "noFill", 0);
  zx_set(child, "packPad", 0);
  zx_set(child, "end", 0);
  zx_set(items, zxv_length(items), child);
  if (!zxv_truth(is_sensitive(v))) {
    propagate_sensitive(child, 0);
  }
  zx_set(child, "parent", v);
  if (!zxv_truth(zx_get(v, "insertingRow"))) {
    list_refresh(v);
  }
  if (zx_equal(zx_get(v, "gtkClass"), "GtkToolPalette") ||
      zx_equal(zx_get(v, "gtkClass"), "GtkToolItemGroup")) {
    tools_changed(v);
  }
}

static void remove_child(Value v, Value child) {
  if (!zx_equal(parent(child), v)) {
    return;
  }
  Value items = zx_get(v, "children"), rest = zx_array();
  int n = 0;
  for (int i = 0; i < zxv_length(items); i++) {
    Value item = zx_get(items, i);
    if (!zx_equal(item, child)) {
      zx_set(rest, n++, item);
    }
  }
  zx_set(v, "children", rest);
  zx_set(child, "parent", zx_null());
  zx_set(child, "listSelected", 0);
  list_refresh(v);
}

static void show_all(Value v) {
  if (zxv_truth(zx_get(v, "noShow"))) {
    return;
  }
  Value items = zx_get(v, "children");
  for (int i = 0; i < zxv_length(items); i++) {
    show_all(zx_get(items, i));
  }
  show(v);
}

static void set_no_show(Value v, Value state) {
  zx_set(v, "noShow", zx_bool(zxv_truth(state)));
}

static Value no_show(Value v) {
  return zx_get(v, "noShow");
}

static double clamp(double x, double low, double high) {
  if (x > high) {
    x = high;
  }
  return x < low ? low : x;
}

static void set_opacity(Value v, double x) {
  zx_set(v, "opacity", (int)(clamp(x, 0, 1) * 255 + 0.5) / 255.0);
}

static double opacity(Value v) {
  return zx_number(zx_get(v, "opacity"));
}

static Value box_new(double orientation, double spacing) {
  Value v = widget();
  zx_set(v, "box", 1);
  zx_set(v, "orientation", orientation);
  zx_set(v, "spacing", spacing);
  zx_set(v, "homogeneous", zx_bool(0));
  zx_set(v, "gtkClass", "GtkBox");
  return v;
}

static Value label_new(Value text) {
  Value v = widget();
  zx_set(v, "text", zxv_is_string(text) ? zxv_to_string(text) : zx(""));
  zx_set(v, "gtkClass", "GtkLabel");
  return v;
}

static Value text_of(Value v) {
  return zx_get(v, "text");
}

static void api_entry_buffer_set_text(Value b, Value text, double length);

static void set_text(Value v, Value text) {
  if (zxv_truth(zx_get(v, "entry")) && zxv_truth(zx_get(v, "gtk_buffer"))) {
    api_entry_buffer_set_text(zx_get(v, "gtk_buffer"), text, -1);
    return;
  }
  if (zxv_is_string(text)) {
    if (zx_equal(text, text_of(v))) {
      return;
    }
    zx_set(v, "text", zxv_to_string(text));
    if (zx_equal(zx_get(v, "gtkClass"), "GtkLabel")) {
      zx_set(v, "gtk_label", text);
      zx_set(v, "gtk_use_markup", zx_bool(0));
      zx_set(v, "gtk_use_underline", zx_bool(0));
    }
    invalidate_paint(v);
    if (zxv_truth(zx_get(v, "entry"))) {
      emit_signal(v, zx("changed"));
    }
  }
}

static Value entry_new(void) {
  Value v = label_new(zx(""));
  zx_set(v, "entry", 1);
  zx_set(v, "gtkClass", "GtkEntry");
  return v;
}

static Value button_new(void) {
  Value v = widget();
  zx_set(v, "button", 1);
  zx_set(v, "text", zx_null());
  zx_set(v, "gtkClass", "GtkButton");
  return v;
}

static Value toggle_new(void) {
  Value v = button_new();
  zx_set(v, "toggle", zx_bool(1));
  zx_set(v, "active", zx_bool(0));
  zx_set(v, "gtkClass", "GtkToggleButton");
  return v;
}

static void click(Value v) {
  if (zxv_truth(zx_get(v, "toggle"))) {
    Value group = zx_get(v, "gtk_group");
    if (zxv_truth(group)) {
      if (!zxv_truth(zx_get(v, "active"))) {
        for (int i = 0; i < zxv_length(group); i++) {
          Value other = zx_get(group, i);
          if (zxv_truth(zx_get(other, "active"))) {
            zx_set(other, "active", zx_bool(0));
            invalidate_paint(other);
            toggled(other);
          }
        }
        zx_set(v, "active", zx_bool(1));
        toggled(v);
      }
    } else {
      zx_set(v, "active", zx_bool(!zxv_truth(zx_get(v, "active"))));
      toggled(v);
    }
    invalidate_paint(v);
  }
  emit_signal(v, zx("clicked"));
}

static Value toggle_label(Value text) {
  Value v = toggle_new();
  set_text(v, text);
  return v;
}

static void set_value(Value a, double x) {
  double high = zx_number(zx_get(a, "upper")) - zx_number(zx_get(a, "page_size"));
  x = clamp(x, zx_number(zx_get(a, "lower")), high);
  if (!zx_equal(zx_get(a, "value"), zx(x))) {
    zx_set(a, "value", x);
    value_changed(a);
  }
}

static void configure(Value a, double x, double low, double high, double step,
                      double page, double size) {
  Value old = zx_get(a, "value");
  zx_set(a, "lower", low);
  zx_set(a, "upper", high);
  zx_set(a, "step_increment", step);
  zx_set(a, "page_increment", page);
  zx_set(a, "page_size", size);
  x = clamp(x, low, high - size);
  zx_set(a, "value", x);
  // GTK configure emits changed even when only the value changed.
  adjustment_changed(a);
  if (!zx_equal(old, zx(x))) {
    value_changed(a);
  }
}

static Value adjustment_new(double x, double low, double high, double step, double page,
                            double size) {
  Value a = zx_object();
  configure(a, x, low, high, step, page, size);
  return a;
}

static void clamp_page(Value a, double first, double last) {
  double low = zx_number(zx_get(a, "lower")), high = zx_number(zx_get(a, "upper")),
         size = zx_number(zx_get(a, "page_size")), x = zx_number(zx_get(a, "value"));
  first = clamp(first, low, high);
  last = clamp(last, low, high);
  if (x + size < last) {
    x = last - size;
  }
  if (x > first) {
    x = first;
  }
  set_value(a, x);
}

static double minimum_increment(Value a) {
  double step = zx_number(zx_get(a, "step_increment")),
         page = zx_number(zx_get(a, "page_increment"));
  if (step == 0) {
    return page;
  }
  if (page == 0) {
    return step;
  }
  return (step < 0 ? -step : step) < (page < 0 ? -page : page) ? step : page;
}

static double get_spacing(Value v) {
  return zx_number(zx_get(v, "spacing"));
}

static void set_spacing(Value v, double x) {
  zx_set(v, "spacing", x);
}

static Value get_homogeneous(Value v) {
  return zx_get(v, "homogeneous");
}

static void set_homogeneous(Value v, Value x) {
  zx_set(v, "homogeneous", zx_bool(zxv_truth(x)));
}

static double get_orientation(Value v) {
  return zxv_truth(zx_get(v, "orientation")) ? 1 : 0;
}

static void set_orientation(Value v, double x) {
  zx_set(v, "orientation", x);
}

static Value get_active(Value v) {
  return zx_get(v, "active");
}

static void set_active(Value v, Value x) {
  if (zxv_truth(x) != zxv_truth(get_active(v))) {
    click(v);
  }
}

static double get_lower(Value v) {
  return zx_number(zx_get(v, "lower"));
}

static void set_lower(Value v, double x) {
  if (x != get_lower(v)) {
    zx_set(v, "lower", x);
    adjustment_changed(v);
  }
}

static double get_upper(Value v) {
  return zx_number(zx_get(v, "upper"));
}

static void set_upper(Value v, double x) {
  if (x != get_upper(v)) {
    zx_set(v, "upper", x);
    adjustment_changed(v);
  }
}

static double get_value(Value v) {
  return zx_number(zx_get(v, "value"));
}

static double get_page_size(Value v) {
  return zx_number(zx_get(v, "page_size"));
}

static void set_page_size(Value v, double x) {
  if (x != get_page_size(v)) {
    zx_set(v, "page_size", x);
    adjustment_changed(v);
  }
}

static double get_page_increment(Value v) {
  return zx_number(zx_get(v, "page_increment"));
}

static void set_page_increment(Value v, double x) {
  if (x != get_page_increment(v)) {
    zx_set(v, "page_increment", x);
    adjustment_changed(v);
  }
}

static double get_step_increment(Value v) {
  return zx_number(zx_get(v, "step_increment"));
}

static void set_step_increment(Value v, double x) {
  if (x != get_step_increment(v)) {
    zx_set(v, "step_increment", x);
    adjustment_changed(v);
  }
}

static void select_bound(Value v, Value path) {
  select_path(v, position_of(v, path));
}

static void unselect_bound(Value v, Value path) {
  unselect_path(v, position_of(v, path));
}

static Value selected_bound(Value v, Value path) {
  return selected(v, position_of(v, path));
}

static void select_iter(Value v, Value it) {
  select_bound(v, model_path(view_model(v), it));
}

static void unselect_iter(Value v, Value it) {
  unselect_bound(v, model_path(view_model(v), it));
}

static Value selected_iter(Value v, Value it) {
  return selected_bound(v, model_path(view_model(v), it));
}

static void select_span(Value v, Value a, Value b) {
  select_range(v, position_of(v, a), position_of(v, b));
}

static void unselect_span(Value v, Value a, Value b) {
  unselect_range(v, position_of(v, a), position_of(v, b));
}

static void replace_bound(Value v, Value path, Value cells) {
  replace_cells(v, position_of(v, path), cells);
}

static Value bound_area(Value v, Value path, Value column) {
  if (zxv_is_number(column)) {
    return allocation(v, position_of(v, path), zx_number(column));
  }
  Value cols = zx_get(v, "columns");
  int pos = 0;
  for (int i = 0; i < zxv_length(cols); i++) {
    Value c = zx_get(cols, i);
    if (!zxv_truth(zx_get(c, "visible"))) {
      continue;
    }
    if (zx_equal(c, column)) {
      return allocation(v, position_of(v, path), pos);
    }
    pos++;
  }
  return zx_null();
}

static Value bound_rect(Value v, Value path, Value cell) {
  if (zxv_truth(cell) && !zxv_is_number(cell)) {
    int index = position_of(v, path);
    if (!valid(v, index)) {
      return zx_null();
    }
    Value cells = zx_get(row(v, index), "cells");
    for (int i = 0; i < zxv_length(cells); i++) {
      if (zx_equal(zx_get(zx_get(cells, i), "renderer"), cell)) {
        return allocation(v, index, i);
      }
    }
    return zx_null();
  }
  return icon_rect(v, position_of(v, path), cell);
}

static void selected_foreach(Value v, Value callback, Value data) {
  Value m = view_model(v);
  if (!zxv_truth(m)) {
    return;
  }
  Value snapshot = paths(v), version = zx_get(m, "revision");
  for (int i = 0; i < zxv_length(snapshot); i++) {
    Value path = zx_get(snapshot, i);
    zx_call(callback, m, path, model_iter(m, path), data);
    if (!zx_equal(version, zx_get(m, "revision"))) {
      return;
    }
  }
}

static void icon_foreach(Value v, Value callback, Value data) {
  for (int i = 0; i < count(v); i++) {
    if (zxv_truth(selected(v, i))) {
      zx_call(callback, v, visible_path(v, i), data);
    }
  }
}

#include "columns.h"
#include "layout.h"
#include "cells.h"
#include "accessible.h"
#include "controls.h"
static Value gtk_style_apply(Value v, Value style);
#include "render.h"
#include "pages.h"
#include "collections.h"
#include "editing.h"
#include "lifecycle.h"
#include "paths.h"
#include "generated.h"
#include "area.h"
#include "chooser.h"
#include "accelerators.h"
#include "modelmore.h"
#include "icons.h"
#include "gestures.h"
#include "textmore.h"
#include "transfer.h"
#include "textview.h"
#include "printing.h"
#include "printing_ops.h"
static Value api_font_selection_new(void);
#include "dialogs.h"
#include "fonts.h"
#include "styles.h"
#include "colors.h"
#include "actions.h"
#include "tools.h"
#include "im.h"
#include "builder.h"
#include "interaction.h"
#include "accessiblemore.h"
#include "extras.h"
// Generated declarations
extern void gtk_about_dialog_add_credit_section(zx_value p0, zx_value p1, zx_value p2);
extern zx_value gtk_about_dialog_get_artists(zx_value p0);
extern zx_value gtk_about_dialog_get_authors(zx_value p0);
extern zx_value gtk_about_dialog_get_comments(zx_value p0);
extern zx_value gtk_about_dialog_get_copyright(zx_value p0);
extern zx_value gtk_about_dialog_get_documenters(zx_value p0);
extern zx_value gtk_about_dialog_get_license(zx_value p0);
extern double gtk_about_dialog_get_license_type(zx_value p0);
extern zx_value gtk_about_dialog_get_logo(zx_value p0);
extern zx_value gtk_about_dialog_get_logo_icon_name(zx_value p0);
extern zx_value gtk_about_dialog_get_program_name(zx_value p0);
extern zx_value gtk_about_dialog_get_translator_credits(zx_value p0);
extern zx_value gtk_about_dialog_get_version(zx_value p0);
extern zx_value gtk_about_dialog_get_website(zx_value p0);
extern zx_value gtk_about_dialog_get_website_label(zx_value p0);
extern zx_value gtk_about_dialog_get_wrap_license(zx_value p0);
extern zx_value gtk_about_dialog_new(void);
extern void gtk_about_dialog_set_artists(zx_value p0, zx_value p1);
extern void gtk_about_dialog_set_authors(zx_value p0, zx_value p1);
extern void gtk_about_dialog_set_comments(zx_value p0, zx_value p1);
extern void gtk_about_dialog_set_copyright(zx_value p0, zx_value p1);
extern void gtk_about_dialog_set_documenters(zx_value p0, zx_value p1);
extern void gtk_about_dialog_set_license(zx_value p0, zx_value p1);
extern void gtk_about_dialog_set_license_type(zx_value p0, double p1);
extern void gtk_about_dialog_set_logo(zx_value p0, zx_value p1);
extern void gtk_about_dialog_set_logo_icon_name(zx_value p0, zx_value p1);
extern void gtk_about_dialog_set_program_name(zx_value p0, zx_value p1);
extern void gtk_about_dialog_set_translator_credits(zx_value p0, zx_value p1);
extern void gtk_about_dialog_set_version(zx_value p0, zx_value p1);
extern void gtk_about_dialog_set_website(zx_value p0, zx_value p1);
extern void gtk_about_dialog_set_website_label(zx_value p0, zx_value p1);
extern void gtk_about_dialog_set_wrap_license(zx_value p0, zx_value p1);
extern zx_value gtk_accel_group_activate(zx_value p0, zx_value p1, zx_value p2,
                                         double p3, double p4);
extern void gtk_accel_group_connect(zx_value p0, double p1, double p2, double p3,
                                    zx_value p4);
extern void gtk_accel_group_connect_by_path(zx_value p0, zx_value p1, zx_value p2);
extern zx_value gtk_accel_group_disconnect(zx_value p0, zx_value p1);
extern zx_value gtk_accel_group_disconnect_key(zx_value p0, double p1, double p2);
extern zx_value gtk_accel_group_find(zx_value p0, zx_value p1, zx_value p2);
extern zx_value gtk_accel_group_from_accel_closure(zx_value p0);
extern zx_value gtk_accel_group_get_is_locked(zx_value p0);
extern double gtk_accel_group_get_modifier_mask(zx_value p0);
extern void gtk_accel_group_lock(zx_value p0);
extern zx_value gtk_accel_group_new(void);
extern zx_value gtk_accel_group_query(zx_value p0, double p1, double p2);
extern void gtk_accel_group_unlock(zx_value p0);
extern zx_value gtk_accel_groups_activate(zx_value p0, double p1, double p2);
extern zx_value gtk_accel_groups_from_object(zx_value p0);
extern zx_value gtk_accel_label_get_accel(zx_value p0);
extern zx_value gtk_accel_label_get_accel_widget(zx_value p0);
extern double gtk_accel_label_get_accel_width(zx_value p0);
extern zx_value gtk_accel_label_new(zx_value p0);
extern zx_value gtk_accel_label_refetch(zx_value p0);
extern void gtk_accel_label_set_accel(zx_value p0, double p1, double p2);
extern void gtk_accel_label_set_accel_closure(zx_value p0, zx_value p1);
extern void gtk_accel_label_set_accel_widget(zx_value p0, zx_value p1);
extern void gtk_accel_map_add_entry(zx_value p0, double p1, double p2);
extern void gtk_accel_map_add_filter(zx_value p0);
extern zx_value gtk_accel_map_change_entry(zx_value p0, double p1, double p2,
                                           zx_value p3);
extern void gtk_accel_map_foreach(zx_value p0, zx_value p1);
extern void gtk_accel_map_foreach_unfiltered(zx_value p0, zx_value p1);
extern zx_value gtk_accel_map_get(void);
extern void gtk_accel_map_load(zx_value p0);
extern void gtk_accel_map_load_fd(double p0);
extern void gtk_accel_map_load_scanner(zx_value p0);
extern void gtk_accel_map_lock_path(zx_value p0);
extern zx_value gtk_accel_map_lookup_entry(zx_value p0);
extern void gtk_accel_map_save(zx_value p0);
extern void gtk_accel_map_save_fd(double p0);
extern void gtk_accel_map_unlock_path(zx_value p0);
extern double gtk_accelerator_get_default_mod_mask(void);
extern zx_value gtk_accelerator_get_label(double p0, double p1);
extern zx_value gtk_accelerator_get_label_with_keycode(zx_value p0, double p1,
                                                       double p2, double p3);
extern zx_value gtk_accelerator_name(double p0, double p1);
extern zx_value gtk_accelerator_name_with_keycode(zx_value p0, double p1, double p2,
                                                  double p3);
extern zx_value gtk_accelerator_parse(zx_value p0);
extern zx_value gtk_accelerator_parse_with_keycode(zx_value p0);
extern void gtk_accelerator_set_default_mod_mask(double p0);
extern zx_value gtk_accelerator_valid(double p0, double p1);
extern void gtk_accessible_connect_widget_destroyed(zx_value p0);
extern void gtk_accessible_set_widget(zx_value p0, zx_value p1);
extern void gtk_action_activate(zx_value p0);
extern zx_value gtk_action_bar_get_center_widget(zx_value p0);
extern zx_value gtk_action_bar_new(void);
extern void gtk_action_bar_pack_end(zx_value p0, zx_value p1);
extern void gtk_action_bar_pack_start(zx_value p0, zx_value p1);
extern void gtk_action_bar_set_center_widget(zx_value p0, zx_value p1);
extern void gtk_action_block_activate(zx_value p0);
extern void gtk_action_connect_accelerator(zx_value p0);
extern zx_value gtk_action_create_icon(zx_value p0, double p1);
extern zx_value gtk_action_create_menu(zx_value p0);
extern zx_value gtk_action_create_menu_item(zx_value p0);
extern zx_value gtk_action_create_tool_item(zx_value p0);
extern void gtk_action_disconnect_accelerator(zx_value p0);
extern zx_value gtk_action_get_accel_closure(zx_value p0);
extern zx_value gtk_action_get_accel_path(zx_value p0);
extern zx_value gtk_action_get_always_show_image(zx_value p0);
extern zx_value gtk_action_get_gicon(zx_value p0);
extern zx_value gtk_action_get_icon_name(zx_value p0);
extern zx_value gtk_action_get_is_important(zx_value p0);
extern zx_value gtk_action_get_label(zx_value p0);
extern zx_value gtk_action_get_name(zx_value p0);
extern zx_value gtk_action_get_proxies(zx_value p0);
extern zx_value gtk_action_get_sensitive(zx_value p0);
extern zx_value gtk_action_get_short_label(zx_value p0);
extern zx_value gtk_action_get_stock_id(zx_value p0);
extern zx_value gtk_action_get_tooltip(zx_value p0);
extern zx_value gtk_action_get_visible(zx_value p0);
extern zx_value gtk_action_get_visible_horizontal(zx_value p0);
extern zx_value gtk_action_get_visible_vertical(zx_value p0);
extern void gtk_action_group_add_action(zx_value p0, zx_value p1);
extern void gtk_action_group_add_action_with_accel(zx_value p0, zx_value p1,
                                                   zx_value p2);
extern void gtk_action_group_add_actions(zx_value p0, zx_value p1, double p2,
                                         zx_value p3);
extern void gtk_action_group_add_actions_full(zx_value p0, zx_value p1, double p2,
                                              zx_value p3, zx_value p4);
extern void gtk_action_group_add_radio_actions(zx_value p0, zx_value p1, double p2,
                                               double p3, zx_value p4, zx_value p5);
extern void gtk_action_group_add_radio_actions_full(zx_value p0, zx_value p1, double p2,
                                                    double p3, zx_value p4, zx_value p5,
                                                    zx_value p6);
extern void gtk_action_group_add_toggle_actions(zx_value p0, zx_value p1, double p2,
                                                zx_value p3);
extern void gtk_action_group_add_toggle_actions_full(zx_value p0, zx_value p1,
                                                     double p2, zx_value p3,
                                                     zx_value p4);
extern zx_value gtk_action_group_get_accel_group(zx_value p0);
extern zx_value gtk_action_group_get_action(zx_value p0, zx_value p1);
extern zx_value gtk_action_group_get_name(zx_value p0);
extern zx_value gtk_action_group_get_sensitive(zx_value p0);
extern zx_value gtk_action_group_get_visible(zx_value p0);
extern zx_value gtk_action_group_list_actions(zx_value p0);
extern zx_value gtk_action_group_new(zx_value p0);
extern void gtk_action_group_remove_action(zx_value p0, zx_value p1);
extern void gtk_action_group_set_accel_group(zx_value p0, zx_value p1);
extern void gtk_action_group_set_sensitive(zx_value p0, zx_value p1);
extern void gtk_action_group_set_translate_func(zx_value p0, zx_value p1, zx_value p2,
                                                zx_value p3);
extern void gtk_action_group_set_translation_domain(zx_value p0, zx_value p1);
extern void gtk_action_group_set_visible(zx_value p0, zx_value p1);
extern zx_value gtk_action_group_translate_string(zx_value p0, zx_value p1);
extern zx_value gtk_action_is_sensitive(zx_value p0);
extern zx_value gtk_action_is_visible(zx_value p0);
extern zx_value gtk_action_new(zx_value p0, zx_value p1, zx_value p2, zx_value p3);
extern void gtk_action_set_accel_group(zx_value p0, zx_value p1);
extern void gtk_action_set_accel_path(zx_value p0, zx_value p1);
extern void gtk_action_set_always_show_image(zx_value p0, zx_value p1);
extern void gtk_action_set_gicon(zx_value p0, zx_value p1);
extern void gtk_action_set_icon_name(zx_value p0, zx_value p1);
extern void gtk_action_set_is_important(zx_value p0, zx_value p1);
extern void gtk_action_set_label(zx_value p0, zx_value p1);
extern void gtk_action_set_sensitive(zx_value p0, zx_value p1);
extern void gtk_action_set_short_label(zx_value p0, zx_value p1);
extern void gtk_action_set_stock_id(zx_value p0, zx_value p1);
extern void gtk_action_set_tooltip(zx_value p0, zx_value p1);
extern void gtk_action_set_visible(zx_value p0, zx_value p1);
extern void gtk_action_set_visible_horizontal(zx_value p0, zx_value p1);
extern void gtk_action_set_visible_vertical(zx_value p0, zx_value p1);
extern void gtk_action_unblock_activate(zx_value p0);
extern zx_value gtk_actionable_get_action_name(zx_value p0);
extern zx_value gtk_actionable_get_action_target_value(zx_value p0);
extern void gtk_actionable_set_action_name(zx_value p0, zx_value p1);
extern void gtk_actionable_set_action_target(zx_value p0, zx_value p1, zx_value p2);
extern void gtk_actionable_set_action_target_value(zx_value p0, zx_value p1);
extern void gtk_actionable_set_detailed_action_name(zx_value p0, zx_value p1);
extern void gtk_activatable_do_set_related_action(zx_value p0, zx_value p1);
extern zx_value gtk_activatable_get_related_action(zx_value p0);
extern zx_value gtk_activatable_get_use_action_appearance(zx_value p0);
extern void gtk_activatable_set_related_action(zx_value p0, zx_value p1);
extern void gtk_activatable_set_use_action_appearance(zx_value p0, zx_value p1);
extern void gtk_activatable_sync_action_properties(zx_value p0, zx_value p1);
extern zx_value gtk_alignment_get_padding(zx_value p0);
extern zx_value gtk_alignment_new(zx_value p0, zx_value p1, zx_value p2, zx_value p3);
extern void gtk_alignment_set(zx_value p0, double p1, double p2, double p3, double p4);
extern void gtk_alignment_set_padding(zx_value p0, double p1, double p2, double p3,
                                      double p4);
extern void gtk_app_chooser_button_append_custom_item(zx_value p0, zx_value p1,
                                                      zx_value p2, zx_value p3);
extern void gtk_app_chooser_button_append_separator(zx_value p0);
extern zx_value gtk_app_chooser_button_get_heading(zx_value p0);
extern zx_value gtk_app_chooser_button_get_show_default_item(zx_value p0);
extern zx_value gtk_app_chooser_button_get_show_dialog_item(zx_value p0);
extern zx_value gtk_app_chooser_button_new(zx_value p0);
extern void gtk_app_chooser_button_set_active_custom_item(zx_value p0, zx_value p1);
extern void gtk_app_chooser_button_set_heading(zx_value p0, zx_value p1);
extern void gtk_app_chooser_button_set_show_default_item(zx_value p0, zx_value p1);
extern void gtk_app_chooser_button_set_show_dialog_item(zx_value p0, zx_value p1);
extern zx_value gtk_app_chooser_dialog_get_heading(zx_value p0);
extern zx_value gtk_app_chooser_dialog_get_widget(zx_value p0);
extern zx_value gtk_app_chooser_dialog_new(zx_value p0, double p1, zx_value p2);
extern zx_value gtk_app_chooser_dialog_new_for_content_type(zx_value p0, double p1,
                                                            zx_value p2);
extern void gtk_app_chooser_dialog_set_heading(zx_value p0, zx_value p1);
extern zx_value gtk_app_chooser_get_app_info(zx_value p0);
extern zx_value gtk_app_chooser_get_content_type(zx_value p0);
extern zx_value gtk_app_chooser_widget_get_default_text(zx_value p0);
extern zx_value gtk_app_chooser_widget_get_show_all(zx_value p0);
extern zx_value gtk_app_chooser_widget_get_show_default(zx_value p0);
extern zx_value gtk_app_chooser_widget_get_show_fallback(zx_value p0);
extern zx_value gtk_app_chooser_widget_get_show_other(zx_value p0);
extern zx_value gtk_app_chooser_widget_get_show_recommended(zx_value p0);
extern zx_value gtk_app_chooser_widget_new(zx_value p0);
extern void gtk_app_chooser_widget_set_default_text(zx_value p0, zx_value p1);
extern void gtk_app_chooser_widget_set_show_all(zx_value p0, zx_value p1);
extern void gtk_app_chooser_widget_set_show_default(zx_value p0, zx_value p1);
extern void gtk_app_chooser_widget_set_show_fallback(zx_value p0, zx_value p1);
extern void gtk_app_chooser_widget_set_show_other(zx_value p0, zx_value p1);
extern void gtk_app_chooser_widget_set_show_recommended(zx_value p0, zx_value p1);
extern void gtk_application_add_window(zx_value p0, zx_value p1);
extern zx_value gtk_application_get_accels_for_action(zx_value p0, zx_value p1);
extern zx_value gtk_application_get_actions_for_accel(zx_value p0, zx_value p1);
extern zx_value gtk_application_get_active_window(zx_value p0);
extern zx_value gtk_application_get_app_menu(zx_value p0);
extern zx_value gtk_application_get_menu_by_id(zx_value p0, zx_value p1);
extern zx_value gtk_application_get_menubar(zx_value p0);
extern zx_value gtk_application_get_window_by_id(zx_value p0, double p1);
extern zx_value gtk_application_get_windows(zx_value p0);
extern zx_value gtk_application_list_action_descriptions(zx_value p0);
extern zx_value gtk_application_new(zx_value p0, double p1);
extern void gtk_application_remove_window(zx_value p0, zx_value p1);
extern void gtk_application_set_accels_for_action(zx_value p0, zx_value p1,
                                                  zx_value p2);
extern void gtk_application_set_app_menu(zx_value p0, zx_value p1);
extern void gtk_application_set_menubar(zx_value p0, zx_value p1);
extern zx_value gtk_application_window_get_help_overlay(zx_value p0);
extern double gtk_application_window_get_id(zx_value p0);
extern zx_value gtk_application_window_get_show_menubar(zx_value p0);
extern zx_value gtk_application_window_new(zx_value p0);
extern void gtk_application_window_set_help_overlay(zx_value p0, zx_value p1);
extern void gtk_application_window_set_show_menubar(zx_value p0, zx_value p1);
extern zx_value gtk_aspect_frame_new(zx_value p0, zx_value p1, zx_value p2, zx_value p3,
                                     zx_value p4);
extern double gtk_assistant_append_page(zx_value p0, zx_value p1);
extern void gtk_assistant_commit(zx_value p0);
extern double gtk_assistant_get_current_page(zx_value p0);
extern double gtk_assistant_get_n_pages(zx_value p0);
extern zx_value gtk_assistant_get_nth_page(zx_value p0, double p1);
extern zx_value gtk_assistant_get_page_complete(zx_value p0, zx_value p1);
extern zx_value gtk_assistant_get_page_has_padding(zx_value p0, zx_value p1);
extern zx_value gtk_assistant_get_page_header_image(zx_value p0, zx_value p1);
extern zx_value gtk_assistant_get_page_side_image(zx_value p0, zx_value p1);
extern zx_value gtk_assistant_get_page_title(zx_value p0, zx_value p1);
extern zx_value gtk_assistant_get_page_type(zx_value p0, zx_value p1);
extern double gtk_assistant_insert_page(zx_value p0, zx_value p1, double p2);
extern zx_value gtk_assistant_new(void);
extern void gtk_assistant_next_page(zx_value p0);
extern double gtk_assistant_prepend_page(zx_value p0, zx_value p1);
extern void gtk_assistant_previous_page(zx_value p0);
extern void gtk_assistant_remove_page(zx_value p0, double p1);
extern void gtk_assistant_set_current_page(zx_value p0, double p1);
extern void gtk_assistant_set_page_complete(zx_value p0, zx_value p1, zx_value p2);
extern void gtk_assistant_set_page_has_padding(zx_value p0, zx_value p1, zx_value p2);
extern void gtk_assistant_set_page_header_image(zx_value p0, zx_value p1, zx_value p2);
extern void gtk_assistant_set_page_side_image(zx_value p0, zx_value p1, zx_value p2);
extern void gtk_assistant_set_page_title(zx_value p0, zx_value p1, zx_value p2);
extern void gtk_assistant_set_page_type(zx_value p0, zx_value p1, zx_value p2);
extern void gtk_binding_entry_add_signal(zx_value p0, double p1, double p2, zx_value p3,
                                         zx_value p4);
extern double gtk_binding_entry_add_signal_from_string(zx_value p0, zx_value p1);
extern void gtk_binding_entry_add_signall(zx_value p0, double p1, double p2,
                                          zx_value p3, zx_value p4);
extern void gtk_binding_entry_remove(zx_value p0, double p1, double p2);
extern void gtk_binding_entry_skip(zx_value p0, double p1, double p2);
extern zx_value gtk_binding_set_activate(zx_value p0, double p1, double p2,
                                         zx_value p3);
extern void gtk_binding_set_add_path(zx_value p0, double p1, zx_value p2, double p3);
extern zx_value gtk_binding_set_by_class(zx_value p0);
extern zx_value gtk_binding_set_find(zx_value p0);
extern zx_value gtk_binding_set_new(zx_value p0);
extern zx_value gtk_bindings_activate(zx_value p0, double p1, double p2);
extern zx_value gtk_bindings_activate_event(zx_value p0, zx_value p1);
extern zx_value gtk_border_copy(zx_value p0);
extern void gtk_border_free(zx_value p0);
extern zx_value gtk_border_new(void);
extern double gtk_box_get_baseline_position(zx_value p0);
extern zx_value gtk_box_get_center_widget(zx_value p0);
extern void gtk_box_set_baseline_position(zx_value p0, double p1);
extern void gtk_box_set_center_widget(zx_value p0, zx_value p1);
extern void gtk_buildable_add_child(zx_value p0, zx_value p1, zx_value p2, zx_value p3);
extern zx_value gtk_buildable_construct_child(zx_value p0, zx_value p1, zx_value p2);
extern zx_value gtk_buildable_get_internal_child(zx_value p0, zx_value p1, zx_value p2);
extern zx_value gtk_buildable_get_name(zx_value p0);
extern void gtk_buildable_set_buildable_property(zx_value p0, zx_value p1, zx_value p2,
                                                 zx_value p3);
extern void gtk_buildable_set_name(zx_value p0, zx_value p1);
extern void gtk_builder_add_callback_symbol(zx_value p0, zx_value p1, zx_value p2);
extern void gtk_builder_add_callback_symbols(zx_value p0, zx_value p1);
extern double gtk_builder_add_from_file(zx_value p0, zx_value p1);
extern double gtk_builder_add_from_string(zx_value p0, zx_value p1, double p2);
extern double gtk_builder_add_objects_from_file(zx_value p0, zx_value p1, zx_value p2);
extern double gtk_builder_add_objects_from_string(zx_value p0, zx_value p1, double p2,
                                                  zx_value p3);
extern void gtk_builder_connect_signals(zx_value p0, zx_value p1);
extern void gtk_builder_connect_signals_full(zx_value p0, zx_value p1, zx_value p2);
extern zx_value gtk_builder_error_quark(void);
extern void gtk_builder_expose_object(zx_value p0, zx_value p1, zx_value p2);
extern double gtk_builder_extend_with_template(zx_value p0, zx_value p1, zx_value p2,
                                               zx_value p3, double p4);
extern zx_value gtk_builder_get_application(zx_value p0);
extern zx_value gtk_builder_get_object(zx_value p0, zx_value p1);
extern zx_value gtk_builder_get_objects(zx_value p0);
extern zx_value gtk_builder_get_translation_domain(zx_value p0);
extern zx_value gtk_builder_get_type_from_name(zx_value p0, zx_value p1);
extern zx_value gtk_builder_lookup_callback_symbol(zx_value p0, zx_value p1);
extern zx_value gtk_builder_new(void);
extern zx_value gtk_builder_new_from_file(zx_value p0);
extern zx_value gtk_builder_new_from_string(zx_value p0, double p1);
extern void gtk_builder_set_application(zx_value p0, zx_value p1);
extern void gtk_builder_set_translation_domain(zx_value p0, zx_value p1);
extern zx_value gtk_builder_value_from_string(zx_value p0, zx_value p1, zx_value p2);
extern zx_value gtk_builder_value_from_string_type(zx_value p0, zx_value p1,
                                                   zx_value p2);
extern zx_value gtk_button_box_get_child_non_homogeneous(zx_value p0, zx_value p1);
extern zx_value gtk_button_box_get_child_secondary(zx_value p0, zx_value p1);
extern double gtk_button_box_get_layout(zx_value p0);
extern zx_value gtk_button_box_new(zx_value p0);
extern void gtk_button_box_set_child_non_homogeneous(zx_value p0, zx_value p1,
                                                     zx_value p2);
extern void gtk_button_box_set_child_secondary(zx_value p0, zx_value p1, zx_value p2);
extern void gtk_button_box_set_layout(zx_value p0, double p1);
extern void gtk_button_enter(zx_value p0);
extern zx_value gtk_button_get_alignment(zx_value p0);
extern zx_value gtk_button_get_always_show_image(zx_value p0);
extern zx_value gtk_button_get_event_window(zx_value p0);
extern zx_value gtk_button_get_focus_on_click(zx_value p0);
extern zx_value gtk_button_get_image(zx_value p0);
extern double gtk_button_get_image_position(zx_value p0);
extern double gtk_button_get_relief(zx_value p0);
extern zx_value gtk_button_get_use_stock(zx_value p0);
extern zx_value gtk_button_get_use_underline(zx_value p0);
extern void gtk_button_leave(zx_value p0);
extern zx_value gtk_button_new_from_icon_name(zx_value p0, zx_value p1);
extern zx_value gtk_button_new_from_stock(zx_value p0);
extern zx_value gtk_button_new_with_mnemonic(zx_value p0);
extern void gtk_button_pressed(zx_value p0);
extern void gtk_button_released(zx_value p0);
extern void gtk_button_set_alignment(zx_value p0, double p1, double p2);
extern void gtk_button_set_always_show_image(zx_value p0, zx_value p1);
extern void gtk_button_set_focus_on_click(zx_value p0, zx_value p1);
extern void gtk_button_set_image(zx_value p0, zx_value p1);
extern void gtk_button_set_image_position(zx_value p0, double p1);
extern void gtk_button_set_relief(zx_value p0, double p1);
extern void gtk_button_set_use_stock(zx_value p0, zx_value p1);
extern void gtk_button_set_use_underline(zx_value p0, zx_value p1);
extern void gtk_calendar_clear_marks(zx_value p0);
extern zx_value gtk_calendar_get_date(zx_value p0);
extern zx_value gtk_calendar_get_day_is_marked(zx_value p0, double p1);
extern double gtk_calendar_get_detail_height_rows(zx_value p0);
extern double gtk_calendar_get_detail_width_chars(zx_value p0);
extern double gtk_calendar_get_display_options(zx_value p0);
extern void gtk_calendar_mark_day(zx_value p0, double p1);
extern zx_value gtk_calendar_new(void);
extern void gtk_calendar_select_day(zx_value p0, double p1);
extern void gtk_calendar_select_month(zx_value p0, double p1, double p2);
extern void gtk_calendar_set_detail_height_rows(zx_value p0, double p1);
extern void gtk_calendar_set_detail_width_chars(zx_value p0, double p1);
extern void gtk_calendar_set_display_options(zx_value p0, double p1);
extern void gtk_calendar_unmark_day(zx_value p0, double p1);
extern void gtk_cell_accessible_parent_activate(zx_value p0, zx_value p1);
extern void gtk_cell_accessible_parent_edit(zx_value p0, zx_value p1);
extern void gtk_cell_accessible_parent_expand_collapse(zx_value p0, zx_value p1);
extern zx_value gtk_cell_accessible_parent_get_cell_area(zx_value p0, zx_value p1);
extern zx_value gtk_cell_accessible_parent_get_cell_extents(zx_value p0, zx_value p1,
                                                            double p2);
extern zx_value gtk_cell_accessible_parent_get_cell_position(zx_value p0, zx_value p1);
extern double gtk_cell_accessible_parent_get_child_index(zx_value p0, zx_value p1);
extern zx_value gtk_cell_accessible_parent_get_column_header_cells(zx_value p0,
                                                                   zx_value p1);
extern double gtk_cell_accessible_parent_get_renderer_state(zx_value p0, zx_value p1);
extern zx_value gtk_cell_accessible_parent_get_row_header_cells(zx_value p0,
                                                                zx_value p1);
extern zx_value gtk_cell_accessible_parent_grab_focus(zx_value p0, zx_value p1);
extern void gtk_cell_accessible_parent_update_relationset(zx_value p0, zx_value p1,
                                                          zx_value p2);
extern zx_value gtk_cell_area_activate(zx_value p0, zx_value p1, zx_value p2,
                                       zx_value p3, double p4, zx_value p5);
extern zx_value gtk_cell_area_activate_cell(zx_value p0, zx_value p1, zx_value p2,
                                            zx_value p3, zx_value p4, double p5);
extern void gtk_cell_area_add(zx_value p0, zx_value p1);
extern void gtk_cell_area_add_focus_sibling(zx_value p0, zx_value p1, zx_value p2);
extern void gtk_cell_area_add_with_properties(zx_value p0, zx_value p1, zx_value p2);
extern void gtk_cell_area_apply_attributes(zx_value p0, zx_value p1, zx_value p2,
                                           zx_value p3, zx_value p4);
extern void gtk_cell_area_attribute_connect(zx_value p0, zx_value p1, zx_value p2,
                                            double p3);
extern void gtk_cell_area_attribute_disconnect(zx_value p0, zx_value p1, zx_value p2);
extern double gtk_cell_area_attribute_get_column(zx_value p0, zx_value p1, zx_value p2);
extern double gtk_cell_area_box_get_spacing(zx_value p0);
extern zx_value gtk_cell_area_box_new(void);
extern void gtk_cell_area_box_pack_end(zx_value p0, zx_value p1, zx_value p2,
                                       zx_value p3, zx_value p4);
extern void gtk_cell_area_box_pack_start(zx_value p0, zx_value p1, zx_value p2,
                                         zx_value p3, zx_value p4);
extern void gtk_cell_area_box_set_spacing(zx_value p0, double p1);
extern zx_value gtk_cell_area_cell_get(zx_value p0, zx_value p1, zx_value p2);
extern zx_value gtk_cell_area_cell_get_property(zx_value p0, zx_value p1, zx_value p2);
extern zx_value gtk_cell_area_cell_get_valist(zx_value p0, zx_value p1, zx_value p2,
                                              zx_value p3);
extern void gtk_cell_area_cell_set(zx_value p0, zx_value p1, zx_value p2);
extern void gtk_cell_area_cell_set_property(zx_value p0, zx_value p1, zx_value p2,
                                            zx_value p3);
extern void gtk_cell_area_cell_set_valist(zx_value p0, zx_value p1, zx_value p2,
                                          zx_value p3);
extern zx_value gtk_cell_area_class_find_cell_property(zx_value p0, zx_value p1);
extern void gtk_cell_area_class_install_cell_property(zx_value p0, double p1,
                                                      zx_value p2);
extern zx_value gtk_cell_area_class_list_cell_properties(zx_value p0);
extern void gtk_cell_area_context_allocate(zx_value p0, double p1, double p2);
extern zx_value gtk_cell_area_context_get_allocation(zx_value p0);
extern zx_value gtk_cell_area_context_get_area(zx_value p0);
extern zx_value gtk_cell_area_context_get_preferred_height(zx_value p0);
extern zx_value gtk_cell_area_context_get_preferred_height_for_width(zx_value p0,
                                                                     double p1);
extern zx_value gtk_cell_area_context_get_preferred_width(zx_value p0);
extern zx_value gtk_cell_area_context_get_preferred_width_for_height(zx_value p0,
                                                                     double p1);
extern void gtk_cell_area_context_push_preferred_height(zx_value p0, double p1,
                                                        double p2);
extern void gtk_cell_area_context_push_preferred_width(zx_value p0, double p1,
                                                       double p2);
extern void gtk_cell_area_context_reset(zx_value p0);
extern zx_value gtk_cell_area_copy_context(zx_value p0, zx_value p1);
extern zx_value gtk_cell_area_create_context(zx_value p0);
extern double gtk_cell_area_event(zx_value p0, zx_value p1, zx_value p2, zx_value p3,
                                  zx_value p4, double p5);
extern zx_value gtk_cell_area_focus(zx_value p0, double p1);
extern void gtk_cell_area_foreach(zx_value p0, zx_value p1, zx_value p2);
extern void gtk_cell_area_foreach_alloc(zx_value p0, zx_value p1, zx_value p2,
                                        zx_value p3, zx_value p4, zx_value p5,
                                        zx_value p6);
extern zx_value gtk_cell_area_get_cell_allocation(zx_value p0, zx_value p1, zx_value p2,
                                                  zx_value p3, zx_value p4);
extern zx_value gtk_cell_area_get_cell_at_position(zx_value p0, zx_value p1,
                                                   zx_value p2, zx_value p3, double p4,
                                                   double p5);
extern zx_value gtk_cell_area_get_current_path_string(zx_value p0);
extern zx_value gtk_cell_area_get_edit_widget(zx_value p0);
extern zx_value gtk_cell_area_get_edited_cell(zx_value p0);
extern zx_value gtk_cell_area_get_focus_cell(zx_value p0);
extern zx_value gtk_cell_area_get_focus_from_sibling(zx_value p0, zx_value p1);
extern zx_value gtk_cell_area_get_focus_siblings(zx_value p0, zx_value p1);
extern zx_value gtk_cell_area_get_preferred_height(zx_value p0, zx_value p1,
                                                   zx_value p2);
extern zx_value gtk_cell_area_get_preferred_height_for_width(zx_value p0, zx_value p1,
                                                             zx_value p2, double p3);
extern zx_value gtk_cell_area_get_preferred_width(zx_value p0, zx_value p1,
                                                  zx_value p2);
extern zx_value gtk_cell_area_get_preferred_width_for_height(zx_value p0, zx_value p1,
                                                             zx_value p2, double p3);
extern double gtk_cell_area_get_request_mode(zx_value p0);
extern zx_value gtk_cell_area_has_renderer(zx_value p0, zx_value p1);
extern zx_value gtk_cell_area_inner_cell_area(zx_value p0, zx_value p1, zx_value p2);
extern zx_value gtk_cell_area_is_activatable(zx_value p0);
extern zx_value gtk_cell_area_is_focus_sibling(zx_value p0, zx_value p1, zx_value p2);
extern void gtk_cell_area_remove(zx_value p0, zx_value p1);
extern void gtk_cell_area_remove_focus_sibling(zx_value p0, zx_value p1, zx_value p2);
extern void gtk_cell_area_render(zx_value p0, zx_value p1, zx_value p2, zx_value p3,
                                 zx_value p4, zx_value p5, double p6, zx_value p7);
extern zx_value gtk_cell_area_request_renderer(zx_value p0, zx_value p1, double p2,
                                               zx_value p3, double p4);
extern void gtk_cell_area_set_focus_cell(zx_value p0, zx_value p1);
extern void gtk_cell_area_stop_editing(zx_value p0, zx_value p1);
extern zx_value gtk_cell_layout_get_area(zx_value p0);
extern void gtk_cell_layout_set_attributes(zx_value p0, zx_value p1, zx_value p2);
extern zx_value gtk_cell_renderer_accel_new(void);
extern zx_value gtk_cell_renderer_activate(zx_value p0, zx_value p1, zx_value p2,
                                           zx_value p3, zx_value p4, zx_value p5,
                                           double p6);
extern void gtk_cell_renderer_class_set_accessible_type(zx_value p0, zx_value p1);
extern zx_value gtk_cell_renderer_combo_new(void);
extern zx_value gtk_cell_renderer_get_aligned_area(zx_value p0, zx_value p1, double p2,
                                                   zx_value p3);
extern zx_value gtk_cell_renderer_get_alignment(zx_value p0);
extern zx_value gtk_cell_renderer_get_preferred_height(zx_value p0, zx_value p1);
extern zx_value
gtk_cell_renderer_get_preferred_height_for_width(zx_value p0, zx_value p1, double p2);
extern zx_value gtk_cell_renderer_get_preferred_size(zx_value p0, zx_value p1);
extern zx_value gtk_cell_renderer_get_preferred_width(zx_value p0, zx_value p1);
extern zx_value
gtk_cell_renderer_get_preferred_width_for_height(zx_value p0, zx_value p1, double p2);
extern double gtk_cell_renderer_get_request_mode(zx_value p0);
extern zx_value gtk_cell_renderer_get_size(zx_value p0, zx_value p1, zx_value p2);
extern double gtk_cell_renderer_get_state(zx_value p0, zx_value p1, double p2);
extern zx_value gtk_cell_renderer_progress_new(void);
extern void gtk_cell_renderer_render(zx_value p0, zx_value p1, zx_value p2, zx_value p3,
                                     zx_value p4, double p5);
extern void gtk_cell_renderer_set_alignment(zx_value p0, double p1, double p2);
extern zx_value gtk_cell_renderer_spin_new(void);
extern zx_value gtk_cell_renderer_spinner_new(void);
extern void gtk_cell_renderer_text_set_fixed_height_from_font(zx_value p0, double p1);
extern zx_value gtk_cell_renderer_toggle_get_radio(zx_value p0);
extern void gtk_cell_renderer_toggle_set_radio(zx_value p0, zx_value p1);
extern zx_value gtk_cell_view_get_displayed_row(zx_value p0);
extern zx_value gtk_cell_view_get_draw_sensitive(zx_value p0);
extern zx_value gtk_cell_view_get_fit_model(zx_value p0);
extern zx_value gtk_cell_view_get_model(zx_value p0);
extern zx_value gtk_cell_view_new(void);
extern zx_value gtk_cell_view_new_with_context(zx_value p0, zx_value p1);
extern zx_value gtk_cell_view_new_with_markup(zx_value p0);
extern zx_value gtk_cell_view_new_with_pixbuf(zx_value p0);
extern zx_value gtk_cell_view_new_with_text(zx_value p0);
extern void gtk_cell_view_set_displayed_row(zx_value p0, zx_value p1);
extern void gtk_cell_view_set_draw_sensitive(zx_value p0, zx_value p1);
extern void gtk_cell_view_set_fit_model(zx_value p0, zx_value p1);
extern void gtk_cell_view_set_model(zx_value p0, zx_value p1);
extern zx_value gtk_check_button_new(void);
extern zx_value gtk_check_button_new_with_label(zx_value p0);
extern zx_value gtk_check_button_new_with_mnemonic(zx_value p0);
extern zx_value gtk_check_menu_item_get_active(zx_value p0);
extern zx_value gtk_check_menu_item_get_draw_as_radio(zx_value p0);
extern zx_value gtk_check_menu_item_get_inconsistent(zx_value p0);
extern zx_value gtk_check_menu_item_new(void);
extern zx_value gtk_check_menu_item_new_with_label(zx_value p0);
extern zx_value gtk_check_menu_item_new_with_mnemonic(zx_value p0);
extern void gtk_check_menu_item_set_active(zx_value p0, zx_value p1);
extern void gtk_check_menu_item_set_draw_as_radio(zx_value p0, zx_value p1);
extern void gtk_check_menu_item_set_inconsistent(zx_value p0, zx_value p1);
extern void gtk_check_menu_item_toggled(zx_value p0);
extern zx_value gtk_check_version(double p0, double p1, double p2);
extern void gtk_clipboard_clear(zx_value p0);
extern zx_value gtk_clipboard_get(zx_value p0);
extern zx_value gtk_clipboard_get_default(zx_value p0);
extern zx_value gtk_clipboard_get_display(zx_value p0);
extern zx_value gtk_clipboard_get_for_display(zx_value p0, zx_value p1);
extern zx_value gtk_clipboard_get_owner(zx_value p0);
extern zx_value gtk_clipboard_get_selection(zx_value p0);
extern void gtk_clipboard_request_contents(zx_value p0, zx_value p1, zx_value p2,
                                           zx_value p3);
extern void gtk_clipboard_request_image(zx_value p0, zx_value p1, zx_value p2);
extern void gtk_clipboard_request_rich_text(zx_value p0, zx_value p1, zx_value p2,
                                            zx_value p3);
extern void gtk_clipboard_request_targets(zx_value p0, zx_value p1, zx_value p2);
extern void gtk_clipboard_request_text(zx_value p0, zx_value p1, zx_value p2);
extern void gtk_clipboard_request_uris(zx_value p0, zx_value p1, zx_value p2);
extern void gtk_clipboard_set_can_store(zx_value p0, zx_value p1, double p2);
extern void gtk_clipboard_set_image(zx_value p0, zx_value p1);
extern void gtk_clipboard_set_text(zx_value p0, zx_value p1, double p2);
extern double gtk_clipboard_set_with_data(zx_value p0, zx_value p1, double p2,
                                          zx_value p3, zx_value p4, zx_value p5);
extern double gtk_clipboard_set_with_owner(zx_value p0, zx_value p1, double p2,
                                           zx_value p3, zx_value p4, zx_value p5);
extern void gtk_clipboard_store(zx_value p0);
extern zx_value gtk_clipboard_wait_for_contents(zx_value p0, zx_value p1);
extern zx_value gtk_clipboard_wait_for_image(zx_value p0);
extern zx_value gtk_clipboard_wait_for_rich_text(zx_value p0, zx_value p1);
extern zx_value gtk_clipboard_wait_for_targets(zx_value p0);
extern zx_value gtk_clipboard_wait_for_text(zx_value p0);
extern zx_value gtk_clipboard_wait_for_uris(zx_value p0);
extern double gtk_clipboard_wait_is_image_available(zx_value p0);
extern double gtk_clipboard_wait_is_rich_text_available(zx_value p0, zx_value p1);
extern double gtk_clipboard_wait_is_target_available(zx_value p0, zx_value p1);
extern double gtk_clipboard_wait_is_text_available(zx_value p0);
extern double gtk_clipboard_wait_is_uris_available(zx_value p0);
extern double gtk_color_button_get_alpha(zx_value p0);
extern zx_value gtk_color_button_get_color(zx_value p0);
extern zx_value gtk_color_button_get_rgba(zx_value p0);
extern zx_value gtk_color_button_get_title(zx_value p0);
extern zx_value gtk_color_button_get_use_alpha(zx_value p0);
extern zx_value gtk_color_button_new(void);
extern zx_value gtk_color_button_new_with_color(zx_value p0);
extern zx_value gtk_color_button_new_with_rgba(zx_value p0);
extern void gtk_color_button_set_alpha(zx_value p0, double p1);
extern void gtk_color_button_set_color(zx_value p0, zx_value p1);
extern void gtk_color_button_set_rgba(zx_value p0, zx_value p1);
extern void gtk_color_button_set_title(zx_value p0, zx_value p1);
extern void gtk_color_button_set_use_alpha(zx_value p0, zx_value p1);
extern void gtk_color_chooser_add_palette(zx_value p0, double p1, double p2, double p3,
                                          zx_value p4);
extern zx_value gtk_color_chooser_dialog_new(zx_value p0, zx_value p1);
extern zx_value gtk_color_chooser_get_rgba(zx_value p0);
extern zx_value gtk_color_chooser_get_use_alpha(zx_value p0);
extern void gtk_color_chooser_set_rgba(zx_value p0, zx_value p1);
extern void gtk_color_chooser_set_use_alpha(zx_value p0, zx_value p1);
extern zx_value gtk_color_chooser_widget_new(void);
extern zx_value gtk_color_selection_dialog_get_color_selection(zx_value p0);
extern zx_value gtk_color_selection_dialog_new(zx_value p0);
extern double gtk_color_selection_get_current_alpha(zx_value p0);
extern zx_value gtk_color_selection_get_current_color(zx_value p0);
extern zx_value gtk_color_selection_get_current_rgba(zx_value p0);
extern zx_value gtk_color_selection_get_has_opacity_control(zx_value p0);
extern zx_value gtk_color_selection_get_has_palette(zx_value p0);
extern double gtk_color_selection_get_previous_alpha(zx_value p0);
extern zx_value gtk_color_selection_get_previous_color(zx_value p0);
extern zx_value gtk_color_selection_get_previous_rgba(zx_value p0);
extern zx_value gtk_color_selection_is_adjusting(zx_value p0);
extern zx_value gtk_color_selection_new(void);
extern zx_value gtk_color_selection_palette_from_string(zx_value p0);
extern zx_value gtk_color_selection_palette_to_string(zx_value p0, double p1);
extern zx_value gtk_color_selection_set_change_palette_with_screen_hook(zx_value p0);
extern void gtk_color_selection_set_current_alpha(zx_value p0, double p1);
extern void gtk_color_selection_set_current_color(zx_value p0, zx_value p1);
extern void gtk_color_selection_set_current_rgba(zx_value p0, zx_value p1);
extern void gtk_color_selection_set_has_opacity_control(zx_value p0, zx_value p1);
extern void gtk_color_selection_set_has_palette(zx_value p0, zx_value p1);
extern void gtk_color_selection_set_previous_alpha(zx_value p0, double p1);
extern void gtk_color_selection_set_previous_color(zx_value p0, zx_value p1);
extern void gtk_color_selection_set_previous_rgba(zx_value p0, zx_value p1);
extern double gtk_combo_box_get_active(zx_value p0);
extern zx_value gtk_combo_box_get_active_id(zx_value p0);
extern zx_value gtk_combo_box_get_active_iter(zx_value p0);
extern zx_value gtk_combo_box_get_add_tearoffs(zx_value p0);
extern double gtk_combo_box_get_button_sensitivity(zx_value p0);
extern double gtk_combo_box_get_column_span_column(zx_value p0);
extern double gtk_combo_box_get_entry_text_column(zx_value p0);
extern zx_value gtk_combo_box_get_focus_on_click(zx_value p0);
extern zx_value gtk_combo_box_get_has_entry(zx_value p0);
extern double gtk_combo_box_get_id_column(zx_value p0);
extern zx_value gtk_combo_box_get_model(zx_value p0);
extern zx_value gtk_combo_box_get_popup_fixed_width(zx_value p0);
extern double gtk_combo_box_get_row_span_column(zx_value p0);
extern zx_value gtk_combo_box_get_title(zx_value p0);
extern double gtk_combo_box_get_wrap_width(zx_value p0);
extern zx_value gtk_combo_box_new(void);
extern zx_value gtk_combo_box_new_with_area(zx_value p0);
extern zx_value gtk_combo_box_new_with_area_and_entry(zx_value p0);
extern zx_value gtk_combo_box_new_with_entry(void);
extern zx_value gtk_combo_box_new_with_model(zx_value p0);
extern zx_value gtk_combo_box_new_with_model_and_entry(zx_value p0);
extern void gtk_combo_box_set_active(zx_value p0, double p1);
extern zx_value gtk_combo_box_set_active_id(zx_value p0, zx_value p1);
extern void gtk_combo_box_set_active_iter(zx_value p0, zx_value p1);
extern void gtk_combo_box_set_add_tearoffs(zx_value p0, zx_value p1);
extern void gtk_combo_box_set_button_sensitivity(zx_value p0, double p1);
extern void gtk_combo_box_set_column_span_column(zx_value p0, double p1);
extern void gtk_combo_box_set_entry_text_column(zx_value p0, double p1);
extern void gtk_combo_box_set_focus_on_click(zx_value p0, zx_value p1);
extern void gtk_combo_box_set_id_column(zx_value p0, double p1);
extern void gtk_combo_box_set_model(zx_value p0, zx_value p1);
extern void gtk_combo_box_set_popup_fixed_width(zx_value p0, zx_value p1);
extern void gtk_combo_box_set_row_span_column(zx_value p0, double p1);
extern void gtk_combo_box_set_title(zx_value p0, zx_value p1);
extern void gtk_combo_box_set_wrap_width(zx_value p0, double p1);
extern void gtk_combo_box_text_append(zx_value p0, zx_value p1, zx_value p2);
extern void gtk_combo_box_text_append_text(zx_value p0, zx_value p1);
extern zx_value gtk_combo_box_text_get_active_text(zx_value p0);
extern void gtk_combo_box_text_insert(zx_value p0, double p1, zx_value p2, zx_value p3);
extern void gtk_combo_box_text_insert_text(zx_value p0, double p1, zx_value p2);
extern zx_value gtk_combo_box_text_new(void);
extern zx_value gtk_combo_box_text_new_with_entry(void);
extern void gtk_combo_box_text_prepend(zx_value p0, zx_value p1, zx_value p2);
extern void gtk_combo_box_text_prepend_text(zx_value p0, zx_value p1);
extern void gtk_combo_box_text_remove(zx_value p0, double p1);
extern void gtk_combo_box_text_remove_all(zx_value p0);
extern void gtk_container_add_with_properties(zx_value p0, zx_value p1, zx_value p2);
extern void gtk_container_cell_accessible_add_child(zx_value p0, zx_value p1);
extern zx_value gtk_container_cell_accessible_get_children(zx_value p0);
extern zx_value gtk_container_cell_accessible_new(void);
extern void gtk_container_cell_accessible_remove_child(zx_value p0, zx_value p1);
extern void gtk_container_check_resize(zx_value p0);
extern zx_value gtk_container_child_get(zx_value p0, zx_value p1, zx_value p2);
extern zx_value gtk_container_child_get_property(zx_value p0, zx_value p1, zx_value p2);
extern zx_value gtk_container_child_get_valist(zx_value p0, zx_value p1, zx_value p2);
extern void gtk_container_child_notify(zx_value p0, zx_value p1, zx_value p2);
extern void gtk_container_child_notify_by_pspec(zx_value p0, zx_value p1, zx_value p2);
extern void gtk_container_child_set(zx_value p0, zx_value p1, zx_value p2);
extern void gtk_container_child_set_property(zx_value p0, zx_value p1, zx_value p2,
                                             zx_value p3);
extern void gtk_container_child_set_valist(zx_value p0, zx_value p1, zx_value p2);
extern zx_value gtk_container_child_type(zx_value p0);
extern void gtk_container_forall(zx_value p0, zx_value p1, zx_value p2);
extern void gtk_container_foreach(zx_value p0, zx_value p1, zx_value p2);
extern zx_value gtk_container_get_focus_chain(zx_value p0);
extern zx_value gtk_container_get_focus_child(zx_value p0);
extern zx_value gtk_container_get_focus_hadjustment(zx_value p0);
extern zx_value gtk_container_get_focus_vadjustment(zx_value p0);
extern zx_value gtk_container_get_path_for_child(zx_value p0, zx_value p1);
extern double gtk_container_get_resize_mode(zx_value p0);
extern void gtk_container_resize_children(zx_value p0);
extern void gtk_container_set_focus_chain(zx_value p0, zx_value p1);
extern void gtk_container_set_focus_child(zx_value p0, zx_value p1);
extern void gtk_container_set_focus_hadjustment(zx_value p0, zx_value p1);
extern void gtk_container_set_focus_vadjustment(zx_value p0, zx_value p1);
extern void gtk_container_set_reallocate_redraws(zx_value p0, zx_value p1);
extern void gtk_container_set_resize_mode(zx_value p0, double p1);
extern void gtk_container_unset_focus_chain(zx_value p0);
extern zx_value gtk_css_provider_error_quark(void);
extern zx_value gtk_css_provider_get_default(void);
extern zx_value gtk_css_provider_get_named(zx_value p0, zx_value p1);
extern zx_value gtk_css_provider_load_from_data(zx_value p0, zx_value p1, double p2);
extern zx_value gtk_css_provider_load_from_file(zx_value p0, zx_value p1);
extern zx_value gtk_css_provider_load_from_path(zx_value p0, zx_value p1);
extern zx_value gtk_css_provider_new(void);
extern zx_value gtk_css_provider_to_string(zx_value p0);
extern double gtk_css_section_get_end_line(zx_value p0);
extern double gtk_css_section_get_end_position(zx_value p0);
extern zx_value gtk_css_section_get_file(zx_value p0);
extern zx_value gtk_css_section_get_parent(zx_value p0);
extern double gtk_css_section_get_section_type(zx_value p0);
extern double gtk_css_section_get_start_line(zx_value p0);
extern double gtk_css_section_get_start_position(zx_value p0);
extern zx_value gtk_css_section_ref(zx_value p0);
extern void gtk_css_section_unref(zx_value p0);
extern void gtk_dialog_add_action_widget(zx_value p0, zx_value p1, double p2);
extern zx_value gtk_dialog_add_button(zx_value p0, zx_value p1, double p2);
extern void gtk_dialog_add_buttons(zx_value p0, zx_value p1);
extern zx_value gtk_dialog_get_action_area(zx_value p0);
extern zx_value gtk_dialog_get_content_area(zx_value p0);
extern zx_value gtk_dialog_get_header_bar(zx_value p0);
extern double gtk_dialog_get_response_for_widget(zx_value p0, zx_value p1);
extern zx_value gtk_dialog_get_widget_for_response(zx_value p0, double p1);
extern zx_value gtk_dialog_new(void);
extern zx_value gtk_dialog_new_with_buttons(zx_value p0, zx_value p1, double p2,
                                            zx_value p3);
extern void gtk_dialog_response(zx_value p0, double p1);
extern void gtk_dialog_set_alternative_button_order(zx_value p0, zx_value p1);
extern void gtk_dialog_set_alternative_button_order_from_array(zx_value p0, double p1,
                                                               zx_value p2);
extern void gtk_dialog_set_default_response(zx_value p0, double p1);
extern void gtk_dialog_set_response_sensitive(zx_value p0, double p1, zx_value p2);
extern zx_value gtk_drag_begin(zx_value p0, zx_value p1, double p2, double p3,
                               zx_value p4);
extern zx_value gtk_drag_begin_with_coordinates(zx_value p0, zx_value p1, double p2,
                                                double p3, zx_value p4, double p5,
                                                double p6);
extern void gtk_drag_cancel(zx_value p0);
extern double gtk_drag_check_threshold(zx_value p0, double p1, double p2, double p3,
                                       double p4);
extern void gtk_drag_dest_add_image_targets(zx_value p0);
extern void gtk_drag_dest_add_text_targets(zx_value p0);
extern void gtk_drag_dest_add_uri_targets(zx_value p0);
extern zx_value gtk_drag_dest_find_target(zx_value p0, zx_value p1, zx_value p2);
extern zx_value gtk_drag_dest_get_target_list(zx_value p0);
extern double gtk_drag_dest_get_track_motion(zx_value p0);
extern void gtk_drag_dest_set(zx_value p0, double p1, zx_value p2, double p3,
                              double p4);
extern void gtk_drag_dest_set_proxy(zx_value p0, zx_value p1, double p2, double p3);
extern void gtk_drag_dest_set_target_list(zx_value p0, zx_value p1);
extern void gtk_drag_dest_set_track_motion(zx_value p0, double p1);
extern void gtk_drag_dest_unset(zx_value p0);
extern void gtk_drag_finish(zx_value p0, double p1, double p2, double p3);
extern void gtk_drag_get_data(zx_value p0, zx_value p1, zx_value p2, double p3);
extern zx_value gtk_drag_get_source_widget(zx_value p0);
extern void gtk_drag_highlight(zx_value p0);
extern void gtk_drag_set_icon_default(zx_value p0);
extern void gtk_drag_set_icon_gicon(zx_value p0, zx_value p1, double p2, double p3);
extern void gtk_drag_set_icon_name(zx_value p0, zx_value p1, double p2, double p3);
extern void gtk_drag_set_icon_pixbuf(zx_value p0, zx_value p1, double p2, double p3);
extern void gtk_drag_set_icon_stock(zx_value p0, zx_value p1, double p2, double p3);
extern void gtk_drag_set_icon_surface(zx_value p0, zx_value p1);
extern void gtk_drag_set_icon_widget(zx_value p0, zx_value p1, double p2, double p3);
extern void gtk_drag_source_add_image_targets(zx_value p0);
extern void gtk_drag_source_add_text_targets(zx_value p0);
extern void gtk_drag_source_add_uri_targets(zx_value p0);
extern zx_value gtk_drag_source_get_target_list(zx_value p0);
extern void gtk_drag_source_set(zx_value p0, double p1, zx_value p2, double p3,
                                double p4);
extern void gtk_drag_source_set_icon_gicon(zx_value p0, zx_value p1);
extern void gtk_drag_source_set_icon_name(zx_value p0, zx_value p1);
extern void gtk_drag_source_set_icon_pixbuf(zx_value p0, zx_value p1);
extern void gtk_drag_source_set_icon_stock(zx_value p0, zx_value p1);
extern void gtk_drag_source_set_target_list(zx_value p0, zx_value p1);
extern void gtk_drag_source_unset(zx_value p0);
extern void gtk_drag_unhighlight(zx_value p0);
extern void gtk_editable_copy_clipboard(zx_value p0);
extern void gtk_editable_cut_clipboard(zx_value p0);
extern void gtk_editable_delete_selection(zx_value p0);
extern void gtk_editable_delete_text(zx_value p0, double p1, double p2);
extern zx_value gtk_editable_get_chars(zx_value p0, double p1, double p2);
extern zx_value gtk_editable_get_editable(zx_value p0);
extern double gtk_editable_get_position(zx_value p0);
extern zx_value gtk_editable_get_selection_bounds(zx_value p0);
extern double gtk_editable_insert_text(zx_value p0, zx_value p1, double p2, double p3);
extern void gtk_editable_paste_clipboard(zx_value p0);
extern void gtk_editable_select_region(zx_value p0, double p1, double p2);
extern void gtk_editable_set_editable(zx_value p0, zx_value p1);
extern void gtk_editable_set_position(zx_value p0, double p1);
extern double gtk_entry_buffer_delete_text(zx_value p0, double p1, double p2);
extern void gtk_entry_buffer_emit_deleted_text(zx_value p0, double p1, double p2);
extern void gtk_entry_buffer_emit_inserted_text(zx_value p0, double p1, zx_value p2,
                                                double p3);
extern double gtk_entry_buffer_get_bytes(zx_value p0);
extern double gtk_entry_buffer_get_length(zx_value p0);
extern double gtk_entry_buffer_get_max_length(zx_value p0);
extern zx_value gtk_entry_buffer_get_text(zx_value p0);
extern double gtk_entry_buffer_insert_text(zx_value p0, double p1, zx_value p2,
                                           double p3);
extern zx_value gtk_entry_buffer_new(zx_value p0, zx_value p1);
extern void gtk_entry_buffer_set_max_length(zx_value p0, double p1);
extern void gtk_entry_buffer_set_text(zx_value p0, zx_value p1, double p2);
extern void gtk_entry_completion_complete(zx_value p0);
extern zx_value gtk_entry_completion_compute_prefix(zx_value p0, zx_value p1);
extern void gtk_entry_completion_delete_action(zx_value p0, double p1);
extern zx_value gtk_entry_completion_get_completion_prefix(zx_value p0);
extern zx_value gtk_entry_completion_get_entry(zx_value p0);
extern zx_value gtk_entry_completion_get_inline_completion(zx_value p0);
extern zx_value gtk_entry_completion_get_inline_selection(zx_value p0);
extern double gtk_entry_completion_get_minimum_key_length(zx_value p0);
extern zx_value gtk_entry_completion_get_model(zx_value p0);
extern zx_value gtk_entry_completion_get_popup_completion(zx_value p0);
extern zx_value gtk_entry_completion_get_popup_set_width(zx_value p0);
extern zx_value gtk_entry_completion_get_popup_single_match(zx_value p0);
extern double gtk_entry_completion_get_text_column(zx_value p0);
extern void gtk_entry_completion_insert_action_markup(zx_value p0, double p1,
                                                      zx_value p2);
extern void gtk_entry_completion_insert_action_text(zx_value p0, double p1,
                                                    zx_value p2);
extern void gtk_entry_completion_insert_prefix(zx_value p0);
extern zx_value gtk_entry_completion_new(void);
extern zx_value gtk_entry_completion_new_with_area(zx_value p0);
extern void gtk_entry_completion_set_inline_completion(zx_value p0, zx_value p1);
extern void gtk_entry_completion_set_inline_selection(zx_value p0, zx_value p1);
extern void gtk_entry_completion_set_match_func(zx_value p0, zx_value p1, zx_value p2,
                                                zx_value p3);
extern void gtk_entry_completion_set_minimum_key_length(zx_value p0, double p1);
extern void gtk_entry_completion_set_model(zx_value p0, zx_value p1);
extern void gtk_entry_completion_set_popup_completion(zx_value p0, zx_value p1);
extern void gtk_entry_completion_set_popup_set_width(zx_value p0, zx_value p1);
extern void gtk_entry_completion_set_popup_single_match(zx_value p0, zx_value p1);
extern void gtk_entry_completion_set_text_column(zx_value p0, double p1);
extern zx_value gtk_entry_get_activates_default(zx_value p0);
extern double gtk_entry_get_alignment(zx_value p0);
extern zx_value gtk_entry_get_attributes(zx_value p0);
extern zx_value gtk_entry_get_buffer(zx_value p0);
extern zx_value gtk_entry_get_completion(zx_value p0);
extern double gtk_entry_get_current_icon_drag_source(zx_value p0);
extern zx_value gtk_entry_get_cursor_hadjustment(zx_value p0);
extern zx_value gtk_entry_get_has_frame(zx_value p0);
extern zx_value gtk_entry_get_icon_activatable(zx_value p0, double p1);
extern zx_value gtk_entry_get_icon_area(zx_value p0, double p1);
extern double gtk_entry_get_icon_at_pos(zx_value p0, double p1, double p2);
extern zx_value gtk_entry_get_icon_gicon(zx_value p0, double p1);
extern zx_value gtk_entry_get_icon_name(zx_value p0, double p1);
extern zx_value gtk_entry_get_icon_pixbuf(zx_value p0, double p1);
extern zx_value gtk_entry_get_icon_sensitive(zx_value p0, double p1);
extern zx_value gtk_entry_get_icon_stock(zx_value p0, double p1);
extern double gtk_entry_get_icon_storage_type(zx_value p0, double p1);
extern zx_value gtk_entry_get_icon_tooltip_markup(zx_value p0, double p1);
extern zx_value gtk_entry_get_icon_tooltip_text(zx_value p0, double p1);
extern zx_value gtk_entry_get_inner_border(zx_value p0);
extern double gtk_entry_get_input_hints(zx_value p0);
extern double gtk_entry_get_input_purpose(zx_value p0);
extern double gtk_entry_get_invisible_char(zx_value p0);
extern double gtk_entry_get_max_length(zx_value p0);
extern double gtk_entry_get_max_width_chars(zx_value p0);
extern zx_value gtk_entry_get_overwrite_mode(zx_value p0);
extern zx_value gtk_entry_get_placeholder_text(zx_value p0);
extern double gtk_entry_get_progress_fraction(zx_value p0);
extern double gtk_entry_get_progress_pulse_step(zx_value p0);
extern zx_value gtk_entry_get_tabs(zx_value p0);
extern zx_value gtk_entry_get_text_area(zx_value p0);
extern double gtk_entry_get_text_length(zx_value p0);
extern zx_value gtk_entry_get_visibility(zx_value p0);
extern double gtk_entry_get_width_chars(zx_value p0);
extern void gtk_entry_grab_focus_without_selecting(zx_value p0);
extern zx_value gtk_entry_im_context_filter_keypress(zx_value p0, zx_value p1);
extern double gtk_entry_layout_index_to_text_index(zx_value p0, double p1);
extern zx_value gtk_entry_new_with_buffer(zx_value p0);
extern void gtk_entry_progress_pulse(zx_value p0);
extern void gtk_entry_reset_im_context(zx_value p0);
extern void gtk_entry_set_activates_default(zx_value p0, zx_value p1);
extern void gtk_entry_set_alignment(zx_value p0, double p1);
extern void gtk_entry_set_attributes(zx_value p0, zx_value p1);
extern void gtk_entry_set_buffer(zx_value p0, zx_value p1);
extern void gtk_entry_set_completion(zx_value p0, zx_value p1);
extern void gtk_entry_set_cursor_hadjustment(zx_value p0, zx_value p1);
extern void gtk_entry_set_has_frame(zx_value p0, zx_value p1);
extern void gtk_entry_set_icon_activatable(zx_value p0, double p1, zx_value p2);
extern void gtk_entry_set_icon_drag_source(zx_value p0, double p1, zx_value p2,
                                           double p3);
extern void gtk_entry_set_icon_from_gicon(zx_value p0, double p1, zx_value p2);
extern void gtk_entry_set_icon_from_icon_name(zx_value p0, double p1, zx_value p2);
extern void gtk_entry_set_icon_from_pixbuf(zx_value p0, double p1, zx_value p2);
extern void gtk_entry_set_icon_from_stock(zx_value p0, double p1, zx_value p2);
extern void gtk_entry_set_icon_sensitive(zx_value p0, double p1, zx_value p2);
extern void gtk_entry_set_icon_tooltip_markup(zx_value p0, double p1, zx_value p2);
extern void gtk_entry_set_icon_tooltip_text(zx_value p0, double p1, zx_value p2);
extern void gtk_entry_set_inner_border(zx_value p0, zx_value p1);
extern void gtk_entry_set_input_hints(zx_value p0, double p1);
extern void gtk_entry_set_input_purpose(zx_value p0, double p1);
extern void gtk_entry_set_invisible_char(zx_value p0, double p1);
extern void gtk_entry_set_max_length(zx_value p0, double p1);
extern void gtk_entry_set_max_width_chars(zx_value p0, double p1);
extern void gtk_entry_set_overwrite_mode(zx_value p0, zx_value p1);
extern void gtk_entry_set_placeholder_text(zx_value p0, zx_value p1);
extern void gtk_entry_set_progress_fraction(zx_value p0, double p1);
extern void gtk_entry_set_progress_pulse_step(zx_value p0, double p1);
extern void gtk_entry_set_tabs(zx_value p0, zx_value p1);
extern void gtk_entry_set_visibility(zx_value p0, zx_value p1);
extern void gtk_entry_set_width_chars(zx_value p0, double p1);
extern double gtk_entry_text_index_to_layout_index(zx_value p0, double p1);
extern void gtk_entry_unset_invisible_char(zx_value p0);
extern zx_value gtk_event_box_get_above_child(zx_value p0);
extern zx_value gtk_event_box_get_visible_window(zx_value p0);
extern zx_value gtk_event_box_new(void);
extern void gtk_event_box_set_above_child(zx_value p0, zx_value p1);
extern void gtk_event_box_set_visible_window(zx_value p0, zx_value p1);
extern double gtk_event_controller_get_propagation_phase(zx_value p0);
extern zx_value gtk_event_controller_get_widget(zx_value p0);
extern double gtk_event_controller_handle_event(zx_value p0, zx_value p1);
extern double gtk_event_controller_key_forward(zx_value p0, zx_value p1);
extern double gtk_event_controller_key_get_group(zx_value p0);
extern zx_value gtk_event_controller_key_get_im_context(zx_value p0);
extern zx_value gtk_event_controller_key_new(zx_value p0);
extern void gtk_event_controller_key_set_im_context(zx_value p0, zx_value p1);
extern zx_value gtk_event_controller_motion_new(zx_value p0);
extern void gtk_event_controller_reset(zx_value p0);
extern double gtk_event_controller_scroll_get_flags(zx_value p0);
extern zx_value gtk_event_controller_scroll_new(zx_value p0, double p1);
extern void gtk_event_controller_scroll_set_flags(zx_value p0, double p1);
extern void gtk_event_controller_set_propagation_phase(zx_value p0, double p1);
extern zx_value gtk_expander_get_expanded(zx_value p0);
extern zx_value gtk_expander_get_label(zx_value p0);
extern zx_value gtk_expander_get_label_fill(zx_value p0);
extern zx_value gtk_expander_get_label_widget(zx_value p0);
extern zx_value gtk_expander_get_resize_toplevel(zx_value p0);
extern double gtk_expander_get_spacing(zx_value p0);
extern zx_value gtk_expander_get_use_markup(zx_value p0);
extern zx_value gtk_expander_get_use_underline(zx_value p0);
extern zx_value gtk_expander_new(zx_value p0);
extern zx_value gtk_expander_new_with_mnemonic(zx_value p0);
extern void gtk_expander_set_expanded(zx_value p0, zx_value p1);
extern void gtk_expander_set_label(zx_value p0, zx_value p1);
extern void gtk_expander_set_label_fill(zx_value p0, zx_value p1);
extern void gtk_expander_set_label_widget(zx_value p0, zx_value p1);
extern void gtk_expander_set_resize_toplevel(zx_value p0, zx_value p1);
extern void gtk_expander_set_spacing(zx_value p0, double p1);
extern void gtk_expander_set_use_markup(zx_value p0, zx_value p1);
extern void gtk_expander_set_use_underline(zx_value p0, zx_value p1);
extern zx_value gtk_false(void);
extern void gtk_file_chooser_add_choice(zx_value p0, zx_value p1, zx_value p2,
                                        zx_value p3, zx_value p4);
extern void gtk_file_chooser_add_filter(zx_value p0, zx_value p1);
extern double gtk_file_chooser_add_shortcut_folder(zx_value p0, zx_value p1);
extern double gtk_file_chooser_add_shortcut_folder_uri(zx_value p0, zx_value p1);
extern zx_value gtk_file_chooser_button_get_focus_on_click(zx_value p0);
extern zx_value gtk_file_chooser_button_get_title(zx_value p0);
extern double gtk_file_chooser_button_get_width_chars(zx_value p0);
extern zx_value gtk_file_chooser_button_new(zx_value p0, zx_value p1);
extern zx_value gtk_file_chooser_button_new_with_dialog(zx_value p0);
extern void gtk_file_chooser_button_set_focus_on_click(zx_value p0, zx_value p1);
extern void gtk_file_chooser_button_set_title(zx_value p0, zx_value p1);
extern void gtk_file_chooser_button_set_width_chars(zx_value p0, double p1);
extern zx_value gtk_file_chooser_dialog_new(zx_value p0, zx_value p1, double p2,
                                            zx_value p3);
extern zx_value gtk_file_chooser_error_quark(void);
extern double gtk_file_chooser_get_action(zx_value p0);
extern zx_value gtk_file_chooser_get_choice(zx_value p0, zx_value p1);
extern zx_value gtk_file_chooser_get_create_folders(zx_value p0);
extern zx_value gtk_file_chooser_get_current_folder(zx_value p0);
extern zx_value gtk_file_chooser_get_current_folder_file(zx_value p0);
extern zx_value gtk_file_chooser_get_current_folder_uri(zx_value p0);
extern zx_value gtk_file_chooser_get_current_name(zx_value p0);
extern zx_value gtk_file_chooser_get_do_overwrite_confirmation(zx_value p0);
extern zx_value gtk_file_chooser_get_extra_widget(zx_value p0);
extern zx_value gtk_file_chooser_get_file(zx_value p0);
extern zx_value gtk_file_chooser_get_filename(zx_value p0);
extern zx_value gtk_file_chooser_get_filenames(zx_value p0);
extern zx_value gtk_file_chooser_get_files(zx_value p0);
extern zx_value gtk_file_chooser_get_filter(zx_value p0);
extern zx_value gtk_file_chooser_get_local_only(zx_value p0);
extern zx_value gtk_file_chooser_get_preview_file(zx_value p0);
extern zx_value gtk_file_chooser_get_preview_filename(zx_value p0);
extern zx_value gtk_file_chooser_get_preview_uri(zx_value p0);
extern zx_value gtk_file_chooser_get_preview_widget(zx_value p0);
extern zx_value gtk_file_chooser_get_preview_widget_active(zx_value p0);
extern zx_value gtk_file_chooser_get_select_multiple(zx_value p0);
extern zx_value gtk_file_chooser_get_show_hidden(zx_value p0);
extern zx_value gtk_file_chooser_get_uri(zx_value p0);
extern zx_value gtk_file_chooser_get_uris(zx_value p0);
extern zx_value gtk_file_chooser_get_use_preview_label(zx_value p0);
extern zx_value gtk_file_chooser_list_filters(zx_value p0);
extern zx_value gtk_file_chooser_list_shortcut_folder_uris(zx_value p0);
extern zx_value gtk_file_chooser_list_shortcut_folders(zx_value p0);
extern zx_value gtk_file_chooser_native_get_accept_label(zx_value p0);
extern zx_value gtk_file_chooser_native_get_cancel_label(zx_value p0);
extern zx_value gtk_file_chooser_native_new(zx_value p0, zx_value p1, zx_value p2,
                                            zx_value p3, zx_value p4);
extern void gtk_file_chooser_native_set_accept_label(zx_value p0, zx_value p1);
extern void gtk_file_chooser_native_set_cancel_label(zx_value p0, zx_value p1);
extern void gtk_file_chooser_remove_choice(zx_value p0, zx_value p1);
extern void gtk_file_chooser_remove_filter(zx_value p0, zx_value p1);
extern double gtk_file_chooser_remove_shortcut_folder(zx_value p0, zx_value p1);
extern double gtk_file_chooser_remove_shortcut_folder_uri(zx_value p0, zx_value p1);
extern void gtk_file_chooser_select_all(zx_value p0);
extern double gtk_file_chooser_select_file(zx_value p0, zx_value p1);
extern double gtk_file_chooser_select_filename(zx_value p0, zx_value p1);
extern double gtk_file_chooser_select_uri(zx_value p0, zx_value p1);
extern void gtk_file_chooser_set_action(zx_value p0, double p1);
extern void gtk_file_chooser_set_choice(zx_value p0, zx_value p1, zx_value p2);
extern void gtk_file_chooser_set_create_folders(zx_value p0, zx_value p1);
extern double gtk_file_chooser_set_current_folder(zx_value p0, zx_value p1);
extern double gtk_file_chooser_set_current_folder_file(zx_value p0, zx_value p1);
extern double gtk_file_chooser_set_current_folder_uri(zx_value p0, zx_value p1);
extern void gtk_file_chooser_set_current_name(zx_value p0, zx_value p1);
extern void gtk_file_chooser_set_do_overwrite_confirmation(zx_value p0, zx_value p1);
extern void gtk_file_chooser_set_extra_widget(zx_value p0, zx_value p1);
extern double gtk_file_chooser_set_file(zx_value p0, zx_value p1);
extern double gtk_file_chooser_set_filename(zx_value p0, zx_value p1);
extern void gtk_file_chooser_set_filter(zx_value p0, zx_value p1);
extern void gtk_file_chooser_set_local_only(zx_value p0, zx_value p1);
extern void gtk_file_chooser_set_preview_widget(zx_value p0, zx_value p1);
extern void gtk_file_chooser_set_preview_widget_active(zx_value p0, zx_value p1);
extern void gtk_file_chooser_set_select_multiple(zx_value p0, zx_value p1);
extern void gtk_file_chooser_set_show_hidden(zx_value p0, zx_value p1);
extern double gtk_file_chooser_set_uri(zx_value p0, zx_value p1);
extern void gtk_file_chooser_set_use_preview_label(zx_value p0, zx_value p1);
extern void gtk_file_chooser_unselect_all(zx_value p0);
extern void gtk_file_chooser_unselect_file(zx_value p0, zx_value p1);
extern void gtk_file_chooser_unselect_filename(zx_value p0, zx_value p1);
extern void gtk_file_chooser_unselect_uri(zx_value p0, zx_value p1);
extern zx_value gtk_file_chooser_widget_new(zx_value p0);
extern void gtk_file_filter_add_custom(zx_value p0, double p1, zx_value p2, zx_value p3,
                                       zx_value p4);
extern void gtk_file_filter_add_mime_type(zx_value p0, zx_value p1);
extern void gtk_file_filter_add_pattern(zx_value p0, zx_value p1);
extern void gtk_file_filter_add_pixbuf_formats(zx_value p0);
extern double gtk_file_filter_filter(zx_value p0, zx_value p1);
extern zx_value gtk_file_filter_get_name(zx_value p0);
extern double gtk_file_filter_get_needed(zx_value p0);
extern zx_value gtk_file_filter_new(void);
extern zx_value gtk_file_filter_new_from_gvariant(zx_value p0);
extern void gtk_file_filter_set_name(zx_value p0, zx_value p1);
extern zx_value gtk_file_filter_to_gvariant(zx_value p0);
extern void gtk_fixed_move(zx_value p0, zx_value p1, double p2, double p3);
extern zx_value gtk_fixed_new(void);
extern void gtk_fixed_put(zx_value p0, zx_value p1, double p2, double p3);
extern void gtk_flow_box_bind_model(zx_value p0, zx_value p1, zx_value p2, zx_value p3,
                                    zx_value p4);
extern void gtk_flow_box_child_changed(zx_value p0);
extern double gtk_flow_box_child_get_index(zx_value p0);
extern zx_value gtk_flow_box_child_is_selected(zx_value p0);
extern zx_value gtk_flow_box_child_new(void);
extern zx_value gtk_flow_box_get_activate_on_single_click(zx_value p0);
extern zx_value gtk_flow_box_get_child_at_index(zx_value p0, double p1);
extern zx_value gtk_flow_box_get_child_at_pos(zx_value p0, double p1, double p2);
extern double gtk_flow_box_get_column_spacing(zx_value p0);
extern zx_value gtk_flow_box_get_homogeneous(zx_value p0);
extern double gtk_flow_box_get_max_children_per_line(zx_value p0);
extern double gtk_flow_box_get_min_children_per_line(zx_value p0);
extern double gtk_flow_box_get_row_spacing(zx_value p0);
extern zx_value gtk_flow_box_get_selected_children(zx_value p0);
extern double gtk_flow_box_get_selection_mode(zx_value p0);
extern void gtk_flow_box_insert(zx_value p0, zx_value p1, double p2);
extern void gtk_flow_box_invalidate_filter(zx_value p0);
extern void gtk_flow_box_invalidate_sort(zx_value p0);
extern zx_value gtk_flow_box_new(void);
extern void gtk_flow_box_select_all(zx_value p0);
extern void gtk_flow_box_select_child(zx_value p0, zx_value p1);
extern void gtk_flow_box_selected_foreach(zx_value p0, zx_value p1, zx_value p2);
extern void gtk_flow_box_set_activate_on_single_click(zx_value p0, zx_value p1);
extern void gtk_flow_box_set_column_spacing(zx_value p0, double p1);
extern void gtk_flow_box_set_filter_func(zx_value p0, zx_value p1, zx_value p2,
                                         zx_value p3);
extern void gtk_flow_box_set_hadjustment(zx_value p0, zx_value p1);
extern void gtk_flow_box_set_homogeneous(zx_value p0, zx_value p1);
extern void gtk_flow_box_set_max_children_per_line(zx_value p0, double p1);
extern void gtk_flow_box_set_min_children_per_line(zx_value p0, double p1);
extern void gtk_flow_box_set_row_spacing(zx_value p0, double p1);
extern void gtk_flow_box_set_selection_mode(zx_value p0, double p1);
extern void gtk_flow_box_set_sort_func(zx_value p0, zx_value p1, zx_value p2,
                                       zx_value p3);
extern void gtk_flow_box_set_vadjustment(zx_value p0, zx_value p1);
extern void gtk_flow_box_unselect_all(zx_value p0);
extern void gtk_flow_box_unselect_child(zx_value p0, zx_value p1);
extern zx_value gtk_font_button_get_font_name(zx_value p0);
extern zx_value gtk_font_button_get_show_size(zx_value p0);
extern zx_value gtk_font_button_get_show_style(zx_value p0);
extern zx_value gtk_font_button_get_title(zx_value p0);
extern zx_value gtk_font_button_get_use_font(zx_value p0);
extern zx_value gtk_font_button_get_use_size(zx_value p0);
extern zx_value gtk_font_button_new(void);
extern zx_value gtk_font_button_new_with_font(zx_value p0);
extern zx_value gtk_font_button_set_font_name(zx_value p0, zx_value p1);
extern void gtk_font_button_set_show_size(zx_value p0, zx_value p1);
extern void gtk_font_button_set_show_style(zx_value p0, zx_value p1);
extern void gtk_font_button_set_title(zx_value p0, zx_value p1);
extern void gtk_font_button_set_use_font(zx_value p0, zx_value p1);
extern void gtk_font_button_set_use_size(zx_value p0, zx_value p1);
extern zx_value gtk_font_chooser_dialog_new(zx_value p0, zx_value p1);
extern zx_value gtk_font_chooser_get_font(zx_value p0);
extern zx_value gtk_font_chooser_get_font_desc(zx_value p0);
extern zx_value gtk_font_chooser_get_font_face(zx_value p0);
extern zx_value gtk_font_chooser_get_font_family(zx_value p0);
extern zx_value gtk_font_chooser_get_font_features(zx_value p0);
extern zx_value gtk_font_chooser_get_font_map(zx_value p0);
extern double gtk_font_chooser_get_font_size(zx_value p0);
extern zx_value gtk_font_chooser_get_language(zx_value p0);
extern double gtk_font_chooser_get_level(zx_value p0);
extern zx_value gtk_font_chooser_get_preview_text(zx_value p0);
extern zx_value gtk_font_chooser_get_show_preview_entry(zx_value p0);
extern void gtk_font_chooser_set_filter_func(zx_value p0, zx_value p1, zx_value p2,
                                             zx_value p3);
extern void gtk_font_chooser_set_font(zx_value p0, zx_value p1);
extern void gtk_font_chooser_set_font_desc(zx_value p0, zx_value p1);
extern void gtk_font_chooser_set_font_map(zx_value p0, zx_value p1);
extern void gtk_font_chooser_set_language(zx_value p0, zx_value p1);
extern void gtk_font_chooser_set_level(zx_value p0, double p1);
extern void gtk_font_chooser_set_preview_text(zx_value p0, zx_value p1);
extern void gtk_font_chooser_set_show_preview_entry(zx_value p0, zx_value p1);
extern zx_value gtk_font_chooser_widget_new(void);
extern zx_value gtk_font_selection_dialog_get_cancel_button(zx_value p0);
extern zx_value gtk_font_selection_dialog_get_font_name(zx_value p0);
extern zx_value gtk_font_selection_dialog_get_font_selection(zx_value p0);
extern zx_value gtk_font_selection_dialog_get_ok_button(zx_value p0);
extern zx_value gtk_font_selection_dialog_get_preview_text(zx_value p0);
extern zx_value gtk_font_selection_dialog_new(zx_value p0);
extern zx_value gtk_font_selection_dialog_set_font_name(zx_value p0, zx_value p1);
extern void gtk_font_selection_dialog_set_preview_text(zx_value p0, zx_value p1);
extern zx_value gtk_font_selection_get_face(zx_value p0);
extern zx_value gtk_font_selection_get_face_list(zx_value p0);
extern zx_value gtk_font_selection_get_family(zx_value p0);
extern zx_value gtk_font_selection_get_family_list(zx_value p0);
extern zx_value gtk_font_selection_get_font_name(zx_value p0);
extern zx_value gtk_font_selection_get_preview_entry(zx_value p0);
extern zx_value gtk_font_selection_get_preview_text(zx_value p0);
extern double gtk_font_selection_get_size(zx_value p0);
extern zx_value gtk_font_selection_get_size_entry(zx_value p0);
extern zx_value gtk_font_selection_get_size_list(zx_value p0);
extern zx_value gtk_font_selection_new(void);
extern zx_value gtk_font_selection_set_font_name(zx_value p0, zx_value p1);
extern void gtk_font_selection_set_preview_text(zx_value p0, zx_value p1);
extern zx_value gtk_frame_get_label(zx_value p0);
extern zx_value gtk_frame_get_label_align(zx_value p0);
extern zx_value gtk_frame_get_label_widget(zx_value p0);
extern double gtk_frame_get_shadow_type(zx_value p0);
extern zx_value gtk_frame_new(zx_value p0);
extern void gtk_frame_set_label(zx_value p0, zx_value p1);
extern void gtk_frame_set_label_align(zx_value p0, double p1, double p2);
extern void gtk_frame_set_label_widget(zx_value p0, zx_value p1);
extern void gtk_frame_set_shadow_type(zx_value p0, double p1);
extern zx_value gtk_gesture_drag_get_offset(zx_value p0);
extern zx_value gtk_gesture_drag_get_start_point(zx_value p0);
extern zx_value gtk_gesture_drag_new(zx_value p0);
extern zx_value gtk_gesture_get_bounding_box(zx_value p0);
extern zx_value gtk_gesture_get_bounding_box_center(zx_value p0);
extern zx_value gtk_gesture_get_device(zx_value p0);
extern zx_value gtk_gesture_get_group(zx_value p0);
extern zx_value gtk_gesture_get_last_event(zx_value p0, zx_value p1);
extern zx_value gtk_gesture_get_last_updated_sequence(zx_value p0);
extern zx_value gtk_gesture_get_point(zx_value p0, zx_value p1);
extern double gtk_gesture_get_sequence_state(zx_value p0, zx_value p1);
extern zx_value gtk_gesture_get_sequences(zx_value p0);
extern zx_value gtk_gesture_get_window(zx_value p0);
extern void gtk_gesture_group(zx_value p0, zx_value p1);
extern double gtk_gesture_handles_sequence(zx_value p0, zx_value p1);
extern double gtk_gesture_is_active(zx_value p0);
extern double gtk_gesture_is_grouped_with(zx_value p0, zx_value p1);
extern double gtk_gesture_is_recognized(zx_value p0);
extern zx_value gtk_gesture_long_press_new(zx_value p0);
extern zx_value gtk_gesture_multi_press_get_area(zx_value p0);
extern zx_value gtk_gesture_multi_press_new(zx_value p0);
extern void gtk_gesture_multi_press_set_area(zx_value p0, zx_value p1);
extern double gtk_gesture_pan_get_orientation(zx_value p0);
extern zx_value gtk_gesture_pan_new(zx_value p0, double p1);
extern void gtk_gesture_pan_set_orientation(zx_value p0, double p1);
extern double gtk_gesture_rotate_get_angle_delta(zx_value p0);
extern zx_value gtk_gesture_rotate_new(zx_value p0);
extern double gtk_gesture_set_sequence_state(zx_value p0, zx_value p1, double p2);
extern double gtk_gesture_set_state(zx_value p0, double p1);
extern void gtk_gesture_set_window(zx_value p0, zx_value p1);
extern double gtk_gesture_single_get_button(zx_value p0);
extern double gtk_gesture_single_get_current_button(zx_value p0);
extern zx_value gtk_gesture_single_get_current_sequence(zx_value p0);
extern double gtk_gesture_single_get_exclusive(zx_value p0);
extern double gtk_gesture_single_get_touch_only(zx_value p0);
extern void gtk_gesture_single_set_button(zx_value p0, double p1);
extern void gtk_gesture_single_set_exclusive(zx_value p0, double p1);
extern void gtk_gesture_single_set_touch_only(zx_value p0, double p1);
extern zx_value gtk_gesture_stylus_get_axes(zx_value p0, zx_value p1);
extern zx_value gtk_gesture_stylus_get_axis(zx_value p0, double p1);
extern zx_value gtk_gesture_stylus_get_device_tool(zx_value p0);
extern zx_value gtk_gesture_stylus_new(zx_value p0);
extern zx_value gtk_gesture_swipe_get_velocity(zx_value p0);
extern zx_value gtk_gesture_swipe_new(zx_value p0);
extern void gtk_gesture_ungroup(zx_value p0);
extern double gtk_gesture_zoom_get_scale_delta(zx_value p0);
extern zx_value gtk_gesture_zoom_new(zx_value p0);
extern double gtk_get_binary_age(void);
extern zx_value gtk_get_current_event(void);
extern zx_value gtk_get_current_event_device(void);
extern zx_value gtk_get_current_event_state(void);
extern double gtk_get_current_event_time(void);
extern double gtk_get_debug_flags(void);
extern zx_value gtk_get_event_widget(zx_value p0);
extern double gtk_get_interface_age(void);
extern double gtk_get_major_version(void);
extern double gtk_get_micro_version(void);
extern double gtk_get_minor_version(void);
extern void gtk_grab_add(zx_value p0);
extern zx_value gtk_grab_get_current(void);
extern void gtk_grab_remove(zx_value p0);
extern void gtk_gradient_add_color_stop(zx_value p0, double p1, zx_value p2);
extern zx_value gtk_gradient_new_linear(double p0, double p1, double p2, double p3);
extern zx_value gtk_gradient_new_radial(double p0, double p1, double p2, double p3,
                                        double p4, double p5);
extern zx_value gtk_gradient_ref(zx_value p0);
extern zx_value gtk_gradient_resolve(zx_value p0, zx_value p1);
extern zx_value gtk_gradient_resolve_for_context(zx_value p0, zx_value p1);
extern zx_value gtk_gradient_to_string(zx_value p0);
extern void gtk_gradient_unref(zx_value p0);
extern void gtk_grid_attach(zx_value p0, zx_value p1, double p2, double p3, double p4,
                            double p5);
extern void gtk_grid_attach_next_to(zx_value p0, zx_value p1, zx_value p2, double p3,
                                    double p4, double p5);
extern double gtk_grid_get_baseline_row(zx_value p0);
extern zx_value gtk_grid_get_child_at(zx_value p0, double p1, double p2);
extern zx_value gtk_grid_get_column_homogeneous(zx_value p0);
extern double gtk_grid_get_column_spacing(zx_value p0);
extern double gtk_grid_get_row_baseline_position(zx_value p0, double p1);
extern zx_value gtk_grid_get_row_homogeneous(zx_value p0);
extern double gtk_grid_get_row_spacing(zx_value p0);
extern void gtk_grid_insert_column(zx_value p0, double p1);
extern void gtk_grid_insert_next_to(zx_value p0, zx_value p1, double p2);
extern void gtk_grid_insert_row(zx_value p0, double p1);
extern zx_value gtk_grid_new(void);
extern void gtk_grid_remove_column(zx_value p0, double p1);
extern void gtk_grid_remove_row(zx_value p0, double p1);
extern void gtk_grid_set_baseline_row(zx_value p0, double p1);
extern void gtk_grid_set_column_homogeneous(zx_value p0, zx_value p1);
extern void gtk_grid_set_column_spacing(zx_value p0, double p1);
extern void gtk_grid_set_row_baseline_position(zx_value p0, double p1, double p2);
extern void gtk_grid_set_row_homogeneous(zx_value p0, zx_value p1);
extern void gtk_grid_set_row_spacing(zx_value p0, double p1);
extern double gtk_handle_box_get_handle_position(zx_value p0);
extern double gtk_handle_box_get_shadow_type(zx_value p0);
extern double gtk_handle_box_get_snap_edge(zx_value p0);
extern zx_value gtk_handle_box_new(void);
extern void gtk_handle_box_set_handle_position(zx_value p0, double p1);
extern void gtk_handle_box_set_shadow_type(zx_value p0, double p1);
extern void gtk_handle_box_set_snap_edge(zx_value p0, double p1);
extern zx_value gtk_hbox_new(zx_value p0, zx_value p1);
extern zx_value gtk_hbutton_box_new(void);
extern zx_value gtk_header_bar_get_custom_title(zx_value p0);
extern zx_value gtk_header_bar_get_decoration_layout(zx_value p0);
extern zx_value gtk_header_bar_get_has_subtitle(zx_value p0);
extern zx_value gtk_header_bar_get_show_close_button(zx_value p0);
extern zx_value gtk_header_bar_get_subtitle(zx_value p0);
extern zx_value gtk_header_bar_get_title(zx_value p0);
extern zx_value gtk_header_bar_new(void);
extern void gtk_header_bar_pack_end(zx_value p0, zx_value p1);
extern void gtk_header_bar_pack_start(zx_value p0, zx_value p1);
extern void gtk_header_bar_set_custom_title(zx_value p0, zx_value p1);
extern void gtk_header_bar_set_decoration_layout(zx_value p0, zx_value p1);
extern void gtk_header_bar_set_has_subtitle(zx_value p0, zx_value p1);
extern void gtk_header_bar_set_show_close_button(zx_value p0, zx_value p1);
extern void gtk_header_bar_set_subtitle(zx_value p0, zx_value p1);
extern void gtk_header_bar_set_title(zx_value p0, zx_value p1);
extern zx_value gtk_hpaned_new(void);
extern zx_value gtk_hscale_new(zx_value p0);
extern zx_value gtk_hscale_new_with_range(zx_value p0, zx_value p1, zx_value p2);
extern zx_value gtk_hscrollbar_new(zx_value p0);
extern zx_value gtk_hseparator_new(void);
extern zx_value gtk_hsv_get_color(zx_value p0);
extern zx_value gtk_hsv_get_metrics(zx_value p0);
extern zx_value gtk_hsv_is_adjusting(zx_value p0);
extern zx_value gtk_hsv_new(void);
extern void gtk_hsv_set_color(zx_value p0, double p1, double p2, double p3);
extern void gtk_hsv_set_metrics(zx_value p0, double p1, double p2);
extern zx_value gtk_hsv_to_rgb(double p0, double p1, double p2);
extern void gtk_icon_factory_add(zx_value p0, zx_value p1, zx_value p2);
extern void gtk_icon_factory_add_default(zx_value p0);
extern zx_value gtk_icon_factory_lookup(zx_value p0, zx_value p1);
extern zx_value gtk_icon_factory_lookup_default(zx_value p0);
extern zx_value gtk_icon_factory_new(void);
extern void gtk_icon_factory_remove_default(zx_value p0);
extern zx_value gtk_icon_info_copy(zx_value p0);
extern void gtk_icon_info_free(zx_value p0);
extern zx_value gtk_icon_info_get_attach_points(zx_value p0);
extern double gtk_icon_info_get_base_scale(zx_value p0);
extern double gtk_icon_info_get_base_size(zx_value p0);
extern zx_value gtk_icon_info_get_builtin_pixbuf(zx_value p0);
extern zx_value gtk_icon_info_get_display_name(zx_value p0);
extern zx_value gtk_icon_info_get_embedded_rect(zx_value p0);
extern zx_value gtk_icon_info_get_filename(zx_value p0);
extern double gtk_icon_info_is_symbolic(zx_value p0);
extern zx_value gtk_icon_info_load_icon(zx_value p0);
extern void gtk_icon_info_load_icon_async(zx_value p0, zx_value p1, zx_value p2,
                                          zx_value p3);
extern zx_value gtk_icon_info_load_icon_finish(zx_value p0, zx_value p1);
extern zx_value gtk_icon_info_load_surface(zx_value p0, zx_value p1);
extern zx_value gtk_icon_info_load_symbolic(zx_value p0, zx_value p1, zx_value p2,
                                            zx_value p3, zx_value p4);
extern void gtk_icon_info_load_symbolic_async(zx_value p0, zx_value p1, zx_value p2,
                                              zx_value p3, zx_value p4, zx_value p5,
                                              zx_value p6, zx_value p7);
extern zx_value gtk_icon_info_load_symbolic_finish(zx_value p0, zx_value p1);
extern zx_value gtk_icon_info_load_symbolic_for_context(zx_value p0, zx_value p1);
extern void gtk_icon_info_load_symbolic_for_context_async(zx_value p0, zx_value p1,
                                                          zx_value p2, zx_value p3,
                                                          zx_value p4);
extern zx_value gtk_icon_info_load_symbolic_for_context_finish(zx_value p0,
                                                               zx_value p1);
extern zx_value gtk_icon_info_load_symbolic_for_style(zx_value p0, zx_value p1,
                                                      double p2);
extern zx_value gtk_icon_info_new_for_pixbuf(zx_value p0, zx_value p1);
extern void gtk_icon_info_set_raw_coordinates(zx_value p0, double p1);
extern void gtk_icon_set_add_source(zx_value p0, zx_value p1);
extern zx_value gtk_icon_set_copy(zx_value p0);
extern zx_value gtk_icon_set_get_sizes(zx_value p0);
extern zx_value gtk_icon_set_new(void);
extern zx_value gtk_icon_set_new_from_pixbuf(zx_value p0);
extern zx_value gtk_icon_set_ref(zx_value p0);
extern zx_value gtk_icon_set_render_icon(zx_value p0, zx_value p1, double p2, double p3,
                                         double p4, zx_value p5, zx_value p6);
extern zx_value gtk_icon_set_render_icon_pixbuf(zx_value p0, zx_value p1, double p2);
extern zx_value gtk_icon_set_render_icon_surface(zx_value p0, zx_value p1, double p2,
                                                 double p3, zx_value p4);
extern void gtk_icon_set_unref(zx_value p0);
extern double gtk_icon_size_from_name(zx_value p0);
extern zx_value gtk_icon_size_get_name(double p0);
extern zx_value gtk_icon_size_lookup(double p0);
extern zx_value gtk_icon_size_lookup_for_settings(zx_value p0, double p1);
extern double gtk_icon_size_register(zx_value p0, double p1, double p2);
extern void gtk_icon_size_register_alias(zx_value p0, double p1);
extern zx_value gtk_icon_source_copy(zx_value p0);
extern void gtk_icon_source_free(zx_value p0);
extern double gtk_icon_source_get_direction(zx_value p0);
extern double gtk_icon_source_get_direction_wildcarded(zx_value p0);
extern zx_value gtk_icon_source_get_filename(zx_value p0);
extern zx_value gtk_icon_source_get_icon_name(zx_value p0);
extern zx_value gtk_icon_source_get_pixbuf(zx_value p0);
extern double gtk_icon_source_get_size(zx_value p0);
extern double gtk_icon_source_get_size_wildcarded(zx_value p0);
extern double gtk_icon_source_get_state(zx_value p0);
extern double gtk_icon_source_get_state_wildcarded(zx_value p0);
extern zx_value gtk_icon_source_new(void);
extern void gtk_icon_source_set_direction(zx_value p0, double p1);
extern void gtk_icon_source_set_direction_wildcarded(zx_value p0, double p1);
extern void gtk_icon_source_set_filename(zx_value p0, zx_value p1);
extern void gtk_icon_source_set_icon_name(zx_value p0, zx_value p1);
extern void gtk_icon_source_set_pixbuf(zx_value p0, zx_value p1);
extern void gtk_icon_source_set_size(zx_value p0, double p1);
extern void gtk_icon_source_set_size_wildcarded(zx_value p0, double p1);
extern void gtk_icon_source_set_state(zx_value p0, double p1);
extern void gtk_icon_source_set_state_wildcarded(zx_value p0, double p1);
extern void gtk_icon_theme_add_builtin_icon(zx_value p0, double p1, zx_value p2);
extern void gtk_icon_theme_add_resource_path(zx_value p0, zx_value p1);
extern void gtk_icon_theme_append_search_path(zx_value p0, zx_value p1);
extern zx_value gtk_icon_theme_choose_icon(zx_value p0, zx_value p1, double p2,
                                           double p3);
extern zx_value gtk_icon_theme_choose_icon_for_scale(zx_value p0, zx_value p1,
                                                     double p2, double p3, double p4);
extern zx_value gtk_icon_theme_error_quark(void);
extern zx_value gtk_icon_theme_get_default(void);
extern zx_value gtk_icon_theme_get_example_icon_name(zx_value p0);
extern zx_value gtk_icon_theme_get_for_screen(zx_value p0);
extern zx_value gtk_icon_theme_get_icon_sizes(zx_value p0, zx_value p1);
extern zx_value gtk_icon_theme_get_search_path(zx_value p0);
extern double gtk_icon_theme_has_icon(zx_value p0, zx_value p1);
extern zx_value gtk_icon_theme_list_contexts(zx_value p0);
extern zx_value gtk_icon_theme_list_icons(zx_value p0, zx_value p1);
extern zx_value gtk_icon_theme_load_icon(zx_value p0, zx_value p1, double p2,
                                         double p3);
extern zx_value gtk_icon_theme_load_icon_for_scale(zx_value p0, zx_value p1, double p2,
                                                   double p3, double p4);
extern zx_value gtk_icon_theme_load_surface(zx_value p0, zx_value p1, double p2,
                                            double p3, zx_value p4, double p5);
extern zx_value gtk_icon_theme_lookup_by_gicon(zx_value p0, zx_value p1, double p2,
                                               double p3);
extern zx_value gtk_icon_theme_lookup_by_gicon_for_scale(zx_value p0, zx_value p1,
                                                         double p2, double p3,
                                                         double p4);
extern zx_value gtk_icon_theme_lookup_icon(zx_value p0, zx_value p1, double p2,
                                           double p3);
extern zx_value gtk_icon_theme_lookup_icon_for_scale(zx_value p0, zx_value p1,
                                                     double p2, double p3, double p4);
extern zx_value gtk_icon_theme_new(void);
extern void gtk_icon_theme_prepend_search_path(zx_value p0, zx_value p1);
extern double gtk_icon_theme_rescan_if_needed(zx_value p0);
extern void gtk_icon_theme_set_custom_theme(zx_value p0, zx_value p1);
extern void gtk_icon_theme_set_screen(zx_value p0, zx_value p1);
extern void gtk_icon_theme_set_search_path(zx_value p0, zx_value p1, double p2);
extern void gtk_icon_view_enable_model_drag_dest(zx_value p0, zx_value p1, double p2,
                                                 double p3);
extern void gtk_icon_view_enable_model_drag_source(zx_value p0, double p1, zx_value p2,
                                                   double p3, double p4);
extern zx_value gtk_icon_view_get_dest_item_at_pos(zx_value p0, double p1, double p2);
extern zx_value gtk_icon_view_get_drag_dest_item(zx_value p0);
extern double gtk_icon_view_get_item_orientation(zx_value p0);
extern double gtk_icon_view_get_markup_column(zx_value p0);
extern zx_value gtk_icon_view_get_reorderable(zx_value p0);
extern double gtk_icon_view_get_tooltip_column(zx_value p0);
extern zx_value gtk_icon_view_get_tooltip_context(zx_value p0, double p1, double p2,
                                                  zx_value p3);
extern zx_value gtk_icon_view_new_with_area(zx_value p0);
extern void gtk_icon_view_set_drag_dest_item(zx_value p0, zx_value p1, double p2);
extern void gtk_icon_view_set_item_orientation(zx_value p0, double p1);
extern void gtk_icon_view_set_markup_column(zx_value p0, double p1);
extern void gtk_icon_view_set_reorderable(zx_value p0, zx_value p1);
extern void gtk_icon_view_set_tooltip_cell(zx_value p0, zx_value p1, zx_value p2,
                                           zx_value p3);
extern void gtk_icon_view_set_tooltip_column(zx_value p0, double p1);
extern void gtk_icon_view_set_tooltip_item(zx_value p0, zx_value p1, zx_value p2);
extern void gtk_icon_view_unset_model_drag_dest(zx_value p0);
extern void gtk_icon_view_unset_model_drag_source(zx_value p0);
extern zx_value gtk_im_context_delete_surrounding(zx_value p0, double p1, double p2);
extern zx_value gtk_im_context_filter_keypress(zx_value p0, zx_value p1);
extern void gtk_im_context_focus_in(zx_value p0);
extern void gtk_im_context_focus_out(zx_value p0);
extern zx_value gtk_im_context_get_preedit_string(zx_value p0);
extern zx_value gtk_im_context_get_surrounding(zx_value p0);
extern void gtk_im_context_reset(zx_value p0);
extern void gtk_im_context_set_client_window(zx_value p0, zx_value p1);
extern void gtk_im_context_set_cursor_location(zx_value p0, zx_value p1);
extern void gtk_im_context_set_surrounding(zx_value p0, zx_value p1, double p2,
                                           double p3);
extern void gtk_im_context_set_use_preedit(zx_value p0, zx_value p1);
extern void gtk_im_context_simple_add_compose_file(zx_value p0, zx_value p1);
extern void gtk_im_context_simple_add_table(zx_value p0, zx_value p1, double p2,
                                            double p3);
extern zx_value gtk_im_context_simple_new(void);
extern void gtk_im_multicontext_append_menuitems(zx_value p0, zx_value p1);
extern zx_value gtk_im_multicontext_get_context_id(zx_value p0);
extern zx_value gtk_im_multicontext_new(void);
extern void gtk_im_multicontext_set_context_id(zx_value p0, zx_value p1);
extern void gtk_image_clear(zx_value p0);
extern zx_value gtk_image_get_animation(zx_value p0);
extern zx_value gtk_image_get_gicon(zx_value p0);
extern zx_value gtk_image_get_icon_name(zx_value p0);
extern zx_value gtk_image_get_icon_set(zx_value p0);
extern zx_value gtk_image_get_pixbuf(zx_value p0);
extern double gtk_image_get_pixel_size(zx_value p0);
extern zx_value gtk_image_get_stock(zx_value p0);
extern double gtk_image_get_storage_type(zx_value p0);
extern zx_value gtk_image_menu_item_get_always_show_image(zx_value p0);
extern zx_value gtk_image_menu_item_get_image(zx_value p0);
extern zx_value gtk_image_menu_item_get_use_stock(zx_value p0);
extern zx_value gtk_image_menu_item_new(void);
extern zx_value gtk_image_menu_item_new_from_stock(zx_value p0, zx_value p1);
extern zx_value gtk_image_menu_item_new_with_label(zx_value p0);
extern zx_value gtk_image_menu_item_new_with_mnemonic(zx_value p0);
extern void gtk_image_menu_item_set_accel_group(zx_value p0, zx_value p1);
extern void gtk_image_menu_item_set_always_show_image(zx_value p0, zx_value p1);
extern void gtk_image_menu_item_set_image(zx_value p0, zx_value p1);
extern void gtk_image_menu_item_set_use_stock(zx_value p0, zx_value p1);
extern zx_value gtk_image_new(void);
extern zx_value gtk_image_new_from_animation(zx_value p0);
extern zx_value gtk_image_new_from_gicon(zx_value p0, zx_value p1);
extern zx_value gtk_image_new_from_icon_name(zx_value p0, zx_value p1);
extern zx_value gtk_image_new_from_icon_set(zx_value p0, zx_value p1);
extern zx_value gtk_image_new_from_pixbuf(zx_value p0);
extern zx_value gtk_image_new_from_stock(zx_value p0, zx_value p1);
extern zx_value gtk_image_new_from_surface(zx_value p0);
extern void gtk_image_set_from_animation(zx_value p0, zx_value p1);
extern void gtk_image_set_from_gicon(zx_value p0, zx_value p1, double p2);
extern void gtk_image_set_from_icon_name(zx_value p0, zx_value p1, double p2);
extern void gtk_image_set_from_icon_set(zx_value p0, zx_value p1, double p2);
extern void gtk_image_set_from_pixbuf(zx_value p0, zx_value p1);
extern void gtk_image_set_from_stock(zx_value p0, zx_value p1, double p2);
extern void gtk_image_set_from_surface(zx_value p0, zx_value p1);
extern void gtk_image_set_pixel_size(zx_value p0, double p1);
extern void gtk_info_bar_add_action_widget(zx_value p0, zx_value p1, double p2);
extern zx_value gtk_info_bar_add_button(zx_value p0, zx_value p1, double p2);
extern void gtk_info_bar_add_buttons(zx_value p0, zx_value p1);
extern zx_value gtk_info_bar_get_action_area(zx_value p0);
extern zx_value gtk_info_bar_get_content_area(zx_value p0);
extern double gtk_info_bar_get_message_type(zx_value p0);
extern zx_value gtk_info_bar_get_revealed(zx_value p0);
extern zx_value gtk_info_bar_get_show_close_button(zx_value p0);
extern zx_value gtk_info_bar_new(void);
extern zx_value gtk_info_bar_new_with_buttons(zx_value p0);
extern void gtk_info_bar_response(zx_value p0, double p1);
extern void gtk_info_bar_set_default_response(zx_value p0, double p1);
extern void gtk_info_bar_set_message_type(zx_value p0, double p1);
extern void gtk_info_bar_set_response_sensitive(zx_value p0, double p1, zx_value p2);
extern void gtk_info_bar_set_revealed(zx_value p0, zx_value p1);
extern void gtk_info_bar_set_show_close_button(zx_value p0, zx_value p1);
extern double gtk_label_get_angle(zx_value p0);
extern zx_value gtk_label_get_attributes(zx_value p0);
extern zx_value gtk_label_get_current_uri(zx_value p0);
extern double gtk_label_get_ellipsize(zx_value p0);
extern double gtk_label_get_justify(zx_value p0);
extern zx_value gtk_label_get_label(zx_value p0);
extern zx_value gtk_label_get_line_wrap(zx_value p0);
extern double gtk_label_get_line_wrap_mode(zx_value p0);
extern double gtk_label_get_lines(zx_value p0);
extern double gtk_label_get_max_width_chars(zx_value p0);
extern double gtk_label_get_mnemonic_keyval(zx_value p0);
extern zx_value gtk_label_get_selectable(zx_value p0);
extern zx_value gtk_label_get_selection_bounds(zx_value p0);
extern zx_value gtk_label_get_single_line_mode(zx_value p0);
extern zx_value gtk_label_get_track_visited_links(zx_value p0);
extern zx_value gtk_label_get_use_markup(zx_value p0);
extern zx_value gtk_label_get_use_underline(zx_value p0);
extern double gtk_label_get_width_chars(zx_value p0);
extern double gtk_label_get_xalign(zx_value p0);
extern double gtk_label_get_yalign(zx_value p0);
extern zx_value gtk_label_new_with_mnemonic(zx_value p0);
extern void gtk_label_select_region(zx_value p0, double p1, double p2);
extern void gtk_label_set_angle(zx_value p0, double p1);
extern void gtk_label_set_attributes(zx_value p0, zx_value p1);
extern void gtk_label_set_ellipsize(zx_value p0, double p1);
extern void gtk_label_set_justify(zx_value p0, double p1);
extern void gtk_label_set_label(zx_value p0, zx_value p1);
extern void gtk_label_set_line_wrap(zx_value p0, zx_value p1);
extern void gtk_label_set_line_wrap_mode(zx_value p0, double p1);
extern void gtk_label_set_lines(zx_value p0, double p1);
extern void gtk_label_set_markup(zx_value p0, zx_value p1);
extern void gtk_label_set_markup_with_mnemonic(zx_value p0, zx_value p1);
extern void gtk_label_set_max_width_chars(zx_value p0, double p1);
extern void gtk_label_set_pattern(zx_value p0, zx_value p1);
extern void gtk_label_set_selectable(zx_value p0, zx_value p1);
extern void gtk_label_set_single_line_mode(zx_value p0, zx_value p1);
extern void gtk_label_set_text_with_mnemonic(zx_value p0, zx_value p1);
extern void gtk_label_set_track_visited_links(zx_value p0, zx_value p1);
extern void gtk_label_set_use_markup(zx_value p0, zx_value p1);
extern void gtk_label_set_use_underline(zx_value p0, zx_value p1);
extern void gtk_label_set_width_chars(zx_value p0, double p1);
extern void gtk_label_set_xalign(zx_value p0, double p1);
extern void gtk_label_set_yalign(zx_value p0, double p1);
extern zx_value gtk_layout_get_bin_window(zx_value p0);
extern zx_value gtk_layout_get_hadjustment(zx_value p0);
extern zx_value gtk_layout_get_size(zx_value p0);
extern zx_value gtk_layout_get_vadjustment(zx_value p0);
extern void gtk_layout_move(zx_value p0, zx_value p1, double p2, double p3);
extern zx_value gtk_layout_new(zx_value p0, zx_value p1);
extern void gtk_layout_put(zx_value p0, zx_value p1, double p2, double p3);
extern void gtk_layout_set_hadjustment(zx_value p0, zx_value p1);
extern void gtk_layout_set_size(zx_value p0, double p1, double p2);
extern void gtk_layout_set_vadjustment(zx_value p0, zx_value p1);
extern void gtk_level_bar_add_offset_value(zx_value p0, zx_value p1, double p2);
extern zx_value gtk_level_bar_get_inverted(zx_value p0);
extern double gtk_level_bar_get_max_value(zx_value p0);
extern double gtk_level_bar_get_min_value(zx_value p0);
extern double gtk_level_bar_get_mode(zx_value p0);
extern zx_value gtk_level_bar_get_offset_value(zx_value p0, zx_value p1);
extern double gtk_level_bar_get_value(zx_value p0);
extern zx_value gtk_level_bar_new(void);
extern zx_value gtk_level_bar_new_for_interval(zx_value p0, zx_value p1);
extern void gtk_level_bar_remove_offset_value(zx_value p0, zx_value p1);
extern void gtk_level_bar_set_inverted(zx_value p0, zx_value p1);
extern void gtk_level_bar_set_max_value(zx_value p0, double p1);
extern void gtk_level_bar_set_min_value(zx_value p0, double p1);
extern void gtk_level_bar_set_mode(zx_value p0, double p1);
extern void gtk_level_bar_set_value(zx_value p0, double p1);
extern zx_value gtk_link_button_get_uri(zx_value p0);
extern zx_value gtk_link_button_get_visited(zx_value p0);
extern zx_value gtk_link_button_new(zx_value p0);
extern zx_value gtk_link_button_new_with_label(zx_value p0, zx_value p1);
extern void gtk_link_button_set_uri(zx_value p0, zx_value p1);
extern void gtk_link_button_set_visited(zx_value p0, zx_value p1);
extern void gtk_list_box_bind_model(zx_value p0, zx_value p1, zx_value p2, zx_value p3,
                                    zx_value p4);
extern void gtk_list_box_drag_highlight_row(zx_value p0, zx_value p1);
extern void gtk_list_box_drag_unhighlight_row(zx_value p0);
extern zx_value gtk_list_box_get_activate_on_single_click(zx_value p0);
extern zx_value gtk_list_box_get_adjustment(zx_value p0);
extern zx_value gtk_list_box_get_row_at_index(zx_value p0, double p1);
extern zx_value gtk_list_box_get_row_at_y(zx_value p0, double p1);
extern zx_value gtk_list_box_get_selected_row(zx_value p0);
extern zx_value gtk_list_box_get_selected_rows(zx_value p0);
extern double gtk_list_box_get_selection_mode(zx_value p0);
extern void gtk_list_box_insert(zx_value p0, zx_value p1, double p2);
extern void gtk_list_box_invalidate_filter(zx_value p0);
extern void gtk_list_box_invalidate_headers(zx_value p0);
extern void gtk_list_box_invalidate_sort(zx_value p0);
extern zx_value gtk_list_box_new(void);
extern void gtk_list_box_prepend(zx_value p0, zx_value p1);
extern void gtk_list_box_row_changed(zx_value p0);
extern zx_value gtk_list_box_row_get_activatable(zx_value p0);
extern zx_value gtk_list_box_row_get_header(zx_value p0);
extern double gtk_list_box_row_get_index(zx_value p0);
extern zx_value gtk_list_box_row_get_selectable(zx_value p0);
extern zx_value gtk_list_box_row_is_selected(zx_value p0);
extern zx_value gtk_list_box_row_new(void);
extern void gtk_list_box_row_set_activatable(zx_value p0, zx_value p1);
extern void gtk_list_box_row_set_header(zx_value p0, zx_value p1);
extern void gtk_list_box_row_set_selectable(zx_value p0, zx_value p1);
extern void gtk_list_box_select_all(zx_value p0);
extern void gtk_list_box_select_row(zx_value p0, zx_value p1);
extern void gtk_list_box_selected_foreach(zx_value p0, zx_value p1, zx_value p2);
extern void gtk_list_box_set_activate_on_single_click(zx_value p0, zx_value p1);
extern void gtk_list_box_set_adjustment(zx_value p0, zx_value p1);
extern void gtk_list_box_set_filter_func(zx_value p0, zx_value p1, zx_value p2,
                                         zx_value p3);
extern void gtk_list_box_set_header_func(zx_value p0, zx_value p1, zx_value p2,
                                         zx_value p3);
extern void gtk_list_box_set_placeholder(zx_value p0, zx_value p1);
extern void gtk_list_box_set_selection_mode(zx_value p0, double p1);
extern void gtk_list_box_set_sort_func(zx_value p0, zx_value p1, zx_value p2,
                                       zx_value p3);
extern void gtk_list_box_unselect_all(zx_value p0);
extern void gtk_list_box_unselect_row(zx_value p0, zx_value p1);
extern zx_value gtk_list_store_insert_with_values(zx_value p0, double p1, zx_value p2);
extern zx_value gtk_list_store_new(double p0, zx_value p1);
extern void gtk_list_store_set(zx_value p0, zx_value p1, zx_value p2);
extern void gtk_list_store_set_valist(zx_value p0, zx_value p1, zx_value p2);
extern zx_value gtk_lock_button_get_permission(zx_value p0);
extern zx_value gtk_lock_button_new(zx_value p0);
extern void gtk_lock_button_set_permission(zx_value p0, zx_value p1);
extern void gtk_main_do_event(zx_value p0);
extern void gtk_menu_attach(zx_value p0, zx_value p1, double p2, double p3, double p4,
                            double p5);
extern void gtk_menu_attach_to_widget(zx_value p0, zx_value p1, zx_value p2);
extern double gtk_menu_bar_get_child_pack_direction(zx_value p0);
extern double gtk_menu_bar_get_pack_direction(zx_value p0);
extern zx_value gtk_menu_bar_new(void);
extern zx_value gtk_menu_bar_new_from_model(zx_value p0);
extern void gtk_menu_bar_set_child_pack_direction(zx_value p0, double p1);
extern void gtk_menu_bar_set_pack_direction(zx_value p0, double p1);
extern zx_value gtk_menu_button_get_align_widget(zx_value p0);
extern double gtk_menu_button_get_direction(zx_value p0);
extern zx_value gtk_menu_button_get_menu_model(zx_value p0);
extern zx_value gtk_menu_button_get_popover(zx_value p0);
extern zx_value gtk_menu_button_get_popup(zx_value p0);
extern zx_value gtk_menu_button_get_use_popover(zx_value p0);
extern zx_value gtk_menu_button_new(void);
extern void gtk_menu_button_set_align_widget(zx_value p0, zx_value p1);
extern void gtk_menu_button_set_direction(zx_value p0, double p1);
extern void gtk_menu_button_set_menu_model(zx_value p0, zx_value p1);
extern void gtk_menu_button_set_popover(zx_value p0, zx_value p1);
extern void gtk_menu_button_set_popup(zx_value p0, zx_value p1);
extern void gtk_menu_button_set_use_popover(zx_value p0, zx_value p1);
extern void gtk_menu_detach(zx_value p0);
extern zx_value gtk_menu_get_accel_group(zx_value p0);
extern zx_value gtk_menu_get_accel_path(zx_value p0);
extern zx_value gtk_menu_get_active(zx_value p0);
extern zx_value gtk_menu_get_attach_widget(zx_value p0);
extern zx_value gtk_menu_get_for_attach_widget(zx_value p0);
extern double gtk_menu_get_monitor(zx_value p0);
extern zx_value gtk_menu_get_reserve_toggle_size(zx_value p0);
extern zx_value gtk_menu_get_tearoff_state(zx_value p0);
extern zx_value gtk_menu_get_title(zx_value p0);
extern void gtk_menu_item_activate(zx_value p0);
extern void gtk_menu_item_deselect(zx_value p0);
extern zx_value gtk_menu_item_get_accel_path(zx_value p0);
extern zx_value gtk_menu_item_get_label(zx_value p0);
extern zx_value gtk_menu_item_get_reserve_indicator(zx_value p0);
extern zx_value gtk_menu_item_get_right_justified(zx_value p0);
extern zx_value gtk_menu_item_get_submenu(zx_value p0);
extern zx_value gtk_menu_item_get_use_underline(zx_value p0);
extern zx_value gtk_menu_item_new(void);
extern zx_value gtk_menu_item_new_with_label(zx_value p0);
extern zx_value gtk_menu_item_new_with_mnemonic(zx_value p0);
extern void gtk_menu_item_select(zx_value p0);
extern void gtk_menu_item_set_accel_path(zx_value p0, zx_value p1);
extern void gtk_menu_item_set_label(zx_value p0, zx_value p1);
extern void gtk_menu_item_set_reserve_indicator(zx_value p0, zx_value p1);
extern void gtk_menu_item_set_right_justified(zx_value p0, zx_value p1);
extern void gtk_menu_item_set_submenu(zx_value p0, zx_value p1);
extern void gtk_menu_item_set_use_underline(zx_value p0, zx_value p1);
extern void gtk_menu_item_toggle_size_allocate(zx_value p0, double p1);
extern double gtk_menu_item_toggle_size_request(zx_value p0);
extern zx_value gtk_menu_new(void);
extern zx_value gtk_menu_new_from_model(zx_value p0);
extern void gtk_menu_popdown(zx_value p0);
extern void gtk_menu_popup(zx_value p0, zx_value p1, zx_value p2, zx_value p3,
                           zx_value p4, double p5, double p6);
extern void gtk_menu_popup_at_pointer(zx_value p0, zx_value p1);
extern void gtk_menu_popup_at_rect(zx_value p0, zx_value p1, zx_value p2, double p3,
                                   double p4, zx_value p5);
extern void gtk_menu_popup_at_widget(zx_value p0, zx_value p1, double p2, double p3,
                                     zx_value p4);
extern void gtk_menu_popup_for_device(zx_value p0, zx_value p1, zx_value p2,
                                      zx_value p3, zx_value p4, zx_value p5,
                                      zx_value p6, double p7, double p8);
extern void gtk_menu_reorder_child(zx_value p0, zx_value p1, double p2);
extern void gtk_menu_reposition(zx_value p0);
extern void gtk_menu_set_accel_group(zx_value p0, zx_value p1);
extern void gtk_menu_set_accel_path(zx_value p0, zx_value p1);
extern void gtk_menu_set_active(zx_value p0, double p1);
extern void gtk_menu_set_monitor(zx_value p0, double p1);
extern void gtk_menu_set_reserve_toggle_size(zx_value p0, zx_value p1);
extern void gtk_menu_set_screen(zx_value p0, zx_value p1);
extern void gtk_menu_set_tearoff_state(zx_value p0, zx_value p1);
extern void gtk_menu_set_title(zx_value p0, zx_value p1);
extern void gtk_menu_shell_activate_item(zx_value p0, zx_value p1, zx_value p2);
extern void gtk_menu_shell_append(zx_value p0, zx_value p1);
extern void gtk_menu_shell_bind_model(zx_value p0, zx_value p1, zx_value p2,
                                      zx_value p3);
extern void gtk_menu_shell_cancel(zx_value p0);
extern void gtk_menu_shell_deactivate(zx_value p0);
extern void gtk_menu_shell_deselect(zx_value p0);
extern zx_value gtk_menu_shell_get_parent_shell(zx_value p0);
extern zx_value gtk_menu_shell_get_selected_item(zx_value p0);
extern zx_value gtk_menu_shell_get_take_focus(zx_value p0);
extern void gtk_menu_shell_insert(zx_value p0, zx_value p1, double p2);
extern void gtk_menu_shell_prepend(zx_value p0, zx_value p1);
extern void gtk_menu_shell_select_first(zx_value p0, zx_value p1);
extern void gtk_menu_shell_select_item(zx_value p0, zx_value p1);
extern void gtk_menu_shell_set_take_focus(zx_value p0, zx_value p1);
extern zx_value gtk_menu_tool_button_get_menu(zx_value p0);
extern zx_value gtk_menu_tool_button_new(zx_value p0, zx_value p1);
extern zx_value gtk_menu_tool_button_new_from_stock(zx_value p0);
extern void gtk_menu_tool_button_set_arrow_tooltip_markup(zx_value p0, zx_value p1);
extern void gtk_menu_tool_button_set_arrow_tooltip_text(zx_value p0, zx_value p1);
extern void gtk_menu_tool_button_set_menu(zx_value p0, zx_value p1);
extern void gtk_message_dialog_format_secondary_markup(zx_value p0, zx_value p1);
extern void gtk_message_dialog_format_secondary_text(zx_value p0, zx_value p1);
extern zx_value gtk_message_dialog_get_image(zx_value p0);
extern zx_value gtk_message_dialog_get_message_area(zx_value p0);
extern zx_value gtk_message_dialog_new(zx_value p0, double p1, double p2, double p3,
                                       zx_value p4);
extern zx_value gtk_message_dialog_new_with_markup(zx_value p0, double p1, double p2,
                                                   double p3, zx_value p4);
extern void gtk_message_dialog_set_image(zx_value p0, zx_value p1);
extern void gtk_message_dialog_set_markup(zx_value p0, zx_value p1);
extern zx_value gtk_misc_get_alignment(zx_value p0);
extern zx_value gtk_misc_get_padding(zx_value p0);
extern void gtk_misc_set_alignment(zx_value p0, double p1, double p2);
extern void gtk_misc_set_padding(zx_value p0, double p1, double p2);
extern zx_value gtk_mount_operation_get_parent(zx_value p0);
extern zx_value gtk_mount_operation_new(zx_value p0);
extern void gtk_mount_operation_set_parent(zx_value p0, zx_value p1);
extern void gtk_native_dialog_destroy(zx_value p0);
extern zx_value gtk_native_dialog_get_modal(zx_value p0);
extern zx_value gtk_native_dialog_get_title(zx_value p0);
extern zx_value gtk_native_dialog_get_transient_for(zx_value p0);
extern zx_value gtk_native_dialog_get_visible(zx_value p0);
extern void gtk_native_dialog_hide(zx_value p0);
extern void gtk_native_dialog_set_modal(zx_value p0, zx_value p1);
extern void gtk_native_dialog_set_title(zx_value p0, zx_value p1);
extern void gtk_native_dialog_set_transient_for(zx_value p0, zx_value p1);
extern void gtk_native_dialog_show(zx_value p0);
extern double gtk_notebook_append_page(zx_value p0, zx_value p1, zx_value p2);
extern double gtk_notebook_append_page_menu(zx_value p0, zx_value p1, zx_value p2,
                                            zx_value p3);
extern void gtk_notebook_detach_tab(zx_value p0, zx_value p1);
extern zx_value gtk_notebook_get_action_widget(zx_value p0, double p1);
extern double gtk_notebook_get_current_page(zx_value p0);
extern zx_value gtk_notebook_get_group_name(zx_value p0);
extern zx_value gtk_notebook_get_menu_label(zx_value p0, zx_value p1);
extern zx_value gtk_notebook_get_menu_label_text(zx_value p0, zx_value p1);
extern double gtk_notebook_get_n_pages(zx_value p0);
extern zx_value gtk_notebook_get_nth_page(zx_value p0, double p1);
extern zx_value gtk_notebook_get_scrollable(zx_value p0);
extern zx_value gtk_notebook_get_show_border(zx_value p0);
extern zx_value gtk_notebook_get_show_tabs(zx_value p0);
extern zx_value gtk_notebook_get_tab_detachable(zx_value p0, zx_value p1);
extern zx_value gtk_notebook_get_tab_label(zx_value p0, zx_value p1);
extern zx_value gtk_notebook_get_tab_label_text(zx_value p0, zx_value p1);
extern double gtk_notebook_get_tab_pos(zx_value p0);
extern zx_value gtk_notebook_get_tab_reorderable(zx_value p0, zx_value p1);
extern double gtk_notebook_insert_page(zx_value p0, zx_value p1, zx_value p2,
                                       double p3);
extern double gtk_notebook_insert_page_menu(zx_value p0, zx_value p1, zx_value p2,
                                            zx_value p3, double p4);
extern zx_value gtk_notebook_new(void);
extern void gtk_notebook_next_page(zx_value p0);
extern void gtk_notebook_page_accessible_invalidate(zx_value p0);
extern zx_value gtk_notebook_page_accessible_new(zx_value p0, zx_value p1);
extern double gtk_notebook_page_num(zx_value p0, zx_value p1);
extern void gtk_notebook_popup_disable(zx_value p0);
extern void gtk_notebook_popup_enable(zx_value p0);
extern double gtk_notebook_prepend_page(zx_value p0, zx_value p1, zx_value p2);
extern double gtk_notebook_prepend_page_menu(zx_value p0, zx_value p1, zx_value p2,
                                             zx_value p3);
extern void gtk_notebook_prev_page(zx_value p0);
extern void gtk_notebook_remove_page(zx_value p0, double p1);
extern void gtk_notebook_reorder_child(zx_value p0, zx_value p1, double p2);
extern void gtk_notebook_set_action_widget(zx_value p0, zx_value p1, double p2);
extern void gtk_notebook_set_current_page(zx_value p0, double p1);
extern void gtk_notebook_set_group_name(zx_value p0, zx_value p1);
extern void gtk_notebook_set_menu_label(zx_value p0, zx_value p1, zx_value p2);
extern void gtk_notebook_set_menu_label_text(zx_value p0, zx_value p1, zx_value p2);
extern void gtk_notebook_set_scrollable(zx_value p0, zx_value p1);
extern void gtk_notebook_set_show_border(zx_value p0, zx_value p1);
extern void gtk_notebook_set_show_tabs(zx_value p0, zx_value p1);
extern void gtk_notebook_set_tab_detachable(zx_value p0, zx_value p1, zx_value p2);
extern void gtk_notebook_set_tab_label(zx_value p0, zx_value p1, zx_value p2);
extern void gtk_notebook_set_tab_label_text(zx_value p0, zx_value p1, zx_value p2);
extern void gtk_notebook_set_tab_pos(zx_value p0, double p1);
extern void gtk_notebook_set_tab_reorderable(zx_value p0, zx_value p1, zx_value p2);
extern zx_value gtk_numerable_icon_get_background_gicon(zx_value p0);
extern zx_value gtk_numerable_icon_get_background_icon_name(zx_value p0);
extern double gtk_numerable_icon_get_count(zx_value p0);
extern zx_value gtk_numerable_icon_get_label(zx_value p0);
extern zx_value gtk_numerable_icon_get_style_context(zx_value p0);
extern zx_value gtk_numerable_icon_new(zx_value p0);
extern zx_value gtk_numerable_icon_new_with_style_context(zx_value p0, zx_value p1);
extern void gtk_numerable_icon_set_background_gicon(zx_value p0, zx_value p1);
extern void gtk_numerable_icon_set_background_icon_name(zx_value p0, zx_value p1);
extern void gtk_numerable_icon_set_count(zx_value p0, double p1);
extern void gtk_numerable_icon_set_label(zx_value p0, zx_value p1);
extern void gtk_numerable_icon_set_style_context(zx_value p0, zx_value p1);
extern zx_value gtk_offscreen_window_new(void);
extern void gtk_overlay_add_overlay(zx_value p0, zx_value p1);
extern zx_value gtk_overlay_get_overlay_pass_through(zx_value p0, zx_value p1);
extern zx_value gtk_overlay_new(void);
extern void gtk_overlay_reorder_overlay(zx_value p0, zx_value p1, double p2);
extern void gtk_overlay_set_overlay_pass_through(zx_value p0, zx_value p1, zx_value p2);
extern zx_value gtk_pad_controller_new(zx_value p0, zx_value p1, zx_value p2);
extern void gtk_pad_controller_set_action(zx_value p0, double p1, double p2, double p3,
                                          zx_value p4, zx_value p5);
extern void gtk_pad_controller_set_action_entries(zx_value p0, zx_value p1);
extern zx_value gtk_page_setup_copy(zx_value p0);
extern double gtk_page_setup_get_bottom_margin(zx_value p0, double p1);
extern double gtk_page_setup_get_left_margin(zx_value p0, double p1);
extern double gtk_page_setup_get_orientation(zx_value p0);
extern double gtk_page_setup_get_page_height(zx_value p0, double p1);
extern double gtk_page_setup_get_page_width(zx_value p0, double p1);
extern double gtk_page_setup_get_paper_height(zx_value p0, double p1);
extern zx_value gtk_page_setup_get_paper_size(zx_value p0);
extern double gtk_page_setup_get_paper_width(zx_value p0, double p1);
extern double gtk_page_setup_get_right_margin(zx_value p0, double p1);
extern double gtk_page_setup_get_top_margin(zx_value p0, double p1);
extern double gtk_page_setup_load_file(zx_value p0, zx_value p1);
extern double gtk_page_setup_load_key_file(zx_value p0, zx_value p1, zx_value p2);
extern zx_value gtk_page_setup_new(void);
extern zx_value gtk_page_setup_new_from_file(zx_value p0);
extern zx_value gtk_page_setup_new_from_gvariant(zx_value p0);
extern zx_value gtk_page_setup_new_from_key_file(zx_value p0, zx_value p1);
extern void gtk_page_setup_set_bottom_margin(zx_value p0, double p1, double p2);
extern void gtk_page_setup_set_left_margin(zx_value p0, double p1, double p2);
extern void gtk_page_setup_set_orientation(zx_value p0, double p1);
extern void gtk_page_setup_set_paper_size(zx_value p0, zx_value p1);
extern void gtk_page_setup_set_paper_size_and_default_margins(zx_value p0, zx_value p1);
extern void gtk_page_setup_set_right_margin(zx_value p0, double p1, double p2);
extern void gtk_page_setup_set_top_margin(zx_value p0, double p1, double p2);
extern double gtk_page_setup_to_file(zx_value p0, zx_value p1);
extern zx_value gtk_page_setup_to_gvariant(zx_value p0);
extern void gtk_page_setup_to_key_file(zx_value p0, zx_value p1, zx_value p2);
extern void gtk_paned_add1(zx_value p0, zx_value p1);
extern void gtk_paned_add2(zx_value p0, zx_value p1);
extern zx_value gtk_paned_get_child1(zx_value p0);
extern zx_value gtk_paned_get_child2(zx_value p0);
extern double gtk_paned_get_position(zx_value p0);
extern zx_value gtk_paned_get_wide_handle(zx_value p0);
extern zx_value gtk_paned_new(zx_value p0);
extern void gtk_paned_pack1(zx_value p0, zx_value p1, zx_value p2, zx_value p3);
extern void gtk_paned_pack2(zx_value p0, zx_value p1, zx_value p2, zx_value p3);
extern void gtk_paned_set_position(zx_value p0, double p1);
extern void gtk_paned_set_wide_handle(zx_value p0, zx_value p1);
extern zx_value gtk_paper_size_copy(zx_value p0);
extern void gtk_paper_size_free(zx_value p0);
extern zx_value gtk_paper_size_get_default(void);
extern double gtk_paper_size_get_default_bottom_margin(zx_value p0, double p1);
extern double gtk_paper_size_get_default_left_margin(zx_value p0, double p1);
extern double gtk_paper_size_get_default_right_margin(zx_value p0, double p1);
extern double gtk_paper_size_get_default_top_margin(zx_value p0, double p1);
extern zx_value gtk_paper_size_get_display_name(zx_value p0);
extern double gtk_paper_size_get_height(zx_value p0, double p1);
extern zx_value gtk_paper_size_get_name(zx_value p0);
extern zx_value gtk_paper_size_get_paper_sizes(double p0);
extern zx_value gtk_paper_size_get_ppd_name(zx_value p0);
extern double gtk_paper_size_get_width(zx_value p0, double p1);
extern double gtk_paper_size_is_custom(zx_value p0);
extern double gtk_paper_size_is_equal(zx_value p0, zx_value p1);
extern double gtk_paper_size_is_ipp(zx_value p0);
extern zx_value gtk_paper_size_new(zx_value p0);
extern zx_value gtk_paper_size_new_custom(zx_value p0, zx_value p1, double p2,
                                          double p3, double p4);
extern zx_value gtk_paper_size_new_from_gvariant(zx_value p0);
extern zx_value gtk_paper_size_new_from_ipp(zx_value p0, double p1, double p2);
extern zx_value gtk_paper_size_new_from_key_file(zx_value p0, zx_value p1);
extern zx_value gtk_paper_size_new_from_ppd(zx_value p0, zx_value p1, double p2,
                                            double p3);
extern void gtk_paper_size_set_size(zx_value p0, double p1, double p2, double p3);
extern zx_value gtk_paper_size_to_gvariant(zx_value p0);
extern void gtk_paper_size_to_key_file(zx_value p0, zx_value p1, zx_value p2);
extern zx_value gtk_places_sidebar_get_local_only(zx_value p0);
extern zx_value gtk_places_sidebar_get_location(zx_value p0);
extern double gtk_places_sidebar_get_open_flags(zx_value p0);
extern zx_value gtk_places_sidebar_get_show_connect_to_server(zx_value p0);
extern zx_value gtk_places_sidebar_get_show_desktop(zx_value p0);
extern zx_value gtk_places_sidebar_get_show_enter_location(zx_value p0);
extern zx_value gtk_places_sidebar_get_show_other_locations(zx_value p0);
extern zx_value gtk_places_sidebar_get_show_recent(zx_value p0);
extern zx_value gtk_places_sidebar_get_show_starred_location(zx_value p0);
extern zx_value gtk_places_sidebar_get_show_trash(zx_value p0);
extern zx_value gtk_places_sidebar_new(void);
extern void gtk_places_sidebar_set_local_only(zx_value p0, zx_value p1);
extern void gtk_places_sidebar_set_location(zx_value p0, zx_value p1);
extern void gtk_places_sidebar_set_open_flags(zx_value p0, double p1);
extern void gtk_places_sidebar_set_show_connect_to_server(zx_value p0, zx_value p1);
extern void gtk_places_sidebar_set_show_desktop(zx_value p0, zx_value p1);
extern void gtk_places_sidebar_set_show_enter_location(zx_value p0, zx_value p1);
extern void gtk_places_sidebar_set_show_other_locations(zx_value p0, zx_value p1);
extern void gtk_places_sidebar_set_show_recent(zx_value p0, zx_value p1);
extern void gtk_places_sidebar_set_show_starred_location(zx_value p0, zx_value p1);
extern void gtk_places_sidebar_set_show_trash(zx_value p0, zx_value p1);
extern void gtk_popover_bind_model(zx_value p0, zx_value p1, zx_value p2);
extern double gtk_popover_get_constrain_to(zx_value p0);
extern zx_value gtk_popover_get_default_widget(zx_value p0);
extern zx_value gtk_popover_get_modal(zx_value p0);
extern zx_value gtk_popover_get_pointing_to(zx_value p0);
extern double gtk_popover_get_position(zx_value p0);
extern zx_value gtk_popover_get_relative_to(zx_value p0);
extern zx_value gtk_popover_get_transitions_enabled(zx_value p0);
extern zx_value gtk_popover_menu_new(void);
extern zx_value gtk_popover_new(zx_value p0);
extern zx_value gtk_popover_new_from_model(zx_value p0, zx_value p1);
extern void gtk_popover_popdown(zx_value p0);
extern void gtk_popover_popup(zx_value p0);
extern void gtk_popover_set_constrain_to(zx_value p0, double p1);
extern void gtk_popover_set_default_widget(zx_value p0, zx_value p1);
extern void gtk_popover_set_modal(zx_value p0, zx_value p1);
extern void gtk_popover_set_pointing_to(zx_value p0, zx_value p1);
extern void gtk_popover_set_position(zx_value p0, double p1);
extern void gtk_popover_set_relative_to(zx_value p0, zx_value p1);
extern void gtk_popover_set_transitions_enabled(zx_value p0, zx_value p1);
extern zx_value gtk_print_context_create_pango_context(zx_value p0);
extern zx_value gtk_print_context_create_pango_layout(zx_value p0);
extern zx_value gtk_print_context_get_cairo_context(zx_value p0);
extern double gtk_print_context_get_dpi_x(zx_value p0);
extern double gtk_print_context_get_dpi_y(zx_value p0);
extern double gtk_print_context_get_hard_margins(zx_value p0, zx_value p1);
extern double gtk_print_context_get_height(zx_value p0);
extern zx_value gtk_print_context_get_page_setup(zx_value p0);
extern zx_value gtk_print_context_get_pango_fontmap(zx_value p0);
extern double gtk_print_context_get_width(zx_value p0);
extern void gtk_print_context_set_cairo_context(zx_value p0, zx_value p1, double p2,
                                                double p3);
extern zx_value gtk_print_error_quark(void);
extern void gtk_print_operation_cancel(zx_value p0);
extern void gtk_print_operation_draw_page_finish(zx_value p0);
extern zx_value gtk_print_operation_get_default_page_setup(zx_value p0);
extern zx_value gtk_print_operation_get_embed_page_setup(zx_value p0);
extern zx_value gtk_print_operation_get_error(zx_value p0);
extern zx_value gtk_print_operation_get_has_selection(zx_value p0);
extern double gtk_print_operation_get_n_pages_to_print(zx_value p0);
extern zx_value gtk_print_operation_get_print_settings(zx_value p0);
extern double gtk_print_operation_get_status(zx_value p0);
extern zx_value gtk_print_operation_get_status_string(zx_value p0);
extern zx_value gtk_print_operation_get_support_selection(zx_value p0);
extern double gtk_print_operation_is_finished(zx_value p0);
extern zx_value gtk_print_operation_new(void);
extern void gtk_print_operation_preview_end_preview(zx_value p0);
extern double gtk_print_operation_preview_is_selected(zx_value p0, double p1);
extern void gtk_print_operation_preview_render_page(zx_value p0, double p1);
extern double gtk_print_operation_run(zx_value p0, double p1, zx_value p2, zx_value p3);
extern void gtk_print_operation_set_allow_async(zx_value p0, zx_value p1);
extern void gtk_print_operation_set_current_page(zx_value p0, double p1);
extern void gtk_print_operation_set_custom_tab_label(zx_value p0, zx_value p1);
extern void gtk_print_operation_set_default_page_setup(zx_value p0, zx_value p1);
extern void gtk_print_operation_set_defer_drawing(zx_value p0);
extern void gtk_print_operation_set_embed_page_setup(zx_value p0, zx_value p1);
extern void gtk_print_operation_set_export_filename(zx_value p0, zx_value p1);
extern void gtk_print_operation_set_has_selection(zx_value p0, zx_value p1);
extern void gtk_print_operation_set_job_name(zx_value p0, zx_value p1);
extern void gtk_print_operation_set_n_pages(zx_value p0, double p1);
extern void gtk_print_operation_set_print_settings(zx_value p0, zx_value p1);
extern void gtk_print_operation_set_show_progress(zx_value p0, zx_value p1);
extern void gtk_print_operation_set_support_selection(zx_value p0, zx_value p1);
extern void gtk_print_operation_set_track_print_status(zx_value p0, zx_value p1);
extern void gtk_print_operation_set_unit(zx_value p0, double p1);
extern void gtk_print_operation_set_use_full_page(zx_value p0, zx_value p1);
extern zx_value gtk_print_settings_copy(zx_value p0);
extern void gtk_print_settings_foreach(zx_value p0, zx_value p1, zx_value p2);
extern zx_value gtk_print_settings_get(zx_value p0, zx_value p1);
extern double gtk_print_settings_get_bool(zx_value p0, zx_value p1);
extern double gtk_print_settings_get_collate(zx_value p0);
extern zx_value gtk_print_settings_get_default_source(zx_value p0);
extern zx_value gtk_print_settings_get_dither(zx_value p0);
extern double gtk_print_settings_get_double(zx_value p0, zx_value p1);
extern double gtk_print_settings_get_double_with_default(zx_value p0, zx_value p1,
                                                         double p2);
extern double gtk_print_settings_get_duplex(zx_value p0);
extern zx_value gtk_print_settings_get_finishings(zx_value p0);
extern double gtk_print_settings_get_int(zx_value p0, zx_value p1);
extern double gtk_print_settings_get_int_with_default(zx_value p0, zx_value p1,
                                                      double p2);
extern double gtk_print_settings_get_length(zx_value p0, zx_value p1, double p2);
extern zx_value gtk_print_settings_get_media_type(zx_value p0);
extern double gtk_print_settings_get_n_copies(zx_value p0);
extern double gtk_print_settings_get_number_up(zx_value p0);
extern double gtk_print_settings_get_number_up_layout(zx_value p0);
extern double gtk_print_settings_get_orientation(zx_value p0);
extern zx_value gtk_print_settings_get_output_bin(zx_value p0);
extern zx_value gtk_print_settings_get_page_ranges(zx_value p0);
extern double gtk_print_settings_get_page_set(zx_value p0);
extern double gtk_print_settings_get_paper_height(zx_value p0, double p1);
extern zx_value gtk_print_settings_get_paper_size(zx_value p0);
extern double gtk_print_settings_get_paper_width(zx_value p0, double p1);
extern double gtk_print_settings_get_print_pages(zx_value p0);
extern zx_value gtk_print_settings_get_printer(zx_value p0);
extern double gtk_print_settings_get_printer_lpi(zx_value p0);
extern double gtk_print_settings_get_quality(zx_value p0);
extern double gtk_print_settings_get_resolution(zx_value p0);
extern double gtk_print_settings_get_resolution_x(zx_value p0);
extern double gtk_print_settings_get_resolution_y(zx_value p0);
extern double gtk_print_settings_get_reverse(zx_value p0);
extern double gtk_print_settings_get_scale(zx_value p0);
extern double gtk_print_settings_get_use_color(zx_value p0);
extern double gtk_print_settings_has_key(zx_value p0, zx_value p1);
extern double gtk_print_settings_load_file(zx_value p0, zx_value p1);
extern double gtk_print_settings_load_key_file(zx_value p0, zx_value p1, zx_value p2);
extern zx_value gtk_print_settings_new(void);
extern zx_value gtk_print_settings_new_from_file(zx_value p0);
extern zx_value gtk_print_settings_new_from_gvariant(zx_value p0);
extern zx_value gtk_print_settings_new_from_key_file(zx_value p0, zx_value p1);
extern void gtk_print_settings_set(zx_value p0, zx_value p1, zx_value p2);
extern void gtk_print_settings_set_bool(zx_value p0, zx_value p1, double p2);
extern void gtk_print_settings_set_collate(zx_value p0, double p1);
extern void gtk_print_settings_set_default_source(zx_value p0, zx_value p1);
extern void gtk_print_settings_set_dither(zx_value p0, zx_value p1);
extern void gtk_print_settings_set_double(zx_value p0, zx_value p1, double p2);
extern void gtk_print_settings_set_duplex(zx_value p0, double p1);
extern void gtk_print_settings_set_finishings(zx_value p0, zx_value p1);
extern void gtk_print_settings_set_int(zx_value p0, zx_value p1, double p2);
extern void gtk_print_settings_set_length(zx_value p0, zx_value p1, double p2,
                                          double p3);
extern void gtk_print_settings_set_media_type(zx_value p0, zx_value p1);
extern void gtk_print_settings_set_n_copies(zx_value p0, double p1);
extern void gtk_print_settings_set_number_up(zx_value p0, double p1);
extern void gtk_print_settings_set_number_up_layout(zx_value p0, double p1);
extern void gtk_print_settings_set_orientation(zx_value p0, double p1);
extern void gtk_print_settings_set_output_bin(zx_value p0, zx_value p1);
extern void gtk_print_settings_set_page_ranges(zx_value p0, zx_value p1, double p2);
extern void gtk_print_settings_set_page_set(zx_value p0, double p1);
extern void gtk_print_settings_set_paper_height(zx_value p0, double p1, double p2);
extern void gtk_print_settings_set_paper_size(zx_value p0, zx_value p1);
extern void gtk_print_settings_set_paper_width(zx_value p0, double p1, double p2);
extern void gtk_print_settings_set_print_pages(zx_value p0, double p1);
extern void gtk_print_settings_set_printer(zx_value p0, zx_value p1);
extern void gtk_print_settings_set_printer_lpi(zx_value p0, double p1);
extern void gtk_print_settings_set_quality(zx_value p0, double p1);
extern void gtk_print_settings_set_resolution(zx_value p0, double p1);
extern void gtk_print_settings_set_resolution_xy(zx_value p0, double p1, double p2);
extern void gtk_print_settings_set_reverse(zx_value p0, double p1);
extern void gtk_print_settings_set_scale(zx_value p0, double p1);
extern void gtk_print_settings_set_use_color(zx_value p0, double p1);
extern double gtk_print_settings_to_file(zx_value p0, zx_value p1);
extern zx_value gtk_print_settings_to_gvariant(zx_value p0);
extern void gtk_print_settings_to_key_file(zx_value p0, zx_value p1, zx_value p2);
extern void gtk_print_settings_unset(zx_value p0, zx_value p1);
extern double gtk_progress_bar_get_ellipsize(zx_value p0);
extern double gtk_progress_bar_get_fraction(zx_value p0);
extern zx_value gtk_progress_bar_get_inverted(zx_value p0);
extern double gtk_progress_bar_get_pulse_step(zx_value p0);
extern zx_value gtk_progress_bar_get_show_text(zx_value p0);
extern zx_value gtk_progress_bar_get_text(zx_value p0);
extern zx_value gtk_progress_bar_new(void);
extern void gtk_progress_bar_pulse(zx_value p0);
extern void gtk_progress_bar_set_ellipsize(zx_value p0, double p1);
extern void gtk_progress_bar_set_fraction(zx_value p0, double p1);
extern void gtk_progress_bar_set_inverted(zx_value p0, zx_value p1);
extern void gtk_progress_bar_set_pulse_step(zx_value p0, double p1);
extern void gtk_progress_bar_set_show_text(zx_value p0, zx_value p1);
extern void gtk_progress_bar_set_text(zx_value p0, zx_value p1);
extern void gtk_propagate_event(zx_value p0, zx_value p1);
extern double gtk_radio_action_get_current_value(zx_value p0);
extern zx_value gtk_radio_action_get_group(zx_value p0);
extern void gtk_radio_action_join_group(zx_value p0, zx_value p1);
extern zx_value gtk_radio_action_new(zx_value p0, zx_value p1, zx_value p2, zx_value p3,
                                     zx_value p4);
extern void gtk_radio_action_set_current_value(zx_value p0, double p1);
extern void gtk_radio_action_set_group(zx_value p0, zx_value p1);
extern zx_value gtk_radio_button_get_group(zx_value p0);
extern zx_value gtk_radio_button_new(zx_value p0);
extern zx_value gtk_radio_button_new_from_widget(zx_value p0);
extern zx_value gtk_radio_button_new_with_label(zx_value p0, zx_value p1);
extern zx_value gtk_radio_button_new_with_label_from_widget(zx_value p0, zx_value p1);
extern zx_value gtk_radio_button_new_with_mnemonic(zx_value p0, zx_value p1);
extern zx_value gtk_radio_button_new_with_mnemonic_from_widget(zx_value p0,
                                                               zx_value p1);
extern void gtk_radio_button_set_group(zx_value p0, zx_value p1);
extern zx_value gtk_radio_menu_item_get_group(zx_value p0);
extern void gtk_radio_menu_item_join_group(zx_value p0, zx_value p1);
extern zx_value gtk_radio_menu_item_new(zx_value p0);
extern zx_value gtk_radio_menu_item_new_from_widget(zx_value p0);
extern zx_value gtk_radio_menu_item_new_with_label(zx_value p0, zx_value p1);
extern zx_value gtk_radio_menu_item_new_with_label_from_widget(zx_value p0,
                                                               zx_value p1);
extern zx_value gtk_radio_menu_item_new_with_mnemonic(zx_value p0, zx_value p1);
extern zx_value gtk_radio_menu_item_new_with_mnemonic_from_widget(zx_value p0,
                                                                  zx_value p1);
extern void gtk_radio_menu_item_set_group(zx_value p0, zx_value p1);
extern zx_value gtk_radio_tool_button_get_group(zx_value p0);
extern zx_value gtk_radio_tool_button_new(zx_value p0);
extern zx_value gtk_radio_tool_button_new_from_stock(zx_value p0, zx_value p1);
extern zx_value gtk_radio_tool_button_new_from_widget(zx_value p0);
extern zx_value gtk_radio_tool_button_new_with_stock_from_widget(zx_value p0,
                                                                 zx_value p1);
extern void gtk_radio_tool_button_set_group(zx_value p0, zx_value p1);
extern zx_value gtk_range_get_adjustment(zx_value p0);
extern double gtk_range_get_fill_level(zx_value p0);
extern zx_value gtk_range_get_flippable(zx_value p0);
extern zx_value gtk_range_get_inverted(zx_value p0);
extern double gtk_range_get_lower_stepper_sensitivity(zx_value p0);
extern double gtk_range_get_min_slider_size(zx_value p0);
extern zx_value gtk_range_get_range_rect(zx_value p0);
extern zx_value gtk_range_get_restrict_to_fill_level(zx_value p0);
extern double gtk_range_get_round_digits(zx_value p0);
extern zx_value gtk_range_get_show_fill_level(zx_value p0);
extern zx_value gtk_range_get_slider_range(zx_value p0);
extern zx_value gtk_range_get_slider_size_fixed(zx_value p0);
extern double gtk_range_get_upper_stepper_sensitivity(zx_value p0);
extern double gtk_range_get_value(zx_value p0);
extern void gtk_range_set_adjustment(zx_value p0, zx_value p1);
extern void gtk_range_set_fill_level(zx_value p0, double p1);
extern void gtk_range_set_flippable(zx_value p0, zx_value p1);
extern void gtk_range_set_increments(zx_value p0, double p1, double p2);
extern void gtk_range_set_inverted(zx_value p0, zx_value p1);
extern void gtk_range_set_lower_stepper_sensitivity(zx_value p0, double p1);
extern void gtk_range_set_min_slider_size(zx_value p0, double p1);
extern void gtk_range_set_range(zx_value p0, double p1, double p2);
extern void gtk_range_set_restrict_to_fill_level(zx_value p0, zx_value p1);
extern void gtk_range_set_round_digits(zx_value p0, double p1);
extern void gtk_range_set_show_fill_level(zx_value p0, zx_value p1);
extern void gtk_range_set_slider_size_fixed(zx_value p0, zx_value p1);
extern void gtk_range_set_upper_stepper_sensitivity(zx_value p0, double p1);
extern void gtk_range_set_value(zx_value p0, double p1);
extern zx_value gtk_rc_style_copy(zx_value p0);
extern zx_value gtk_recent_action_get_show_numbers(zx_value p0);
extern zx_value gtk_recent_action_new(zx_value p0, zx_value p1, zx_value p2,
                                      zx_value p3);
extern zx_value gtk_recent_action_new_for_manager(zx_value p0, zx_value p1, zx_value p2,
                                                  zx_value p3, zx_value p4);
extern void gtk_recent_action_set_show_numbers(zx_value p0, zx_value p1);
extern void gtk_recent_chooser_add_filter(zx_value p0, zx_value p1);
extern zx_value gtk_recent_chooser_dialog_new(zx_value p0, zx_value p1, zx_value p2);
extern zx_value gtk_recent_chooser_dialog_new_for_manager(zx_value p0, zx_value p1,
                                                          zx_value p2, zx_value p3);
extern zx_value gtk_recent_chooser_error_quark(void);
extern zx_value gtk_recent_chooser_get_current_item(zx_value p0);
extern zx_value gtk_recent_chooser_get_current_uri(zx_value p0);
extern zx_value gtk_recent_chooser_get_filter(zx_value p0);
extern zx_value gtk_recent_chooser_get_items(zx_value p0);
extern double gtk_recent_chooser_get_limit(zx_value p0);
extern zx_value gtk_recent_chooser_get_local_only(zx_value p0);
extern zx_value gtk_recent_chooser_get_select_multiple(zx_value p0);
extern zx_value gtk_recent_chooser_get_show_icons(zx_value p0);
extern zx_value gtk_recent_chooser_get_show_not_found(zx_value p0);
extern zx_value gtk_recent_chooser_get_show_private(zx_value p0);
extern zx_value gtk_recent_chooser_get_show_tips(zx_value p0);
extern double gtk_recent_chooser_get_sort_type(zx_value p0);
extern zx_value gtk_recent_chooser_get_uris(zx_value p0);
extern zx_value gtk_recent_chooser_list_filters(zx_value p0);
extern zx_value gtk_recent_chooser_menu_get_show_numbers(zx_value p0);
extern zx_value gtk_recent_chooser_menu_new(void);
extern zx_value gtk_recent_chooser_menu_new_for_manager(zx_value p0);
extern void gtk_recent_chooser_menu_set_show_numbers(zx_value p0, zx_value p1);
extern void gtk_recent_chooser_remove_filter(zx_value p0, zx_value p1);
extern void gtk_recent_chooser_select_all(zx_value p0);
extern double gtk_recent_chooser_select_uri(zx_value p0, zx_value p1);
extern double gtk_recent_chooser_set_current_uri(zx_value p0, zx_value p1);
extern void gtk_recent_chooser_set_filter(zx_value p0, zx_value p1);
extern void gtk_recent_chooser_set_limit(zx_value p0, double p1);
extern void gtk_recent_chooser_set_local_only(zx_value p0, zx_value p1);
extern void gtk_recent_chooser_set_select_multiple(zx_value p0, zx_value p1);
extern void gtk_recent_chooser_set_show_icons(zx_value p0, zx_value p1);
extern void gtk_recent_chooser_set_show_not_found(zx_value p0, zx_value p1);
extern void gtk_recent_chooser_set_show_private(zx_value p0, zx_value p1);
extern void gtk_recent_chooser_set_show_tips(zx_value p0, zx_value p1);
extern void gtk_recent_chooser_set_sort_func(zx_value p0, zx_value p1, zx_value p2,
                                             zx_value p3);
extern void gtk_recent_chooser_set_sort_type(zx_value p0, double p1);
extern void gtk_recent_chooser_unselect_all(zx_value p0);
extern void gtk_recent_chooser_unselect_uri(zx_value p0, zx_value p1);
extern zx_value gtk_recent_chooser_widget_new(void);
extern zx_value gtk_recent_chooser_widget_new_for_manager(zx_value p0);
extern void gtk_recent_filter_add_age(zx_value p0, double p1);
extern void gtk_recent_filter_add_application(zx_value p0, zx_value p1);
extern void gtk_recent_filter_add_custom(zx_value p0, double p1, zx_value p2,
                                         zx_value p3, zx_value p4);
extern void gtk_recent_filter_add_group(zx_value p0, zx_value p1);
extern void gtk_recent_filter_add_mime_type(zx_value p0, zx_value p1);
extern void gtk_recent_filter_add_pattern(zx_value p0, zx_value p1);
extern void gtk_recent_filter_add_pixbuf_formats(zx_value p0);
extern double gtk_recent_filter_filter(zx_value p0, zx_value p1);
extern zx_value gtk_recent_filter_get_name(zx_value p0);
extern double gtk_recent_filter_get_needed(zx_value p0);
extern zx_value gtk_recent_filter_new(void);
extern void gtk_recent_filter_set_name(zx_value p0, zx_value p1);
extern double gtk_recent_info_exists(zx_value p0);
extern double gtk_recent_info_get_added(zx_value p0);
extern double gtk_recent_info_get_age(zx_value p0);
extern zx_value gtk_recent_info_get_application_info(zx_value p0, zx_value p1);
extern zx_value gtk_recent_info_get_applications(zx_value p0);
extern zx_value gtk_recent_info_get_description(zx_value p0);
extern zx_value gtk_recent_info_get_display_name(zx_value p0);
extern zx_value gtk_recent_info_get_groups(zx_value p0);
extern zx_value gtk_recent_info_get_mime_type(zx_value p0);
extern double gtk_recent_info_get_modified(zx_value p0);
extern double gtk_recent_info_get_private_hint(zx_value p0);
extern zx_value gtk_recent_info_get_short_name(zx_value p0);
extern zx_value gtk_recent_info_get_uri(zx_value p0);
extern zx_value gtk_recent_info_get_uri_display(zx_value p0);
extern double gtk_recent_info_get_visited(zx_value p0);
extern double gtk_recent_info_has_application(zx_value p0, zx_value p1);
extern double gtk_recent_info_has_group(zx_value p0, zx_value p1);
extern double gtk_recent_info_is_local(zx_value p0);
extern zx_value gtk_recent_info_last_application(zx_value p0);
extern double gtk_recent_info_match(zx_value p0, zx_value p1);
extern zx_value gtk_recent_info_ref(zx_value p0);
extern void gtk_recent_info_unref(zx_value p0);
extern double gtk_recent_manager_add_full(zx_value p0, zx_value p1, zx_value p2);
extern zx_value gtk_recent_manager_error_quark(void);
extern zx_value gtk_recent_manager_get_default(void);
extern zx_value gtk_recent_manager_get_items(zx_value p0);
extern double gtk_recent_manager_has_item(zx_value p0, zx_value p1);
extern zx_value gtk_recent_manager_lookup_item(zx_value p0, zx_value p1);
extern double gtk_recent_manager_move_item(zx_value p0, zx_value p1, zx_value p2);
extern zx_value gtk_recent_manager_new(void);
extern double gtk_recent_manager_purge_items(zx_value p0);
extern double gtk_recent_manager_remove_item(zx_value p0, zx_value p1);
extern zx_value gtk_renderer_cell_accessible_new(zx_value p0);
extern zx_value gtk_requisition_copy(zx_value p0);
extern void gtk_requisition_free(zx_value p0);
extern zx_value gtk_requisition_new(void);
extern zx_value gtk_revealer_get_child_revealed(zx_value p0);
extern zx_value gtk_revealer_get_reveal_child(zx_value p0);
extern double gtk_revealer_get_transition_duration(zx_value p0);
extern double gtk_revealer_get_transition_type(zx_value p0);
extern zx_value gtk_revealer_new(void);
extern void gtk_revealer_set_reveal_child(zx_value p0, zx_value p1);
extern void gtk_revealer_set_transition_duration(zx_value p0, double p1);
extern void gtk_revealer_set_transition_type(zx_value p0, double p1);
extern zx_value gtk_rgb_to_hsv(double p0, double p1, double p2);
extern void gtk_scale_add_mark(zx_value p0, double p1, double p2, zx_value p3);
extern zx_value gtk_scale_button_get_adjustment(zx_value p0);
extern double gtk_scale_button_get_value(zx_value p0);
extern zx_value gtk_scale_button_new(zx_value p0, zx_value p1, zx_value p2, zx_value p3,
                                     zx_value p4);
extern void gtk_scale_button_set_adjustment(zx_value p0, zx_value p1);
extern void gtk_scale_button_set_value(zx_value p0, double p1);
extern void gtk_scale_clear_marks(zx_value p0);
extern double gtk_scale_get_digits(zx_value p0);
extern zx_value gtk_scale_get_draw_value(zx_value p0);
extern zx_value gtk_scale_get_has_origin(zx_value p0);
extern double gtk_scale_get_value_pos(zx_value p0);
extern zx_value gtk_scale_new(zx_value p0, zx_value p1);
extern zx_value gtk_scale_new_with_range(zx_value p0, zx_value p1, zx_value p2,
                                         zx_value p3);
extern void gtk_scale_set_digits(zx_value p0, double p1);
extern void gtk_scale_set_draw_value(zx_value p0, zx_value p1);
extern void gtk_scale_set_has_origin(zx_value p0, zx_value p1);
extern void gtk_scale_set_value_pos(zx_value p0, double p1);
extern zx_value gtk_scrollable_get_hadjustment(zx_value p0);
extern double gtk_scrollable_get_hscroll_policy(zx_value p0);
extern zx_value gtk_scrollable_get_vadjustment(zx_value p0);
extern double gtk_scrollable_get_vscroll_policy(zx_value p0);
extern void gtk_scrollable_set_hadjustment(zx_value p0, zx_value p1);
extern void gtk_scrollable_set_hscroll_policy(zx_value p0, double p1);
extern void gtk_scrollable_set_vadjustment(zx_value p0, zx_value p1);
extern void gtk_scrollable_set_vscroll_policy(zx_value p0, double p1);
extern zx_value gtk_scrollbar_new(zx_value p0, zx_value p1);
extern void gtk_scrolled_window_add_with_viewport(zx_value p0, zx_value p1);
extern zx_value gtk_scrolled_window_get_capture_button_press(zx_value p0);
extern zx_value gtk_scrolled_window_get_hadjustment(zx_value p0);
extern zx_value gtk_scrolled_window_get_hscrollbar(zx_value p0);
extern zx_value gtk_scrolled_window_get_kinetic_scrolling(zx_value p0);
extern double gtk_scrolled_window_get_max_content_height(zx_value p0);
extern double gtk_scrolled_window_get_max_content_width(zx_value p0);
extern double gtk_scrolled_window_get_min_content_height(zx_value p0);
extern double gtk_scrolled_window_get_min_content_width(zx_value p0);
extern zx_value gtk_scrolled_window_get_overlay_scrolling(zx_value p0);
extern double gtk_scrolled_window_get_placement(zx_value p0);
extern zx_value gtk_scrolled_window_get_policy(zx_value p0);
extern zx_value gtk_scrolled_window_get_propagate_natural_height(zx_value p0);
extern zx_value gtk_scrolled_window_get_propagate_natural_width(zx_value p0);
extern double gtk_scrolled_window_get_shadow_type(zx_value p0);
extern zx_value gtk_scrolled_window_get_vadjustment(zx_value p0);
extern zx_value gtk_scrolled_window_get_vscrollbar(zx_value p0);
extern zx_value gtk_scrolled_window_new(zx_value p0, zx_value p1);
extern void gtk_scrolled_window_set_capture_button_press(zx_value p0, zx_value p1);
extern void gtk_scrolled_window_set_hadjustment(zx_value p0, zx_value p1);
extern void gtk_scrolled_window_set_kinetic_scrolling(zx_value p0, zx_value p1);
extern void gtk_scrolled_window_set_max_content_height(zx_value p0, double p1);
extern void gtk_scrolled_window_set_max_content_width(zx_value p0, double p1);
extern void gtk_scrolled_window_set_min_content_height(zx_value p0, double p1);
extern void gtk_scrolled_window_set_min_content_width(zx_value p0, double p1);
extern void gtk_scrolled_window_set_overlay_scrolling(zx_value p0, zx_value p1);
extern void gtk_scrolled_window_set_placement(zx_value p0, double p1);
extern void gtk_scrolled_window_set_policy(zx_value p0, double p1, double p2);
extern void gtk_scrolled_window_set_propagate_natural_height(zx_value p0, zx_value p1);
extern void gtk_scrolled_window_set_propagate_natural_width(zx_value p0, zx_value p1);
extern void gtk_scrolled_window_set_shadow_type(zx_value p0, double p1);
extern void gtk_scrolled_window_set_vadjustment(zx_value p0, zx_value p1);
extern void gtk_scrolled_window_unset_placement(zx_value p0);
extern zx_value gtk_search_bar_get_search_mode(zx_value p0);
extern zx_value gtk_search_bar_get_show_close_button(zx_value p0);
extern zx_value gtk_search_bar_new(void);
extern void gtk_search_bar_set_search_mode(zx_value p0, zx_value p1);
extern void gtk_search_bar_set_show_close_button(zx_value p0, zx_value p1);
extern zx_value gtk_search_entry_new(void);
extern zx_value gtk_selection_data_copy(zx_value p0);
extern void gtk_selection_data_free(zx_value p0);
extern zx_value gtk_selection_data_get_data(zx_value p0);
extern zx_value gtk_selection_data_get_data_type(zx_value p0);
extern zx_value gtk_selection_data_get_data_with_length(zx_value p0);
extern zx_value gtk_selection_data_get_display(zx_value p0);
extern double gtk_selection_data_get_format(zx_value p0);
extern double gtk_selection_data_get_length(zx_value p0);
extern zx_value gtk_selection_data_get_pixbuf(zx_value p0);
extern zx_value gtk_selection_data_get_selection(zx_value p0);
extern zx_value gtk_selection_data_get_target(zx_value p0);
extern zx_value gtk_selection_data_get_targets(zx_value p0);
extern zx_value gtk_selection_data_get_text(zx_value p0);
extern zx_value gtk_selection_data_get_uris(zx_value p0);
extern void gtk_selection_data_set(zx_value p0, zx_value p1, double p2, zx_value p3,
                                   double p4);
extern double gtk_selection_data_set_pixbuf(zx_value p0, zx_value p1);
extern double gtk_selection_data_set_text(zx_value p0, zx_value p1, double p2);
extern double gtk_selection_data_set_uris(zx_value p0, zx_value p1);
extern double gtk_selection_data_targets_include_image(zx_value p0, double p1);
extern double gtk_selection_data_targets_include_rich_text(zx_value p0, zx_value p1);
extern double gtk_selection_data_targets_include_text(zx_value p0);
extern double gtk_selection_data_targets_include_uri(zx_value p0);
extern zx_value gtk_separator_menu_item_new(void);
extern zx_value gtk_separator_new(zx_value p0);
extern zx_value gtk_separator_tool_item_get_draw(zx_value p0);
extern zx_value gtk_separator_tool_item_new(void);
extern void gtk_separator_tool_item_set_draw(zx_value p0, zx_value p1);
extern void gtk_set_debug_flags(double p0);
extern zx_value gtk_settings_get_default(void);
extern zx_value gtk_settings_get_for_screen(zx_value p0);
extern void gtk_settings_reset_property(zx_value p0, zx_value p1);
extern void gtk_settings_set_double_property(zx_value p0, zx_value p1, zx_value p2,
                                             zx_value p3);
extern void gtk_settings_set_long_property(zx_value p0, zx_value p1, zx_value p2,
                                           zx_value p3);
extern void gtk_settings_set_property_value(zx_value p0, zx_value p1, zx_value p2);
extern void gtk_settings_set_string_property(zx_value p0, zx_value p1, zx_value p2,
                                             zx_value p3);
extern zx_value gtk_shortcut_label_get_accelerator(zx_value p0);
extern zx_value gtk_shortcut_label_get_disabled_text(zx_value p0);
extern zx_value gtk_shortcut_label_new(zx_value p0);
extern void gtk_shortcut_label_set_accelerator(zx_value p0, zx_value p1);
extern void gtk_shortcut_label_set_disabled_text(zx_value p0, zx_value p1);
extern void gtk_size_group_add_widget(zx_value p0, zx_value p1);
extern zx_value gtk_size_group_get_ignore_hidden(zx_value p0);
extern double gtk_size_group_get_mode(zx_value p0);
extern zx_value gtk_size_group_get_widgets(zx_value p0);
extern zx_value gtk_size_group_new(zx_value p0);
extern void gtk_size_group_remove_widget(zx_value p0, zx_value p1);
extern void gtk_size_group_set_ignore_hidden(zx_value p0, zx_value p1);
extern void gtk_size_group_set_mode(zx_value p0, double p1);
extern void gtk_spin_button_configure(zx_value p0, zx_value p1, double p2, double p3);
extern zx_value gtk_spin_button_get_adjustment(zx_value p0);
extern double gtk_spin_button_get_digits(zx_value p0);
extern zx_value gtk_spin_button_get_increments(zx_value p0);
extern zx_value gtk_spin_button_get_numeric(zx_value p0);
extern zx_value gtk_spin_button_get_range(zx_value p0);
extern zx_value gtk_spin_button_get_snap_to_ticks(zx_value p0);
extern double gtk_spin_button_get_update_policy(zx_value p0);
extern double gtk_spin_button_get_value(zx_value p0);
extern double gtk_spin_button_get_value_as_int(zx_value p0);
extern zx_value gtk_spin_button_get_wrap(zx_value p0);
extern zx_value gtk_spin_button_new(zx_value p0, zx_value p1, zx_value p2);
extern zx_value gtk_spin_button_new_with_range(zx_value p0, zx_value p1, zx_value p2);
extern void gtk_spin_button_set_adjustment(zx_value p0, zx_value p1);
extern void gtk_spin_button_set_digits(zx_value p0, double p1);
extern void gtk_spin_button_set_increments(zx_value p0, double p1, double p2);
extern void gtk_spin_button_set_numeric(zx_value p0, zx_value p1);
extern void gtk_spin_button_set_range(zx_value p0, double p1, double p2);
extern void gtk_spin_button_set_snap_to_ticks(zx_value p0, zx_value p1);
extern void gtk_spin_button_set_update_policy(zx_value p0, double p1);
extern void gtk_spin_button_set_value(zx_value p0, double p1);
extern void gtk_spin_button_set_wrap(zx_value p0, zx_value p1);
extern void gtk_spin_button_spin(zx_value p0, double p1, double p2);
extern void gtk_spin_button_update(zx_value p0);
extern zx_value gtk_spinner_new(void);
extern void gtk_spinner_start(zx_value p0);
extern void gtk_spinner_stop(zx_value p0);
extern void gtk_stack_add_named(zx_value p0, zx_value p1, zx_value p2);
extern void gtk_stack_add_titled(zx_value p0, zx_value p1, zx_value p2, zx_value p3);
extern zx_value gtk_stack_get_child_by_name(zx_value p0, zx_value p1);
extern zx_value gtk_stack_get_hhomogeneous(zx_value p0);
extern zx_value gtk_stack_get_homogeneous(zx_value p0);
extern zx_value gtk_stack_get_interpolate_size(zx_value p0);
extern double gtk_stack_get_transition_duration(zx_value p0);
extern double gtk_stack_get_transition_type(zx_value p0);
extern zx_value gtk_stack_get_vhomogeneous(zx_value p0);
extern zx_value gtk_stack_get_visible_child(zx_value p0);
extern zx_value gtk_stack_get_visible_child_name(zx_value p0);
extern zx_value gtk_stack_new(void);
extern void gtk_stack_set_hhomogeneous(zx_value p0, zx_value p1);
extern void gtk_stack_set_homogeneous(zx_value p0, zx_value p1);
extern void gtk_stack_set_interpolate_size(zx_value p0, zx_value p1);
extern void gtk_stack_set_transition_duration(zx_value p0, double p1);
extern void gtk_stack_set_transition_type(zx_value p0, double p1);
extern void gtk_stack_set_vhomogeneous(zx_value p0, zx_value p1);
extern void gtk_stack_set_visible_child(zx_value p0, zx_value p1);
extern void gtk_stack_set_visible_child_full(zx_value p0, zx_value p1, double p2);
extern void gtk_stack_set_visible_child_name(zx_value p0, zx_value p1);
extern zx_value gtk_stack_sidebar_get_stack(zx_value p0);
extern zx_value gtk_stack_sidebar_new(void);
extern void gtk_stack_sidebar_set_stack(zx_value p0, zx_value p1);
extern zx_value gtk_stack_switcher_get_stack(zx_value p0);
extern zx_value gtk_stack_switcher_new(void);
extern void gtk_stack_switcher_set_stack(zx_value p0, zx_value p1);
extern zx_value gtk_status_icon_get_gicon(zx_value p0);
extern zx_value gtk_status_icon_get_has_tooltip(zx_value p0);
extern zx_value gtk_status_icon_get_icon_name(zx_value p0);
extern zx_value gtk_status_icon_get_pixbuf(zx_value p0);
extern zx_value gtk_status_icon_get_stock(zx_value p0);
extern double gtk_status_icon_get_storage_type(zx_value p0);
extern zx_value gtk_status_icon_get_title(zx_value p0);
extern zx_value gtk_status_icon_get_tooltip_markup(zx_value p0);
extern zx_value gtk_status_icon_get_tooltip_text(zx_value p0);
extern zx_value gtk_status_icon_get_visible(zx_value p0);
extern zx_value gtk_status_icon_new(void);
extern zx_value gtk_status_icon_new_from_gicon(zx_value p0);
extern zx_value gtk_status_icon_new_from_icon_name(zx_value p0);
extern zx_value gtk_status_icon_new_from_pixbuf(zx_value p0);
extern zx_value gtk_status_icon_new_from_stock(zx_value p0);
extern void gtk_status_icon_set_from_gicon(zx_value p0, zx_value p1);
extern void gtk_status_icon_set_from_icon_name(zx_value p0, zx_value p1);
extern void gtk_status_icon_set_from_pixbuf(zx_value p0, zx_value p1);
extern void gtk_status_icon_set_from_stock(zx_value p0, zx_value p1);
extern void gtk_status_icon_set_has_tooltip(zx_value p0, zx_value p1);
extern void gtk_status_icon_set_title(zx_value p0, zx_value p1);
extern void gtk_status_icon_set_tooltip_markup(zx_value p0, zx_value p1);
extern void gtk_status_icon_set_tooltip_text(zx_value p0, zx_value p1);
extern void gtk_status_icon_set_visible(zx_value p0, zx_value p1);
extern double gtk_statusbar_get_context_id(zx_value p0, zx_value p1);
extern zx_value gtk_statusbar_get_message_area(zx_value p0);
extern zx_value gtk_statusbar_new(void);
extern void gtk_statusbar_pop(zx_value p0, double p1);
extern double gtk_statusbar_push(zx_value p0, double p1, zx_value p2);
extern void gtk_statusbar_remove(zx_value p0, double p1, double p2);
extern void gtk_statusbar_remove_all(zx_value p0, double p1);
extern void gtk_stock_add(zx_value p0, double p1);
extern void gtk_stock_add_static(zx_value p0, double p1);
extern zx_value gtk_stock_item_copy(zx_value p0);
extern void gtk_stock_item_free(zx_value p0);
extern zx_value gtk_stock_list_ids(void);
extern zx_value gtk_stock_lookup(zx_value p0);
extern void gtk_stock_set_translate_func(zx_value p0, zx_value p1, zx_value p2,
                                         zx_value p3);
extern void gtk_style_context_add_class(zx_value p0, zx_value p1);
extern void gtk_style_context_add_provider(zx_value p0, zx_value p1, double p2);
extern void gtk_style_context_add_provider_for_screen(zx_value p0, zx_value p1,
                                                      double p2);
extern void gtk_style_context_add_region(zx_value p0, zx_value p1, double p2);
extern zx_value gtk_style_context_get(zx_value p0, double p1, zx_value p2);
extern zx_value gtk_style_context_get_background_color(zx_value p0, double p1);
extern zx_value gtk_style_context_get_border(zx_value p0, double p1);
extern zx_value gtk_style_context_get_border_color(zx_value p0, double p1);
extern zx_value gtk_style_context_get_color(zx_value p0, double p1);
extern double gtk_style_context_get_direction(zx_value p0);
extern zx_value gtk_style_context_get_font(zx_value p0, double p1);
extern zx_value gtk_style_context_get_frame_clock(zx_value p0);
extern double gtk_style_context_get_junction_sides(zx_value p0);
extern zx_value gtk_style_context_get_margin(zx_value p0, double p1);
extern zx_value gtk_style_context_get_padding(zx_value p0, double p1);
extern zx_value gtk_style_context_get_parent(zx_value p0);
extern zx_value gtk_style_context_get_path(zx_value p0);
extern zx_value gtk_style_context_get_property(zx_value p0, zx_value p1, double p2);
extern double gtk_style_context_get_scale(zx_value p0);
extern zx_value gtk_style_context_get_screen(zx_value p0);
extern zx_value gtk_style_context_get_section(zx_value p0, zx_value p1);
extern double gtk_style_context_get_state(zx_value p0);
extern zx_value gtk_style_context_get_style(zx_value p0, zx_value p1);
extern zx_value gtk_style_context_get_style_property(zx_value p0, zx_value p1);
extern zx_value gtk_style_context_get_style_valist(zx_value p0, zx_value p1);
extern zx_value gtk_style_context_get_valist(zx_value p0, double p1, zx_value p2);
extern zx_value gtk_style_context_has_class(zx_value p0, zx_value p1);
extern zx_value gtk_style_context_has_region(zx_value p0, zx_value p1);
extern void gtk_style_context_invalidate(zx_value p0);
extern zx_value gtk_style_context_list_classes(zx_value p0);
extern zx_value gtk_style_context_list_regions(zx_value p0);
extern zx_value gtk_style_context_lookup_color(zx_value p0, zx_value p1);
extern zx_value gtk_style_context_new(void);
extern void gtk_style_context_remove_class(zx_value p0, zx_value p1);
extern void gtk_style_context_remove_provider(zx_value p0, zx_value p1);
extern void gtk_style_context_remove_provider_for_screen(zx_value p0, zx_value p1);
extern void gtk_style_context_remove_region(zx_value p0, zx_value p1);
extern void gtk_style_context_reset_widgets(zx_value p0);
extern void gtk_style_context_restore(zx_value p0);
extern void gtk_style_context_save(zx_value p0);
extern void gtk_style_context_set_background(zx_value p0, zx_value p1);
extern void gtk_style_context_set_direction(zx_value p0, double p1);
extern void gtk_style_context_set_frame_clock(zx_value p0, zx_value p1);
extern void gtk_style_context_set_junction_sides(zx_value p0, double p1);
extern void gtk_style_context_set_parent(zx_value p0, zx_value p1);
extern void gtk_style_context_set_path(zx_value p0, zx_value p1);
extern void gtk_style_context_set_scale(zx_value p0, double p1);
extern void gtk_style_context_set_screen(zx_value p0, zx_value p1);
extern void gtk_style_context_set_state(zx_value p0, double p1);
extern void gtk_style_properties_clear(zx_value p0);
extern zx_value gtk_style_properties_get(zx_value p0, double p1, zx_value p2);
extern zx_value gtk_style_properties_get_property(zx_value p0, zx_value p1, double p2);
extern zx_value gtk_style_properties_get_valist(zx_value p0, double p1, zx_value p2);
extern zx_value gtk_style_properties_lookup_color(zx_value p0, zx_value p1);
extern void gtk_style_properties_map_color(zx_value p0, zx_value p1, zx_value p2);
extern void gtk_style_properties_merge(zx_value p0, zx_value p1, zx_value p2);
extern zx_value gtk_style_properties_new(void);
extern void gtk_style_properties_set(zx_value p0, double p1, zx_value p2);
extern void gtk_style_properties_set_property(zx_value p0, zx_value p1, double p2,
                                              zx_value p3);
extern void gtk_style_properties_set_valist(zx_value p0, double p1, zx_value p2);
extern void gtk_style_properties_unset_property(zx_value p0, zx_value p1, double p2);
extern zx_value gtk_style_provider_get_style_property(zx_value p0, zx_value p1,
                                                      double p2, zx_value p3);
extern zx_value gtk_switch_get_active(zx_value p0);
extern zx_value gtk_switch_get_state(zx_value p0);
extern zx_value gtk_switch_new(void);
extern void gtk_switch_set_active(zx_value p0, zx_value p1);
extern void gtk_switch_set_state(zx_value p0, zx_value p1);
extern zx_value gtk_symbolic_color_new_alpha(zx_value p0, double p1);
extern zx_value gtk_symbolic_color_new_literal(zx_value p0);
extern zx_value gtk_symbolic_color_new_mix(zx_value p0, zx_value p1, double p2);
extern zx_value gtk_symbolic_color_new_name(zx_value p0);
extern zx_value gtk_symbolic_color_new_shade(zx_value p0, double p1);
extern zx_value gtk_symbolic_color_ref(zx_value p0);
extern zx_value gtk_symbolic_color_resolve(zx_value p0, zx_value p1);
extern zx_value gtk_symbolic_color_to_string(zx_value p0);
extern void gtk_symbolic_color_unref(zx_value p0);
extern void gtk_table_attach(zx_value p0, zx_value p1, double p2, double p3, double p4,
                             double p5, double p6, double p7, double p8, double p9);
extern void gtk_table_attach_defaults(zx_value p0, zx_value p1, double p2, double p3,
                                      double p4, double p5);
extern double gtk_table_get_col_spacing(zx_value p0, double p1);
extern double gtk_table_get_default_col_spacing(zx_value p0);
extern double gtk_table_get_default_row_spacing(zx_value p0);
extern zx_value gtk_table_get_homogeneous(zx_value p0);
extern double gtk_table_get_row_spacing(zx_value p0, double p1);
extern zx_value gtk_table_get_size(zx_value p0);
extern zx_value gtk_table_new(zx_value p0, zx_value p1, zx_value p2);
extern void gtk_table_resize(zx_value p0, double p1, double p2);
extern void gtk_table_set_col_spacing(zx_value p0, double p1, double p2);
extern void gtk_table_set_col_spacings(zx_value p0, double p1);
extern void gtk_table_set_homogeneous(zx_value p0, zx_value p1);
extern void gtk_table_set_row_spacing(zx_value p0, double p1, double p2);
extern void gtk_table_set_row_spacings(zx_value p0, double p1);
extern zx_value gtk_target_entry_copy(zx_value p0);
extern void gtk_target_entry_free(zx_value p0);
extern zx_value gtk_target_entry_new(zx_value p0, double p1, double p2);
extern void gtk_target_list_add(zx_value p0, zx_value p1, double p2, double p3);
extern void gtk_target_list_add_image_targets(zx_value p0, double p1, double p2);
extern void gtk_target_list_add_rich_text_targets(zx_value p0, double p1, double p2,
                                                  zx_value p3);
extern void gtk_target_list_add_table(zx_value p0, zx_value p1, double p2);
extern void gtk_target_list_add_text_targets(zx_value p0, double p1);
extern void gtk_target_list_add_uri_targets(zx_value p0, double p1);
extern zx_value gtk_target_list_find(zx_value p0, zx_value p1);
extern zx_value gtk_target_list_new(zx_value p0, double p1);
extern zx_value gtk_target_list_ref(zx_value p0);
extern void gtk_target_list_remove(zx_value p0, zx_value p1);
extern void gtk_target_list_unref(zx_value p0);
extern void gtk_target_table_free(zx_value p0, double p1);
extern zx_value gtk_target_table_new_from_list(zx_value p0);
extern double gtk_targets_include_image(zx_value p0, double p1, double p2);
extern double gtk_targets_include_rich_text(zx_value p0, double p1, zx_value p2);
extern double gtk_targets_include_text(zx_value p0, double p1);
extern double gtk_targets_include_uri(zx_value p0, double p1);
extern zx_value gtk_text_attributes_copy(zx_value p0);
extern void gtk_text_attributes_copy_values(zx_value p0, zx_value p1);
extern zx_value gtk_text_attributes_new(void);
extern zx_value gtk_text_attributes_ref(zx_value p0);
extern void gtk_text_attributes_unref(zx_value p0);
extern void gtk_text_buffer_add_mark(zx_value p0, zx_value p1, zx_value p2);
extern void gtk_text_buffer_add_selection_clipboard(zx_value p0, zx_value p1);
extern void gtk_text_buffer_apply_tag(zx_value p0, zx_value p1, zx_value p2,
                                      zx_value p3);
extern void gtk_text_buffer_apply_tag_by_name(zx_value p0, zx_value p1, zx_value p2,
                                              zx_value p3);
extern zx_value gtk_text_buffer_backspace(zx_value p0, zx_value p1, zx_value p2,
                                          zx_value p3);
extern void gtk_text_buffer_begin_user_action(zx_value p0);
extern void gtk_text_buffer_copy_clipboard(zx_value p0, zx_value p1);
extern zx_value gtk_text_buffer_create_child_anchor(zx_value p0, zx_value p1);
extern zx_value gtk_text_buffer_create_mark(zx_value p0, zx_value p1, zx_value p2,
                                            zx_value p3);
extern zx_value gtk_text_buffer_create_tag(zx_value p0, zx_value p1, zx_value p2);
extern void gtk_text_buffer_cut_clipboard(zx_value p0, zx_value p1, zx_value p2);
extern void gtk_text_buffer_delete(zx_value p0, zx_value p1, zx_value p2);
extern zx_value gtk_text_buffer_delete_interactive(zx_value p0, zx_value p1,
                                                   zx_value p2, zx_value p3);
extern void gtk_text_buffer_delete_mark(zx_value p0, zx_value p1);
extern void gtk_text_buffer_delete_mark_by_name(zx_value p0, zx_value p1);
extern zx_value gtk_text_buffer_delete_selection(zx_value p0, zx_value p1, zx_value p2);
extern zx_value gtk_text_buffer_deserialize(zx_value p0, zx_value p1, zx_value p2,
                                            zx_value p3, zx_value p4, double p5);
extern zx_value gtk_text_buffer_deserialize_get_can_create_tags(zx_value p0,
                                                                zx_value p1);
extern void gtk_text_buffer_deserialize_set_can_create_tags(zx_value p0, zx_value p1,
                                                            zx_value p2);
extern void gtk_text_buffer_end_user_action(zx_value p0);
extern zx_value gtk_text_buffer_get_bounds(zx_value p0);
extern double gtk_text_buffer_get_char_count(zx_value p0);
extern zx_value gtk_text_buffer_get_copy_target_list(zx_value p0);
extern zx_value gtk_text_buffer_get_deserialize_formats(zx_value p0);
extern zx_value gtk_text_buffer_get_end_iter(zx_value p0);
extern zx_value gtk_text_buffer_get_has_selection(zx_value p0);
extern zx_value gtk_text_buffer_get_insert(zx_value p0);
extern zx_value gtk_text_buffer_get_iter_at_child_anchor(zx_value p0, zx_value p1);
extern zx_value gtk_text_buffer_get_iter_at_line(zx_value p0, double p1);
extern zx_value gtk_text_buffer_get_iter_at_line_index(zx_value p0, double p1,
                                                       double p2);
extern zx_value gtk_text_buffer_get_iter_at_line_offset(zx_value p0, double p1,
                                                        double p2);
extern zx_value gtk_text_buffer_get_iter_at_mark(zx_value p0, zx_value p1);
extern zx_value gtk_text_buffer_get_iter_at_offset(zx_value p0, double p1);
extern double gtk_text_buffer_get_line_count(zx_value p0);
extern zx_value gtk_text_buffer_get_mark(zx_value p0, zx_value p1);
extern zx_value gtk_text_buffer_get_modified(zx_value p0);
extern zx_value gtk_text_buffer_get_paste_target_list(zx_value p0);
extern zx_value gtk_text_buffer_get_selection_bound(zx_value p0);
extern zx_value gtk_text_buffer_get_selection_bounds(zx_value p0);
extern zx_value gtk_text_buffer_get_serialize_formats(zx_value p0);
extern zx_value gtk_text_buffer_get_slice(zx_value p0, zx_value p1, zx_value p2,
                                          zx_value p3);
extern zx_value gtk_text_buffer_get_start_iter(zx_value p0);
extern zx_value gtk_text_buffer_get_tag_table(zx_value p0);
extern zx_value gtk_text_buffer_get_text(zx_value p0, zx_value p1, zx_value p2,
                                         zx_value p3);
extern void gtk_text_buffer_insert(zx_value p0, zx_value p1, zx_value p2, double p3);
extern void gtk_text_buffer_insert_at_cursor(zx_value p0, zx_value p1, double p2);
extern void gtk_text_buffer_insert_child_anchor(zx_value p0, zx_value p1, zx_value p2);
extern zx_value gtk_text_buffer_insert_interactive(zx_value p0, zx_value p1,
                                                   zx_value p2, double p3, zx_value p4);
extern zx_value gtk_text_buffer_insert_interactive_at_cursor(zx_value p0, zx_value p1,
                                                             double p2, zx_value p3);
extern void gtk_text_buffer_insert_markup(zx_value p0, zx_value p1, zx_value p2,
                                          double p3);
extern void gtk_text_buffer_insert_pixbuf(zx_value p0, zx_value p1, zx_value p2);
extern void gtk_text_buffer_insert_range(zx_value p0, zx_value p1, zx_value p2,
                                         zx_value p3);
extern zx_value gtk_text_buffer_insert_range_interactive(zx_value p0, zx_value p1,
                                                         zx_value p2, zx_value p3,
                                                         zx_value p4);
extern void gtk_text_buffer_insert_with_tags(zx_value p0, zx_value p1, zx_value p2,
                                             double p3, zx_value p4);
extern void gtk_text_buffer_insert_with_tags_by_name(zx_value p0, zx_value p1,
                                                     zx_value p2, double p3,
                                                     zx_value p4);
extern void gtk_text_buffer_move_mark(zx_value p0, zx_value p1, zx_value p2);
extern void gtk_text_buffer_move_mark_by_name(zx_value p0, zx_value p1, zx_value p2);
extern zx_value gtk_text_buffer_new(zx_value p0);
extern void gtk_text_buffer_paste_clipboard(zx_value p0, zx_value p1, zx_value p2,
                                            zx_value p3);
extern void gtk_text_buffer_place_cursor(zx_value p0, zx_value p1);
extern zx_value gtk_text_buffer_register_deserialize_format(zx_value p0, zx_value p1,
                                                            zx_value p2, zx_value p3,
                                                            zx_value p4);
extern zx_value gtk_text_buffer_register_deserialize_tagset(zx_value p0, zx_value p1);
extern zx_value gtk_text_buffer_register_serialize_format(zx_value p0, zx_value p1,
                                                          zx_value p2, zx_value p3,
                                                          zx_value p4);
extern zx_value gtk_text_buffer_register_serialize_tagset(zx_value p0, zx_value p1);
extern void gtk_text_buffer_remove_all_tags(zx_value p0, zx_value p1, zx_value p2);
extern void gtk_text_buffer_remove_selection_clipboard(zx_value p0, zx_value p1);
extern void gtk_text_buffer_remove_tag(zx_value p0, zx_value p1, zx_value p2,
                                       zx_value p3);
extern void gtk_text_buffer_remove_tag_by_name(zx_value p0, zx_value p1, zx_value p2,
                                               zx_value p3);
extern void gtk_text_buffer_select_range(zx_value p0, zx_value p1, zx_value p2);
extern zx_value gtk_text_buffer_serialize(zx_value p0, zx_value p1, zx_value p2,
                                          zx_value p3, zx_value p4);
extern void gtk_text_buffer_set_modified(zx_value p0, zx_value p1);
extern void gtk_text_buffer_set_text(zx_value p0, zx_value p1, double p2);
extern void gtk_text_buffer_unregister_deserialize_format(zx_value p0, zx_value p1);
extern void gtk_text_buffer_unregister_serialize_format(zx_value p0, zx_value p1);
extern zx_value gtk_text_child_anchor_get_deleted(zx_value p0);
extern zx_value gtk_text_child_anchor_get_widgets(zx_value p0);
extern zx_value gtk_text_child_anchor_new(void);
extern void gtk_text_iter_assign(zx_value p0, zx_value p1);
extern zx_value gtk_text_iter_backward_char(zx_value p0);
extern zx_value gtk_text_iter_backward_chars(zx_value p0, double p1);
extern zx_value gtk_text_iter_backward_cursor_position(zx_value p0);
extern zx_value gtk_text_iter_backward_cursor_positions(zx_value p0, double p1);
extern zx_value gtk_text_iter_backward_find_char(zx_value p0, zx_value p1, zx_value p2,
                                                 zx_value p3);
extern zx_value gtk_text_iter_backward_line(zx_value p0);
extern zx_value gtk_text_iter_backward_lines(zx_value p0, double p1);
extern zx_value gtk_text_iter_backward_search(zx_value p0, zx_value p1, double p2,
                                              zx_value p3);
extern zx_value gtk_text_iter_backward_sentence_start(zx_value p0);
extern zx_value gtk_text_iter_backward_sentence_starts(zx_value p0, double p1);
extern zx_value gtk_text_iter_backward_to_tag_toggle(zx_value p0, zx_value p1);
extern zx_value gtk_text_iter_backward_visible_cursor_position(zx_value p0);
extern zx_value gtk_text_iter_backward_visible_cursor_positions(zx_value p0, double p1);
extern zx_value gtk_text_iter_backward_visible_line(zx_value p0);
extern zx_value gtk_text_iter_backward_visible_lines(zx_value p0, double p1);
extern zx_value gtk_text_iter_backward_visible_word_start(zx_value p0);
extern zx_value gtk_text_iter_backward_visible_word_starts(zx_value p0, double p1);
extern zx_value gtk_text_iter_backward_word_start(zx_value p0);
extern zx_value gtk_text_iter_backward_word_starts(zx_value p0, double p1);
extern zx_value gtk_text_iter_begins_tag(zx_value p0, zx_value p1);
extern zx_value gtk_text_iter_can_insert(zx_value p0, zx_value p1);
extern double gtk_text_iter_compare(zx_value p0, zx_value p1);
extern zx_value gtk_text_iter_copy(zx_value p0);
extern zx_value gtk_text_iter_editable(zx_value p0, zx_value p1);
extern zx_value gtk_text_iter_ends_line(zx_value p0);
extern zx_value gtk_text_iter_ends_sentence(zx_value p0);
extern zx_value gtk_text_iter_ends_tag(zx_value p0, zx_value p1);
extern zx_value gtk_text_iter_ends_word(zx_value p0);
extern zx_value gtk_text_iter_equal(zx_value p0, zx_value p1);
extern zx_value gtk_text_iter_forward_char(zx_value p0);
extern zx_value gtk_text_iter_forward_chars(zx_value p0, double p1);
extern zx_value gtk_text_iter_forward_cursor_position(zx_value p0);
extern zx_value gtk_text_iter_forward_cursor_positions(zx_value p0, double p1);
extern zx_value gtk_text_iter_forward_find_char(zx_value p0, zx_value p1, zx_value p2,
                                                zx_value p3);
extern zx_value gtk_text_iter_forward_line(zx_value p0);
extern zx_value gtk_text_iter_forward_lines(zx_value p0, double p1);
extern zx_value gtk_text_iter_forward_search(zx_value p0, zx_value p1, double p2,
                                             zx_value p3);
extern zx_value gtk_text_iter_forward_sentence_end(zx_value p0);
extern zx_value gtk_text_iter_forward_sentence_ends(zx_value p0, double p1);
extern void gtk_text_iter_forward_to_end(zx_value p0);
extern zx_value gtk_text_iter_forward_to_line_end(zx_value p0);
extern zx_value gtk_text_iter_forward_to_tag_toggle(zx_value p0, zx_value p1);
extern zx_value gtk_text_iter_forward_visible_cursor_position(zx_value p0);
extern zx_value gtk_text_iter_forward_visible_cursor_positions(zx_value p0, double p1);
extern zx_value gtk_text_iter_forward_visible_line(zx_value p0);
extern zx_value gtk_text_iter_forward_visible_lines(zx_value p0, double p1);
extern zx_value gtk_text_iter_forward_visible_word_end(zx_value p0);
extern zx_value gtk_text_iter_forward_visible_word_ends(zx_value p0, double p1);
extern zx_value gtk_text_iter_forward_word_end(zx_value p0);
extern zx_value gtk_text_iter_forward_word_ends(zx_value p0, double p1);
extern void gtk_text_iter_free(zx_value p0);
extern zx_value gtk_text_iter_get_attributes(zx_value p0, zx_value p1);
extern zx_value gtk_text_iter_get_buffer(zx_value p0);
extern double gtk_text_iter_get_bytes_in_line(zx_value p0);
extern double gtk_text_iter_get_char(zx_value p0);
extern double gtk_text_iter_get_chars_in_line(zx_value p0);
extern zx_value gtk_text_iter_get_child_anchor(zx_value p0);
extern zx_value gtk_text_iter_get_language(zx_value p0);
extern double gtk_text_iter_get_line(zx_value p0);
extern double gtk_text_iter_get_line_index(zx_value p0);
extern double gtk_text_iter_get_line_offset(zx_value p0);
extern zx_value gtk_text_iter_get_marks(zx_value p0);
extern double gtk_text_iter_get_offset(zx_value p0);
extern zx_value gtk_text_iter_get_pixbuf(zx_value p0);
extern zx_value gtk_text_iter_get_slice(zx_value p0, zx_value p1);
extern zx_value gtk_text_iter_get_tags(zx_value p0);
extern zx_value gtk_text_iter_get_text(zx_value p0, zx_value p1);
extern zx_value gtk_text_iter_get_toggled_tags(zx_value p0, zx_value p1);
extern double gtk_text_iter_get_visible_line_index(zx_value p0);
extern double gtk_text_iter_get_visible_line_offset(zx_value p0);
extern zx_value gtk_text_iter_get_visible_slice(zx_value p0, zx_value p1);
extern zx_value gtk_text_iter_get_visible_text(zx_value p0, zx_value p1);
extern zx_value gtk_text_iter_has_tag(zx_value p0, zx_value p1);
extern zx_value gtk_text_iter_in_range(zx_value p0, zx_value p1, zx_value p2);
extern zx_value gtk_text_iter_inside_sentence(zx_value p0);
extern zx_value gtk_text_iter_inside_word(zx_value p0);
extern zx_value gtk_text_iter_is_cursor_position(zx_value p0);
extern zx_value gtk_text_iter_is_end(zx_value p0);
extern zx_value gtk_text_iter_is_start(zx_value p0);
extern void gtk_text_iter_order(zx_value p0, zx_value p1);
extern void gtk_text_iter_set_line(zx_value p0, double p1);
extern void gtk_text_iter_set_line_index(zx_value p0, double p1);
extern void gtk_text_iter_set_line_offset(zx_value p0, double p1);
extern void gtk_text_iter_set_offset(zx_value p0, double p1);
extern void gtk_text_iter_set_visible_line_index(zx_value p0, double p1);
extern void gtk_text_iter_set_visible_line_offset(zx_value p0, double p1);
extern zx_value gtk_text_iter_starts_line(zx_value p0);
extern zx_value gtk_text_iter_starts_sentence(zx_value p0);
extern zx_value gtk_text_iter_starts_tag(zx_value p0, zx_value p1);
extern zx_value gtk_text_iter_starts_word(zx_value p0);
extern zx_value gtk_text_iter_toggles_tag(zx_value p0, zx_value p1);
extern zx_value gtk_text_mark_get_buffer(zx_value p0);
extern zx_value gtk_text_mark_get_deleted(zx_value p0);
extern zx_value gtk_text_mark_get_left_gravity(zx_value p0);
extern zx_value gtk_text_mark_get_name(zx_value p0);
extern zx_value gtk_text_mark_get_visible(zx_value p0);
extern zx_value gtk_text_mark_new(zx_value p0, zx_value p1);
extern void gtk_text_mark_set_visible(zx_value p0, zx_value p1);
extern void gtk_text_tag_changed(zx_value p0, zx_value p1);
extern zx_value gtk_text_tag_event(zx_value p0, zx_value p1, zx_value p2, zx_value p3);
extern double gtk_text_tag_get_priority(zx_value p0);
extern zx_value gtk_text_tag_new(zx_value p0);
extern void gtk_text_tag_set_priority(zx_value p0, double p1);
extern zx_value gtk_text_tag_table_add(zx_value p0, zx_value p1);
extern void gtk_text_tag_table_foreach(zx_value p0, zx_value p1, zx_value p2);
extern double gtk_text_tag_table_get_size(zx_value p0);
extern zx_value gtk_text_tag_table_lookup(zx_value p0, zx_value p1);
extern zx_value gtk_text_tag_table_new(void);
extern void gtk_text_tag_table_remove(zx_value p0, zx_value p1);
extern void gtk_text_view_add_child_at_anchor(zx_value p0, zx_value p1, zx_value p2);
extern void gtk_text_view_add_child_in_window(zx_value p0, zx_value p1, double p2,
                                              double p3, double p4);
extern zx_value gtk_text_view_backward_display_line(zx_value p0, zx_value p1);
extern zx_value gtk_text_view_backward_display_line_start(zx_value p0, zx_value p1);
extern zx_value gtk_text_view_buffer_to_window_coords(zx_value p0, double p1, double p2,
                                                      double p3);
extern zx_value gtk_text_view_forward_display_line(zx_value p0, zx_value p1);
extern zx_value gtk_text_view_forward_display_line_end(zx_value p0, zx_value p1);
extern zx_value gtk_text_view_get_accepts_tab(zx_value p0);
extern double gtk_text_view_get_border_window_size(zx_value p0, double p1);
extern double gtk_text_view_get_bottom_margin(zx_value p0);
extern zx_value gtk_text_view_get_buffer(zx_value p0);
extern zx_value gtk_text_view_get_cursor_locations(zx_value p0, zx_value p1);
extern zx_value gtk_text_view_get_cursor_visible(zx_value p0);
extern zx_value gtk_text_view_get_default_attributes(zx_value p0);
extern zx_value gtk_text_view_get_editable(zx_value p0);
extern zx_value gtk_text_view_get_hadjustment(zx_value p0);
extern double gtk_text_view_get_indent(zx_value p0);
extern double gtk_text_view_get_input_hints(zx_value p0);
extern double gtk_text_view_get_input_purpose(zx_value p0);
extern zx_value gtk_text_view_get_iter_at_location(zx_value p0, double p1, double p2);
extern zx_value gtk_text_view_get_iter_at_position(zx_value p0, double p1, double p2);
extern zx_value gtk_text_view_get_iter_location(zx_value p0, zx_value p1);
extern double gtk_text_view_get_justification(zx_value p0);
extern double gtk_text_view_get_left_margin(zx_value p0);
extern zx_value gtk_text_view_get_line_at_y(zx_value p0, double p1);
extern zx_value gtk_text_view_get_line_yrange(zx_value p0, zx_value p1);
extern zx_value gtk_text_view_get_monospace(zx_value p0);
extern zx_value gtk_text_view_get_overwrite(zx_value p0);
extern double gtk_text_view_get_pixels_above_lines(zx_value p0);
extern double gtk_text_view_get_pixels_below_lines(zx_value p0);
extern double gtk_text_view_get_pixels_inside_wrap(zx_value p0);
extern double gtk_text_view_get_right_margin(zx_value p0);
extern zx_value gtk_text_view_get_tabs(zx_value p0);
extern double gtk_text_view_get_top_margin(zx_value p0);
extern zx_value gtk_text_view_get_vadjustment(zx_value p0);
extern zx_value gtk_text_view_get_visible_rect(zx_value p0);
extern zx_value gtk_text_view_get_window(zx_value p0, double p1);
extern double gtk_text_view_get_window_type(zx_value p0, zx_value p1);
extern double gtk_text_view_get_wrap_mode(zx_value p0);
extern zx_value gtk_text_view_im_context_filter_keypress(zx_value p0, zx_value p1);
extern void gtk_text_view_move_child(zx_value p0, zx_value p1, double p2, double p3);
extern zx_value gtk_text_view_move_mark_onscreen(zx_value p0, zx_value p1);
extern zx_value gtk_text_view_move_visually(zx_value p0, zx_value p1, double p2);
extern zx_value gtk_text_view_new(void);
extern zx_value gtk_text_view_new_with_buffer(zx_value p0);
extern zx_value gtk_text_view_place_cursor_onscreen(zx_value p0);
extern void gtk_text_view_reset_im_context(zx_value p0);
extern void gtk_text_view_scroll_mark_onscreen(zx_value p0, zx_value p1);
extern zx_value gtk_text_view_scroll_to_iter(zx_value p0, zx_value p1, double p2,
                                             zx_value p3, double p4, double p5);
extern void gtk_text_view_scroll_to_mark(zx_value p0, zx_value p1, double p2,
                                         zx_value p3, double p4, double p5);
extern void gtk_text_view_set_accepts_tab(zx_value p0, zx_value p1);
extern void gtk_text_view_set_border_window_size(zx_value p0, double p1, double p2);
extern void gtk_text_view_set_bottom_margin(zx_value p0, double p1);
extern void gtk_text_view_set_buffer(zx_value p0, zx_value p1);
extern void gtk_text_view_set_cursor_visible(zx_value p0, zx_value p1);
extern void gtk_text_view_set_editable(zx_value p0, zx_value p1);
extern void gtk_text_view_set_indent(zx_value p0, double p1);
extern void gtk_text_view_set_input_hints(zx_value p0, double p1);
extern void gtk_text_view_set_input_purpose(zx_value p0, double p1);
extern void gtk_text_view_set_justification(zx_value p0, double p1);
extern void gtk_text_view_set_left_margin(zx_value p0, double p1);
extern void gtk_text_view_set_monospace(zx_value p0, zx_value p1);
extern void gtk_text_view_set_overwrite(zx_value p0, zx_value p1);
extern void gtk_text_view_set_pixels_above_lines(zx_value p0, double p1);
extern void gtk_text_view_set_pixels_below_lines(zx_value p0, double p1);
extern void gtk_text_view_set_pixels_inside_wrap(zx_value p0, double p1);
extern void gtk_text_view_set_right_margin(zx_value p0, double p1);
extern void gtk_text_view_set_tabs(zx_value p0, zx_value p1);
extern void gtk_text_view_set_top_margin(zx_value p0, double p1);
extern void gtk_text_view_set_wrap_mode(zx_value p0, double p1);
extern zx_value gtk_text_view_starts_display_line(zx_value p0, zx_value p1);
extern zx_value gtk_text_view_window_to_buffer_coords(zx_value p0, double p1, double p2,
                                                      double p3);
extern zx_value gtk_toggle_action_get_active(zx_value p0);
extern zx_value gtk_toggle_action_get_draw_as_radio(zx_value p0);
extern zx_value gtk_toggle_action_new(zx_value p0, zx_value p1, zx_value p2,
                                      zx_value p3);
extern void gtk_toggle_action_set_active(zx_value p0, zx_value p1);
extern void gtk_toggle_action_set_draw_as_radio(zx_value p0, zx_value p1);
extern void gtk_toggle_action_toggled(zx_value p0);
extern zx_value gtk_toggle_button_get_inconsistent(zx_value p0);
extern zx_value gtk_toggle_button_get_mode(zx_value p0);
extern zx_value gtk_toggle_button_new_with_mnemonic(zx_value p0);
extern void gtk_toggle_button_set_inconsistent(zx_value p0, zx_value p1);
extern void gtk_toggle_button_set_mode(zx_value p0, zx_value p1);
extern zx_value gtk_toggle_tool_button_get_active(zx_value p0);
extern zx_value gtk_toggle_tool_button_new(void);
extern zx_value gtk_toggle_tool_button_new_from_stock(zx_value p0);
extern void gtk_toggle_tool_button_set_active(zx_value p0, zx_value p1);
extern zx_value gtk_tool_button_get_icon_name(zx_value p0);
extern zx_value gtk_tool_button_get_icon_widget(zx_value p0);
extern zx_value gtk_tool_button_get_label(zx_value p0);
extern zx_value gtk_tool_button_get_label_widget(zx_value p0);
extern zx_value gtk_tool_button_get_stock_id(zx_value p0);
extern zx_value gtk_tool_button_get_use_underline(zx_value p0);
extern zx_value gtk_tool_button_new(zx_value p0, zx_value p1);
extern zx_value gtk_tool_button_new_from_stock(zx_value p0);
extern void gtk_tool_button_set_icon_name(zx_value p0, zx_value p1);
extern void gtk_tool_button_set_icon_widget(zx_value p0, zx_value p1);
extern void gtk_tool_button_set_label(zx_value p0, zx_value p1);
extern void gtk_tool_button_set_label_widget(zx_value p0, zx_value p1);
extern void gtk_tool_button_set_stock_id(zx_value p0, zx_value p1);
extern void gtk_tool_button_set_use_underline(zx_value p0, zx_value p1);
extern double gtk_tool_item_get_ellipsize_mode(zx_value p0);
extern zx_value gtk_tool_item_get_expand(zx_value p0);
extern zx_value gtk_tool_item_get_homogeneous(zx_value p0);
extern double gtk_tool_item_get_icon_size(zx_value p0);
extern zx_value gtk_tool_item_get_is_important(zx_value p0);
extern double gtk_tool_item_get_orientation(zx_value p0);
extern zx_value gtk_tool_item_get_proxy_menu_item(zx_value p0, zx_value p1);
extern double gtk_tool_item_get_relief_style(zx_value p0);
extern double gtk_tool_item_get_text_alignment(zx_value p0);
extern double gtk_tool_item_get_text_orientation(zx_value p0);
extern zx_value gtk_tool_item_get_text_size_group(zx_value p0);
extern double gtk_tool_item_get_toolbar_style(zx_value p0);
extern zx_value gtk_tool_item_get_use_drag_window(zx_value p0);
extern zx_value gtk_tool_item_get_visible_horizontal(zx_value p0);
extern zx_value gtk_tool_item_get_visible_vertical(zx_value p0);
extern zx_value gtk_tool_item_group_get_collapsed(zx_value p0);
extern zx_value gtk_tool_item_group_get_drop_item(zx_value p0, double p1, double p2);
extern double gtk_tool_item_group_get_ellipsize(zx_value p0);
extern double gtk_tool_item_group_get_header_relief(zx_value p0);
extern double gtk_tool_item_group_get_item_position(zx_value p0, zx_value p1);
extern zx_value gtk_tool_item_group_get_label(zx_value p0);
extern zx_value gtk_tool_item_group_get_label_widget(zx_value p0);
extern double gtk_tool_item_group_get_n_items(zx_value p0);
extern zx_value gtk_tool_item_group_get_nth_item(zx_value p0, double p1);
extern void gtk_tool_item_group_insert(zx_value p0, zx_value p1, double p2);
extern zx_value gtk_tool_item_group_new(zx_value p0);
extern void gtk_tool_item_group_set_collapsed(zx_value p0, zx_value p1);
extern void gtk_tool_item_group_set_ellipsize(zx_value p0, double p1);
extern void gtk_tool_item_group_set_header_relief(zx_value p0, double p1);
extern void gtk_tool_item_group_set_item_position(zx_value p0, zx_value p1, double p2);
extern void gtk_tool_item_group_set_label(zx_value p0, zx_value p1);
extern void gtk_tool_item_group_set_label_widget(zx_value p0, zx_value p1);
extern zx_value gtk_tool_item_new(void);
extern void gtk_tool_item_rebuild_menu(zx_value p0);
extern zx_value gtk_tool_item_retrieve_proxy_menu_item(zx_value p0);
extern void gtk_tool_item_set_expand(zx_value p0, zx_value p1);
extern void gtk_tool_item_set_homogeneous(zx_value p0, zx_value p1);
extern void gtk_tool_item_set_is_important(zx_value p0, zx_value p1);
extern void gtk_tool_item_set_proxy_menu_item(zx_value p0, zx_value p1, zx_value p2);
extern void gtk_tool_item_set_tooltip_markup(zx_value p0, zx_value p1);
extern void gtk_tool_item_set_tooltip_text(zx_value p0, zx_value p1);
extern void gtk_tool_item_set_use_drag_window(zx_value p0, zx_value p1);
extern void gtk_tool_item_set_visible_horizontal(zx_value p0, zx_value p1);
extern void gtk_tool_item_set_visible_vertical(zx_value p0, zx_value p1);
extern void gtk_tool_item_toolbar_reconfigured(zx_value p0);
extern void gtk_tool_palette_add_drag_dest(zx_value p0, zx_value p1, double p2,
                                           double p3, double p4);
extern zx_value gtk_tool_palette_get_drag_item(zx_value p0, zx_value p1);
extern zx_value gtk_tool_palette_get_drag_target_group(void);
extern zx_value gtk_tool_palette_get_drag_target_item(void);
extern zx_value gtk_tool_palette_get_drop_group(zx_value p0, double p1, double p2);
extern zx_value gtk_tool_palette_get_drop_item(zx_value p0, double p1, double p2);
extern zx_value gtk_tool_palette_get_exclusive(zx_value p0, zx_value p1);
extern zx_value gtk_tool_palette_get_expand(zx_value p0, zx_value p1);
extern double gtk_tool_palette_get_group_position(zx_value p0, zx_value p1);
extern zx_value gtk_tool_palette_get_hadjustment(zx_value p0);
extern double gtk_tool_palette_get_icon_size(zx_value p0);
extern double gtk_tool_palette_get_style(zx_value p0);
extern zx_value gtk_tool_palette_get_vadjustment(zx_value p0);
extern zx_value gtk_tool_palette_new(void);
extern void gtk_tool_palette_set_drag_source(zx_value p0, double p1);
extern void gtk_tool_palette_set_exclusive(zx_value p0, zx_value p1, zx_value p2);
extern void gtk_tool_palette_set_expand(zx_value p0, zx_value p1, zx_value p2);
extern void gtk_tool_palette_set_group_position(zx_value p0, zx_value p1, double p2);
extern void gtk_tool_palette_set_icon_size(zx_value p0, double p1);
extern void gtk_tool_palette_set_style(zx_value p0, double p1);
extern void gtk_tool_palette_unset_icon_size(zx_value p0);
extern void gtk_tool_palette_unset_style(zx_value p0);
extern double gtk_tool_shell_get_ellipsize_mode(zx_value p0);
extern double gtk_tool_shell_get_icon_size(zx_value p0);
extern double gtk_tool_shell_get_orientation(zx_value p0);
extern double gtk_tool_shell_get_relief_style(zx_value p0);
extern double gtk_tool_shell_get_style(zx_value p0);
extern double gtk_tool_shell_get_text_alignment(zx_value p0);
extern double gtk_tool_shell_get_text_orientation(zx_value p0);
extern zx_value gtk_tool_shell_get_text_size_group(zx_value p0);
extern void gtk_tool_shell_rebuild_menu(zx_value p0);
extern double gtk_toolbar_get_drop_index(zx_value p0, double p1, double p2);
extern double gtk_toolbar_get_icon_size(zx_value p0);
extern double gtk_toolbar_get_item_index(zx_value p0, zx_value p1);
extern double gtk_toolbar_get_n_items(zx_value p0);
extern zx_value gtk_toolbar_get_nth_item(zx_value p0, double p1);
extern double gtk_toolbar_get_relief_style(zx_value p0);
extern zx_value gtk_toolbar_get_show_arrow(zx_value p0);
extern double gtk_toolbar_get_style(zx_value p0);
extern void gtk_toolbar_insert(zx_value p0, zx_value p1, double p2);
extern zx_value gtk_toolbar_new(void);
extern void gtk_toolbar_set_drop_highlight_item(zx_value p0, zx_value p1, double p2);
extern void gtk_toolbar_set_icon_size(zx_value p0, double p1);
extern void gtk_toolbar_set_show_arrow(zx_value p0, zx_value p1);
extern void gtk_toolbar_set_style(zx_value p0, double p1);
extern void gtk_toolbar_unset_icon_size(zx_value p0);
extern void gtk_toolbar_unset_style(zx_value p0);
extern void gtk_tooltip_set_custom(zx_value p0, zx_value p1);
extern void gtk_tooltip_set_icon(zx_value p0, zx_value p1);
extern void gtk_tooltip_set_icon_from_gicon(zx_value p0, zx_value p1, double p2);
extern void gtk_tooltip_set_icon_from_icon_name(zx_value p0, zx_value p1, double p2);
extern void gtk_tooltip_set_icon_from_stock(zx_value p0, zx_value p1, double p2);
extern void gtk_tooltip_set_markup(zx_value p0, zx_value p1);
extern void gtk_tooltip_set_text(zx_value p0, zx_value p1);
extern void gtk_tooltip_set_tip_area(zx_value p0, zx_value p1);
extern void gtk_tooltip_trigger_tooltip_query(zx_value p0);
extern zx_value gtk_toplevel_accessible_get_children(zx_value p0);
extern zx_value gtk_tree_drag_dest_drag_data_received(zx_value p0, zx_value p1,
                                                      zx_value p2);
extern zx_value gtk_tree_drag_dest_row_drop_possible(zx_value p0, zx_value p1,
                                                     zx_value p2);
extern zx_value gtk_tree_drag_source_drag_data_delete(zx_value p0, zx_value p1);
extern zx_value gtk_tree_drag_source_drag_data_get(zx_value p0, zx_value p1,
                                                   zx_value p2);
extern zx_value gtk_tree_drag_source_row_draggable(zx_value p0, zx_value p1);
extern zx_value gtk_tree_get_row_drag_data(zx_value p0);
extern void gtk_tree_model_filter_clear_cache(zx_value p0);
extern zx_value gtk_tree_model_filter_convert_child_iter_to_iter(zx_value p0,
                                                                 zx_value p1);
extern zx_value gtk_tree_model_filter_convert_child_path_to_path(zx_value p0,
                                                                 zx_value p1);
extern zx_value gtk_tree_model_filter_convert_iter_to_child_iter(zx_value p0,
                                                                 zx_value p1);
extern zx_value gtk_tree_model_filter_convert_path_to_child_path(zx_value p0,
                                                                 zx_value p1);
extern zx_value gtk_tree_model_filter_get_model(zx_value p0);
extern zx_value gtk_tree_model_filter_new(zx_value p0, zx_value p1);
extern void gtk_tree_model_filter_refilter(zx_value p0);
extern void gtk_tree_model_filter_set_modify_func(zx_value p0, double p1, zx_value p2,
                                                  zx_value p3, zx_value p4,
                                                  zx_value p5);
extern void gtk_tree_model_filter_set_visible_column(zx_value p0, double p1);
extern void gtk_tree_model_filter_set_visible_func(zx_value p0, zx_value p1,
                                                   zx_value p2, zx_value p3);
extern zx_value gtk_tree_model_get(zx_value p0, zx_value p1, zx_value p2);
extern double gtk_tree_model_get_flags(zx_value p0);
extern zx_value gtk_tree_model_get_valist(zx_value p0, zx_value p1, zx_value p2);
extern void gtk_tree_model_ref_node(zx_value p0, zx_value p1);
extern void gtk_tree_model_rows_reordered_with_length(zx_value p0, zx_value p1,
                                                      zx_value p2, zx_value p3,
                                                      double p4);
extern void gtk_tree_model_sort_clear_cache(zx_value p0);
extern zx_value gtk_tree_model_sort_convert_child_iter_to_iter(zx_value p0,
                                                               zx_value p1);
extern zx_value gtk_tree_model_sort_convert_child_path_to_path(zx_value p0,
                                                               zx_value p1);
extern zx_value gtk_tree_model_sort_convert_iter_to_child_iter(zx_value p0,
                                                               zx_value p1);
extern zx_value gtk_tree_model_sort_convert_path_to_child_path(zx_value p0,
                                                               zx_value p1);
extern zx_value gtk_tree_model_sort_get_model(zx_value p0);
extern zx_value gtk_tree_model_sort_iter_is_valid(zx_value p0, zx_value p1);
extern zx_value gtk_tree_model_sort_new_with_model(zx_value p0);
extern void gtk_tree_model_sort_reset_default_sort_func(zx_value p0);
extern void gtk_tree_model_unref_node(zx_value p0, zx_value p1);
extern void gtk_tree_path_free(zx_value p0);
extern zx_value gtk_tree_path_new_from_indices(zx_value p0);
extern void gtk_tree_row_reference_free(zx_value p0);
extern zx_value gtk_tree_selection_get_select_function(zx_value p0);
extern zx_value gtk_tree_selection_get_user_data(zx_value p0);
extern void gtk_tree_selection_set_select_function(zx_value p0, zx_value p1,
                                                   zx_value p2, zx_value p3);
extern zx_value gtk_tree_set_row_drag_data(zx_value p0, zx_value p1, zx_value p2);
extern zx_value gtk_tree_sortable_has_default_sort_func(zx_value p0);
extern zx_value gtk_tree_store_insert_with_values(zx_value p0, zx_value p1, double p2,
                                                  zx_value p3);
extern zx_value gtk_tree_store_new(double p0, zx_value p1);
extern void gtk_tree_store_set(zx_value p0, zx_value p1, zx_value p2);
extern void gtk_tree_store_set_valist(zx_value p0, zx_value p1, zx_value p2);
extern zx_value gtk_tree_view_column_cell_get_position(zx_value p0, zx_value p1);
extern zx_value gtk_tree_view_column_cell_get_size(zx_value p0, zx_value p1);
extern zx_value gtk_tree_view_column_cell_is_visible(zx_value p0);
extern void gtk_tree_view_column_focus_cell(zx_value p0, zx_value p1);
extern zx_value gtk_tree_view_column_new_with_area(zx_value p0);
extern void gtk_tree_view_column_queue_resize(zx_value p0);
extern void gtk_tree_view_column_set_attributes(zx_value p0, zx_value p1, zx_value p2,
                                                double p3);
extern void gtk_tree_view_columns_autosize(zx_value p0);
extern void gtk_tree_view_enable_model_drag_dest(zx_value p0, zx_value p1, double p2,
                                                 double p3);
extern void gtk_tree_view_enable_model_drag_source(zx_value p0, double p1, zx_value p2,
                                                   double p3, double p4);
extern zx_value gtk_tree_view_get_bin_window(zx_value p0);
extern zx_value gtk_tree_view_get_cell_area(zx_value p0, zx_value p1, zx_value p2);
extern zx_value gtk_tree_view_get_dest_row_at_pos(zx_value p0, double p1, double p2);
extern zx_value gtk_tree_view_get_drag_dest_row(zx_value p0);
extern zx_value gtk_tree_view_get_enable_search(zx_value p0);
extern zx_value gtk_tree_view_get_enable_tree_lines(zx_value p0);
extern zx_value gtk_tree_view_get_fixed_height_mode(zx_value p0);
extern double gtk_tree_view_get_grid_lines(zx_value p0);
extern zx_value gtk_tree_view_get_hadjustment(zx_value p0);
extern zx_value gtk_tree_view_get_hover_expand(zx_value p0);
extern zx_value gtk_tree_view_get_hover_selection(zx_value p0);
extern double gtk_tree_view_get_level_indentation(zx_value p0);
extern zx_value gtk_tree_view_get_reorderable(zx_value p0);
extern zx_value gtk_tree_view_get_row_separator_func(zx_value p0);
extern zx_value gtk_tree_view_get_rubber_banding(zx_value p0);
extern zx_value gtk_tree_view_get_rules_hint(zx_value p0);
extern double gtk_tree_view_get_search_column(zx_value p0);
extern zx_value gtk_tree_view_get_search_entry(zx_value p0);
extern zx_value gtk_tree_view_get_search_equal_func(zx_value p0);
extern zx_value gtk_tree_view_get_search_position_func(zx_value p0);
extern zx_value gtk_tree_view_get_show_expanders(zx_value p0);
extern double gtk_tree_view_get_tooltip_column(zx_value p0);
extern zx_value gtk_tree_view_get_tooltip_context(zx_value p0, double p1, double p2,
                                                  zx_value p3);
extern zx_value gtk_tree_view_get_vadjustment(zx_value p0);
extern zx_value gtk_tree_view_get_visible_rect(zx_value p0);
extern double gtk_tree_view_insert_column_with_attributes(zx_value p0, double p1,
                                                          zx_value p2, zx_value p3,
                                                          zx_value p4, double p5);
extern double gtk_tree_view_insert_column_with_data_func(zx_value p0, double p1,
                                                         zx_value p2, zx_value p3,
                                                         zx_value p4, zx_value p5,
                                                         zx_value p6);
extern zx_value gtk_tree_view_is_blank_at_pos(zx_value p0, double p1, double p2);
extern zx_value gtk_tree_view_is_rubber_banding_active(zx_value p0);
extern void gtk_tree_view_map_expanded_rows(zx_value p0, zx_value p1, zx_value p2);
extern void gtk_tree_view_scroll_to_cell(zx_value p0, zx_value p1, zx_value p2,
                                         zx_value p3, double p4, double p5);
extern void gtk_tree_view_scroll_to_point(zx_value p0, double p1, double p2);
extern void gtk_tree_view_set_column_drag_function(zx_value p0, zx_value p1,
                                                   zx_value p2, zx_value p3);
extern void gtk_tree_view_set_destroy_count_func(zx_value p0, zx_value p1, zx_value p2,
                                                 zx_value p3);
extern void gtk_tree_view_set_drag_dest_row(zx_value p0, zx_value p1, double p2);
extern void gtk_tree_view_set_enable_search(zx_value p0, zx_value p1);
extern void gtk_tree_view_set_enable_tree_lines(zx_value p0, zx_value p1);
extern void gtk_tree_view_set_fixed_height_mode(zx_value p0, zx_value p1);
extern void gtk_tree_view_set_grid_lines(zx_value p0, double p1);
extern void gtk_tree_view_set_hadjustment(zx_value p0, zx_value p1);
extern void gtk_tree_view_set_hover_expand(zx_value p0, zx_value p1);
extern void gtk_tree_view_set_hover_selection(zx_value p0, zx_value p1);
extern void gtk_tree_view_set_level_indentation(zx_value p0, double p1);
extern void gtk_tree_view_set_reorderable(zx_value p0, zx_value p1);
extern void gtk_tree_view_set_row_separator_func(zx_value p0, zx_value p1, zx_value p2,
                                                 zx_value p3);
extern void gtk_tree_view_set_rubber_banding(zx_value p0, zx_value p1);
extern void gtk_tree_view_set_rules_hint(zx_value p0, zx_value p1);
extern void gtk_tree_view_set_search_column(zx_value p0, double p1);
extern void gtk_tree_view_set_search_entry(zx_value p0, zx_value p1);
extern void gtk_tree_view_set_search_equal_func(zx_value p0, zx_value p1, zx_value p2,
                                                zx_value p3);
extern void gtk_tree_view_set_search_position_func(zx_value p0, zx_value p1,
                                                   zx_value p2, zx_value p3);
extern void gtk_tree_view_set_show_expanders(zx_value p0, zx_value p1);
extern void gtk_tree_view_set_tooltip_cell(zx_value p0, zx_value p1, zx_value p2,
                                           zx_value p3, zx_value p4);
extern void gtk_tree_view_set_tooltip_column(zx_value p0, double p1);
extern void gtk_tree_view_set_tooltip_row(zx_value p0, zx_value p1, zx_value p2);
extern void gtk_tree_view_set_vadjustment(zx_value p0, zx_value p1);
extern void gtk_tree_view_unset_rows_drag_dest(zx_value p0);
extern void gtk_tree_view_unset_rows_drag_source(zx_value p0);
extern zx_value gtk_true(void);
extern void gtk_ui_manager_add_ui(zx_value p0, double p1, zx_value p2, zx_value p3,
                                  zx_value p4, double p5, zx_value p6);
extern double gtk_ui_manager_add_ui_from_file(zx_value p0, zx_value p1);
extern double gtk_ui_manager_add_ui_from_string(zx_value p0, zx_value p1, double p2);
extern void gtk_ui_manager_ensure_update(zx_value p0);
extern zx_value gtk_ui_manager_get_accel_group(zx_value p0);
extern zx_value gtk_ui_manager_get_action(zx_value p0, zx_value p1);
extern zx_value gtk_ui_manager_get_action_groups(zx_value p0);
extern zx_value gtk_ui_manager_get_add_tearoffs(zx_value p0);
extern zx_value gtk_ui_manager_get_toplevels(zx_value p0, double p1);
extern zx_value gtk_ui_manager_get_ui(zx_value p0);
extern zx_value gtk_ui_manager_get_widget(zx_value p0, zx_value p1);
extern void gtk_ui_manager_insert_action_group(zx_value p0, zx_value p1, double p2);
extern zx_value gtk_ui_manager_new(void);
extern double gtk_ui_manager_new_merge_id(zx_value p0);
extern void gtk_ui_manager_remove_action_group(zx_value p0, zx_value p1);
extern void gtk_ui_manager_remove_ui(zx_value p0, double p1);
extern void gtk_ui_manager_set_add_tearoffs(zx_value p0, zx_value p1);
extern zx_value gtk_vbox_new(zx_value p0, zx_value p1);
extern zx_value gtk_vbutton_box_new(void);
extern zx_value gtk_viewport_get_hadjustment(zx_value p0);
extern double gtk_viewport_get_shadow_type(zx_value p0);
extern zx_value gtk_viewport_get_vadjustment(zx_value p0);
extern zx_value gtk_viewport_new(zx_value p0, zx_value p1);
extern void gtk_viewport_set_hadjustment(zx_value p0, zx_value p1);
extern void gtk_viewport_set_shadow_type(zx_value p0, double p1);
extern void gtk_viewport_set_vadjustment(zx_value p0, zx_value p1);
extern zx_value gtk_volume_button_new(void);
extern zx_value gtk_vpaned_new(void);
extern zx_value gtk_vscale_new(zx_value p0);
extern zx_value gtk_vscale_new_with_range(zx_value p0, zx_value p1, zx_value p2);
extern zx_value gtk_vscrollbar_new(zx_value p0);
extern zx_value gtk_vseparator_new(void);
extern void gtk_widget_add_accelerator(zx_value p0, zx_value p1, zx_value p2, double p3,
                                       double p4, double p5);
extern void gtk_widget_add_device_events(zx_value p0, zx_value p1, double p2);
extern void gtk_widget_add_events(zx_value p0, double p1);
extern void gtk_widget_add_mnemonic_label(zx_value p0, zx_value p1);
extern zx_value gtk_widget_can_activate_accel(zx_value p0, double p1);
extern zx_value gtk_widget_child_focus(zx_value p0, double p1);
extern void gtk_widget_child_notify(zx_value p0, zx_value p1);
extern zx_value gtk_widget_class_path(zx_value p0);
extern void gtk_widget_destroy(zx_value p0);
extern zx_value gtk_widget_event(zx_value p0, zx_value p1);
extern void gtk_widget_freeze_child_notify(zx_value p0);
extern zx_value gtk_widget_get_action_group(zx_value p0, zx_value p1);
extern double gtk_widget_get_allocated_baseline(zx_value p0);
extern zx_value gtk_widget_get_allocated_size(zx_value p0);
extern zx_value gtk_widget_get_ancestor(zx_value p0, zx_value p1);
extern zx_value gtk_widget_get_app_paintable(zx_value p0);
extern zx_value gtk_widget_get_can_default(zx_value p0);
extern zx_value gtk_widget_get_can_focus(zx_value p0);
extern zx_value gtk_widget_get_child_requisition(zx_value p0);
extern zx_value gtk_widget_get_child_visible(zx_value p0);
extern zx_value gtk_widget_get_clip(zx_value p0);
extern zx_value gtk_widget_get_clipboard(zx_value p0, zx_value p1);
extern zx_value gtk_widget_get_composite_name(zx_value p0);
extern double gtk_widget_get_default_direction(void);
extern zx_value gtk_widget_get_device_enabled(zx_value p0, zx_value p1);
extern zx_value gtk_widget_get_device_events(zx_value p0, zx_value p1);
extern double gtk_widget_get_direction(zx_value p0);
extern zx_value gtk_widget_get_display(zx_value p0);
extern zx_value gtk_widget_get_double_buffered(zx_value p0);
extern double gtk_widget_get_events(zx_value p0);
extern zx_value gtk_widget_get_focus_on_click(zx_value p0);
extern zx_value gtk_widget_get_font_map(zx_value p0);
extern zx_value gtk_widget_get_font_options(zx_value p0);
extern zx_value gtk_widget_get_has_tooltip(zx_value p0);
extern zx_value gtk_widget_get_has_window(zx_value p0);
extern zx_value gtk_widget_get_hexpand_set(zx_value p0);
extern zx_value gtk_widget_get_mapped(zx_value p0);
extern double gtk_widget_get_margin_left(zx_value p0);
extern double gtk_widget_get_margin_right(zx_value p0);
extern zx_value gtk_widget_get_name(zx_value p0);
extern zx_value gtk_widget_get_parent_window(zx_value p0);
extern zx_value gtk_widget_get_path(zx_value p0);
extern zx_value gtk_widget_get_pointer(zx_value p0);
extern zx_value gtk_widget_get_preferred_height_and_baseline_for_width(zx_value p0,
                                                                       double p1);
extern zx_value gtk_widget_get_preferred_height_for_width(zx_value p0, double p1);
extern zx_value gtk_widget_get_preferred_width_for_height(zx_value p0, double p1);
extern zx_value gtk_widget_get_realized(zx_value p0);
extern zx_value gtk_widget_get_receives_default(zx_value p0);
extern double gtk_widget_get_request_mode(zx_value p0);
extern zx_value gtk_widget_get_root_window(zx_value p0);
extern double gtk_widget_get_scale_factor(zx_value p0);
extern zx_value gtk_widget_get_screen(zx_value p0);
extern zx_value gtk_widget_get_settings(zx_value p0);
extern double gtk_widget_get_state(zx_value p0);
extern double gtk_widget_get_state_flags(zx_value p0);
extern zx_value gtk_widget_get_style_context(zx_value p0);
extern zx_value gtk_widget_get_support_multidevice(zx_value p0);
extern zx_value gtk_widget_get_tooltip_markup(zx_value p0);
extern zx_value gtk_widget_get_tooltip_text(zx_value p0);
extern zx_value gtk_widget_get_tooltip_window(zx_value p0);
extern zx_value gtk_widget_get_valign_with_baseline(zx_value p0);
extern zx_value gtk_widget_get_vexpand_set(zx_value p0);
extern zx_value gtk_widget_get_visual(zx_value p0);
extern zx_value gtk_widget_get_window(zx_value p0);
extern void gtk_widget_grab_default(zx_value p0);
extern void gtk_widget_grab_focus(zx_value p0);
extern zx_value gtk_widget_has_default(zx_value p0);
extern zx_value gtk_widget_has_focus(zx_value p0);
extern zx_value gtk_widget_has_grab(zx_value p0);
extern zx_value gtk_widget_has_screen(zx_value p0);
extern zx_value gtk_widget_has_visible_focus(zx_value p0);
extern zx_value gtk_widget_hide_on_delete(zx_value p0);
extern zx_value gtk_widget_in_destruction(zx_value p0);
extern void gtk_widget_input_shape_combine_region(zx_value p0, zx_value p1);
extern void gtk_widget_insert_action_group(zx_value p0, zx_value p1, zx_value p2);
extern zx_value gtk_widget_intersect(zx_value p0, zx_value p1);
extern zx_value gtk_widget_is_composited(zx_value p0);
extern zx_value gtk_widget_is_drawable(zx_value p0);
extern zx_value gtk_widget_is_focus(zx_value p0);
extern zx_value gtk_widget_is_toplevel(zx_value p0);
extern zx_value gtk_widget_list_accel_closures(zx_value p0);
extern zx_value gtk_widget_list_action_prefixes(zx_value p0);
extern zx_value gtk_widget_list_mnemonic_labels(zx_value p0);
extern void gtk_widget_map(zx_value p0);
extern zx_value gtk_widget_mnemonic_activate(zx_value p0, zx_value p1);
extern zx_value gtk_widget_path(zx_value p0);
extern double gtk_widget_path_append_for_widget(zx_value p0, zx_value p1);
extern double gtk_widget_path_append_type(zx_value p0, zx_value p1);
extern double gtk_widget_path_append_with_siblings(zx_value p0, zx_value p1, double p2);
extern zx_value gtk_widget_path_copy(zx_value p0);
extern void gtk_widget_path_free(zx_value p0);
extern zx_value gtk_widget_path_get_object_type(zx_value p0);
extern zx_value gtk_widget_path_has_parent(zx_value p0, zx_value p1);
extern zx_value gtk_widget_path_is_type(zx_value p0, zx_value p1);
extern void gtk_widget_path_iter_add_class(zx_value p0, double p1, zx_value p2);
extern void gtk_widget_path_iter_add_region(zx_value p0, double p1, zx_value p2,
                                            double p3);
extern void gtk_widget_path_iter_clear_classes(zx_value p0, double p1);
extern void gtk_widget_path_iter_clear_regions(zx_value p0, double p1);
extern zx_value gtk_widget_path_iter_get_name(zx_value p0, double p1);
extern zx_value gtk_widget_path_iter_get_object_name(zx_value p0, double p1);
extern zx_value gtk_widget_path_iter_get_object_type(zx_value p0, double p1);
extern zx_value gtk_widget_path_iter_get_sibling_index(zx_value p0, double p1);
extern zx_value gtk_widget_path_iter_get_siblings(zx_value p0, double p1);
extern zx_value gtk_widget_path_iter_get_state(zx_value p0, double p1);
extern zx_value gtk_widget_path_iter_has_class(zx_value p0, double p1, zx_value p2);
extern zx_value gtk_widget_path_iter_has_name(zx_value p0, double p1, zx_value p2);
extern zx_value gtk_widget_path_iter_has_qclass(zx_value p0, double p1, zx_value p2);
extern zx_value gtk_widget_path_iter_has_qname(zx_value p0, double p1, zx_value p2);
extern zx_value gtk_widget_path_iter_has_qregion(zx_value p0, double p1, zx_value p2);
extern zx_value gtk_widget_path_iter_has_region(zx_value p0, double p1, zx_value p2);
extern zx_value gtk_widget_path_iter_list_classes(zx_value p0, double p1);
extern zx_value gtk_widget_path_iter_list_regions(zx_value p0, double p1);
extern void gtk_widget_path_iter_remove_class(zx_value p0, double p1, zx_value p2);
extern void gtk_widget_path_iter_remove_region(zx_value p0, double p1, zx_value p2);
extern void gtk_widget_path_iter_set_name(zx_value p0, double p1, zx_value p2);
extern void gtk_widget_path_iter_set_object_name(zx_value p0, double p1, zx_value p2);
extern void gtk_widget_path_iter_set_object_type(zx_value p0, double p1, zx_value p2);
extern void gtk_widget_path_iter_set_state(zx_value p0, double p1, zx_value p2);
extern double gtk_widget_path_length(zx_value p0);
extern zx_value gtk_widget_path_new(void);
extern void gtk_widget_path_prepend_type(zx_value p0, zx_value p1);
extern zx_value gtk_widget_path_ref(zx_value p0);
extern zx_value gtk_widget_path_to_string(zx_value p0);
extern void gtk_widget_path_unref(zx_value p0);
extern void gtk_widget_queue_allocate(zx_value p0);
extern void gtk_widget_queue_compute_expand(zx_value p0);
extern void gtk_widget_queue_draw_area(zx_value p0, double p1, double p2, double p3,
                                       double p4);
extern void gtk_widget_queue_draw_region(zx_value p0, zx_value p1);
extern void gtk_widget_queue_resize(zx_value p0);
extern void gtk_widget_queue_resize_no_redraw(zx_value p0);
extern void gtk_widget_realize(zx_value p0);
extern void gtk_widget_register_window(zx_value p0, zx_value p1);
extern zx_value gtk_widget_remove_accelerator(zx_value p0, zx_value p1, double p2,
                                              double p3);
extern void gtk_widget_remove_mnemonic_label(zx_value p0, zx_value p1);
extern void gtk_widget_reparent(zx_value p0, zx_value p1);
extern void gtk_widget_reset_style(zx_value p0);
extern void gtk_widget_set_allocation(zx_value p0, zx_value p1);
extern void gtk_widget_set_app_paintable(zx_value p0, zx_value p1);
extern void gtk_widget_set_can_default(zx_value p0, zx_value p1);
extern void gtk_widget_set_can_focus(zx_value p0, zx_value p1);
extern void gtk_widget_set_child_visible(zx_value p0, zx_value p1);
extern void gtk_widget_set_clip(zx_value p0, zx_value p1);
extern void gtk_widget_set_composite_name(zx_value p0, zx_value p1);
extern void gtk_widget_set_default_direction(double p0);
extern void gtk_widget_set_device_enabled(zx_value p0, zx_value p1, zx_value p2);
extern void gtk_widget_set_device_events(zx_value p0, zx_value p1, zx_value p2);
extern void gtk_widget_set_direction(zx_value p0, double p1);
extern void gtk_widget_set_double_buffered(zx_value p0, zx_value p1);
extern void gtk_widget_set_events(zx_value p0, double p1);
extern void gtk_widget_set_focus_on_click(zx_value p0, zx_value p1);
extern void gtk_widget_set_font_map(zx_value p0, zx_value p1);
extern void gtk_widget_set_font_options(zx_value p0, zx_value p1);
extern void gtk_widget_set_has_tooltip(zx_value p0, zx_value p1);
extern void gtk_widget_set_has_window(zx_value p0, zx_value p1);
extern void gtk_widget_set_hexpand_set(zx_value p0, zx_value p1);
extern void gtk_widget_set_mapped(zx_value p0, zx_value p1);
extern void gtk_widget_set_margin_left(zx_value p0, double p1);
extern void gtk_widget_set_margin_right(zx_value p0, double p1);
extern void gtk_widget_set_name(zx_value p0, zx_value p1);
extern void gtk_widget_set_parent(zx_value p0, zx_value p1);
extern void gtk_widget_set_parent_window(zx_value p0, zx_value p1);
extern void gtk_widget_set_realized(zx_value p0, zx_value p1);
extern void gtk_widget_set_receives_default(zx_value p0, zx_value p1);
extern void gtk_widget_set_redraw_on_allocate(zx_value p0, zx_value p1);
extern void gtk_widget_set_state(zx_value p0, double p1);
extern void gtk_widget_set_state_flags(zx_value p0, double p1, zx_value p2);
extern void gtk_widget_set_support_multidevice(zx_value p0, zx_value p1);
extern void gtk_widget_set_tooltip_markup(zx_value p0, zx_value p1);
extern void gtk_widget_set_tooltip_text(zx_value p0, zx_value p1);
extern void gtk_widget_set_tooltip_window(zx_value p0, zx_value p1);
extern void gtk_widget_set_vexpand_set(zx_value p0, zx_value p1);
extern void gtk_widget_set_visual(zx_value p0, zx_value p1);
extern void gtk_widget_set_window(zx_value p0, zx_value p1);
extern void gtk_widget_shape_combine_region(zx_value p0, zx_value p1);
extern void gtk_widget_show_now(zx_value p0);
extern void gtk_widget_size_allocate_with_baseline(zx_value p0, zx_value p1, double p2);
extern zx_value gtk_widget_size_request(zx_value p0);
extern zx_value gtk_widget_style_get(zx_value p0, zx_value p1);
extern zx_value gtk_widget_style_get_property(zx_value p0, zx_value p1);
extern zx_value gtk_widget_style_get_valist(zx_value p0, zx_value p1);
extern void gtk_widget_thaw_child_notify(zx_value p0);
extern zx_value gtk_widget_translate_coordinates(zx_value p0, zx_value p1, double p2,
                                                 double p3);
extern void gtk_widget_trigger_tooltip_query(zx_value p0);
extern void gtk_widget_unmap(zx_value p0);
extern void gtk_widget_unparent(zx_value p0);
extern void gtk_widget_unrealize(zx_value p0);
extern void gtk_widget_unregister_window(zx_value p0, zx_value p1);
extern void gtk_widget_unset_state_flags(zx_value p0, double p1);
extern zx_value gtk_window_activate_default(zx_value p0);
extern zx_value gtk_window_activate_focus(zx_value p0);
extern zx_value gtk_window_activate_key(zx_value p0, zx_value p1);
extern void gtk_window_add_accel_group(zx_value p0, zx_value p1);
extern void gtk_window_add_mnemonic(zx_value p0, double p1, zx_value p2);
extern void gtk_window_close(zx_value p0);
extern void gtk_window_deiconify(zx_value p0);
extern void gtk_window_fullscreen(zx_value p0);
extern void gtk_window_fullscreen_on_monitor(zx_value p0, double p1);
extern zx_value gtk_window_get_accept_focus(zx_value p0);
extern zx_value gtk_window_get_application(zx_value p0);
extern zx_value gtk_window_get_attached_to(zx_value p0);
extern zx_value gtk_window_get_decorated(zx_value p0);
extern zx_value gtk_window_get_default_icon_list(void);
extern zx_value gtk_window_get_default_icon_name(void);
extern zx_value gtk_window_get_default_widget(zx_value p0);
extern zx_value gtk_window_get_deletable(zx_value p0);
extern zx_value gtk_window_get_destroy_with_parent(zx_value p0);
extern zx_value gtk_window_get_focus(zx_value p0);
extern zx_value gtk_window_get_focus_on_map(zx_value p0);
extern zx_value gtk_window_get_focus_visible(zx_value p0);
extern double gtk_window_get_gravity(zx_value p0);
extern zx_value gtk_window_get_group(zx_value p0);
extern zx_value gtk_window_get_has_resize_grip(zx_value p0);
extern zx_value gtk_window_get_hide_titlebar_when_maximized(zx_value p0);
extern zx_value gtk_window_get_icon(zx_value p0);
extern zx_value gtk_window_get_icon_list(zx_value p0);
extern zx_value gtk_window_get_icon_name(zx_value p0);
extern double gtk_window_get_mnemonic_modifier(zx_value p0);
extern zx_value gtk_window_get_mnemonics_visible(zx_value p0);
extern zx_value gtk_window_get_modal(zx_value p0);
extern double gtk_window_get_opacity(zx_value p0);
extern zx_value gtk_window_get_position(zx_value p0);
extern zx_value gtk_window_get_resizable(zx_value p0);
extern zx_value gtk_window_get_role(zx_value p0);
extern zx_value gtk_window_get_screen(zx_value p0);
extern zx_value gtk_window_get_size(zx_value p0);
extern zx_value gtk_window_get_skip_pager_hint(zx_value p0);
extern zx_value gtk_window_get_skip_taskbar_hint(zx_value p0);
extern zx_value gtk_window_get_titlebar(zx_value p0);
extern zx_value gtk_window_get_transient_for(zx_value p0);
extern double gtk_window_get_type_hint(zx_value p0);
extern zx_value gtk_window_get_urgency_hint(zx_value p0);
extern void gtk_window_group_add_window(zx_value p0, zx_value p1);
extern zx_value gtk_window_group_get_current_grab(zx_value p0);
extern zx_value gtk_window_group_list_windows(zx_value p0);
extern zx_value gtk_window_group_new(void);
extern void gtk_window_group_remove_window(zx_value p0, zx_value p1);
extern zx_value gtk_window_has_group(zx_value p0);
extern zx_value gtk_window_has_toplevel_focus(zx_value p0);
extern void gtk_window_iconify(zx_value p0);
extern zx_value gtk_window_is_active(zx_value p0);
extern zx_value gtk_window_is_maximized(zx_value p0);
extern zx_value gtk_window_list_toplevels(void);
extern void gtk_window_maximize(zx_value p0);
extern zx_value gtk_window_mnemonic_activate(zx_value p0, double p1, double p2);
extern void gtk_window_move(zx_value p0, double p1, double p2);
extern void gtk_window_present(zx_value p0);
extern void gtk_window_present_with_time(zx_value p0, double p1);
extern zx_value gtk_window_propagate_key_event(zx_value p0, zx_value p1);
extern void gtk_window_remove_accel_group(zx_value p0, zx_value p1);
extern void gtk_window_remove_mnemonic(zx_value p0, double p1, zx_value p2);
extern void gtk_window_resize(zx_value p0, double p1, double p2);
extern void gtk_window_set_accept_focus(zx_value p0, zx_value p1);
extern void gtk_window_set_application(zx_value p0, zx_value p1);
extern void gtk_window_set_attached_to(zx_value p0, zx_value p1);
extern void gtk_window_set_decorated(zx_value p0, zx_value p1);
extern void gtk_window_set_default(zx_value p0, zx_value p1);
extern void gtk_window_set_default_icon(zx_value p0);
extern void gtk_window_set_default_icon_list(zx_value p0);
extern void gtk_window_set_default_icon_name(zx_value p0);
extern void gtk_window_set_deletable(zx_value p0, zx_value p1);
extern void gtk_window_set_destroy_with_parent(zx_value p0, zx_value p1);
extern void gtk_window_set_focus(zx_value p0, zx_value p1);
extern void gtk_window_set_focus_on_map(zx_value p0, zx_value p1);
extern void gtk_window_set_focus_visible(zx_value p0, zx_value p1);
extern void gtk_window_set_gravity(zx_value p0, double p1);
extern void gtk_window_set_has_resize_grip(zx_value p0, zx_value p1);
extern void gtk_window_set_has_user_ref_count(zx_value p0, zx_value p1);
extern void gtk_window_set_hide_titlebar_when_maximized(zx_value p0, zx_value p1);
extern void gtk_window_set_icon(zx_value p0, zx_value p1);
extern void gtk_window_set_icon_list(zx_value p0, zx_value p1);
extern void gtk_window_set_icon_name(zx_value p0, zx_value p1);
extern void gtk_window_set_keep_above(zx_value p0, zx_value p1);
extern void gtk_window_set_keep_below(zx_value p0, zx_value p1);
extern void gtk_window_set_mnemonic_modifier(zx_value p0, double p1);
extern void gtk_window_set_mnemonics_visible(zx_value p0, zx_value p1);
extern void gtk_window_set_modal(zx_value p0, zx_value p1);
extern void gtk_window_set_opacity(zx_value p0, double p1);
extern void gtk_window_set_position(zx_value p0, zx_value p1);
extern void gtk_window_set_resizable(zx_value p0, zx_value p1);
extern void gtk_window_set_role(zx_value p0, zx_value p1);
extern void gtk_window_set_screen(zx_value p0, zx_value p1);
extern void gtk_window_set_skip_pager_hint(zx_value p0, zx_value p1);
extern void gtk_window_set_skip_taskbar_hint(zx_value p0, zx_value p1);
extern void gtk_window_set_startup_id(zx_value p0, zx_value p1);
extern void gtk_window_set_titlebar(zx_value p0, zx_value p1);
extern void gtk_window_set_transient_for(zx_value p0, zx_value p1);
extern void gtk_window_set_type_hint(zx_value p0, double p1);
extern void gtk_window_set_urgency_hint(zx_value p0, zx_value p1);
extern void gtk_window_set_wmclass(zx_value p0, zx_value p1, zx_value p2);
extern void gtk_window_stick(zx_value p0);
extern void gtk_window_unfullscreen(zx_value p0);
extern void gtk_window_unmaximize(zx_value p0);
extern void gtk_window_unstick(zx_value p0);
// End declarations
extern double ATK_ROLE_DRAWING_AREA;
extern double ATK_ROLE_FILLER;
extern double ATK_ROLE_FRAME;
extern double ATK_ROLE_ICON;
extern double ATK_ROLE_LABEL;
extern double ATK_ROLE_LAYERED_PANE;
extern double ATK_ROLE_PUSH_BUTTON;
extern double ATK_ROLE_TABLE;
extern double ATK_ROLE_TABLE_CELL;
extern double ATK_ROLE_TABLE_COLUMN_HEADER;
extern double ATK_ROLE_TEXT;
extern double ATK_ROLE_TOGGLE_BUTTON;
extern double ATK_ROLE_TREE_TABLE;
extern double ATK_STATE_CHECKED;
extern double ATK_STATE_DEFUNCT;
extern double ATK_STATE_EDITABLE;
extern double ATK_STATE_ENABLED;
extern double ATK_STATE_EXPANDABLE;
extern double ATK_STATE_EXPANDED;
extern double ATK_STATE_FOCUSABLE;
extern double ATK_STATE_FOCUSED;
extern double ATK_STATE_HORIZONTAL;
extern double ATK_STATE_MULTI_LINE;
extern double ATK_STATE_RESIZABLE;
extern double ATK_STATE_SELECTABLE;
extern double ATK_STATE_SELECTED;
extern double ATK_STATE_SENSITIVE;
extern double ATK_STATE_SHOWING;
extern double ATK_STATE_SINGLE_LINE;
extern double ATK_STATE_TRANSIENT;
extern double ATK_STATE_VERTICAL;
extern double ATK_STATE_VISIBLE;
extern double ATK_STATE_MANAGES_DESCENDANTS;
extern double ATK_RELATION_LABEL_FOR;
extern double ATK_RELATION_LABELLED_BY;
extern double ATK_RELATION_NODE_CHILD_OF;
extern double ATK_RELATION_NODE_PARENT_OF;
extern zx_value gtk_widget_get_accessible(zx_value w);
extern zx_value gtk_accessible_get_widget(zx_value a);
extern void gtk_label_set_mnemonic_widget(zx_value label, zx_value v);
extern zx_value gtk_label_get_mnemonic_widget(zx_value label);
extern zx_value atk_get_root(void);
extern zx_value atk_relation_new(zx_value targets, double n, double type);
extern void atk_relation_set_add(zx_value set, zx_value relation);
extern zx_value atk_relation_set_new(void);
extern zx_value atk_table_cell_get_position(zx_value p0);
extern zx_value atk_table_cell_get_column_header_cells(zx_value p0);
extern zx_value atk_table_cell_get_row_header_cells(zx_value p0);
extern zx_value atk_table_cell_get_table(zx_value p0);
extern double atk_table_cell_get_row_span(zx_value p0);
extern double atk_table_cell_get_column_span(zx_value p0);
extern zx_value atk_table_cell_get_row_column_span(zx_value p0);
extern void atk_object_set_parent(zx_value p0, zx_value p1);
extern zx_value atk_object_get_name(zx_value a);
extern void atk_object_set_name(zx_value a, zx_value x);
extern zx_value atk_object_get_description(zx_value a);
extern void atk_object_set_description(zx_value a, zx_value x);
extern double atk_object_get_role(zx_value a);
extern void atk_object_set_role(zx_value a, double role);
extern zx_value atk_object_get_parent(zx_value a);
extern double atk_object_get_index_in_parent(zx_value a);
extern double atk_object_get_n_accessible_children(zx_value a);
extern zx_value atk_object_ref_accessible_child(zx_value a, double index);
extern zx_value atk_object_ref_state_set(zx_value a);
extern zx_value atk_object_ref_relation_set(zx_value a);
extern zx_value atk_state_set_contains_state(zx_value states, double state);
extern zx_value atk_text_get_text(zx_value a, double start, double end);
extern double atk_text_get_character_count(zx_value a);
extern double atk_relation_set_get_n_relations(zx_value set);
extern zx_value atk_relation_set_get_relation(zx_value set, double i);
extern zx_value atk_relation_set_get_relation_by_type(zx_value set, double type);
extern zx_value atk_relation_set_contains(zx_value set, double type);
extern zx_value atk_relation_get_target(zx_value r);
extern double atk_relation_get_relation_type(zx_value r);
extern double atk_table_get_n_rows(zx_value a);
extern double atk_table_get_n_columns(zx_value a);
extern double atk_table_get_index_at(zx_value a, double r, double c);
extern double atk_table_get_row_at_index(zx_value a, double i);
extern double atk_table_get_column_at_index(zx_value a, double i);
extern zx_value atk_table_ref_at(zx_value a, double r, double c);
extern zx_value atk_table_get_column_header(zx_value a, double c);
extern zx_value atk_table_is_row_selected(zx_value a, double i);
extern zx_value atk_table_add_row_selection(zx_value a, double i);
extern zx_value atk_table_remove_row_selection(zx_value a, double i);
extern double atk_selection_get_selection_count(zx_value a);
extern zx_value atk_selection_ref_selection(zx_value a, double i);
extern zx_value atk_selection_is_child_selected(zx_value a, double i);
extern zx_value atk_selection_add_selection(zx_value a, double i);
extern zx_value atk_selection_remove_selection(zx_value a, double i);
extern zx_value atk_selection_clear_selection(zx_value a);
extern zx_value atk_selection_select_all_selection(zx_value a);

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
extern void gtk_icon_view_select_path(zx_value v, zx_value i);
extern void gtk_icon_view_unselect_path(zx_value v, zx_value i);
extern void gtk_icon_view_select_all(zx_value v);
extern void gtk_icon_view_unselect_all(zx_value v);
extern zx_value gtk_icon_view_get_selected_items(zx_value v);
extern zx_value gtk_icon_view_path_is_selected(zx_value v, zx_value i);
extern double gtk_icon_view_get_selection_mode(zx_value v);
extern void gtk_icon_view_set_selection_mode(zx_value v, double m);
extern void gtk_tree_selection_select_path(zx_value v, zx_value i);
extern void gtk_tree_selection_unselect_path(zx_value v, zx_value i);
extern void gtk_tree_selection_select_all(zx_value v);
extern void gtk_tree_selection_unselect_all(zx_value v);
extern zx_value gtk_tree_selection_get_selected_rows(zx_value v);
extern zx_value gtk_tree_selection_path_is_selected(zx_value v, zx_value i);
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

extern void gtk_tree_selection_select_range(zx_value v, zx_value first, zx_value last);
extern void gtk_tree_selection_unselect_range(zx_value v, zx_value first,
                                              zx_value last);
extern zx_value gtk_tree_selection_get_selected(zx_value v);
extern zx_value gtk_tree_selection_get_tree_view(zx_value v);
extern void gtk3_set_row_cells(zx_value v, zx_value path, zx_value cells);
extern void gtk3_clear_rows(zx_value v);
extern void gtk3_rubberband_begin(zx_value v, double x, double y, zx_value additive);
extern void gtk3_rubberband_update(zx_value v, double x, double y);
extern void gtk3_rubberband_end(zx_value v);
extern void gtk3_set_scroll_offsets(zx_value v, double x, double y, double header);
extern zx_value gtk_icon_view_convert_widget_to_bin_window_coords(zx_value v, double x,
                                                                  double y);
extern zx_value gtk_tree_view_get_background_area(zx_value v, zx_value path,
                                                  zx_value cell);
extern zx_value gtk_icon_view_get_cell_rect(zx_value v, zx_value path, zx_value cell);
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

extern zx_value gtk_widget_get_parent(zx_value v);
extern zx_value gtk_widget_get_toplevel(zx_value v);
extern zx_value gtk_widget_is_ancestor(zx_value v, zx_value candidate);
extern zx_value gtk_widget_is_sensitive(zx_value v);
extern zx_value gtk_widget_is_visible(zx_value v);
extern zx_value gtk_container_get_children(zx_value v);
extern void gtk_container_add(zx_value v, zx_value child);
extern void gtk_container_remove(zx_value v, zx_value child);
extern void gtk_widget_show_all(zx_value v);
extern zx_value gtk_widget_get_no_show_all(zx_value v);
extern void gtk_widget_set_no_show_all(zx_value v, zx_value state);
extern void gtk_widget_set_opacity(zx_value v, double x);
extern double gtk_widget_get_opacity(zx_value v);
extern zx_value gtk_box_new(double orientation, double spacing);
extern zx_value gtk_label_new(zx_value text);
extern zx_value gtk_entry_new(void);
extern zx_value gtk_button_new(void);
extern zx_value gtk_button_new_with_label(zx_value text);
extern zx_value gtk_toggle_button_new(void);
extern zx_value gtk_toggle_button_new_with_label(zx_value text);
extern void gtk_button_clicked(zx_value v);
extern zx_value gtk_adjustment_new(double x, double low, double high, double step,
                                   double page, double size);
extern void gtk_adjustment_configure(zx_value a, double x, double low, double high,
                                     double step, double page, double size);
extern void gtk_adjustment_set_value(zx_value a, double x);
extern void gtk_adjustment_clamp_page(zx_value a, double first, double last);
extern double gtk_adjustment_get_minimum_increment(zx_value a);
extern zx_value gtk_label_get_text(zx_value v);
extern void gtk_label_set_text(zx_value v, zx_value text);
extern zx_value gtk_entry_get_text(zx_value v);
extern void gtk_entry_set_text(zx_value v, zx_value text);
extern zx_value gtk_button_get_label(zx_value v);
extern void gtk_button_set_label(zx_value v, zx_value text);
extern double gtk_box_get_spacing(zx_value v);
extern void gtk_box_set_spacing(zx_value v, double x);
extern zx_value gtk_box_get_homogeneous(zx_value v);
extern void gtk_box_set_homogeneous(zx_value v, zx_value x);
extern double gtk_orientable_get_orientation(zx_value v);
extern void gtk_orientable_set_orientation(zx_value v, double x);
extern zx_value gtk_toggle_button_get_active(zx_value v);
extern void gtk_toggle_button_set_active(zx_value v, zx_value x);
extern double gtk_adjustment_get_lower(zx_value v);
extern void gtk_adjustment_set_lower(zx_value v, double x);
extern double gtk_adjustment_get_upper(zx_value v);
extern void gtk_adjustment_set_upper(zx_value v, double x);
extern double gtk_adjustment_get_value(zx_value v);
extern double gtk_adjustment_get_page_size(zx_value v);
extern void gtk_adjustment_set_page_size(zx_value v, double x);
extern double gtk_adjustment_get_page_increment(zx_value v);
extern void gtk_adjustment_set_page_increment(zx_value v, double x);
extern double gtk_adjustment_get_step_increment(zx_value v);
extern void gtk_adjustment_set_step_increment(zx_value v, double x);
extern double GTK_ORIENTATION_HORIZONTAL;
extern double GTK_ORIENTATION_VERTICAL;

extern zx_value gtk_tree_path_new(void);
extern zx_value gtk_tree_path_new_first(void);
extern zx_value gtk_tree_path_copy(zx_value path);
extern zx_value gtk_tree_path_get_indices(zx_value path);
extern double gtk_tree_path_get_depth(zx_value path);
extern zx_value gtk_tree_path_new_from_indicesv(zx_value indices, double length);
extern zx_value gtk_tree_path_new_from_string(zx_value text);
extern zx_value gtk_tree_path_to_string(zx_value path);
extern void gtk_tree_path_append_index(zx_value path, double index);
extern void gtk_tree_path_prepend_index(zx_value path, double index);
extern void gtk_tree_path_next(zx_value path);
extern zx_value gtk_tree_path_prev(zx_value path);
extern zx_value gtk_tree_path_up(zx_value path);
extern void gtk_tree_path_down(zx_value path);
extern double gtk_tree_path_compare(zx_value a, zx_value b);
extern zx_value gtk_tree_path_is_ancestor(zx_value a, zx_value b);
extern zx_value gtk_tree_path_is_descendant(zx_value a, zx_value b);
extern zx_value gtk_tree_iter_copy(zx_value iter);
extern zx_value gtk_tree_row_reference_new(zx_value m, zx_value path);
extern zx_value gtk_tree_row_reference_copy(zx_value iter);
extern zx_value gtk_tree_row_reference_get_path(zx_value ref);
extern zx_value gtk_tree_row_reference_get_model(zx_value ref);
extern zx_value gtk_tree_row_reference_valid(zx_value ref);
extern zx_value gtk_tree_model_get_iter(zx_value m, zx_value path);
extern zx_value gtk_tree_model_get_iter_from_string(zx_value m, zx_value text);
extern zx_value gtk_tree_model_get_iter_first(zx_value m);
extern zx_value gtk_tree_model_get_value(zx_value m, zx_value it, double col);
extern zx_value gtk_tree_model_get_path(zx_value m, zx_value it);
extern zx_value gtk_tree_model_get_string_from_iter(zx_value m, zx_value it);
extern zx_value gtk_tree_model_get_column_type(zx_value m, double col);
extern double gtk_tree_model_get_n_columns(zx_value m);
extern zx_value gtk_tree_model_iter_children(zx_value m, zx_value it);
extern double gtk_tree_model_iter_n_children(zx_value m, zx_value it);
extern zx_value gtk_tree_model_iter_nth_child(zx_value m, zx_value parent_iter,
                                              double i);
extern zx_value gtk_tree_model_iter_has_child(zx_value m, zx_value it);
extern zx_value gtk_tree_model_iter_parent(zx_value m, zx_value it);
extern zx_value gtk_tree_model_iter_previous(zx_value m, zx_value it);
extern zx_value gtk_tree_model_iter_next(zx_value m, zx_value it);
extern void gtk_tree_store_set_value(zx_value m, zx_value it, double col,
                                     zx_value value);
extern void gtk_tree_store_set_valuesv(zx_value m, zx_value it, zx_value cols,
                                       zx_value values, double n);
extern zx_value gtk_tree_store_iter_is_valid(zx_value m, zx_value iter);
extern zx_value gtk_tree_store_remove(zx_value m, zx_value it);
extern void gtk_tree_store_clear(zx_value m);
extern void gtk_tree_store_swap(zx_value m, zx_value a, zx_value b);
extern zx_value gtk_tree_store_append(zx_value m, zx_value it);
extern zx_value gtk_tree_store_prepend(zx_value m, zx_value it);
extern void gtk_tree_store_reorder(zx_value m, zx_value it, zx_value order);
extern void gtk_list_store_set_value(zx_value m, zx_value it, double col,
                                     zx_value value);
extern void gtk_list_store_set_valuesv(zx_value m, zx_value it, zx_value cols,
                                       zx_value values, double n);
extern zx_value gtk_list_store_iter_is_valid(zx_value m, zx_value iter);
extern zx_value gtk_list_store_remove(zx_value m, zx_value it);
extern void gtk_list_store_clear(zx_value m);
extern void gtk_list_store_swap(zx_value m, zx_value a, zx_value b);
extern zx_value gtk_list_store_append(zx_value m);
extern zx_value gtk_list_store_prepend(zx_value m);
extern void gtk_list_store_reorder(zx_value m, zx_value order);
extern zx_value gtk_tree_store_newv(double n, zx_value types);
extern zx_value gtk_tree_store_insert(zx_value m, zx_value parent_iter, double pos);
extern zx_value gtk_tree_store_is_ancestor(zx_value m, zx_value it, zx_value child);
extern double gtk_tree_store_iter_depth(zx_value m, zx_value it);
extern zx_value gtk_list_store_newv(double n, zx_value types);
extern zx_value gtk_list_store_insert(zx_value m, double pos);
extern zx_value gtk_tree_view_new_with_model(zx_value m);
extern zx_value gtk_tree_view_get_model(zx_value v);
extern void gtk_tree_view_set_model(zx_value v, zx_value m);
extern zx_value gtk_icon_view_new_with_model(zx_value m);
extern zx_value gtk_icon_view_get_model(zx_value v);
extern void gtk_icon_view_set_model(zx_value v, zx_value m);
extern void gtk_tree_view_expand_all(zx_value v);
extern void gtk_tree_view_collapse_all(zx_value v);
extern void gtk_tree_view_expand_to_path(zx_value v, zx_value path);
extern zx_value gtk_tree_view_expand_row(zx_value v, zx_value path, zx_value deep);
extern zx_value gtk_tree_view_collapse_row(zx_value v, zx_value path);
extern zx_value gtk_tree_view_row_expanded(zx_value v, zx_value path);
extern void gtk_tree_selection_select_iter(zx_value v, zx_value it);
extern void gtk_tree_selection_unselect_iter(zx_value v, zx_value it);
extern zx_value gtk_tree_selection_iter_is_selected(zx_value v, zx_value it);
extern double GTK_TREE_MODEL_ITERS_PERSIST;
extern double GTK_TREE_MODEL_LIST_ONLY;

extern void gtk_tree_model_foreach(zx_value m, zx_value callback, zx_value data);
extern void gtk_tree_selection_selected_foreach(zx_value v, zx_value callback,
                                                zx_value data);
extern void gtk_icon_view_selected_foreach(zx_value v, zx_value callback,
                                           zx_value data);
extern zx_value gtk_tree_path_get_indices_with_depth(zx_value path);
extern zx_value gtk_tree_store_insert_before(zx_value m, zx_value p, zx_value sibling);
extern zx_value gtk_tree_store_insert_after(zx_value m, zx_value p, zx_value sibling);
extern zx_value gtk_tree_store_insert_with_valuesv(zx_value m, zx_value p,
                                                   double position, zx_value cols,
                                                   zx_value values, double n);
extern void gtk_tree_store_move_before(zx_value m, zx_value it, zx_value sibling);
extern void gtk_tree_store_move_after(zx_value m, zx_value it, zx_value sibling);
extern void gtk_tree_store_set_column_types(zx_value m, double count, zx_value types);
extern zx_value gtk_list_store_insert_before(zx_value m, zx_value sibling);
extern zx_value gtk_list_store_insert_after(zx_value m, zx_value sibling);
extern zx_value gtk_list_store_insert_with_valuesv(zx_value m, double position,
                                                   zx_value cols, zx_value values,
                                                   double n);
extern void gtk_list_store_move_before(zx_value m, zx_value it, zx_value sibling);
extern void gtk_list_store_move_after(zx_value m, zx_value it, zx_value sibling);
extern void gtk_list_store_set_column_types(zx_value m, double count, zx_value types);

extern zx_value gtk_tree_view_column_new(void);
extern zx_value gtk_tree_view_column_get_title(zx_value c);
extern void gtk_tree_view_column_set_title(zx_value c, zx_value x);
extern double gtk_tree_view_column_get_alignment(zx_value c);
extern void gtk_tree_view_column_set_alignment(zx_value c, double x);
extern zx_value gtk_tree_view_column_get_visible(zx_value c);
extern void gtk_tree_view_column_set_visible(zx_value c, zx_value x);
extern zx_value gtk_tree_view_column_get_expand(zx_value c);
extern void gtk_tree_view_column_set_expand(zx_value c, zx_value x);
extern zx_value gtk_tree_view_column_get_resizable(zx_value c);
extern void gtk_tree_view_column_set_resizable(zx_value c, zx_value x);
extern double gtk_tree_view_column_get_sizing(zx_value c);
extern void gtk_tree_view_column_set_sizing(zx_value c, double x);
extern zx_value gtk_tree_view_column_get_clickable(zx_value c);
extern void gtk_tree_view_column_set_clickable(zx_value c, zx_value x);
extern zx_value gtk_tree_view_column_get_reorderable(zx_value c);
extern void gtk_tree_view_column_set_reorderable(zx_value c, zx_value x);
extern zx_value gtk_tree_view_column_get_sort_indicator(zx_value c);
extern void gtk_tree_view_column_set_sort_indicator(zx_value c, zx_value x);
extern double gtk_tree_view_column_get_sort_order(zx_value c);
extern void gtk_tree_view_column_set_sort_order(zx_value c, double x);
extern double gtk_tree_view_column_get_sort_column_id(zx_value c);
extern void gtk_tree_view_column_set_sort_column_id(zx_value c, double x);
extern double gtk_tree_view_column_get_min_width(zx_value c);
extern void gtk_tree_view_column_set_min_width(zx_value c, double x);
extern double gtk_tree_view_column_get_max_width(zx_value c);
extern void gtk_tree_view_column_set_max_width(zx_value c, double x);
extern double gtk_tree_view_column_get_fixed_width(zx_value c);
extern void gtk_tree_view_column_set_fixed_width(zx_value c, double x);
extern double gtk_tree_view_column_get_spacing(zx_value c);
extern void gtk_tree_view_column_set_spacing(zx_value c, double x);
extern zx_value gtk_tree_view_column_get_tree_view(zx_value c);
extern zx_value gtk_tree_view_column_get_widget(zx_value c);
extern void gtk_tree_view_column_set_widget(zx_value c, zx_value x);
extern double gtk_tree_view_get_n_columns(zx_value v);
extern zx_value gtk_tree_view_get_column(zx_value v, double i);
extern zx_value gtk_tree_view_get_columns(zx_value v);
extern double gtk_tree_view_insert_column(zx_value v, zx_value column, double position);
extern double gtk_tree_view_append_column(zx_value v, zx_value c);
extern double gtk_tree_view_remove_column(zx_value v, zx_value c);
extern void gtk_tree_view_move_column_after(zx_value v, zx_value c, zx_value base);
extern void gtk_tree_view_set_expander_column(zx_value v, zx_value c);
extern zx_value gtk_tree_view_get_expander_column(zx_value v);
extern zx_value gtk_tree_view_get_headers_visible(zx_value v);
extern void gtk_tree_view_set_headers_visible(zx_value v, zx_value enabled);
extern zx_value gtk_tree_view_get_headers_clickable(zx_value v);
extern void gtk_tree_view_set_headers_clickable(zx_value v, zx_value enabled);
extern zx_value gtk_tree_view_get_cursor(zx_value v);
extern void gtk_tree_view_set_cursor(zx_value v, zx_value path, zx_value column,
                                     zx_value editing);
extern void gtk_tree_view_set_cursor_on_cell(zx_value v, zx_value path, zx_value column,
                                             zx_value cell, zx_value editing);
extern void gtk_icon_view_set_cursor(zx_value v, zx_value path, zx_value cell,
                                     zx_value editing);
extern zx_value gtk_icon_view_get_cursor(zx_value v);
extern double GTK_TREE_VIEW_COLUMN_GROW_ONLY;
extern double GTK_TREE_VIEW_COLUMN_AUTOSIZE;
extern double GTK_TREE_VIEW_COLUMN_FIXED;
extern double GTK_SORT_ASCENDING;
extern double GTK_SORT_DESCENDING;

extern zx_value gtk_tree_sortable_get_sort_column_id(zx_value m);
extern void gtk_tree_sortable_set_sort_column_id(zx_value m, double column,
                                                 double order);
extern void gtk_tree_sortable_set_sort_func(zx_value m, double column, zx_value func,
                                            zx_value data);
extern void gtk_tree_sortable_set_default_sort_func(zx_value m, zx_value func,
                                                    zx_value data);
extern void gtk_tree_view_column_clicked(zx_value m);
extern double GTK_TREE_SORTABLE_DEFAULT_SORT_COLUMN_ID;
extern double GTK_TREE_SORTABLE_UNSORTED_SORT_COLUMN_ID;

extern double g_signal_connect(zx_value object, zx_value name, zx_value callback,
                               zx_value data);
extern double g_signal_connect_after(zx_value object, zx_value name, zx_value callback,
                                     zx_value data);
extern zx_value g_signal_handler_is_connected(zx_value object, double id);
extern void g_signal_handler_disconnect(zx_value object, double id);
extern void g_signal_handler_block(zx_value object, double id);
extern void g_signal_handler_unblock(zx_value object, double id);
extern void gtk_adjustment_changed(zx_value a);
extern void gtk_adjustment_value_changed(zx_value a);
extern void gtk_toggle_button_toggled(zx_value v);
extern void gtk_tree_sortable_sort_column_changed(zx_value m);
extern void gtk_icon_view_item_activated(zx_value v, zx_value path);
extern void gtk_tree_view_row_activated(zx_value v, zx_value path, zx_value column);
extern void gtk_tree_model_row_changed(zx_value m, zx_value p, zx_value it);
extern void gtk_tree_model_row_inserted(zx_value m, zx_value p, zx_value it);
extern void gtk_tree_model_row_deleted(zx_value m, zx_value p);
extern void gtk_tree_model_row_has_child_toggled(zx_value m, zx_value p, zx_value it);
extern void gtk_tree_model_rows_reordered(zx_value m, zx_value p, zx_value it,
                                          zx_value order);

extern void gtk_box_pack_start(zx_value box, zx_value child, zx_value expand,
                               zx_value fill, double pad);
extern void gtk_box_pack_end(zx_value box, zx_value child, zx_value expand,
                             zx_value fill, double pad);
extern zx_value gtk_box_query_child_packing(zx_value box, zx_value child);
extern void gtk_box_set_child_packing(zx_value box, zx_value child, zx_value expand,
                                      zx_value fill, double pad, double end);
extern void gtk_box_reorder_child(zx_value v, zx_value child, double pos);
extern double gtk_container_get_border_width(zx_value v);
extern void gtk_container_set_border_width(zx_value v, double width);
extern zx_value gtk_bin_get_child(zx_value v);
extern zx_value gtk_window_new(double type);
extern void gtk_window_set_title(zx_value v, zx_value title);
extern zx_value gtk_window_get_title(zx_value v);
extern double gtk_window_get_window_type(zx_value v);
extern void gtk_window_set_default_size(zx_value v, double width, double height);
extern zx_value gtk_window_get_default_size(zx_value v);
extern zx_value gtk_widget_get_preferred_width(zx_value v);
extern zx_value gtk_widget_get_preferred_height(zx_value v);
extern zx_value gtk_widget_get_preferred_size(zx_value v);
extern zx_value gtk_widget_get_requisition(zx_value v);
extern zx_value gtk_widget_get_allocation(zx_value v);
extern double gtk_widget_get_allocated_width(zx_value v);
extern double gtk_widget_get_allocated_height(zx_value v);
extern void gtk_widget_size_allocate(zx_value v, zx_value area);
extern zx_value gtk_widget_compute_expand(zx_value v, double axis);
extern zx_value gtk_widget_activate(zx_value v);
extern void gtk_widget_queue_draw(zx_value v);
extern void gtk3_set_intrinsic_size(zx_value v, double w, double h);
extern zx_value gtk3_render_widget(zx_value v);
extern zx_value gtk3_render_window(zx_value v);
extern zx_value gtk_drawing_area_new(void);
extern void gtk_widget_set_margin_start(zx_value v, double x);
extern double gtk_widget_get_margin_start(zx_value v);
extern void gtk_widget_set_margin_end(zx_value v, double x);
extern double gtk_widget_get_margin_end(zx_value v);
extern void gtk_widget_set_margin_top(zx_value v, double x);
extern double gtk_widget_get_margin_top(zx_value v);
extern void gtk_widget_set_margin_bottom(zx_value v, double x);
extern double gtk_widget_get_margin_bottom(zx_value v);
extern void gtk_widget_set_halign(zx_value v, double x);
extern double gtk_widget_get_halign(zx_value v);
extern void gtk_widget_set_valign(zx_value v, double x);
extern double gtk_widget_get_valign(zx_value v);
extern void gtk_widget_set_hexpand(zx_value v, zx_value x);
extern zx_value gtk_widget_get_hexpand(zx_value v);
extern void gtk_widget_set_vexpand(zx_value v, zx_value x);
extern zx_value gtk_widget_get_vexpand(zx_value v);
extern double GTK_ALIGN_FILL;
extern double GTK_ALIGN_START;
extern double GTK_ALIGN_END;
extern double GTK_ALIGN_CENTER;
extern double GTK_ALIGN_BASELINE;
extern double GTK_PACK_START;
extern double GTK_PACK_END;
extern double GTK_WINDOW_TOPLEVEL;
extern double GTK_WINDOW_POPUP;

extern void gtk3_cell_renderer_text_set_editable(zx_value c, zx_value enabled);
extern zx_value gtk3_get_cell_editor(zx_value v);
extern zx_value gtk_cell_renderer_is_activatable(zx_value c);
extern zx_value gtk_cell_renderer_start_editing(zx_value cell, zx_value event,
                                                zx_value v, zx_value path,
                                                zx_value background, zx_value area,
                                                double flags);
extern void gtk_cell_renderer_stop_editing(zx_value cell, zx_value cancel);
extern void gtk_cell_editable_start_editing(zx_value e, zx_value event);
extern void gtk_cell_editable_editing_done(zx_value e);
extern void gtk_cell_editable_remove_widget(zx_value e);
extern zx_value gtk_cell_renderer_text_new(void);
extern zx_value gtk_cell_renderer_pixbuf_new(void);
extern zx_value gtk_cell_renderer_toggle_new(void);
extern void gtk_cell_renderer_set_fixed_size(zx_value c, double w, double h);
extern zx_value gtk_cell_renderer_get_fixed_size(zx_value c);
extern void gtk_cell_renderer_set_padding(zx_value c, double x, double y);
extern zx_value gtk_cell_renderer_get_padding(zx_value c);
extern zx_value gtk_cell_layout_get_cells(zx_value l);
extern void gtk_cell_layout_pack_start(zx_value l, zx_value c, zx_value expand);
extern void gtk_cell_layout_pack_end(zx_value l, zx_value c, zx_value expand);
extern void gtk_cell_layout_reorder(zx_value l, zx_value c, double pos);
extern void gtk_cell_layout_clear(zx_value l);
extern void gtk_cell_layout_add_attribute(zx_value l, zx_value c, zx_value name,
                                          double col);
extern void gtk_cell_layout_clear_attributes(zx_value l, zx_value c);
extern void gtk_cell_layout_set_cell_data_func(zx_value l, zx_value c, zx_value func,
                                               zx_value data);
extern void gtk_tree_view_column_pack_start(zx_value l, zx_value c, zx_value expand);
extern void gtk_tree_view_column_pack_end(zx_value l, zx_value c, zx_value expand);
extern void gtk_tree_view_column_clear(zx_value l);
extern void gtk_tree_view_column_add_attribute(zx_value l, zx_value c, zx_value name,
                                               double col);
extern void gtk_tree_view_column_clear_attributes(zx_value l, zx_value c);
extern void gtk_tree_view_column_set_cell_data_func(zx_value l, zx_value c,
                                                    zx_value func, zx_value data);
extern void gtk_tree_view_column_cell_set_cell_data(zx_value l, zx_value m, zx_value it,
                                                    zx_value expander,
                                                    zx_value expanded);
extern zx_value gtk_tree_view_column_new_with_attributes(zx_value title, zx_value c,
                                                         zx_value name, double col);
extern double gtk_tree_view_column_get_width(zx_value c);
extern double gtk_tree_view_column_get_x_offset(zx_value c);
extern double gtk_icon_view_get_item_row(zx_value v, zx_value p);
extern double gtk_icon_view_get_item_column(zx_value v, zx_value p);
extern void gtk_icon_view_set_text_column(zx_value v, double col);
extern void gtk_icon_view_set_pixbuf_column(zx_value v, double col);
extern zx_value gtk_icon_view_get_visible_range(zx_value v);
extern zx_value gtk_tree_view_get_visible_range(zx_value v);
extern double gtk_icon_view_get_text_column(zx_value v);
extern double gtk_icon_view_get_pixbuf_column(zx_value v);
extern double gtk_icon_view_get_columns(zx_value v);
extern void gtk_icon_view_set_columns(zx_value v, double x);
extern double gtk_icon_view_get_item_width(zx_value v);
extern void gtk_icon_view_set_item_width(zx_value v, double x);
extern double gtk_icon_view_get_margin(zx_value v);
extern void gtk_icon_view_set_margin(zx_value v, double x);
extern double gtk_icon_view_get_row_spacing(zx_value v);
extern void gtk_icon_view_set_row_spacing(zx_value v, double x);
extern double gtk_icon_view_get_column_spacing(zx_value v);
extern void gtk_icon_view_set_column_spacing(zx_value v, double x);
extern double gtk_icon_view_get_spacing(zx_value v);
extern void gtk_icon_view_set_spacing(zx_value v, double x);
extern void gtk_icon_view_set_activate_on_single_click(zx_value v, zx_value x);
extern void gtk_tree_view_set_activate_on_single_click(zx_value v, zx_value x);
extern void gtk_icon_view_scroll_to_path(zx_value v, zx_value path, zx_value align,
                                         double ry, double rx);
extern zx_value gtk_icon_view_get_activate_on_single_click(zx_value v);
extern zx_value gtk_tree_view_get_activate_on_single_click(zx_value v);
extern void gtk_cell_renderer_set_visible(zx_value v, zx_value x);
extern zx_value gtk_cell_renderer_get_visible(zx_value v);
extern void gtk_cell_renderer_set_sensitive(zx_value v, zx_value x);
extern zx_value gtk_cell_renderer_get_sensitive(zx_value v);
extern void gtk_cell_renderer_toggle_set_active(zx_value v, zx_value x);
extern zx_value gtk_cell_renderer_toggle_get_active(zx_value v);
extern void gtk_cell_renderer_toggle_set_activatable(zx_value v, zx_value x);
extern zx_value gtk_cell_renderer_toggle_get_activatable(zx_value v);

static void zx_module_init(void) {
  zxv_declared_public();
  // Generated registrations
  zxv_export("gtk_about_dialog_add_credit_section",
             zxv_callback(api_about_dialog_add_credit_section));
  zxv_export("gtk_about_dialog_get_artists",
             zxv_callback(api_about_dialog_get_artists));
  zxv_export("gtk_about_dialog_get_authors",
             zxv_callback(api_about_dialog_get_authors));
  zxv_export("gtk_about_dialog_get_comments",
             zxv_callback(api_about_dialog_get_comments));
  zxv_export("gtk_about_dialog_get_copyright",
             zxv_callback(api_about_dialog_get_copyright));
  zxv_export("gtk_about_dialog_get_documenters",
             zxv_callback(api_about_dialog_get_documenters));
  zxv_export("gtk_about_dialog_get_license",
             zxv_callback(api_about_dialog_get_license));
  zxv_export("gtk_about_dialog_get_license_type",
             zxv_callback(api_about_dialog_get_license_type));
  zxv_export("gtk_about_dialog_get_logo", zxv_callback(api_about_dialog_get_logo));
  zxv_export("gtk_about_dialog_get_logo_icon_name",
             zxv_callback(api_about_dialog_get_logo_icon_name));
  zxv_export("gtk_about_dialog_get_program_name",
             zxv_callback(api_about_dialog_get_program_name));
  zxv_export("gtk_about_dialog_get_translator_credits",
             zxv_callback(api_about_dialog_get_translator_credits));
  zxv_export("gtk_about_dialog_get_version",
             zxv_callback(api_about_dialog_get_version));
  zxv_export("gtk_about_dialog_get_website",
             zxv_callback(api_about_dialog_get_website));
  zxv_export("gtk_about_dialog_get_website_label",
             zxv_callback(api_about_dialog_get_website_label));
  zxv_export("gtk_about_dialog_get_wrap_license",
             zxv_callback(api_about_dialog_get_wrap_license));
  zxv_export("gtk_about_dialog_new", zxv_callback(api_about_dialog_new));
  zxv_export("gtk_about_dialog_set_artists",
             zxv_callback(api_about_dialog_set_artists));
  zxv_export("gtk_about_dialog_set_authors",
             zxv_callback(api_about_dialog_set_authors));
  zxv_export("gtk_about_dialog_set_comments",
             zxv_callback(api_about_dialog_set_comments));
  zxv_export("gtk_about_dialog_set_copyright",
             zxv_callback(api_about_dialog_set_copyright));
  zxv_export("gtk_about_dialog_set_documenters",
             zxv_callback(api_about_dialog_set_documenters));
  zxv_export("gtk_about_dialog_set_license",
             zxv_callback(api_about_dialog_set_license));
  zxv_export("gtk_about_dialog_set_license_type",
             zxv_callback(api_about_dialog_set_license_type));
  zxv_export("gtk_about_dialog_set_logo", zxv_callback(api_about_dialog_set_logo));
  zxv_export("gtk_about_dialog_set_logo_icon_name",
             zxv_callback(api_about_dialog_set_logo_icon_name));
  zxv_export("gtk_about_dialog_set_program_name",
             zxv_callback(api_about_dialog_set_program_name));
  zxv_export("gtk_about_dialog_set_translator_credits",
             zxv_callback(api_about_dialog_set_translator_credits));
  zxv_export("gtk_about_dialog_set_version",
             zxv_callback(api_about_dialog_set_version));
  zxv_export("gtk_about_dialog_set_website",
             zxv_callback(api_about_dialog_set_website));
  zxv_export("gtk_about_dialog_set_website_label",
             zxv_callback(api_about_dialog_set_website_label));
  zxv_export("gtk_about_dialog_set_wrap_license",
             zxv_callback(api_about_dialog_set_wrap_license));
  zxv_export("gtk_accel_group_activate", zxv_callback(api_accel_group_activate));
  zxv_export("gtk_accel_group_connect", zxv_callback(api_accel_group_connect));
  zxv_export("gtk_accel_group_connect_by_path",
             zxv_callback(api_accel_group_connect_by_path));
  zxv_export("gtk_accel_group_disconnect", zxv_callback(api_accel_group_disconnect));
  zxv_export("gtk_accel_group_disconnect_key",
             zxv_callback(api_accel_group_disconnect_key));
  zxv_export("gtk_accel_group_find", zxv_callback(api_accel_group_find));
  zxv_export("gtk_accel_group_from_accel_closure",
             zxv_callback(api_accel_group_from_accel_closure));
  zxv_export("gtk_accel_group_get_is_locked",
             zxv_callback(api_accel_group_get_is_locked));
  zxv_export("gtk_accel_group_get_modifier_mask",
             zxv_callback(api_accel_group_get_modifier_mask));
  zxv_export("gtk_accel_group_lock", zxv_callback(api_accel_group_lock));
  zxv_export("gtk_accel_group_new", zxv_callback(api_accel_group_new));
  zxv_export("gtk_accel_group_query", zxv_callback(api_accel_group_query));
  zxv_export("gtk_accel_group_unlock", zxv_callback(api_accel_group_unlock));
  zxv_export("gtk_accel_groups_activate", zxv_callback(api_accel_groups_activate));
  zxv_export("gtk_accel_groups_from_object",
             zxv_callback(api_accel_groups_from_object));
  zxv_export("gtk_accel_label_get_accel", zxv_callback(api_accel_label_get_accel));
  zxv_export("gtk_accel_label_get_accel_widget",
             zxv_callback(api_accel_label_get_accel_widget));
  zxv_export("gtk_accel_label_get_accel_width",
             zxv_callback(api_accel_label_get_accel_width));
  zxv_export("gtk_accel_label_new", zxv_callback(api_accel_label_new));
  zxv_export("gtk_accel_label_refetch", zxv_callback(api_accel_label_refetch));
  zxv_export("gtk_accel_label_set_accel", zxv_callback(api_accel_label_set_accel));
  zxv_export("gtk_accel_label_set_accel_closure",
             zxv_callback(api_accel_label_set_accel_closure));
  zxv_export("gtk_accel_label_set_accel_widget",
             zxv_callback(api_accel_label_set_accel_widget));
  zxv_export("gtk_accel_map_add_entry", zxv_callback(api_accel_map_add_entry));
  zxv_export("gtk_accel_map_add_filter", zxv_callback(api_accel_map_add_filter));
  zxv_export("gtk_accel_map_change_entry", zxv_callback(api_accel_map_change_entry));
  zxv_export("gtk_accel_map_foreach", zxv_callback(api_accel_map_foreach));
  zxv_export("gtk_accel_map_foreach_unfiltered",
             zxv_callback(api_accel_map_foreach_unfiltered));
  zxv_export("gtk_accel_map_get", zxv_callback(api_accel_map_get));
  zxv_export("gtk_accel_map_load", zxv_callback(api_accel_map_load));
  zxv_export("gtk_accel_map_load_fd", zxv_callback(api_accel_map_load_fd));
  zxv_export("gtk_accel_map_load_scanner", zxv_callback(api_accel_map_load_scanner));
  zxv_export("gtk_accel_map_lock_path", zxv_callback(api_accel_map_lock_path));
  zxv_export("gtk_accel_map_lookup_entry", zxv_callback(api_accel_map_lookup_entry));
  zxv_export("gtk_accel_map_save", zxv_callback(api_accel_map_save));
  zxv_export("gtk_accel_map_save_fd", zxv_callback(api_accel_map_save_fd));
  zxv_export("gtk_accel_map_unlock_path", zxv_callback(api_accel_map_unlock_path));
  zxv_export("gtk_accelerator_get_default_mod_mask",
             zxv_callback(api_accelerator_get_default_mod_mask));
  zxv_export("gtk_accelerator_get_label", zxv_callback(api_accelerator_get_label));
  zxv_export("gtk_accelerator_get_label_with_keycode",
             zxv_callback(api_accelerator_get_label_with_keycode));
  zxv_export("gtk_accelerator_name", zxv_callback(api_accelerator_name));
  zxv_export("gtk_accelerator_name_with_keycode",
             zxv_callback(api_accelerator_name_with_keycode));
  zxv_export("gtk_accelerator_parse", zxv_callback(api_accelerator_parse));
  zxv_export("gtk_accelerator_parse_with_keycode",
             zxv_callback(api_accelerator_parse_with_keycode));
  zxv_export("gtk_accelerator_set_default_mod_mask",
             zxv_callback(api_accelerator_set_default_mod_mask));
  zxv_export("gtk_accelerator_valid", zxv_callback(api_accelerator_valid));
  zxv_export("gtk_accessible_connect_widget_destroyed",
             zxv_callback(api_accessible_connect_widget_destroyed));
  zxv_export("gtk_accessible_set_widget", zxv_callback(api_accessible_set_widget));
  zxv_export("gtk_action_activate", zxv_callback(api_action_activate));
  zxv_export("gtk_action_bar_get_center_widget",
             zxv_callback(api_action_bar_get_center_widget));
  zxv_export("gtk_action_bar_new", zxv_callback(api_action_bar_new));
  zxv_export("gtk_action_bar_pack_end", zxv_callback(api_action_bar_pack_end));
  zxv_export("gtk_action_bar_pack_start", zxv_callback(api_action_bar_pack_start));
  zxv_export("gtk_action_bar_set_center_widget",
             zxv_callback(api_action_bar_set_center_widget));
  zxv_export("gtk_action_block_activate", zxv_callback(api_action_block_activate));
  zxv_export("gtk_action_connect_accelerator",
             zxv_callback(api_action_connect_accelerator));
  zxv_export("gtk_action_create_icon", zxv_callback(api_action_create_icon));
  zxv_export("gtk_action_create_menu", zxv_callback(api_action_create_menu));
  zxv_export("gtk_action_create_menu_item", zxv_callback(api_action_create_menu_item));
  zxv_export("gtk_action_create_tool_item", zxv_callback(api_action_create_tool_item));
  zxv_export("gtk_action_disconnect_accelerator",
             zxv_callback(api_action_disconnect_accelerator));
  zxv_export("gtk_action_get_accel_closure",
             zxv_callback(api_action_get_accel_closure));
  zxv_export("gtk_action_get_accel_path", zxv_callback(api_action_get_accel_path));
  zxv_export("gtk_action_get_always_show_image",
             zxv_callback(api_action_get_always_show_image));
  zxv_export("gtk_action_get_gicon", zxv_callback(api_action_get_gicon));
  zxv_export("gtk_action_get_icon_name", zxv_callback(api_action_get_icon_name));
  zxv_export("gtk_action_get_is_important", zxv_callback(api_action_get_is_important));
  zxv_export("gtk_action_get_label", zxv_callback(api_action_get_label));
  zxv_export("gtk_action_get_name", zxv_callback(api_action_get_name));
  zxv_export("gtk_action_get_proxies", zxv_callback(api_action_get_proxies));
  zxv_export("gtk_action_get_sensitive", zxv_callback(api_action_get_sensitive));
  zxv_export("gtk_action_get_short_label", zxv_callback(api_action_get_short_label));
  zxv_export("gtk_action_get_stock_id", zxv_callback(api_action_get_stock_id));
  zxv_export("gtk_action_get_tooltip", zxv_callback(api_action_get_tooltip));
  zxv_export("gtk_action_get_visible", zxv_callback(api_action_get_visible));
  zxv_export("gtk_action_get_visible_horizontal",
             zxv_callback(api_action_get_visible_horizontal));
  zxv_export("gtk_action_get_visible_vertical",
             zxv_callback(api_action_get_visible_vertical));
  zxv_export("gtk_action_group_add_action", zxv_callback(api_action_group_add_action));
  zxv_export("gtk_action_group_add_action_with_accel",
             zxv_callback(api_action_group_add_action_with_accel));
  zxv_export("gtk_action_group_add_actions",
             zxv_callback(api_action_group_add_actions));
  zxv_export("gtk_action_group_add_actions_full",
             zxv_callback(api_action_group_add_actions_full));
  zxv_export("gtk_action_group_add_radio_actions",
             zxv_callback(api_action_group_add_radio_actions));
  zxv_export("gtk_action_group_add_radio_actions_full",
             zxv_callback(api_action_group_add_radio_actions_full));
  zxv_export("gtk_action_group_add_toggle_actions",
             zxv_callback(api_action_group_add_toggle_actions));
  zxv_export("gtk_action_group_add_toggle_actions_full",
             zxv_callback(api_action_group_add_toggle_actions_full));
  zxv_export("gtk_action_group_get_accel_group",
             zxv_callback(api_action_group_get_accel_group));
  zxv_export("gtk_action_group_get_action", zxv_callback(api_action_group_get_action));
  zxv_export("gtk_action_group_get_name", zxv_callback(api_action_group_get_name));
  zxv_export("gtk_action_group_get_sensitive",
             zxv_callback(api_action_group_get_sensitive));
  zxv_export("gtk_action_group_get_visible",
             zxv_callback(api_action_group_get_visible));
  zxv_export("gtk_action_group_list_actions",
             zxv_callback(api_action_group_list_actions));
  zxv_export("gtk_action_group_new", zxv_callback(api_action_group_new));
  zxv_export("gtk_action_group_remove_action",
             zxv_callback(api_action_group_remove_action));
  zxv_export("gtk_action_group_set_accel_group",
             zxv_callback(api_action_group_set_accel_group));
  zxv_export("gtk_action_group_set_sensitive",
             zxv_callback(api_action_group_set_sensitive));
  zxv_export("gtk_action_group_set_translate_func",
             zxv_callback(api_action_group_set_translate_func));
  zxv_export("gtk_action_group_set_translation_domain",
             zxv_callback(api_action_group_set_translation_domain));
  zxv_export("gtk_action_group_set_visible",
             zxv_callback(api_action_group_set_visible));
  zxv_export("gtk_action_group_translate_string",
             zxv_callback(api_action_group_translate_string));
  zxv_export("gtk_action_is_sensitive", zxv_callback(api_action_is_sensitive));
  zxv_export("gtk_action_is_visible", zxv_callback(api_action_is_visible));
  zxv_export("gtk_action_new", zxv_callback(api_action_new));
  zxv_export("gtk_action_set_accel_group", zxv_callback(api_action_set_accel_group));
  zxv_export("gtk_action_set_accel_path", zxv_callback(api_action_set_accel_path));
  zxv_export("gtk_action_set_always_show_image",
             zxv_callback(api_action_set_always_show_image));
  zxv_export("gtk_action_set_gicon", zxv_callback(api_action_set_gicon));
  zxv_export("gtk_action_set_icon_name", zxv_callback(api_action_set_icon_name));
  zxv_export("gtk_action_set_is_important", zxv_callback(api_action_set_is_important));
  zxv_export("gtk_action_set_label", zxv_callback(api_action_set_label));
  zxv_export("gtk_action_set_sensitive", zxv_callback(api_action_set_sensitive));
  zxv_export("gtk_action_set_short_label", zxv_callback(api_action_set_short_label));
  zxv_export("gtk_action_set_stock_id", zxv_callback(api_action_set_stock_id));
  zxv_export("gtk_action_set_tooltip", zxv_callback(api_action_set_tooltip));
  zxv_export("gtk_action_set_visible", zxv_callback(api_action_set_visible));
  zxv_export("gtk_action_set_visible_horizontal",
             zxv_callback(api_action_set_visible_horizontal));
  zxv_export("gtk_action_set_visible_vertical",
             zxv_callback(api_action_set_visible_vertical));
  zxv_export("gtk_action_unblock_activate", zxv_callback(api_action_unblock_activate));
  zxv_export("gtk_actionable_get_action_name",
             zxv_callback(api_actionable_get_action_name));
  zxv_export("gtk_actionable_get_action_target_value",
             zxv_callback(api_actionable_get_action_target_value));
  zxv_export("gtk_actionable_set_action_name",
             zxv_callback(api_actionable_set_action_name));
  zxv_export("gtk_actionable_set_action_target",
             zxv_callback(api_actionable_set_action_target));
  zxv_export("gtk_actionable_set_action_target_value",
             zxv_callback(api_actionable_set_action_target_value));
  zxv_export("gtk_actionable_set_detailed_action_name",
             zxv_callback(api_actionable_set_detailed_action_name));
  zxv_export("gtk_activatable_do_set_related_action",
             zxv_callback(api_activatable_do_set_related_action));
  zxv_export("gtk_activatable_get_related_action",
             zxv_callback(api_activatable_get_related_action));
  zxv_export("gtk_activatable_get_use_action_appearance",
             zxv_callback(api_activatable_get_use_action_appearance));
  zxv_export("gtk_activatable_set_related_action",
             zxv_callback(api_activatable_set_related_action));
  zxv_export("gtk_activatable_set_use_action_appearance",
             zxv_callback(api_activatable_set_use_action_appearance));
  zxv_export("gtk_activatable_sync_action_properties",
             zxv_callback(api_activatable_sync_action_properties));
  zxv_export("gtk_alignment_get_padding", zxv_callback(api_alignment_get_padding));
  zxv_export("gtk_alignment_new", zxv_callback(api_alignment_new));
  zxv_export("gtk_alignment_set", zxv_callback(api_alignment_set));
  zxv_export("gtk_alignment_set_padding", zxv_callback(api_alignment_set_padding));
  zxv_export("gtk_app_chooser_button_append_custom_item",
             zxv_callback(api_app_chooser_button_append_custom_item));
  zxv_export("gtk_app_chooser_button_append_separator",
             zxv_callback(api_app_chooser_button_append_separator));
  zxv_export("gtk_app_chooser_button_get_heading",
             zxv_callback(api_app_chooser_button_get_heading));
  zxv_export("gtk_app_chooser_button_get_show_default_item",
             zxv_callback(api_app_chooser_button_get_show_default_item));
  zxv_export("gtk_app_chooser_button_get_show_dialog_item",
             zxv_callback(api_app_chooser_button_get_show_dialog_item));
  zxv_export("gtk_app_chooser_button_new", zxv_callback(api_app_chooser_button_new));
  zxv_export("gtk_app_chooser_button_set_active_custom_item",
             zxv_callback(api_app_chooser_button_set_active_custom_item));
  zxv_export("gtk_app_chooser_button_set_heading",
             zxv_callback(api_app_chooser_button_set_heading));
  zxv_export("gtk_app_chooser_button_set_show_default_item",
             zxv_callback(api_app_chooser_button_set_show_default_item));
  zxv_export("gtk_app_chooser_button_set_show_dialog_item",
             zxv_callback(api_app_chooser_button_set_show_dialog_item));
  zxv_export("gtk_app_chooser_dialog_get_heading",
             zxv_callback(api_app_chooser_dialog_get_heading));
  zxv_export("gtk_app_chooser_dialog_get_widget",
             zxv_callback(api_app_chooser_dialog_get_widget));
  zxv_export("gtk_app_chooser_dialog_new", zxv_callback(api_app_chooser_dialog_new));
  zxv_export("gtk_app_chooser_dialog_new_for_content_type",
             zxv_callback(api_app_chooser_dialog_new_for_content_type));
  zxv_export("gtk_app_chooser_dialog_set_heading",
             zxv_callback(api_app_chooser_dialog_set_heading));
  zxv_export("gtk_app_chooser_get_app_info",
             zxv_callback(api_app_chooser_get_app_info));
  zxv_export("gtk_app_chooser_get_content_type",
             zxv_callback(api_app_chooser_get_content_type));
  zxv_export("gtk_app_chooser_widget_get_default_text",
             zxv_callback(api_app_chooser_widget_get_default_text));
  zxv_export("gtk_app_chooser_widget_get_show_all",
             zxv_callback(api_app_chooser_widget_get_show_all));
  zxv_export("gtk_app_chooser_widget_get_show_default",
             zxv_callback(api_app_chooser_widget_get_show_default));
  zxv_export("gtk_app_chooser_widget_get_show_fallback",
             zxv_callback(api_app_chooser_widget_get_show_fallback));
  zxv_export("gtk_app_chooser_widget_get_show_other",
             zxv_callback(api_app_chooser_widget_get_show_other));
  zxv_export("gtk_app_chooser_widget_get_show_recommended",
             zxv_callback(api_app_chooser_widget_get_show_recommended));
  zxv_export("gtk_app_chooser_widget_new", zxv_callback(api_app_chooser_widget_new));
  zxv_export("gtk_app_chooser_widget_set_default_text",
             zxv_callback(api_app_chooser_widget_set_default_text));
  zxv_export("gtk_app_chooser_widget_set_show_all",
             zxv_callback(api_app_chooser_widget_set_show_all));
  zxv_export("gtk_app_chooser_widget_set_show_default",
             zxv_callback(api_app_chooser_widget_set_show_default));
  zxv_export("gtk_app_chooser_widget_set_show_fallback",
             zxv_callback(api_app_chooser_widget_set_show_fallback));
  zxv_export("gtk_app_chooser_widget_set_show_other",
             zxv_callback(api_app_chooser_widget_set_show_other));
  zxv_export("gtk_app_chooser_widget_set_show_recommended",
             zxv_callback(api_app_chooser_widget_set_show_recommended));
  zxv_export("gtk_application_add_window", zxv_callback(api_application_add_window));
  zxv_export("gtk_application_get_accels_for_action",
             zxv_callback(api_application_get_accels_for_action));
  zxv_export("gtk_application_get_actions_for_accel",
             zxv_callback(api_application_get_actions_for_accel));
  zxv_export("gtk_application_get_active_window",
             zxv_callback(api_application_get_active_window));
  zxv_export("gtk_application_get_app_menu",
             zxv_callback(api_application_get_app_menu));
  zxv_export("gtk_application_get_menu_by_id",
             zxv_callback(api_application_get_menu_by_id));
  zxv_export("gtk_application_get_menubar", zxv_callback(api_application_get_menubar));
  zxv_export("gtk_application_get_window_by_id",
             zxv_callback(api_application_get_window_by_id));
  zxv_export("gtk_application_get_windows", zxv_callback(api_application_get_windows));
  zxv_export("gtk_application_list_action_descriptions",
             zxv_callback(api_application_list_action_descriptions));
  zxv_export("gtk_application_new", zxv_callback(api_application_new));
  zxv_export("gtk_application_remove_window",
             zxv_callback(api_application_remove_window));
  zxv_export("gtk_application_set_accels_for_action",
             zxv_callback(api_application_set_accels_for_action));
  zxv_export("gtk_application_set_app_menu",
             zxv_callback(api_application_set_app_menu));
  zxv_export("gtk_application_set_menubar", zxv_callback(api_application_set_menubar));
  zxv_export("gtk_application_window_get_help_overlay",
             zxv_callback(api_application_window_get_help_overlay));
  zxv_export("gtk_application_window_get_id",
             zxv_callback(api_application_window_get_id));
  zxv_export("gtk_application_window_get_show_menubar",
             zxv_callback(api_application_window_get_show_menubar));
  zxv_export("gtk_application_window_new", zxv_callback(api_application_window_new));
  zxv_export("gtk_application_window_set_help_overlay",
             zxv_callback(api_application_window_set_help_overlay));
  zxv_export("gtk_application_window_set_show_menubar",
             zxv_callback(api_application_window_set_show_menubar));
  zxv_export("gtk_aspect_frame_new", zxv_callback(api_aspect_frame_new));
  zxv_export("gtk_assistant_append_page", zxv_callback(api_assistant_append_page));
  zxv_export("gtk_assistant_commit", zxv_callback(api_assistant_commit));
  zxv_export("gtk_assistant_get_current_page", zxv_callback(page_index));
  zxv_export("gtk_assistant_get_n_pages", zxv_callback(child_count));
  zxv_export("gtk_assistant_get_nth_page", zxv_callback(page_child));
  zxv_export("gtk_assistant_get_page_complete",
             zxv_callback(api_assistant_get_page_complete));
  zxv_export("gtk_assistant_get_page_has_padding",
             zxv_callback(api_assistant_get_page_has_padding));
  zxv_export("gtk_assistant_get_page_header_image",
             zxv_callback(api_assistant_get_page_header_image));
  zxv_export("gtk_assistant_get_page_side_image",
             zxv_callback(api_assistant_get_page_side_image));
  zxv_export("gtk_assistant_get_page_title",
             zxv_callback(api_assistant_get_page_title));
  zxv_export("gtk_assistant_get_page_type", zxv_callback(api_assistant_get_page_type));
  zxv_export("gtk_assistant_insert_page", zxv_callback(api_assistant_insert_page));
  zxv_export("gtk_assistant_new", zxv_callback(api_assistant_new));
  zxv_export("gtk_assistant_next_page", zxv_callback(api_assistant_next_page));
  zxv_export("gtk_assistant_prepend_page", zxv_callback(api_assistant_prepend_page));
  zxv_export("gtk_assistant_previous_page", zxv_callback(api_assistant_previous_page));
  zxv_export("gtk_assistant_remove_page", zxv_callback(remove_page));
  zxv_export("gtk_assistant_set_current_page", zxv_callback(switch_page));
  zxv_export("gtk_assistant_set_page_complete",
             zxv_callback(api_assistant_set_page_complete));
  zxv_export("gtk_assistant_set_page_has_padding",
             zxv_callback(api_assistant_set_page_has_padding));
  zxv_export("gtk_assistant_set_page_header_image",
             zxv_callback(api_assistant_set_page_header_image));
  zxv_export("gtk_assistant_set_page_side_image",
             zxv_callback(api_assistant_set_page_side_image));
  zxv_export("gtk_assistant_set_page_title",
             zxv_callback(api_assistant_set_page_title));
  zxv_export("gtk_assistant_set_page_type", zxv_callback(api_assistant_set_page_type));
  zxv_export("gtk_binding_entry_add_signal",
             zxv_callback(api_binding_entry_add_signal));
  zxv_export("gtk_binding_entry_add_signal_from_string",
             zxv_callback(api_binding_entry_add_signal_from_string));
  zxv_export("gtk_binding_entry_add_signall",
             zxv_callback(api_binding_entry_add_signall));
  zxv_export("gtk_binding_entry_remove", zxv_callback(api_binding_entry_remove));
  zxv_export("gtk_binding_entry_skip", zxv_callback(api_binding_entry_skip));
  zxv_export("gtk_binding_set_activate", zxv_callback(api_binding_set_activate));
  zxv_export("gtk_binding_set_add_path", zxv_callback(api_binding_set_add_path));
  zxv_export("gtk_binding_set_by_class", zxv_callback(api_binding_set_by_class));
  zxv_export("gtk_binding_set_find", zxv_callback(api_binding_set_find));
  zxv_export("gtk_binding_set_new", zxv_callback(api_binding_set_new));
  zxv_export("gtk_bindings_activate", zxv_callback(api_bindings_activate));
  zxv_export("gtk_bindings_activate_event", zxv_callback(api_bindings_activate_event));
  zxv_export("gtk_border_copy", zxv_callback(api_border_copy));
  zxv_export("gtk_border_free", zxv_callback(api_border_free));
  zxv_export("gtk_border_new", zxv_callback(api_border_new));
  zxv_export("gtk_box_get_baseline_position",
             zxv_callback(api_box_get_baseline_position));
  zxv_export("gtk_box_get_center_widget", zxv_callback(api_box_get_center_widget));
  zxv_export("gtk_box_set_baseline_position",
             zxv_callback(api_box_set_baseline_position));
  zxv_export("gtk_box_set_center_widget", zxv_callback(api_box_set_center_widget));
  zxv_export("gtk_buildable_add_child", zxv_callback(api_buildable_add_child));
  zxv_export("gtk_buildable_construct_child",
             zxv_callback(api_buildable_construct_child));
  zxv_export("gtk_buildable_get_internal_child",
             zxv_callback(api_buildable_get_internal_child));
  zxv_export("gtk_buildable_get_name", zxv_callback(api_buildable_get_name));
  zxv_export("gtk_buildable_set_buildable_property",
             zxv_callback(api_buildable_set_buildable_property));
  zxv_export("gtk_buildable_set_name", zxv_callback(api_buildable_set_name));
  zxv_export("gtk_builder_add_callback_symbol",
             zxv_callback(api_builder_add_callback_symbol));
  zxv_export("gtk_builder_add_callback_symbols",
             zxv_callback(api_builder_add_callback_symbols));
  zxv_export("gtk_builder_add_from_file", zxv_callback(api_builder_add_from_file));
  zxv_export("gtk_builder_add_from_string", zxv_callback(api_builder_add_from_string));
  zxv_export("gtk_builder_add_objects_from_file",
             zxv_callback(api_builder_add_objects_from_file));
  zxv_export("gtk_builder_add_objects_from_string",
             zxv_callback(api_builder_add_objects_from_string));
  zxv_export("gtk_builder_connect_signals", zxv_callback(api_builder_connect_signals));
  zxv_export("gtk_builder_connect_signals_full",
             zxv_callback(api_builder_connect_signals_full));
  zxv_export("gtk_builder_error_quark", zxv_callback(api_builder_error_quark));
  zxv_export("gtk_builder_expose_object", zxv_callback(api_builder_expose_object));
  zxv_export("gtk_builder_extend_with_template",
             zxv_callback(api_builder_extend_with_template));
  zxv_export("gtk_builder_get_application", zxv_callback(api_builder_get_application));
  zxv_export("gtk_builder_get_object", zxv_callback(api_builder_get_object));
  zxv_export("gtk_builder_get_objects", zxv_callback(api_builder_get_objects));
  zxv_export("gtk_builder_get_translation_domain",
             zxv_callback(api_builder_get_translation_domain));
  zxv_export("gtk_builder_get_type_from_name",
             zxv_callback(api_builder_get_type_from_name));
  zxv_export("gtk_builder_lookup_callback_symbol",
             zxv_callback(api_builder_lookup_callback_symbol));
  zxv_export("gtk_builder_new", zxv_callback(api_builder_new));
  zxv_export("gtk_builder_new_from_file", zxv_callback(api_builder_new_from_file));
  zxv_export("gtk_builder_new_from_string", zxv_callback(api_builder_new_from_string));
  zxv_export("gtk_builder_set_application", zxv_callback(api_builder_set_application));
  zxv_export("gtk_builder_set_translation_domain",
             zxv_callback(api_builder_set_translation_domain));
  zxv_export("gtk_builder_value_from_string",
             zxv_callback(api_builder_value_from_string));
  zxv_export("gtk_builder_value_from_string_type",
             zxv_callback(api_builder_value_from_string_type));
  zxv_export("gtk_button_box_get_child_non_homogeneous",
             zxv_callback(api_button_box_get_child_non_homogeneous));
  zxv_export("gtk_button_box_get_child_secondary",
             zxv_callback(api_button_box_get_child_secondary));
  zxv_export("gtk_button_box_get_layout", zxv_callback(api_button_box_get_layout));
  zxv_export("gtk_button_box_new", zxv_callback(api_button_box_new));
  zxv_export("gtk_button_box_set_child_non_homogeneous",
             zxv_callback(api_button_box_set_child_non_homogeneous));
  zxv_export("gtk_button_box_set_child_secondary",
             zxv_callback(api_button_box_set_child_secondary));
  zxv_export("gtk_button_box_set_layout", zxv_callback(api_button_box_set_layout));
  zxv_export("gtk_button_enter", zxv_callback(api_button_enter));
  zxv_export("gtk_button_get_alignment", zxv_callback(api_button_get_alignment));
  zxv_export("gtk_button_get_always_show_image",
             zxv_callback(api_button_get_always_show_image));
  zxv_export("gtk_button_get_event_window", zxv_callback(api_button_get_event_window));
  zxv_export("gtk_button_get_focus_on_click",
             zxv_callback(api_button_get_focus_on_click));
  zxv_export("gtk_button_get_image", zxv_callback(api_button_get_image));
  zxv_export("gtk_button_get_image_position",
             zxv_callback(api_button_get_image_position));
  zxv_export("gtk_button_get_relief", zxv_callback(api_button_get_relief));
  zxv_export("gtk_button_get_use_stock", zxv_callback(api_button_get_use_stock));
  zxv_export("gtk_button_get_use_underline",
             zxv_callback(api_button_get_use_underline));
  zxv_export("gtk_button_leave", zxv_callback(api_button_leave));
  zxv_export("gtk_button_new_from_icon_name",
             zxv_callback(api_button_new_from_icon_name));
  zxv_export("gtk_button_new_from_stock", zxv_callback(api_button_new_from_stock));
  zxv_export("gtk_button_new_with_mnemonic",
             zxv_callback(api_button_new_with_mnemonic));
  zxv_export("gtk_button_pressed", zxv_callback(api_button_pressed));
  zxv_export("gtk_button_released", zxv_callback(api_button_released));
  zxv_export("gtk_button_set_alignment", zxv_callback(api_button_set_alignment));
  zxv_export("gtk_button_set_always_show_image",
             zxv_callback(api_button_set_always_show_image));
  zxv_export("gtk_button_set_focus_on_click",
             zxv_callback(api_button_set_focus_on_click));
  zxv_export("gtk_button_set_image", zxv_callback(api_button_set_image));
  zxv_export("gtk_button_set_image_position",
             zxv_callback(api_button_set_image_position));
  zxv_export("gtk_button_set_relief", zxv_callback(api_button_set_relief));
  zxv_export("gtk_button_set_use_stock", zxv_callback(api_button_set_use_stock));
  zxv_export("gtk_button_set_use_underline",
             zxv_callback(api_button_set_use_underline));
  zxv_export("gtk_calendar_clear_marks", zxv_callback(api_calendar_clear_marks));
  zxv_export("gtk_calendar_get_date", zxv_callback(api_calendar_get_date));
  zxv_export("gtk_calendar_get_day_is_marked",
             zxv_callback(api_calendar_get_day_is_marked));
  zxv_export("gtk_calendar_get_detail_height_rows",
             zxv_callback(api_calendar_get_detail_height_rows));
  zxv_export("gtk_calendar_get_detail_width_chars",
             zxv_callback(api_calendar_get_detail_width_chars));
  zxv_export("gtk_calendar_get_display_options",
             zxv_callback(api_calendar_get_display_options));
  zxv_export("gtk_calendar_mark_day", zxv_callback(api_calendar_mark_day));
  zxv_export("gtk_calendar_new", zxv_callback(api_calendar_new));
  zxv_export("gtk_calendar_select_day", zxv_callback(api_calendar_select_day));
  zxv_export("gtk_calendar_select_month", zxv_callback(api_calendar_select_month));
  zxv_export("gtk_calendar_set_detail_height_rows",
             zxv_callback(api_calendar_set_detail_height_rows));
  zxv_export("gtk_calendar_set_detail_width_chars",
             zxv_callback(api_calendar_set_detail_width_chars));
  zxv_export("gtk_calendar_set_display_options",
             zxv_callback(api_calendar_set_display_options));
  zxv_export("gtk_calendar_unmark_day", zxv_callback(api_calendar_unmark_day));
  zxv_export("gtk_cell_accessible_parent_activate",
             zxv_callback(api_cell_accessible_parent_activate));
  zxv_export("gtk_cell_accessible_parent_edit",
             zxv_callback(api_cell_accessible_parent_edit));
  zxv_export("gtk_cell_accessible_parent_expand_collapse",
             zxv_callback(api_cell_accessible_parent_expand_collapse));
  zxv_export("gtk_cell_accessible_parent_get_cell_area",
             zxv_callback(api_cell_accessible_parent_get_cell_area));
  zxv_export("gtk_cell_accessible_parent_get_cell_extents",
             zxv_callback(api_cell_accessible_parent_get_cell_extents));
  zxv_export("gtk_cell_accessible_parent_get_cell_position",
             zxv_callback(api_cell_accessible_parent_get_cell_position));
  zxv_export("gtk_cell_accessible_parent_get_child_index",
             zxv_callback(api_cell_accessible_parent_get_child_index));
  zxv_export("gtk_cell_accessible_parent_get_column_header_cells",
             zxv_callback(api_cell_accessible_parent_get_column_header_cells));
  zxv_export("gtk_cell_accessible_parent_get_renderer_state",
             zxv_callback(api_cell_accessible_parent_get_renderer_state));
  zxv_export("gtk_cell_accessible_parent_get_row_header_cells",
             zxv_callback(api_cell_accessible_parent_get_row_header_cells));
  zxv_export("gtk_cell_accessible_parent_grab_focus",
             zxv_callback(api_cell_accessible_parent_grab_focus));
  zxv_export("gtk_cell_accessible_parent_update_relationset",
             zxv_callback(api_cell_accessible_parent_update_relationset));
  zxv_export("gtk_cell_area_activate", zxv_callback(api_cell_area_activate));
  zxv_export("gtk_cell_area_activate_cell", zxv_callback(api_cell_area_activate_cell));
  zxv_export("gtk_cell_area_add", zxv_callback(api_cell_area_add));
  zxv_export("gtk_cell_area_add_focus_sibling",
             zxv_callback(api_cell_area_add_focus_sibling));
  zxv_export("gtk_cell_area_add_with_properties",
             zxv_callback(api_cell_area_add_with_properties));
  zxv_export("gtk_cell_area_apply_attributes",
             zxv_callback(api_cell_area_apply_attributes));
  zxv_export("gtk_cell_area_attribute_connect",
             zxv_callback(api_cell_area_attribute_connect));
  zxv_export("gtk_cell_area_attribute_disconnect",
             zxv_callback(api_cell_area_attribute_disconnect));
  zxv_export("gtk_cell_area_attribute_get_column",
             zxv_callback(api_cell_area_attribute_get_column));
  zxv_export("gtk_cell_area_box_get_spacing",
             zxv_callback(api_cell_area_box_get_spacing));
  zxv_export("gtk_cell_area_box_new", zxv_callback(api_cell_area_box_new));
  zxv_export("gtk_cell_area_box_pack_end", zxv_callback(api_cell_area_box_pack_end));
  zxv_export("gtk_cell_area_box_pack_start",
             zxv_callback(api_cell_area_box_pack_start));
  zxv_export("gtk_cell_area_box_set_spacing",
             zxv_callback(api_cell_area_box_set_spacing));
  zxv_export("gtk_cell_area_cell_get", zxv_callback(api_cell_area_cell_get));
  zxv_export("gtk_cell_area_cell_get_property",
             zxv_callback(api_cell_area_cell_get_property));
  zxv_export("gtk_cell_area_cell_get_valist",
             zxv_callback(api_cell_area_cell_get_valist));
  zxv_export("gtk_cell_area_cell_set", zxv_callback(api_cell_area_cell_set));
  zxv_export("gtk_cell_area_cell_set_property",
             zxv_callback(api_cell_area_cell_set_property));
  zxv_export("gtk_cell_area_cell_set_valist",
             zxv_callback(api_cell_area_cell_set_valist));
  zxv_export("gtk_cell_area_class_find_cell_property",
             zxv_callback(api_cell_area_class_find_cell_property));
  zxv_export("gtk_cell_area_class_install_cell_property",
             zxv_callback(api_cell_area_class_install_cell_property));
  zxv_export("gtk_cell_area_class_list_cell_properties",
             zxv_callback(api_cell_area_class_list_cell_properties));
  zxv_export("gtk_cell_area_context_allocate",
             zxv_callback(api_cell_area_context_allocate));
  zxv_export("gtk_cell_area_context_get_allocation",
             zxv_callback(api_cell_area_context_get_allocation));
  zxv_export("gtk_cell_area_context_get_area",
             zxv_callback(api_cell_area_context_get_area));
  zxv_export("gtk_cell_area_context_get_preferred_height",
             zxv_callback(api_cell_area_context_get_preferred_height));
  zxv_export("gtk_cell_area_context_get_preferred_height_for_width",
             zxv_callback(api_cell_area_context_get_preferred_height_for_width));
  zxv_export("gtk_cell_area_context_get_preferred_width",
             zxv_callback(api_cell_area_context_get_preferred_width));
  zxv_export("gtk_cell_area_context_get_preferred_width_for_height",
             zxv_callback(api_cell_area_context_get_preferred_width_for_height));
  zxv_export("gtk_cell_area_context_push_preferred_height",
             zxv_callback(api_cell_area_context_push_preferred_height));
  zxv_export("gtk_cell_area_context_push_preferred_width",
             zxv_callback(api_cell_area_context_push_preferred_width));
  zxv_export("gtk_cell_area_context_reset", zxv_callback(api_cell_area_context_reset));
  zxv_export("gtk_cell_area_copy_context", zxv_callback(api_cell_area_copy_context));
  zxv_export("gtk_cell_area_create_context",
             zxv_callback(api_cell_area_create_context));
  zxv_export("gtk_cell_area_event", zxv_callback(api_cell_area_event));
  zxv_export("gtk_cell_area_focus", zxv_callback(api_cell_area_focus));
  zxv_export("gtk_cell_area_foreach", zxv_callback(api_cell_area_foreach));
  zxv_export("gtk_cell_area_foreach_alloc", zxv_callback(api_cell_area_foreach_alloc));
  zxv_export("gtk_cell_area_get_cell_allocation",
             zxv_callback(api_cell_area_get_cell_allocation));
  zxv_export("gtk_cell_area_get_cell_at_position",
             zxv_callback(api_cell_area_get_cell_at_position));
  zxv_export("gtk_cell_area_get_current_path_string",
             zxv_callback(api_cell_area_get_current_path_string));
  zxv_export("gtk_cell_area_get_edit_widget",
             zxv_callback(api_cell_area_get_edit_widget));
  zxv_export("gtk_cell_area_get_edited_cell",
             zxv_callback(api_cell_area_get_edited_cell));
  zxv_export("gtk_cell_area_get_focus_cell",
             zxv_callback(api_cell_area_get_focus_cell));
  zxv_export("gtk_cell_area_get_focus_from_sibling",
             zxv_callback(api_cell_area_get_focus_from_sibling));
  zxv_export("gtk_cell_area_get_focus_siblings",
             zxv_callback(api_cell_area_get_focus_siblings));
  zxv_export("gtk_cell_area_get_preferred_height",
             zxv_callback(api_cell_area_get_preferred_height));
  zxv_export("gtk_cell_area_get_preferred_height_for_width",
             zxv_callback(api_cell_area_get_preferred_height_for_width));
  zxv_export("gtk_cell_area_get_preferred_width",
             zxv_callback(api_cell_area_get_preferred_width));
  zxv_export("gtk_cell_area_get_preferred_width_for_height",
             zxv_callback(api_cell_area_get_preferred_width_for_height));
  zxv_export("gtk_cell_area_get_request_mode",
             zxv_callback(api_cell_area_get_request_mode));
  zxv_export("gtk_cell_area_has_renderer", zxv_callback(api_cell_area_has_renderer));
  zxv_export("gtk_cell_area_inner_cell_area",
             zxv_callback(api_cell_area_inner_cell_area));
  zxv_export("gtk_cell_area_is_activatable",
             zxv_callback(api_cell_area_is_activatable));
  zxv_export("gtk_cell_area_is_focus_sibling",
             zxv_callback(api_cell_area_is_focus_sibling));
  zxv_export("gtk_cell_area_remove", zxv_callback(api_cell_area_remove));
  zxv_export("gtk_cell_area_remove_focus_sibling",
             zxv_callback(api_cell_area_remove_focus_sibling));
  zxv_export("gtk_cell_area_render", zxv_callback(api_cell_area_render));
  zxv_export("gtk_cell_area_request_renderer",
             zxv_callback(api_cell_area_request_renderer));
  zxv_export("gtk_cell_area_set_focus_cell",
             zxv_callback(api_cell_area_set_focus_cell));
  zxv_export("gtk_cell_area_stop_editing", zxv_callback(api_cell_area_stop_editing));
  zxv_export("gtk_cell_layout_get_area", zxv_callback(api_cell_layout_get_area));
  zxv_export("gtk_cell_layout_set_attributes",
             zxv_callback(api_cell_layout_set_attributes));
  zxv_export("gtk_cell_renderer_accel_new", zxv_callback(api_cell_renderer_accel_new));
  zxv_export("gtk_cell_renderer_activate", zxv_callback(api_cell_renderer_activate));
  zxv_export("gtk_cell_renderer_class_set_accessible_type",
             zxv_callback(api_cell_renderer_class_set_accessible_type));
  zxv_export("gtk_cell_renderer_combo_new", zxv_callback(api_cell_renderer_combo_new));
  zxv_export("gtk_cell_renderer_get_aligned_area",
             zxv_callback(api_cell_renderer_get_aligned_area));
  zxv_export("gtk_cell_renderer_get_alignment",
             zxv_callback(api_cell_renderer_get_alignment));
  zxv_export("gtk_cell_renderer_get_preferred_height",
             zxv_callback(api_cell_renderer_get_preferred_height));
  zxv_export("gtk_cell_renderer_get_preferred_height_for_width",
             zxv_callback(api_cell_renderer_get_preferred_height_for_width));
  zxv_export("gtk_cell_renderer_get_preferred_size",
             zxv_callback(api_cell_renderer_get_preferred_size));
  zxv_export("gtk_cell_renderer_get_preferred_width",
             zxv_callback(api_cell_renderer_get_preferred_width));
  zxv_export("gtk_cell_renderer_get_preferred_width_for_height",
             zxv_callback(api_cell_renderer_get_preferred_width_for_height));
  zxv_export("gtk_cell_renderer_get_request_mode",
             zxv_callback(api_cell_renderer_get_request_mode));
  zxv_export("gtk_cell_renderer_get_size", zxv_callback(api_cell_renderer_get_size));
  zxv_export("gtk_cell_renderer_get_state", zxv_callback(api_cell_renderer_get_state));
  zxv_export("gtk_cell_renderer_progress_new",
             zxv_callback(api_cell_renderer_progress_new));
  zxv_export("gtk_cell_renderer_render", zxv_callback(api_cell_renderer_render));
  zxv_export("gtk_cell_renderer_set_alignment",
             zxv_callback(api_cell_renderer_set_alignment));
  zxv_export("gtk_cell_renderer_spin_new", zxv_callback(api_cell_renderer_spin_new));
  zxv_export("gtk_cell_renderer_spinner_new",
             zxv_callback(api_cell_renderer_spinner_new));
  zxv_export("gtk_cell_renderer_text_set_fixed_height_from_font",
             zxv_callback(api_cell_renderer_text_set_fixed_height_from_font));
  zxv_export("gtk_cell_renderer_toggle_get_radio",
             zxv_callback(api_cell_renderer_toggle_get_radio));
  zxv_export("gtk_cell_renderer_toggle_set_radio",
             zxv_callback(api_cell_renderer_toggle_set_radio));
  zxv_export("gtk_cell_view_get_displayed_row",
             zxv_callback(api_cell_view_get_displayed_row));
  zxv_export("gtk_cell_view_get_draw_sensitive",
             zxv_callback(api_cell_view_get_draw_sensitive));
  zxv_export("gtk_cell_view_get_fit_model", zxv_callback(api_cell_view_get_fit_model));
  zxv_export("gtk_cell_view_get_model", zxv_callback(api_cell_view_get_model));
  zxv_export("gtk_cell_view_new", zxv_callback(api_cell_view_new));
  zxv_export("gtk_cell_view_new_with_context",
             zxv_callback(api_cell_view_new_with_context));
  zxv_export("gtk_cell_view_new_with_markup",
             zxv_callback(api_cell_view_new_with_markup));
  zxv_export("gtk_cell_view_new_with_pixbuf",
             zxv_callback(api_cell_view_new_with_pixbuf));
  zxv_export("gtk_cell_view_new_with_text", zxv_callback(api_cell_view_new_with_text));
  zxv_export("gtk_cell_view_set_displayed_row",
             zxv_callback(api_cell_view_set_displayed_row));
  zxv_export("gtk_cell_view_set_draw_sensitive",
             zxv_callback(api_cell_view_set_draw_sensitive));
  zxv_export("gtk_cell_view_set_fit_model", zxv_callback(api_cell_view_set_fit_model));
  zxv_export("gtk_cell_view_set_model", zxv_callback(api_cell_view_set_model));
  zxv_export("gtk_check_button_new", zxv_callback(api_check_button_new));
  zxv_export("gtk_check_button_new_with_label",
             zxv_callback(api_check_button_new_with_label));
  zxv_export("gtk_check_button_new_with_mnemonic",
             zxv_callback(api_check_button_new_with_mnemonic));
  zxv_export("gtk_check_menu_item_get_active",
             zxv_callback(api_check_menu_item_get_active));
  zxv_export("gtk_check_menu_item_get_draw_as_radio",
             zxv_callback(api_check_menu_item_get_draw_as_radio));
  zxv_export("gtk_check_menu_item_get_inconsistent",
             zxv_callback(api_check_menu_item_get_inconsistent));
  zxv_export("gtk_check_menu_item_new", zxv_callback(api_check_menu_item_new));
  zxv_export("gtk_check_menu_item_new_with_label",
             zxv_callback(api_check_menu_item_new_with_label));
  zxv_export("gtk_check_menu_item_new_with_mnemonic",
             zxv_callback(api_check_menu_item_new_with_mnemonic));
  zxv_export("gtk_check_menu_item_set_active",
             zxv_callback(api_check_menu_item_set_active));
  zxv_export("gtk_check_menu_item_set_draw_as_radio",
             zxv_callback(api_check_menu_item_set_draw_as_radio));
  zxv_export("gtk_check_menu_item_set_inconsistent",
             zxv_callback(api_check_menu_item_set_inconsistent));
  zxv_export("gtk_check_menu_item_toggled", zxv_callback(api_check_menu_item_toggled));
  zxv_export("gtk_check_version", zxv_callback(api_check_version));
  zxv_export("gtk_clipboard_clear", zxv_callback(api_clipboard_clear));
  zxv_export("gtk_clipboard_get", zxv_callback(api_clipboard_get));
  zxv_export("gtk_clipboard_get_default", zxv_callback(api_clipboard_get_default));
  zxv_export("gtk_clipboard_get_display", zxv_callback(api_clipboard_get_display));
  zxv_export("gtk_clipboard_get_for_display",
             zxv_callback(api_clipboard_get_for_display));
  zxv_export("gtk_clipboard_get_owner", zxv_callback(api_clipboard_get_owner));
  zxv_export("gtk_clipboard_get_selection", zxv_callback(api_clipboard_get_selection));
  zxv_export("gtk_clipboard_request_contents",
             zxv_callback(api_clipboard_request_contents));
  zxv_export("gtk_clipboard_request_image", zxv_callback(api_clipboard_request_image));
  zxv_export("gtk_clipboard_request_rich_text",
             zxv_callback(api_clipboard_request_rich_text));
  zxv_export("gtk_clipboard_request_targets",
             zxv_callback(api_clipboard_request_targets));
  zxv_export("gtk_clipboard_request_text", zxv_callback(api_clipboard_request_text));
  zxv_export("gtk_clipboard_request_uris", zxv_callback(api_clipboard_request_uris));
  zxv_export("gtk_clipboard_set_can_store", zxv_callback(api_clipboard_set_can_store));
  zxv_export("gtk_clipboard_set_image", zxv_callback(api_clipboard_set_image));
  zxv_export("gtk_clipboard_set_text", zxv_callback(api_clipboard_set_text));
  zxv_export("gtk_clipboard_set_with_data", zxv_callback(api_clipboard_set_with_data));
  zxv_export("gtk_clipboard_set_with_owner",
             zxv_callback(api_clipboard_set_with_owner));
  zxv_export("gtk_clipboard_store", zxv_callback(api_clipboard_store));
  zxv_export("gtk_clipboard_wait_for_contents",
             zxv_callback(api_clipboard_wait_for_contents));
  zxv_export("gtk_clipboard_wait_for_image",
             zxv_callback(api_clipboard_wait_for_image));
  zxv_export("gtk_clipboard_wait_for_rich_text",
             zxv_callback(api_clipboard_wait_for_rich_text));
  zxv_export("gtk_clipboard_wait_for_targets",
             zxv_callback(api_clipboard_wait_for_targets));
  zxv_export("gtk_clipboard_wait_for_text", zxv_callback(api_clipboard_wait_for_text));
  zxv_export("gtk_clipboard_wait_for_uris", zxv_callback(api_clipboard_wait_for_uris));
  zxv_export("gtk_clipboard_wait_is_image_available",
             zxv_callback(api_clipboard_wait_is_image_available));
  zxv_export("gtk_clipboard_wait_is_rich_text_available",
             zxv_callback(api_clipboard_wait_is_rich_text_available));
  zxv_export("gtk_clipboard_wait_is_target_available",
             zxv_callback(api_clipboard_wait_is_target_available));
  zxv_export("gtk_clipboard_wait_is_text_available",
             zxv_callback(api_clipboard_wait_is_text_available));
  zxv_export("gtk_clipboard_wait_is_uris_available",
             zxv_callback(api_clipboard_wait_is_uris_available));
  zxv_export("gtk_color_button_get_alpha", zxv_callback(api_color_button_get_alpha));
  zxv_export("gtk_color_button_get_color", zxv_callback(api_color_button_get_color));
  zxv_export("gtk_color_button_get_rgba", zxv_callback(api_color_button_get_rgba));
  zxv_export("gtk_color_button_get_title", zxv_callback(api_color_button_get_title));
  zxv_export("gtk_color_button_get_use_alpha",
             zxv_callback(api_color_button_get_use_alpha));
  zxv_export("gtk_color_button_new", zxv_callback(api_color_button_new));
  zxv_export("gtk_color_button_new_with_color",
             zxv_callback(api_color_button_new_with_color));
  zxv_export("gtk_color_button_new_with_rgba",
             zxv_callback(api_color_button_new_with_rgba));
  zxv_export("gtk_color_button_set_alpha", zxv_callback(api_color_button_set_alpha));
  zxv_export("gtk_color_button_set_color", zxv_callback(api_color_button_set_color));
  zxv_export("gtk_color_button_set_rgba", zxv_callback(api_color_button_set_rgba));
  zxv_export("gtk_color_button_set_title", zxv_callback(api_color_button_set_title));
  zxv_export("gtk_color_button_set_use_alpha",
             zxv_callback(api_color_button_set_use_alpha));
  zxv_export("gtk_color_chooser_add_palette",
             zxv_callback(api_color_chooser_add_palette));
  zxv_export("gtk_color_chooser_dialog_new",
             zxv_callback(api_color_chooser_dialog_new));
  zxv_export("gtk_color_chooser_get_rgba", zxv_callback(api_color_chooser_get_rgba));
  zxv_export("gtk_color_chooser_get_use_alpha",
             zxv_callback(api_color_chooser_get_use_alpha));
  zxv_export("gtk_color_chooser_set_rgba", zxv_callback(api_color_chooser_set_rgba));
  zxv_export("gtk_color_chooser_set_use_alpha",
             zxv_callback(api_color_chooser_set_use_alpha));
  zxv_export("gtk_color_chooser_widget_new",
             zxv_callback(api_color_chooser_widget_new));
  zxv_export("gtk_color_selection_dialog_get_color_selection",
             zxv_callback(api_color_selection_dialog_get_color_selection));
  zxv_export("gtk_color_selection_dialog_new",
             zxv_callback(api_color_selection_dialog_new));
  zxv_export("gtk_color_selection_get_current_alpha",
             zxv_callback(api_color_selection_get_current_alpha));
  zxv_export("gtk_color_selection_get_current_color",
             zxv_callback(api_color_selection_get_current_color));
  zxv_export("gtk_color_selection_get_current_rgba",
             zxv_callback(api_color_selection_get_current_rgba));
  zxv_export("gtk_color_selection_get_has_opacity_control",
             zxv_callback(api_color_selection_get_has_opacity_control));
  zxv_export("gtk_color_selection_get_has_palette",
             zxv_callback(api_color_selection_get_has_palette));
  zxv_export("gtk_color_selection_get_previous_alpha",
             zxv_callback(api_color_selection_get_previous_alpha));
  zxv_export("gtk_color_selection_get_previous_color",
             zxv_callback(api_color_selection_get_previous_color));
  zxv_export("gtk_color_selection_get_previous_rgba",
             zxv_callback(api_color_selection_get_previous_rgba));
  zxv_export("gtk_color_selection_is_adjusting",
             zxv_callback(api_color_selection_is_adjusting));
  zxv_export("gtk_color_selection_new", zxv_callback(api_color_selection_new));
  zxv_export("gtk_color_selection_palette_from_string",
             zxv_callback(api_color_selection_palette_from_string));
  zxv_export("gtk_color_selection_palette_to_string",
             zxv_callback(api_color_selection_palette_to_string));
  zxv_export("gtk_color_selection_set_change_palette_with_screen_hook",
             zxv_callback(api_color_selection_set_change_palette_with_screen_hook));
  zxv_export("gtk_color_selection_set_current_alpha",
             zxv_callback(api_color_selection_set_current_alpha));
  zxv_export("gtk_color_selection_set_current_color",
             zxv_callback(api_color_selection_set_current_color));
  zxv_export("gtk_color_selection_set_current_rgba",
             zxv_callback(api_color_selection_set_current_rgba));
  zxv_export("gtk_color_selection_set_has_opacity_control",
             zxv_callback(api_color_selection_set_has_opacity_control));
  zxv_export("gtk_color_selection_set_has_palette",
             zxv_callback(api_color_selection_set_has_palette));
  zxv_export("gtk_color_selection_set_previous_alpha",
             zxv_callback(api_color_selection_set_previous_alpha));
  zxv_export("gtk_color_selection_set_previous_color",
             zxv_callback(api_color_selection_set_previous_color));
  zxv_export("gtk_color_selection_set_previous_rgba",
             zxv_callback(api_color_selection_set_previous_rgba));
  zxv_export("gtk_combo_box_get_active", zxv_callback(api_combo_box_get_active));
  zxv_export("gtk_combo_box_get_active_id", zxv_callback(api_combo_box_get_active_id));
  zxv_export("gtk_combo_box_get_active_iter",
             zxv_callback(api_combo_box_get_active_iter));
  zxv_export("gtk_combo_box_get_add_tearoffs",
             zxv_callback(api_combo_box_get_add_tearoffs));
  zxv_export("gtk_combo_box_get_button_sensitivity",
             zxv_callback(api_combo_box_get_button_sensitivity));
  zxv_export("gtk_combo_box_get_column_span_column",
             zxv_callback(api_combo_box_get_column_span_column));
  zxv_export("gtk_combo_box_get_entry_text_column",
             zxv_callback(api_combo_box_get_entry_text_column));
  zxv_export("gtk_combo_box_get_focus_on_click",
             zxv_callback(api_combo_box_get_focus_on_click));
  zxv_export("gtk_combo_box_get_has_entry", zxv_callback(api_combo_box_get_has_entry));
  zxv_export("gtk_combo_box_get_id_column", zxv_callback(api_combo_box_get_id_column));
  zxv_export("gtk_combo_box_get_model", zxv_callback(api_combo_box_get_model));
  zxv_export("gtk_combo_box_get_popup_fixed_width",
             zxv_callback(api_combo_box_get_popup_fixed_width));
  zxv_export("gtk_combo_box_get_row_span_column",
             zxv_callback(api_combo_box_get_row_span_column));
  zxv_export("gtk_combo_box_get_title", zxv_callback(api_combo_box_get_title));
  zxv_export("gtk_combo_box_get_wrap_width",
             zxv_callback(api_combo_box_get_wrap_width));
  zxv_export("gtk_combo_box_new", zxv_callback(api_combo_box_new));
  zxv_export("gtk_combo_box_new_with_area", zxv_callback(api_combo_box_new_with_area));
  zxv_export("gtk_combo_box_new_with_area_and_entry",
             zxv_callback(api_combo_box_new_with_area_and_entry));
  zxv_export("gtk_combo_box_new_with_entry",
             zxv_callback(api_combo_box_new_with_entry));
  zxv_export("gtk_combo_box_new_with_model",
             zxv_callback(api_combo_box_new_with_model));
  zxv_export("gtk_combo_box_new_with_model_and_entry",
             zxv_callback(api_combo_box_new_with_model_and_entry));
  zxv_export("gtk_combo_box_set_active", zxv_callback(api_combo_box_set_active));
  zxv_export("gtk_combo_box_set_active_id", zxv_callback(api_combo_box_set_active_id));
  zxv_export("gtk_combo_box_set_active_iter",
             zxv_callback(api_combo_box_set_active_iter));
  zxv_export("gtk_combo_box_set_add_tearoffs",
             zxv_callback(api_combo_box_set_add_tearoffs));
  zxv_export("gtk_combo_box_set_button_sensitivity",
             zxv_callback(api_combo_box_set_button_sensitivity));
  zxv_export("gtk_combo_box_set_column_span_column",
             zxv_callback(api_combo_box_set_column_span_column));
  zxv_export("gtk_combo_box_set_entry_text_column",
             zxv_callback(api_combo_box_set_entry_text_column));
  zxv_export("gtk_combo_box_set_focus_on_click",
             zxv_callback(api_combo_box_set_focus_on_click));
  zxv_export("gtk_combo_box_set_id_column", zxv_callback(api_combo_box_set_id_column));
  zxv_export("gtk_combo_box_set_model", zxv_callback(api_combo_box_set_model));
  zxv_export("gtk_combo_box_set_popup_fixed_width",
             zxv_callback(api_combo_box_set_popup_fixed_width));
  zxv_export("gtk_combo_box_set_row_span_column",
             zxv_callback(api_combo_box_set_row_span_column));
  zxv_export("gtk_combo_box_set_title", zxv_callback(api_combo_box_set_title));
  zxv_export("gtk_combo_box_set_wrap_width",
             zxv_callback(api_combo_box_set_wrap_width));
  zxv_export("gtk_combo_box_text_append", zxv_callback(api_combo_box_text_append));
  zxv_export("gtk_combo_box_text_append_text",
             zxv_callback(api_combo_box_text_append_text));
  zxv_export("gtk_combo_box_text_get_active_text",
             zxv_callback(api_combo_box_text_get_active_text));
  zxv_export("gtk_combo_box_text_insert", zxv_callback(api_combo_box_text_insert));
  zxv_export("gtk_combo_box_text_insert_text",
             zxv_callback(api_combo_box_text_insert_text));
  zxv_export("gtk_combo_box_text_new", zxv_callback(api_combo_box_text_new));
  zxv_export("gtk_combo_box_text_new_with_entry",
             zxv_callback(api_combo_box_text_new_with_entry));
  zxv_export("gtk_combo_box_text_prepend", zxv_callback(api_combo_box_text_prepend));
  zxv_export("gtk_combo_box_text_prepend_text",
             zxv_callback(api_combo_box_text_prepend_text));
  zxv_export("gtk_combo_box_text_remove", zxv_callback(api_combo_box_text_remove));
  zxv_export("gtk_combo_box_text_remove_all",
             zxv_callback(api_combo_box_text_remove_all));
  zxv_export("gtk_container_add_with_properties",
             zxv_callback(api_container_add_with_properties));
  zxv_export("gtk_container_cell_accessible_add_child",
             zxv_callback(api_container_cell_accessible_add_child));
  zxv_export("gtk_container_cell_accessible_get_children",
             zxv_callback(api_container_cell_accessible_get_children));
  zxv_export("gtk_container_cell_accessible_new",
             zxv_callback(api_container_cell_accessible_new));
  zxv_export("gtk_container_cell_accessible_remove_child",
             zxv_callback(api_container_cell_accessible_remove_child));
  zxv_export("gtk_container_check_resize", zxv_callback(api_container_check_resize));
  zxv_export("gtk_container_child_get", zxv_callback(api_container_child_get));
  zxv_export("gtk_container_child_get_property",
             zxv_callback(api_container_child_get_property));
  zxv_export("gtk_container_child_get_valist",
             zxv_callback(api_container_child_get_valist));
  zxv_export("gtk_container_child_notify", zxv_callback(api_container_child_notify));
  zxv_export("gtk_container_child_notify_by_pspec",
             zxv_callback(api_container_child_notify_by_pspec));
  zxv_export("gtk_container_child_set", zxv_callback(api_container_child_set));
  zxv_export("gtk_container_child_set_property",
             zxv_callback(api_container_child_set_property));
  zxv_export("gtk_container_child_set_valist",
             zxv_callback(api_container_child_set_valist));
  zxv_export("gtk_container_child_type", zxv_callback(api_container_child_type));
  zxv_export("gtk_container_forall", zxv_callback(api_container_forall));
  zxv_export("gtk_container_foreach", zxv_callback(api_container_foreach));
  zxv_export("gtk_container_get_focus_chain",
             zxv_callback(api_container_get_focus_chain));
  zxv_export("gtk_container_get_focus_child",
             zxv_callback(api_container_get_focus_child));
  zxv_export("gtk_container_get_focus_hadjustment",
             zxv_callback(api_container_get_focus_hadjustment));
  zxv_export("gtk_container_get_focus_vadjustment",
             zxv_callback(api_container_get_focus_vadjustment));
  zxv_export("gtk_container_get_path_for_child",
             zxv_callback(api_container_get_path_for_child));
  zxv_export("gtk_container_get_resize_mode",
             zxv_callback(api_container_get_resize_mode));
  zxv_export("gtk_container_resize_children",
             zxv_callback(api_container_resize_children));
  zxv_export("gtk_container_set_focus_chain",
             zxv_callback(api_container_set_focus_chain));
  zxv_export("gtk_container_set_focus_child",
             zxv_callback(api_container_set_focus_child));
  zxv_export("gtk_container_set_focus_hadjustment",
             zxv_callback(api_container_set_focus_hadjustment));
  zxv_export("gtk_container_set_focus_vadjustment",
             zxv_callback(api_container_set_focus_vadjustment));
  zxv_export("gtk_container_set_reallocate_redraws",
             zxv_callback(api_container_set_reallocate_redraws));
  zxv_export("gtk_container_set_resize_mode",
             zxv_callback(api_container_set_resize_mode));
  zxv_export("gtk_container_unset_focus_chain",
             zxv_callback(api_container_unset_focus_chain));
  zxv_export("gtk_css_provider_error_quark",
             zxv_callback(api_css_provider_error_quark));
  zxv_export("gtk_css_provider_get_default",
             zxv_callback(api_css_provider_get_default));
  zxv_export("gtk_css_provider_get_named", zxv_callback(api_css_provider_get_named));
  zxv_export("gtk_css_provider_load_from_data",
             zxv_callback(api_css_provider_load_from_data));
  zxv_export("gtk_css_provider_load_from_file",
             zxv_callback(api_css_provider_load_from_file));
  zxv_export("gtk_css_provider_load_from_path",
             zxv_callback(api_css_provider_load_from_path));
  zxv_export("gtk_css_provider_new", zxv_callback(api_css_provider_new));
  zxv_export("gtk_css_provider_to_string", zxv_callback(api_css_provider_to_string));
  zxv_export("gtk_css_section_get_end_line",
             zxv_callback(api_css_section_get_end_line));
  zxv_export("gtk_css_section_get_end_position",
             zxv_callback(api_css_section_get_end_position));
  zxv_export("gtk_css_section_get_file", zxv_callback(api_css_section_get_file));
  zxv_export("gtk_css_section_get_parent", zxv_callback(api_css_section_get_parent));
  zxv_export("gtk_css_section_get_section_type",
             zxv_callback(api_css_section_get_section_type));
  zxv_export("gtk_css_section_get_start_line",
             zxv_callback(api_css_section_get_start_line));
  zxv_export("gtk_css_section_get_start_position",
             zxv_callback(api_css_section_get_start_position));
  zxv_export("gtk_css_section_ref", zxv_callback(api_css_section_ref));
  zxv_export("gtk_css_section_unref", zxv_callback(api_css_section_unref));
  zxv_export("gtk_dialog_add_action_widget",
             zxv_callback(api_dialog_add_action_widget));
  zxv_export("gtk_dialog_add_button", zxv_callback(api_dialog_add_button));
  zxv_export("gtk_dialog_add_buttons", zxv_callback(api_dialog_add_buttons));
  zxv_export("gtk_dialog_get_action_area", zxv_callback(api_dialog_get_action_area));
  zxv_export("gtk_dialog_get_content_area", zxv_callback(api_dialog_get_content_area));
  zxv_export("gtk_dialog_get_header_bar", zxv_callback(api_dialog_get_header_bar));
  zxv_export("gtk_dialog_get_response_for_widget",
             zxv_callback(api_dialog_get_response_for_widget));
  zxv_export("gtk_dialog_get_widget_for_response",
             zxv_callback(api_dialog_get_widget_for_response));
  zxv_export("gtk_dialog_new", zxv_callback(api_dialog_new));
  zxv_export("gtk_dialog_new_with_buttons", zxv_callback(api_dialog_new_with_buttons));
  zxv_export("gtk_dialog_response", zxv_callback(api_dialog_response));
  zxv_export("gtk_dialog_set_alternative_button_order",
             zxv_callback(api_dialog_set_alternative_button_order));
  zxv_export("gtk_dialog_set_alternative_button_order_from_array",
             zxv_callback(api_dialog_set_alternative_button_order_from_array));
  zxv_export("gtk_dialog_set_default_response",
             zxv_callback(api_dialog_set_default_response));
  zxv_export("gtk_dialog_set_response_sensitive",
             zxv_callback(api_dialog_set_response_sensitive));
  zxv_export("gtk_drag_begin", zxv_callback(api_drag_begin));
  zxv_export("gtk_drag_begin_with_coordinates",
             zxv_callback(api_drag_begin_with_coordinates));
  zxv_export("gtk_drag_cancel", zxv_callback(api_drag_cancel));
  zxv_export("gtk_drag_check_threshold", zxv_callback(api_drag_check_threshold));
  zxv_export("gtk_drag_dest_add_image_targets",
             zxv_callback(api_drag_dest_add_image_targets));
  zxv_export("gtk_drag_dest_add_text_targets",
             zxv_callback(api_drag_dest_add_text_targets));
  zxv_export("gtk_drag_dest_add_uri_targets",
             zxv_callback(api_drag_dest_add_uri_targets));
  zxv_export("gtk_drag_dest_find_target", zxv_callback(api_drag_dest_find_target));
  zxv_export("gtk_drag_dest_get_target_list",
             zxv_callback(api_drag_dest_get_target_list));
  zxv_export("gtk_drag_dest_get_track_motion",
             zxv_callback(api_drag_dest_get_track_motion));
  zxv_export("gtk_drag_dest_set", zxv_callback(api_drag_dest_set));
  zxv_export("gtk_drag_dest_set_proxy", zxv_callback(api_drag_dest_set_proxy));
  zxv_export("gtk_drag_dest_set_target_list",
             zxv_callback(api_drag_dest_set_target_list));
  zxv_export("gtk_drag_dest_set_track_motion",
             zxv_callback(api_drag_dest_set_track_motion));
  zxv_export("gtk_drag_dest_unset", zxv_callback(api_drag_dest_unset));
  zxv_export("gtk_drag_finish", zxv_callback(api_drag_finish));
  zxv_export("gtk_drag_get_data", zxv_callback(api_drag_get_data));
  zxv_export("gtk_drag_get_source_widget", zxv_callback(api_drag_get_source_widget));
  zxv_export("gtk_drag_highlight", zxv_callback(api_drag_highlight));
  zxv_export("gtk_drag_set_icon_default", zxv_callback(api_drag_set_icon_default));
  zxv_export("gtk_drag_set_icon_gicon", zxv_callback(api_drag_set_icon_gicon));
  zxv_export("gtk_drag_set_icon_name", zxv_callback(api_drag_set_icon_name));
  zxv_export("gtk_drag_set_icon_pixbuf", zxv_callback(api_drag_set_icon_pixbuf));
  zxv_export("gtk_drag_set_icon_stock", zxv_callback(api_drag_set_icon_stock));
  zxv_export("gtk_drag_set_icon_surface", zxv_callback(api_drag_set_icon_surface));
  zxv_export("gtk_drag_set_icon_widget", zxv_callback(api_drag_set_icon_widget));
  zxv_export("gtk_drag_source_add_image_targets",
             zxv_callback(api_drag_source_add_image_targets));
  zxv_export("gtk_drag_source_add_text_targets",
             zxv_callback(api_drag_source_add_text_targets));
  zxv_export("gtk_drag_source_add_uri_targets",
             zxv_callback(api_drag_source_add_uri_targets));
  zxv_export("gtk_drag_source_get_target_list",
             zxv_callback(api_drag_source_get_target_list));
  zxv_export("gtk_drag_source_set", zxv_callback(api_drag_source_set));
  zxv_export("gtk_drag_source_set_icon_gicon",
             zxv_callback(api_drag_source_set_icon_gicon));
  zxv_export("gtk_drag_source_set_icon_name",
             zxv_callback(api_drag_source_set_icon_name));
  zxv_export("gtk_drag_source_set_icon_pixbuf",
             zxv_callback(api_drag_source_set_icon_pixbuf));
  zxv_export("gtk_drag_source_set_icon_stock",
             zxv_callback(api_drag_source_set_icon_stock));
  zxv_export("gtk_drag_source_set_target_list",
             zxv_callback(api_drag_source_set_target_list));
  zxv_export("gtk_drag_source_unset", zxv_callback(api_drag_source_unset));
  zxv_export("gtk_drag_unhighlight", zxv_callback(api_drag_unhighlight));
  zxv_export("gtk_editable_copy_clipboard", zxv_callback(api_editable_copy_clipboard));
  zxv_export("gtk_editable_cut_clipboard", zxv_callback(api_editable_cut_clipboard));
  zxv_export("gtk_editable_delete_selection",
             zxv_callback(api_editable_delete_selection));
  zxv_export("gtk_editable_delete_text", zxv_callback(api_editable_delete_text));
  zxv_export("gtk_editable_get_chars", zxv_callback(api_editable_get_chars));
  zxv_export("gtk_editable_get_editable", zxv_callback(api_editable_get_editable));
  zxv_export("gtk_editable_get_position", zxv_callback(api_editable_get_position));
  zxv_export("gtk_editable_get_selection_bounds",
             zxv_callback(api_editable_get_selection_bounds));
  zxv_export("gtk_editable_insert_text", zxv_callback(api_editable_insert_text));
  zxv_export("gtk_editable_paste_clipboard",
             zxv_callback(api_editable_paste_clipboard));
  zxv_export("gtk_editable_select_region", zxv_callback(api_editable_select_region));
  zxv_export("gtk_editable_set_editable", zxv_callback(api_editable_set_editable));
  zxv_export("gtk_editable_set_position", zxv_callback(api_editable_set_position));
  zxv_export("gtk_entry_buffer_delete_text",
             zxv_callback(api_entry_buffer_delete_text));
  zxv_export("gtk_entry_buffer_emit_deleted_text",
             zxv_callback(api_entry_buffer_emit_deleted_text));
  zxv_export("gtk_entry_buffer_emit_inserted_text",
             zxv_callback(api_entry_buffer_emit_inserted_text));
  zxv_export("gtk_entry_buffer_get_bytes", zxv_callback(api_entry_buffer_get_bytes));
  zxv_export("gtk_entry_buffer_get_length", zxv_callback(api_entry_buffer_get_length));
  zxv_export("gtk_entry_buffer_get_max_length",
             zxv_callback(api_entry_buffer_get_max_length));
  zxv_export("gtk_entry_buffer_get_text", zxv_callback(api_entry_buffer_get_text));
  zxv_export("gtk_entry_buffer_insert_text",
             zxv_callback(api_entry_buffer_insert_text));
  zxv_export("gtk_entry_buffer_new", zxv_callback(api_entry_buffer_new));
  zxv_export("gtk_entry_buffer_set_max_length",
             zxv_callback(api_entry_buffer_set_max_length));
  zxv_export("gtk_entry_buffer_set_text", zxv_callback(api_entry_buffer_set_text));
  zxv_export("gtk_entry_completion_complete",
             zxv_callback(api_entry_completion_complete));
  zxv_export("gtk_entry_completion_compute_prefix",
             zxv_callback(api_entry_completion_compute_prefix));
  zxv_export("gtk_entry_completion_delete_action",
             zxv_callback(api_entry_completion_delete_action));
  zxv_export("gtk_entry_completion_get_completion_prefix",
             zxv_callback(api_entry_completion_get_completion_prefix));
  zxv_export("gtk_entry_completion_get_entry",
             zxv_callback(api_entry_completion_get_entry));
  zxv_export("gtk_entry_completion_get_inline_completion",
             zxv_callback(api_entry_completion_get_inline_completion));
  zxv_export("gtk_entry_completion_get_inline_selection",
             zxv_callback(api_entry_completion_get_inline_selection));
  zxv_export("gtk_entry_completion_get_minimum_key_length",
             zxv_callback(api_entry_completion_get_minimum_key_length));
  zxv_export("gtk_entry_completion_get_model",
             zxv_callback(api_entry_completion_get_model));
  zxv_export("gtk_entry_completion_get_popup_completion",
             zxv_callback(api_entry_completion_get_popup_completion));
  zxv_export("gtk_entry_completion_get_popup_set_width",
             zxv_callback(api_entry_completion_get_popup_set_width));
  zxv_export("gtk_entry_completion_get_popup_single_match",
             zxv_callback(api_entry_completion_get_popup_single_match));
  zxv_export("gtk_entry_completion_get_text_column",
             zxv_callback(api_entry_completion_get_text_column));
  zxv_export("gtk_entry_completion_insert_action_markup",
             zxv_callback(api_entry_completion_insert_action_markup));
  zxv_export("gtk_entry_completion_insert_action_text",
             zxv_callback(api_entry_completion_insert_action_text));
  zxv_export("gtk_entry_completion_insert_prefix",
             zxv_callback(api_entry_completion_insert_prefix));
  zxv_export("gtk_entry_completion_new", zxv_callback(api_entry_completion_new));
  zxv_export("gtk_entry_completion_new_with_area",
             zxv_callback(api_entry_completion_new_with_area));
  zxv_export("gtk_entry_completion_set_inline_completion",
             zxv_callback(api_entry_completion_set_inline_completion));
  zxv_export("gtk_entry_completion_set_inline_selection",
             zxv_callback(api_entry_completion_set_inline_selection));
  zxv_export("gtk_entry_completion_set_match_func",
             zxv_callback(api_entry_completion_set_match_func));
  zxv_export("gtk_entry_completion_set_minimum_key_length",
             zxv_callback(api_entry_completion_set_minimum_key_length));
  zxv_export("gtk_entry_completion_set_model",
             zxv_callback(api_entry_completion_set_model));
  zxv_export("gtk_entry_completion_set_popup_completion",
             zxv_callback(api_entry_completion_set_popup_completion));
  zxv_export("gtk_entry_completion_set_popup_set_width",
             zxv_callback(api_entry_completion_set_popup_set_width));
  zxv_export("gtk_entry_completion_set_popup_single_match",
             zxv_callback(api_entry_completion_set_popup_single_match));
  zxv_export("gtk_entry_completion_set_text_column",
             zxv_callback(api_entry_completion_set_text_column));
  zxv_export("gtk_entry_get_activates_default",
             zxv_callback(api_entry_get_activates_default));
  zxv_export("gtk_entry_get_alignment", zxv_callback(api_entry_get_alignment));
  zxv_export("gtk_entry_get_attributes", zxv_callback(api_entry_get_attributes));
  zxv_export("gtk_entry_get_buffer", zxv_callback(api_entry_get_buffer));
  zxv_export("gtk_entry_get_completion", zxv_callback(api_entry_get_completion));
  zxv_export("gtk_entry_get_current_icon_drag_source",
             zxv_callback(api_entry_get_current_icon_drag_source));
  zxv_export("gtk_entry_get_cursor_hadjustment",
             zxv_callback(api_entry_get_cursor_hadjustment));
  zxv_export("gtk_entry_get_has_frame", zxv_callback(api_entry_get_has_frame));
  zxv_export("gtk_entry_get_icon_activatable",
             zxv_callback(api_entry_get_icon_activatable));
  zxv_export("gtk_entry_get_icon_area", zxv_callback(api_entry_get_icon_area));
  zxv_export("gtk_entry_get_icon_at_pos", zxv_callback(api_entry_get_icon_at_pos));
  zxv_export("gtk_entry_get_icon_gicon", zxv_callback(api_entry_get_icon_gicon));
  zxv_export("gtk_entry_get_icon_name", zxv_callback(api_entry_get_icon_name));
  zxv_export("gtk_entry_get_icon_pixbuf", zxv_callback(api_entry_get_icon_pixbuf));
  zxv_export("gtk_entry_get_icon_sensitive",
             zxv_callback(api_entry_get_icon_sensitive));
  zxv_export("gtk_entry_get_icon_stock", zxv_callback(api_entry_get_icon_stock));
  zxv_export("gtk_entry_get_icon_storage_type",
             zxv_callback(api_entry_get_icon_storage_type));
  zxv_export("gtk_entry_get_icon_tooltip_markup",
             zxv_callback(api_entry_get_icon_tooltip_markup));
  zxv_export("gtk_entry_get_icon_tooltip_text",
             zxv_callback(api_entry_get_icon_tooltip_text));
  zxv_export("gtk_entry_get_inner_border", zxv_callback(api_entry_get_inner_border));
  zxv_export("gtk_entry_get_input_hints", zxv_callback(api_entry_get_input_hints));
  zxv_export("gtk_entry_get_input_purpose", zxv_callback(api_entry_get_input_purpose));
  zxv_export("gtk_entry_get_invisible_char",
             zxv_callback(api_entry_get_invisible_char));
  zxv_export("gtk_entry_get_max_length", zxv_callback(api_entry_get_max_length));
  zxv_export("gtk_entry_get_max_width_chars",
             zxv_callback(api_entry_get_max_width_chars));
  zxv_export("gtk_entry_get_overwrite_mode",
             zxv_callback(api_entry_get_overwrite_mode));
  zxv_export("gtk_entry_get_placeholder_text",
             zxv_callback(api_entry_get_placeholder_text));
  zxv_export("gtk_entry_get_progress_fraction",
             zxv_callback(api_entry_get_progress_fraction));
  zxv_export("gtk_entry_get_progress_pulse_step",
             zxv_callback(api_entry_get_progress_pulse_step));
  zxv_export("gtk_entry_get_tabs", zxv_callback(api_entry_get_tabs));
  zxv_export("gtk_entry_get_text_area", zxv_callback(api_entry_get_text_area));
  zxv_export("gtk_entry_get_text_length", zxv_callback(api_entry_get_text_length));
  zxv_export("gtk_entry_get_visibility", zxv_callback(api_entry_get_visibility));
  zxv_export("gtk_entry_get_width_chars", zxv_callback(api_entry_get_width_chars));
  zxv_export("gtk_entry_grab_focus_without_selecting",
             zxv_callback(api_entry_grab_focus_without_selecting));
  zxv_export("gtk_entry_im_context_filter_keypress",
             zxv_callback(api_entry_im_context_filter_keypress));
  zxv_export("gtk_entry_layout_index_to_text_index",
             zxv_callback(api_entry_layout_index_to_text_index));
  zxv_export("gtk_entry_new_with_buffer", zxv_callback(api_entry_new_with_buffer));
  zxv_export("gtk_entry_progress_pulse", zxv_callback(api_entry_progress_pulse));
  zxv_export("gtk_entry_reset_im_context", zxv_callback(api_entry_reset_im_context));
  zxv_export("gtk_entry_set_activates_default",
             zxv_callback(api_entry_set_activates_default));
  zxv_export("gtk_entry_set_alignment", zxv_callback(api_entry_set_alignment));
  zxv_export("gtk_entry_set_attributes", zxv_callback(api_entry_set_attributes));
  zxv_export("gtk_entry_set_buffer", zxv_callback(api_entry_set_buffer));
  zxv_export("gtk_entry_set_completion", zxv_callback(api_entry_set_completion));
  zxv_export("gtk_entry_set_cursor_hadjustment",
             zxv_callback(api_entry_set_cursor_hadjustment));
  zxv_export("gtk_entry_set_has_frame", zxv_callback(api_entry_set_has_frame));
  zxv_export("gtk_entry_set_icon_activatable",
             zxv_callback(api_entry_set_icon_activatable));
  zxv_export("gtk_entry_set_icon_drag_source",
             zxv_callback(api_entry_set_icon_drag_source));
  zxv_export("gtk_entry_set_icon_from_gicon",
             zxv_callback(api_entry_set_icon_from_gicon));
  zxv_export("gtk_entry_set_icon_from_icon_name",
             zxv_callback(api_entry_set_icon_from_icon_name));
  zxv_export("gtk_entry_set_icon_from_pixbuf",
             zxv_callback(api_entry_set_icon_from_pixbuf));
  zxv_export("gtk_entry_set_icon_from_stock",
             zxv_callback(api_entry_set_icon_from_stock));
  zxv_export("gtk_entry_set_icon_sensitive",
             zxv_callback(api_entry_set_icon_sensitive));
  zxv_export("gtk_entry_set_icon_tooltip_markup",
             zxv_callback(api_entry_set_icon_tooltip_markup));
  zxv_export("gtk_entry_set_icon_tooltip_text",
             zxv_callback(api_entry_set_icon_tooltip_text));
  zxv_export("gtk_entry_set_inner_border", zxv_callback(api_entry_set_inner_border));
  zxv_export("gtk_entry_set_input_hints", zxv_callback(api_entry_set_input_hints));
  zxv_export("gtk_entry_set_input_purpose", zxv_callback(api_entry_set_input_purpose));
  zxv_export("gtk_entry_set_invisible_char",
             zxv_callback(api_entry_set_invisible_char));
  zxv_export("gtk_entry_set_max_length", zxv_callback(api_entry_set_max_length));
  zxv_export("gtk_entry_set_max_width_chars",
             zxv_callback(api_entry_set_max_width_chars));
  zxv_export("gtk_entry_set_overwrite_mode",
             zxv_callback(api_entry_set_overwrite_mode));
  zxv_export("gtk_entry_set_placeholder_text",
             zxv_callback(api_entry_set_placeholder_text));
  zxv_export("gtk_entry_set_progress_fraction",
             zxv_callback(api_entry_set_progress_fraction));
  zxv_export("gtk_entry_set_progress_pulse_step",
             zxv_callback(api_entry_set_progress_pulse_step));
  zxv_export("gtk_entry_set_tabs", zxv_callback(api_entry_set_tabs));
  zxv_export("gtk_entry_set_visibility", zxv_callback(api_entry_set_visibility));
  zxv_export("gtk_entry_set_width_chars", zxv_callback(api_entry_set_width_chars));
  zxv_export("gtk_entry_text_index_to_layout_index",
             zxv_callback(api_entry_text_index_to_layout_index));
  zxv_export("gtk_entry_unset_invisible_char",
             zxv_callback(api_entry_unset_invisible_char));
  zxv_export("gtk_event_box_get_above_child",
             zxv_callback(api_event_box_get_above_child));
  zxv_export("gtk_event_box_get_visible_window",
             zxv_callback(api_event_box_get_visible_window));
  zxv_export("gtk_event_box_new", zxv_callback(api_event_box_new));
  zxv_export("gtk_event_box_set_above_child",
             zxv_callback(api_event_box_set_above_child));
  zxv_export("gtk_event_box_set_visible_window",
             zxv_callback(api_event_box_set_visible_window));
  zxv_export("gtk_event_controller_get_propagation_phase",
             zxv_callback(api_event_controller_get_propagation_phase));
  zxv_export("gtk_event_controller_get_widget",
             zxv_callback(api_event_controller_get_widget));
  zxv_export("gtk_event_controller_handle_event",
             zxv_callback(api_event_controller_handle_event));
  zxv_export("gtk_event_controller_key_forward",
             zxv_callback(api_event_controller_key_forward));
  zxv_export("gtk_event_controller_key_get_group",
             zxv_callback(api_event_controller_key_get_group));
  zxv_export("gtk_event_controller_key_get_im_context",
             zxv_callback(api_event_controller_key_get_im_context));
  zxv_export("gtk_event_controller_key_new",
             zxv_callback(api_event_controller_key_new));
  zxv_export("gtk_event_controller_key_set_im_context",
             zxv_callback(api_event_controller_key_set_im_context));
  zxv_export("gtk_event_controller_motion_new",
             zxv_callback(api_event_controller_motion_new));
  zxv_export("gtk_event_controller_reset", zxv_callback(api_event_controller_reset));
  zxv_export("gtk_event_controller_scroll_get_flags",
             zxv_callback(api_event_controller_scroll_get_flags));
  zxv_export("gtk_event_controller_scroll_new",
             zxv_callback(api_event_controller_scroll_new));
  zxv_export("gtk_event_controller_scroll_set_flags",
             zxv_callback(api_event_controller_scroll_set_flags));
  zxv_export("gtk_event_controller_set_propagation_phase",
             zxv_callback(api_event_controller_set_propagation_phase));
  zxv_export("gtk_expander_get_expanded", zxv_callback(api_expander_get_expanded));
  zxv_export("gtk_expander_get_label", zxv_callback(api_expander_get_label));
  zxv_export("gtk_expander_get_label_fill", zxv_callback(api_expander_get_label_fill));
  zxv_export("gtk_expander_get_label_widget",
             zxv_callback(api_expander_get_label_widget));
  zxv_export("gtk_expander_get_resize_toplevel",
             zxv_callback(api_expander_get_resize_toplevel));
  zxv_export("gtk_expander_get_spacing", zxv_callback(api_expander_get_spacing));
  zxv_export("gtk_expander_get_use_markup", zxv_callback(api_expander_get_use_markup));
  zxv_export("gtk_expander_get_use_underline",
             zxv_callback(api_expander_get_use_underline));
  zxv_export("gtk_expander_new", zxv_callback(api_expander_new));
  zxv_export("gtk_expander_new_with_mnemonic",
             zxv_callback(api_expander_new_with_mnemonic));
  zxv_export("gtk_expander_set_expanded", zxv_callback(api_expander_set_expanded));
  zxv_export("gtk_expander_set_label", zxv_callback(api_expander_set_label));
  zxv_export("gtk_expander_set_label_fill", zxv_callback(api_expander_set_label_fill));
  zxv_export("gtk_expander_set_label_widget",
             zxv_callback(api_expander_set_label_widget));
  zxv_export("gtk_expander_set_resize_toplevel",
             zxv_callback(api_expander_set_resize_toplevel));
  zxv_export("gtk_expander_set_spacing", zxv_callback(api_expander_set_spacing));
  zxv_export("gtk_expander_set_use_markup", zxv_callback(api_expander_set_use_markup));
  zxv_export("gtk_expander_set_use_underline",
             zxv_callback(api_expander_set_use_underline));
  zxv_export("gtk_false", zxv_callback(api_false));
  zxv_export("gtk_file_chooser_add_choice", zxv_callback(api_file_chooser_add_choice));
  zxv_export("gtk_file_chooser_add_filter", zxv_callback(api_file_chooser_add_filter));
  zxv_export("gtk_file_chooser_add_shortcut_folder",
             zxv_callback(api_file_chooser_add_shortcut_folder));
  zxv_export("gtk_file_chooser_add_shortcut_folder_uri",
             zxv_callback(api_file_chooser_add_shortcut_folder_uri));
  zxv_export("gtk_file_chooser_button_get_focus_on_click",
             zxv_callback(api_file_chooser_button_get_focus_on_click));
  zxv_export("gtk_file_chooser_button_get_title",
             zxv_callback(api_file_chooser_button_get_title));
  zxv_export("gtk_file_chooser_button_get_width_chars",
             zxv_callback(api_file_chooser_button_get_width_chars));
  zxv_export("gtk_file_chooser_button_new", zxv_callback(api_file_chooser_button_new));
  zxv_export("gtk_file_chooser_button_new_with_dialog",
             zxv_callback(api_file_chooser_button_new_with_dialog));
  zxv_export("gtk_file_chooser_button_set_focus_on_click",
             zxv_callback(api_file_chooser_button_set_focus_on_click));
  zxv_export("gtk_file_chooser_button_set_title",
             zxv_callback(api_file_chooser_button_set_title));
  zxv_export("gtk_file_chooser_button_set_width_chars",
             zxv_callback(api_file_chooser_button_set_width_chars));
  zxv_export("gtk_file_chooser_dialog_new", zxv_callback(api_file_chooser_dialog_new));
  zxv_export("gtk_file_chooser_error_quark",
             zxv_callback(api_file_chooser_error_quark));
  zxv_export("gtk_file_chooser_get_action", zxv_callback(api_file_chooser_get_action));
  zxv_export("gtk_file_chooser_get_choice", zxv_callback(api_file_chooser_get_choice));
  zxv_export("gtk_file_chooser_get_create_folders",
             zxv_callback(api_file_chooser_get_create_folders));
  zxv_export("gtk_file_chooser_get_current_folder",
             zxv_callback(api_file_chooser_get_current_folder));
  zxv_export("gtk_file_chooser_get_current_folder_file",
             zxv_callback(api_file_chooser_get_current_folder_file));
  zxv_export("gtk_file_chooser_get_current_folder_uri",
             zxv_callback(api_file_chooser_get_current_folder_uri));
  zxv_export("gtk_file_chooser_get_current_name",
             zxv_callback(api_file_chooser_get_current_name));
  zxv_export("gtk_file_chooser_get_do_overwrite_confirmation",
             zxv_callback(api_file_chooser_get_do_overwrite_confirmation));
  zxv_export("gtk_file_chooser_get_extra_widget",
             zxv_callback(api_file_chooser_get_extra_widget));
  zxv_export("gtk_file_chooser_get_file", zxv_callback(api_file_chooser_get_file));
  zxv_export("gtk_file_chooser_get_filename",
             zxv_callback(api_file_chooser_get_filename));
  zxv_export("gtk_file_chooser_get_filenames",
             zxv_callback(api_file_chooser_get_filenames));
  zxv_export("gtk_file_chooser_get_files", zxv_callback(api_file_chooser_get_files));
  zxv_export("gtk_file_chooser_get_filter", zxv_callback(api_file_chooser_get_filter));
  zxv_export("gtk_file_chooser_get_local_only",
             zxv_callback(api_file_chooser_get_local_only));
  zxv_export("gtk_file_chooser_get_preview_file",
             zxv_callback(api_file_chooser_get_preview_file));
  zxv_export("gtk_file_chooser_get_preview_filename",
             zxv_callback(api_file_chooser_get_preview_filename));
  zxv_export("gtk_file_chooser_get_preview_uri",
             zxv_callback(api_file_chooser_get_preview_uri));
  zxv_export("gtk_file_chooser_get_preview_widget",
             zxv_callback(api_file_chooser_get_preview_widget));
  zxv_export("gtk_file_chooser_get_preview_widget_active",
             zxv_callback(api_file_chooser_get_preview_widget_active));
  zxv_export("gtk_file_chooser_get_select_multiple",
             zxv_callback(api_file_chooser_get_select_multiple));
  zxv_export("gtk_file_chooser_get_show_hidden",
             zxv_callback(api_file_chooser_get_show_hidden));
  zxv_export("gtk_file_chooser_get_uri", zxv_callback(api_file_chooser_get_uri));
  zxv_export("gtk_file_chooser_get_uris", zxv_callback(api_file_chooser_get_uris));
  zxv_export("gtk_file_chooser_get_use_preview_label",
             zxv_callback(api_file_chooser_get_use_preview_label));
  zxv_export("gtk_file_chooser_list_filters",
             zxv_callback(api_file_chooser_list_filters));
  zxv_export("gtk_file_chooser_list_shortcut_folder_uris",
             zxv_callback(api_file_chooser_list_shortcut_folder_uris));
  zxv_export("gtk_file_chooser_list_shortcut_folders",
             zxv_callback(api_file_chooser_list_shortcut_folders));
  zxv_export("gtk_file_chooser_native_get_accept_label",
             zxv_callback(api_file_chooser_native_get_accept_label));
  zxv_export("gtk_file_chooser_native_get_cancel_label",
             zxv_callback(api_file_chooser_native_get_cancel_label));
  zxv_export("gtk_file_chooser_native_new", zxv_callback(api_file_chooser_native_new));
  zxv_export("gtk_file_chooser_native_set_accept_label",
             zxv_callback(api_file_chooser_native_set_accept_label));
  zxv_export("gtk_file_chooser_native_set_cancel_label",
             zxv_callback(api_file_chooser_native_set_cancel_label));
  zxv_export("gtk_file_chooser_remove_choice",
             zxv_callback(api_file_chooser_remove_choice));
  zxv_export("gtk_file_chooser_remove_filter",
             zxv_callback(api_file_chooser_remove_filter));
  zxv_export("gtk_file_chooser_remove_shortcut_folder",
             zxv_callback(api_file_chooser_remove_shortcut_folder));
  zxv_export("gtk_file_chooser_remove_shortcut_folder_uri",
             zxv_callback(api_file_chooser_remove_shortcut_folder_uri));
  zxv_export("gtk_file_chooser_select_all", zxv_callback(api_file_chooser_select_all));
  zxv_export("gtk_file_chooser_select_file",
             zxv_callback(api_file_chooser_select_file));
  zxv_export("gtk_file_chooser_select_filename",
             zxv_callback(api_file_chooser_select_filename));
  zxv_export("gtk_file_chooser_select_uri", zxv_callback(api_file_chooser_select_uri));
  zxv_export("gtk_file_chooser_set_action", zxv_callback(api_file_chooser_set_action));
  zxv_export("gtk_file_chooser_set_choice", zxv_callback(api_file_chooser_set_choice));
  zxv_export("gtk_file_chooser_set_create_folders",
             zxv_callback(api_file_chooser_set_create_folders));
  zxv_export("gtk_file_chooser_set_current_folder",
             zxv_callback(api_file_chooser_set_current_folder));
  zxv_export("gtk_file_chooser_set_current_folder_file",
             zxv_callback(api_file_chooser_set_current_folder_file));
  zxv_export("gtk_file_chooser_set_current_folder_uri",
             zxv_callback(api_file_chooser_set_current_folder_uri));
  zxv_export("gtk_file_chooser_set_current_name",
             zxv_callback(api_file_chooser_set_current_name));
  zxv_export("gtk_file_chooser_set_do_overwrite_confirmation",
             zxv_callback(api_file_chooser_set_do_overwrite_confirmation));
  zxv_export("gtk_file_chooser_set_extra_widget",
             zxv_callback(api_file_chooser_set_extra_widget));
  zxv_export("gtk_file_chooser_set_file", zxv_callback(api_file_chooser_set_file));
  zxv_export("gtk_file_chooser_set_filename",
             zxv_callback(api_file_chooser_set_filename));
  zxv_export("gtk_file_chooser_set_filter", zxv_callback(api_file_chooser_set_filter));
  zxv_export("gtk_file_chooser_set_local_only",
             zxv_callback(api_file_chooser_set_local_only));
  zxv_export("gtk_file_chooser_set_preview_widget",
             zxv_callback(api_file_chooser_set_preview_widget));
  zxv_export("gtk_file_chooser_set_preview_widget_active",
             zxv_callback(api_file_chooser_set_preview_widget_active));
  zxv_export("gtk_file_chooser_set_select_multiple",
             zxv_callback(api_file_chooser_set_select_multiple));
  zxv_export("gtk_file_chooser_set_show_hidden",
             zxv_callback(api_file_chooser_set_show_hidden));
  zxv_export("gtk_file_chooser_set_uri", zxv_callback(api_file_chooser_set_uri));
  zxv_export("gtk_file_chooser_set_use_preview_label",
             zxv_callback(api_file_chooser_set_use_preview_label));
  zxv_export("gtk_file_chooser_unselect_all",
             zxv_callback(api_file_chooser_unselect_all));
  zxv_export("gtk_file_chooser_unselect_file",
             zxv_callback(api_file_chooser_unselect_file));
  zxv_export("gtk_file_chooser_unselect_filename",
             zxv_callback(api_file_chooser_unselect_filename));
  zxv_export("gtk_file_chooser_unselect_uri",
             zxv_callback(api_file_chooser_unselect_uri));
  zxv_export("gtk_file_chooser_widget_new", zxv_callback(api_file_chooser_widget_new));
  zxv_export("gtk_file_filter_add_custom", zxv_callback(api_file_filter_add_custom));
  zxv_export("gtk_file_filter_add_mime_type",
             zxv_callback(api_file_filter_add_mime_type));
  zxv_export("gtk_file_filter_add_pattern", zxv_callback(api_file_filter_add_pattern));
  zxv_export("gtk_file_filter_add_pixbuf_formats",
             zxv_callback(api_file_filter_add_pixbuf_formats));
  zxv_export("gtk_file_filter_filter", zxv_callback(api_file_filter_filter));
  zxv_export("gtk_file_filter_get_name", zxv_callback(api_file_filter_get_name));
  zxv_export("gtk_file_filter_get_needed", zxv_callback(api_file_filter_get_needed));
  zxv_export("gtk_file_filter_new", zxv_callback(api_file_filter_new));
  zxv_export("gtk_file_filter_new_from_gvariant",
             zxv_callback(api_file_filter_new_from_gvariant));
  zxv_export("gtk_file_filter_set_name", zxv_callback(api_file_filter_set_name));
  zxv_export("gtk_file_filter_to_gvariant", zxv_callback(api_file_filter_to_gvariant));
  zxv_export("gtk_fixed_move", zxv_callback(api_fixed_move));
  zxv_export("gtk_fixed_new", zxv_callback(api_fixed_new));
  zxv_export("gtk_fixed_put", zxv_callback(api_fixed_put));
  zxv_export("gtk_flow_box_bind_model", zxv_callback(api_flow_box_bind_model));
  zxv_export("gtk_flow_box_child_changed", zxv_callback(api_flow_box_child_changed));
  zxv_export("gtk_flow_box_child_get_index", zxv_callback(list_child_index));
  zxv_export("gtk_flow_box_child_is_selected", zxv_callback(list_child_selected));
  zxv_export("gtk_flow_box_child_new", zxv_callback(api_flow_box_child_new));
  zxv_export("gtk_flow_box_get_activate_on_single_click",
             zxv_callback(api_flow_box_get_activate_on_single_click));
  zxv_export("gtk_flow_box_get_child_at_index", zxv_callback(child_at));
  zxv_export("gtk_flow_box_get_child_at_pos",
             zxv_callback(api_flow_box_get_child_at_pos));
  zxv_export("gtk_flow_box_get_column_spacing",
             zxv_callback(api_flow_box_get_column_spacing));
  zxv_export("gtk_flow_box_get_homogeneous",
             zxv_callback(api_flow_box_get_homogeneous));
  zxv_export("gtk_flow_box_get_max_children_per_line",
             zxv_callback(api_flow_box_get_max_children_per_line));
  zxv_export("gtk_flow_box_get_min_children_per_line",
             zxv_callback(api_flow_box_get_min_children_per_line));
  zxv_export("gtk_flow_box_get_row_spacing",
             zxv_callback(api_flow_box_get_row_spacing));
  zxv_export("gtk_flow_box_get_selected_children", zxv_callback(list_selection));
  zxv_export("gtk_flow_box_get_selection_mode",
             zxv_callback(api_flow_box_get_selection_mode));
  zxv_export("gtk_flow_box_insert", zxv_callback(list_insert_child));
  zxv_export("gtk_flow_box_invalidate_filter",
             zxv_callback(api_flow_box_invalidate_filter));
  zxv_export("gtk_flow_box_invalidate_sort",
             zxv_callback(api_flow_box_invalidate_sort));
  zxv_export("gtk_flow_box_new", zxv_callback(api_flow_box_new));
  zxv_export("gtk_flow_box_select_all", zxv_callback(api_flow_box_select_all));
  zxv_export("gtk_flow_box_select_child", zxv_callback(api_flow_box_select_child));
  zxv_export("gtk_flow_box_selected_foreach", zxv_callback(list_foreach_selected));
  zxv_export("gtk_flow_box_set_activate_on_single_click",
             zxv_callback(api_flow_box_set_activate_on_single_click));
  zxv_export("gtk_flow_box_set_column_spacing",
             zxv_callback(api_flow_box_set_column_spacing));
  zxv_export("gtk_flow_box_set_filter_func",
             zxv_callback(api_flow_box_set_filter_func));
  zxv_export("gtk_flow_box_set_hadjustment",
             zxv_callback(api_flow_box_set_hadjustment));
  zxv_export("gtk_flow_box_set_homogeneous",
             zxv_callback(api_flow_box_set_homogeneous));
  zxv_export("gtk_flow_box_set_max_children_per_line",
             zxv_callback(api_flow_box_set_max_children_per_line));
  zxv_export("gtk_flow_box_set_min_children_per_line",
             zxv_callback(api_flow_box_set_min_children_per_line));
  zxv_export("gtk_flow_box_set_row_spacing",
             zxv_callback(api_flow_box_set_row_spacing));
  zxv_export("gtk_flow_box_set_selection_mode", zxv_callback(list_mode));
  zxv_export("gtk_flow_box_set_sort_func", zxv_callback(api_flow_box_set_sort_func));
  zxv_export("gtk_flow_box_set_vadjustment",
             zxv_callback(api_flow_box_set_vadjustment));
  zxv_export("gtk_flow_box_unselect_all", zxv_callback(api_flow_box_unselect_all));
  zxv_export("gtk_flow_box_unselect_child", zxv_callback(api_flow_box_unselect_child));
  zxv_export("gtk_font_button_get_font_name",
             zxv_callback(api_font_button_get_font_name));
  zxv_export("gtk_font_button_get_show_size",
             zxv_callback(api_font_button_get_show_size));
  zxv_export("gtk_font_button_get_show_style",
             zxv_callback(api_font_button_get_show_style));
  zxv_export("gtk_font_button_get_title", zxv_callback(api_font_button_get_title));
  zxv_export("gtk_font_button_get_use_font",
             zxv_callback(api_font_button_get_use_font));
  zxv_export("gtk_font_button_get_use_size",
             zxv_callback(api_font_button_get_use_size));
  zxv_export("gtk_font_button_new", zxv_callback(api_font_button_new));
  zxv_export("gtk_font_button_new_with_font",
             zxv_callback(api_font_button_new_with_font));
  zxv_export("gtk_font_button_set_font_name",
             zxv_callback(api_font_button_set_font_name));
  zxv_export("gtk_font_button_set_show_size",
             zxv_callback(api_font_button_set_show_size));
  zxv_export("gtk_font_button_set_show_style",
             zxv_callback(api_font_button_set_show_style));
  zxv_export("gtk_font_button_set_title", zxv_callback(api_font_button_set_title));
  zxv_export("gtk_font_button_set_use_font",
             zxv_callback(api_font_button_set_use_font));
  zxv_export("gtk_font_button_set_use_size",
             zxv_callback(api_font_button_set_use_size));
  zxv_export("gtk_font_chooser_dialog_new", zxv_callback(api_font_chooser_dialog_new));
  zxv_export("gtk_font_chooser_get_font", zxv_callback(api_font_chooser_get_font));
  zxv_export("gtk_font_chooser_get_font_desc",
             zxv_callback(api_font_chooser_get_font_desc));
  zxv_export("gtk_font_chooser_get_font_face",
             zxv_callback(api_font_chooser_get_font_face));
  zxv_export("gtk_font_chooser_get_font_family",
             zxv_callback(api_font_chooser_get_font_family));
  zxv_export("gtk_font_chooser_get_font_features",
             zxv_callback(api_font_chooser_get_font_features));
  zxv_export("gtk_font_chooser_get_font_map",
             zxv_callback(api_font_chooser_get_font_map));
  zxv_export("gtk_font_chooser_get_font_size",
             zxv_callback(api_font_chooser_get_font_size));
  zxv_export("gtk_font_chooser_get_language",
             zxv_callback(api_font_chooser_get_language));
  zxv_export("gtk_font_chooser_get_level", zxv_callback(api_font_chooser_get_level));
  zxv_export("gtk_font_chooser_get_preview_text",
             zxv_callback(api_font_chooser_get_preview_text));
  zxv_export("gtk_font_chooser_get_show_preview_entry",
             zxv_callback(api_font_chooser_get_show_preview_entry));
  zxv_export("gtk_font_chooser_set_filter_func",
             zxv_callback(api_font_chooser_set_filter_func));
  zxv_export("gtk_font_chooser_set_font", zxv_callback(api_font_chooser_set_font));
  zxv_export("gtk_font_chooser_set_font_desc",
             zxv_callback(api_font_chooser_set_font_desc));
  zxv_export("gtk_font_chooser_set_font_map",
             zxv_callback(api_font_chooser_set_font_map));
  zxv_export("gtk_font_chooser_set_language",
             zxv_callback(api_font_chooser_set_language));
  zxv_export("gtk_font_chooser_set_level", zxv_callback(api_font_chooser_set_level));
  zxv_export("gtk_font_chooser_set_preview_text",
             zxv_callback(api_font_chooser_set_preview_text));
  zxv_export("gtk_font_chooser_set_show_preview_entry",
             zxv_callback(api_font_chooser_set_show_preview_entry));
  zxv_export("gtk_font_chooser_widget_new", zxv_callback(api_font_chooser_widget_new));
  zxv_export("gtk_font_selection_dialog_get_cancel_button",
             zxv_callback(api_font_selection_dialog_get_cancel_button));
  zxv_export("gtk_font_selection_dialog_get_font_name",
             zxv_callback(api_font_selection_dialog_get_font_name));
  zxv_export("gtk_font_selection_dialog_get_font_selection",
             zxv_callback(api_font_selection_dialog_get_font_selection));
  zxv_export("gtk_font_selection_dialog_get_ok_button",
             zxv_callback(api_font_selection_dialog_get_ok_button));
  zxv_export("gtk_font_selection_dialog_get_preview_text",
             zxv_callback(api_font_selection_dialog_get_preview_text));
  zxv_export("gtk_font_selection_dialog_new",
             zxv_callback(api_font_selection_dialog_new));
  zxv_export("gtk_font_selection_dialog_set_font_name",
             zxv_callback(api_font_selection_dialog_set_font_name));
  zxv_export("gtk_font_selection_dialog_set_preview_text",
             zxv_callback(api_font_selection_dialog_set_preview_text));
  zxv_export("gtk_font_selection_get_face", zxv_callback(api_font_selection_get_face));
  zxv_export("gtk_font_selection_get_face_list",
             zxv_callback(api_font_selection_get_face_list));
  zxv_export("gtk_font_selection_get_family",
             zxv_callback(api_font_selection_get_family));
  zxv_export("gtk_font_selection_get_family_list",
             zxv_callback(api_font_selection_get_family_list));
  zxv_export("gtk_font_selection_get_font_name",
             zxv_callback(api_font_selection_get_font_name));
  zxv_export("gtk_font_selection_get_preview_entry",
             zxv_callback(api_font_selection_get_preview_entry));
  zxv_export("gtk_font_selection_get_preview_text",
             zxv_callback(api_font_selection_get_preview_text));
  zxv_export("gtk_font_selection_get_size", zxv_callback(api_font_selection_get_size));
  zxv_export("gtk_font_selection_get_size_entry",
             zxv_callback(api_font_selection_get_size_entry));
  zxv_export("gtk_font_selection_get_size_list",
             zxv_callback(api_font_selection_get_size_list));
  zxv_export("gtk_font_selection_new", zxv_callback(api_font_selection_new));
  zxv_export("gtk_font_selection_set_font_name",
             zxv_callback(api_font_selection_set_font_name));
  zxv_export("gtk_font_selection_set_preview_text",
             zxv_callback(api_font_selection_set_preview_text));
  zxv_export("gtk_frame_get_label", zxv_callback(api_frame_get_label));
  zxv_export("gtk_frame_get_label_align", zxv_callback(api_frame_get_label_align));
  zxv_export("gtk_frame_get_label_widget", zxv_callback(api_frame_get_label_widget));
  zxv_export("gtk_frame_get_shadow_type", zxv_callback(api_frame_get_shadow_type));
  zxv_export("gtk_frame_new", zxv_callback(api_frame_new));
  zxv_export("gtk_frame_set_label", zxv_callback(api_frame_set_label));
  zxv_export("gtk_frame_set_label_align", zxv_callback(api_frame_set_label_align));
  zxv_export("gtk_frame_set_label_widget", zxv_callback(api_frame_set_label_widget));
  zxv_export("gtk_frame_set_shadow_type", zxv_callback(api_frame_set_shadow_type));
  zxv_export("gtk_gesture_drag_get_offset", zxv_callback(api_gesture_drag_get_offset));
  zxv_export("gtk_gesture_drag_get_start_point",
             zxv_callback(api_gesture_drag_get_start_point));
  zxv_export("gtk_gesture_drag_new", zxv_callback(api_gesture_drag_new));
  zxv_export("gtk_gesture_get_bounding_box",
             zxv_callback(api_gesture_get_bounding_box));
  zxv_export("gtk_gesture_get_bounding_box_center",
             zxv_callback(api_gesture_get_bounding_box_center));
  zxv_export("gtk_gesture_get_device", zxv_callback(api_gesture_get_device));
  zxv_export("gtk_gesture_get_group", zxv_callback(api_gesture_get_group));
  zxv_export("gtk_gesture_get_last_event", zxv_callback(api_gesture_get_last_event));
  zxv_export("gtk_gesture_get_last_updated_sequence",
             zxv_callback(api_gesture_get_last_updated_sequence));
  zxv_export("gtk_gesture_get_point", zxv_callback(api_gesture_get_point));
  zxv_export("gtk_gesture_get_sequence_state",
             zxv_callback(api_gesture_get_sequence_state));
  zxv_export("gtk_gesture_get_sequences", zxv_callback(api_gesture_get_sequences));
  zxv_export("gtk_gesture_get_window", zxv_callback(api_gesture_get_window));
  zxv_export("gtk_gesture_group", zxv_callback(api_gesture_group));
  zxv_export("gtk_gesture_handles_sequence",
             zxv_callback(api_gesture_handles_sequence));
  zxv_export("gtk_gesture_is_active", zxv_callback(api_gesture_is_active));
  zxv_export("gtk_gesture_is_grouped_with", zxv_callback(api_gesture_is_grouped_with));
  zxv_export("gtk_gesture_is_recognized", zxv_callback(api_gesture_is_recognized));
  zxv_export("gtk_gesture_long_press_new", zxv_callback(api_gesture_long_press_new));
  zxv_export("gtk_gesture_multi_press_get_area",
             zxv_callback(api_gesture_multi_press_get_area));
  zxv_export("gtk_gesture_multi_press_new", zxv_callback(api_gesture_multi_press_new));
  zxv_export("gtk_gesture_multi_press_set_area",
             zxv_callback(api_gesture_multi_press_set_area));
  zxv_export("gtk_gesture_pan_get_orientation",
             zxv_callback(api_gesture_pan_get_orientation));
  zxv_export("gtk_gesture_pan_new", zxv_callback(api_gesture_pan_new));
  zxv_export("gtk_gesture_pan_set_orientation",
             zxv_callback(api_gesture_pan_set_orientation));
  zxv_export("gtk_gesture_rotate_get_angle_delta",
             zxv_callback(api_gesture_rotate_get_angle_delta));
  zxv_export("gtk_gesture_rotate_new", zxv_callback(api_gesture_rotate_new));
  zxv_export("gtk_gesture_set_sequence_state",
             zxv_callback(api_gesture_set_sequence_state));
  zxv_export("gtk_gesture_set_state", zxv_callback(api_gesture_set_state));
  zxv_export("gtk_gesture_set_window", zxv_callback(api_gesture_set_window));
  zxv_export("gtk_gesture_single_get_button",
             zxv_callback(api_gesture_single_get_button));
  zxv_export("gtk_gesture_single_get_current_button",
             zxv_callback(api_gesture_single_get_current_button));
  zxv_export("gtk_gesture_single_get_current_sequence",
             zxv_callback(api_gesture_single_get_current_sequence));
  zxv_export("gtk_gesture_single_get_exclusive",
             zxv_callback(api_gesture_single_get_exclusive));
  zxv_export("gtk_gesture_single_get_touch_only",
             zxv_callback(api_gesture_single_get_touch_only));
  zxv_export("gtk_gesture_single_set_button",
             zxv_callback(api_gesture_single_set_button));
  zxv_export("gtk_gesture_single_set_exclusive",
             zxv_callback(api_gesture_single_set_exclusive));
  zxv_export("gtk_gesture_single_set_touch_only",
             zxv_callback(api_gesture_single_set_touch_only));
  zxv_export("gtk_gesture_stylus_get_axes", zxv_callback(api_gesture_stylus_get_axes));
  zxv_export("gtk_gesture_stylus_get_axis", zxv_callback(api_gesture_stylus_get_axis));
  zxv_export("gtk_gesture_stylus_get_device_tool",
             zxv_callback(api_gesture_stylus_get_device_tool));
  zxv_export("gtk_gesture_stylus_new", zxv_callback(api_gesture_stylus_new));
  zxv_export("gtk_gesture_swipe_get_velocity",
             zxv_callback(api_gesture_swipe_get_velocity));
  zxv_export("gtk_gesture_swipe_new", zxv_callback(api_gesture_swipe_new));
  zxv_export("gtk_gesture_ungroup", zxv_callback(api_gesture_ungroup));
  zxv_export("gtk_gesture_zoom_get_scale_delta",
             zxv_callback(api_gesture_zoom_get_scale_delta));
  zxv_export("gtk_gesture_zoom_new", zxv_callback(api_gesture_zoom_new));
  zxv_export("gtk_get_binary_age", zxv_callback(api_get_binary_age));
  zxv_export("gtk_get_current_event", zxv_callback(api_get_current_event));
  zxv_export("gtk_get_current_event_device",
             zxv_callback(api_get_current_event_device));
  zxv_export("gtk_get_current_event_state", zxv_callback(api_get_current_event_state));
  zxv_export("gtk_get_current_event_time", zxv_callback(api_get_current_event_time));
  zxv_export("gtk_get_debug_flags", zxv_callback(api_get_debug_flags));
  zxv_export("gtk_get_event_widget", zxv_callback(api_get_event_widget));
  zxv_export("gtk_get_interface_age", zxv_callback(api_get_interface_age));
  zxv_export("gtk_get_major_version", zxv_callback(api_get_major_version));
  zxv_export("gtk_get_micro_version", zxv_callback(api_get_micro_version));
  zxv_export("gtk_get_minor_version", zxv_callback(api_get_minor_version));
  zxv_export("gtk_grab_add", zxv_callback(api_grab_add));
  zxv_export("gtk_grab_get_current", zxv_callback(api_grab_get_current));
  zxv_export("gtk_grab_remove", zxv_callback(api_grab_remove));
  zxv_export("gtk_gradient_add_color_stop", zxv_callback(api_gradient_add_color_stop));
  zxv_export("gtk_gradient_new_linear", zxv_callback(api_gradient_new_linear));
  zxv_export("gtk_gradient_new_radial", zxv_callback(api_gradient_new_radial));
  zxv_export("gtk_gradient_ref", zxv_callback(api_gradient_ref));
  zxv_export("gtk_gradient_resolve", zxv_callback(api_gradient_resolve));
  zxv_export("gtk_gradient_resolve_for_context",
             zxv_callback(api_gradient_resolve_for_context));
  zxv_export("gtk_gradient_to_string", zxv_callback(api_gradient_to_string));
  zxv_export("gtk_gradient_unref", zxv_callback(api_gradient_unref));
  zxv_export("gtk_grid_attach", zxv_callback(api_grid_attach));
  zxv_export("gtk_grid_attach_next_to", zxv_callback(api_grid_attach_next_to));
  zxv_export("gtk_grid_get_baseline_row", zxv_callback(api_grid_get_baseline_row));
  zxv_export("gtk_grid_get_child_at", zxv_callback(api_grid_get_child_at));
  zxv_export("gtk_grid_get_column_homogeneous",
             zxv_callback(api_grid_get_column_homogeneous));
  zxv_export("gtk_grid_get_column_spacing", zxv_callback(api_grid_get_column_spacing));
  zxv_export("gtk_grid_get_row_baseline_position",
             zxv_callback(api_grid_get_row_baseline_position));
  zxv_export("gtk_grid_get_row_homogeneous",
             zxv_callback(api_grid_get_row_homogeneous));
  zxv_export("gtk_grid_get_row_spacing", zxv_callback(api_grid_get_row_spacing));
  zxv_export("gtk_grid_insert_column", zxv_callback(api_grid_insert_column));
  zxv_export("gtk_grid_insert_next_to", zxv_callback(api_grid_insert_next_to));
  zxv_export("gtk_grid_insert_row", zxv_callback(api_grid_insert_row));
  zxv_export("gtk_grid_new", zxv_callback(api_grid_new));
  zxv_export("gtk_grid_remove_column", zxv_callback(api_grid_remove_column));
  zxv_export("gtk_grid_remove_row", zxv_callback(api_grid_remove_row));
  zxv_export("gtk_grid_set_baseline_row", zxv_callback(api_grid_set_baseline_row));
  zxv_export("gtk_grid_set_column_homogeneous",
             zxv_callback(api_grid_set_column_homogeneous));
  zxv_export("gtk_grid_set_column_spacing", zxv_callback(api_grid_set_column_spacing));
  zxv_export("gtk_grid_set_row_baseline_position",
             zxv_callback(api_grid_set_row_baseline_position));
  zxv_export("gtk_grid_set_row_homogeneous",
             zxv_callback(api_grid_set_row_homogeneous));
  zxv_export("gtk_grid_set_row_spacing", zxv_callback(api_grid_set_row_spacing));
  zxv_export("gtk_handle_box_get_handle_position",
             zxv_callback(api_handle_box_get_handle_position));
  zxv_export("gtk_handle_box_get_shadow_type",
             zxv_callback(api_handle_box_get_shadow_type));
  zxv_export("gtk_handle_box_get_snap_edge",
             zxv_callback(api_handle_box_get_snap_edge));
  zxv_export("gtk_handle_box_new", zxv_callback(api_handle_box_new));
  zxv_export("gtk_handle_box_set_handle_position",
             zxv_callback(api_handle_box_set_handle_position));
  zxv_export("gtk_handle_box_set_shadow_type",
             zxv_callback(api_handle_box_set_shadow_type));
  zxv_export("gtk_handle_box_set_snap_edge",
             zxv_callback(api_handle_box_set_snap_edge));
  zxv_export("gtk_hbox_new", zxv_callback(api_hbox_new));
  zxv_export("gtk_hbutton_box_new", zxv_callback(api_hbutton_box_new));
  zxv_export("gtk_header_bar_get_custom_title",
             zxv_callback(api_header_bar_get_custom_title));
  zxv_export("gtk_header_bar_get_decoration_layout",
             zxv_callback(api_header_bar_get_decoration_layout));
  zxv_export("gtk_header_bar_get_has_subtitle",
             zxv_callback(api_header_bar_get_has_subtitle));
  zxv_export("gtk_header_bar_get_show_close_button",
             zxv_callback(api_header_bar_get_show_close_button));
  zxv_export("gtk_header_bar_get_subtitle", zxv_callback(api_header_bar_get_subtitle));
  zxv_export("gtk_header_bar_get_title", zxv_callback(api_header_bar_get_title));
  zxv_export("gtk_header_bar_new", zxv_callback(api_header_bar_new));
  zxv_export("gtk_header_bar_pack_end", zxv_callback(api_header_bar_pack_end));
  zxv_export("gtk_header_bar_pack_start", zxv_callback(api_header_bar_pack_start));
  zxv_export("gtk_header_bar_set_custom_title",
             zxv_callback(api_header_bar_set_custom_title));
  zxv_export("gtk_header_bar_set_decoration_layout",
             zxv_callback(api_header_bar_set_decoration_layout));
  zxv_export("gtk_header_bar_set_has_subtitle",
             zxv_callback(api_header_bar_set_has_subtitle));
  zxv_export("gtk_header_bar_set_show_close_button",
             zxv_callback(api_header_bar_set_show_close_button));
  zxv_export("gtk_header_bar_set_subtitle", zxv_callback(api_header_bar_set_subtitle));
  zxv_export("gtk_header_bar_set_title", zxv_callback(api_header_bar_set_title));
  zxv_export("gtk_hpaned_new", zxv_callback(api_hpaned_new));
  zxv_export("gtk_hscale_new", zxv_callback(api_hscale_new));
  zxv_export("gtk_hscale_new_with_range", zxv_callback(api_hscale_new_with_range));
  zxv_export("gtk_hscrollbar_new", zxv_callback(api_hscrollbar_new));
  zxv_export("gtk_hseparator_new", zxv_callback(api_hseparator_new));
  zxv_export("gtk_hsv_get_color", zxv_callback(api_hsv_get_color));
  zxv_export("gtk_hsv_get_metrics", zxv_callback(api_hsv_get_metrics));
  zxv_export("gtk_hsv_is_adjusting", zxv_callback(api_hsv_is_adjusting));
  zxv_export("gtk_hsv_new", zxv_callback(api_hsv_new));
  zxv_export("gtk_hsv_set_color", zxv_callback(api_hsv_set_color));
  zxv_export("gtk_hsv_set_metrics", zxv_callback(api_hsv_set_metrics));
  zxv_export("gtk_hsv_to_rgb", zxv_callback(api_hsv_to_rgb));
  zxv_export("gtk_icon_factory_add", zxv_callback(api_icon_factory_add));
  zxv_export("gtk_icon_factory_add_default",
             zxv_callback(api_icon_factory_add_default));
  zxv_export("gtk_icon_factory_lookup", zxv_callback(api_icon_factory_lookup));
  zxv_export("gtk_icon_factory_lookup_default",
             zxv_callback(api_icon_factory_lookup_default));
  zxv_export("gtk_icon_factory_new", zxv_callback(api_icon_factory_new));
  zxv_export("gtk_icon_factory_remove_default",
             zxv_callback(api_icon_factory_remove_default));
  zxv_export("gtk_icon_info_copy", zxv_callback(api_icon_info_copy));
  zxv_export("gtk_icon_info_free", zxv_callback(api_icon_info_free));
  zxv_export("gtk_icon_info_get_attach_points",
             zxv_callback(api_icon_info_get_attach_points));
  zxv_export("gtk_icon_info_get_base_scale",
             zxv_callback(api_icon_info_get_base_scale));
  zxv_export("gtk_icon_info_get_base_size", zxv_callback(api_icon_info_get_base_size));
  zxv_export("gtk_icon_info_get_builtin_pixbuf",
             zxv_callback(api_icon_info_get_builtin_pixbuf));
  zxv_export("gtk_icon_info_get_display_name",
             zxv_callback(api_icon_info_get_display_name));
  zxv_export("gtk_icon_info_get_embedded_rect",
             zxv_callback(api_icon_info_get_embedded_rect));
  zxv_export("gtk_icon_info_get_filename", zxv_callback(api_icon_info_get_filename));
  zxv_export("gtk_icon_info_is_symbolic", zxv_callback(api_icon_info_is_symbolic));
  zxv_export("gtk_icon_info_load_icon", zxv_callback(api_icon_info_load_icon));
  zxv_export("gtk_icon_info_load_icon_async",
             zxv_callback(api_icon_info_load_icon_async));
  zxv_export("gtk_icon_info_load_icon_finish",
             zxv_callback(api_icon_info_load_icon_finish));
  zxv_export("gtk_icon_info_load_surface", zxv_callback(api_icon_info_load_surface));
  zxv_export("gtk_icon_info_load_symbolic", zxv_callback(api_icon_info_load_symbolic));
  zxv_export("gtk_icon_info_load_symbolic_async",
             zxv_callback(api_icon_info_load_symbolic_async));
  zxv_export("gtk_icon_info_load_symbolic_finish",
             zxv_callback(api_icon_info_load_symbolic_finish));
  zxv_export("gtk_icon_info_load_symbolic_for_context",
             zxv_callback(api_icon_info_load_symbolic_for_context));
  zxv_export("gtk_icon_info_load_symbolic_for_context_async",
             zxv_callback(api_icon_info_load_symbolic_for_context_async));
  zxv_export("gtk_icon_info_load_symbolic_for_context_finish",
             zxv_callback(api_icon_info_load_symbolic_for_context_finish));
  zxv_export("gtk_icon_info_load_symbolic_for_style",
             zxv_callback(api_icon_info_load_symbolic_for_style));
  zxv_export("gtk_icon_info_new_for_pixbuf",
             zxv_callback(api_icon_info_new_for_pixbuf));
  zxv_export("gtk_icon_info_set_raw_coordinates",
             zxv_callback(api_icon_info_set_raw_coordinates));
  zxv_export("gtk_icon_set_add_source", zxv_callback(api_icon_set_add_source));
  zxv_export("gtk_icon_set_copy", zxv_callback(api_icon_set_copy));
  zxv_export("gtk_icon_set_get_sizes", zxv_callback(api_icon_set_get_sizes));
  zxv_export("gtk_icon_set_new", zxv_callback(api_icon_set_new));
  zxv_export("gtk_icon_set_new_from_pixbuf",
             zxv_callback(api_icon_set_new_from_pixbuf));
  zxv_export("gtk_icon_set_ref", zxv_callback(api_icon_set_ref));
  zxv_export("gtk_icon_set_render_icon", zxv_callback(api_icon_set_render_icon));
  zxv_export("gtk_icon_set_render_icon_pixbuf",
             zxv_callback(api_icon_set_render_icon_pixbuf));
  zxv_export("gtk_icon_set_render_icon_surface",
             zxv_callback(api_icon_set_render_icon_surface));
  zxv_export("gtk_icon_set_unref", zxv_callback(api_icon_set_unref));
  zxv_export("gtk_icon_size_from_name", zxv_callback(api_icon_size_from_name));
  zxv_export("gtk_icon_size_get_name", zxv_callback(api_icon_size_get_name));
  zxv_export("gtk_icon_size_lookup", zxv_callback(api_icon_size_lookup));
  zxv_export("gtk_icon_size_lookup_for_settings",
             zxv_callback(api_icon_size_lookup_for_settings));
  zxv_export("gtk_icon_size_register", zxv_callback(api_icon_size_register));
  zxv_export("gtk_icon_size_register_alias",
             zxv_callback(api_icon_size_register_alias));
  zxv_export("gtk_icon_source_copy", zxv_callback(api_icon_source_copy));
  zxv_export("gtk_icon_source_free", zxv_callback(api_icon_source_free));
  zxv_export("gtk_icon_source_get_direction",
             zxv_callback(api_icon_source_get_direction));
  zxv_export("gtk_icon_source_get_direction_wildcarded",
             zxv_callback(api_icon_source_get_direction_wildcarded));
  zxv_export("gtk_icon_source_get_filename",
             zxv_callback(api_icon_source_get_filename));
  zxv_export("gtk_icon_source_get_icon_name",
             zxv_callback(api_icon_source_get_icon_name));
  zxv_export("gtk_icon_source_get_pixbuf", zxv_callback(api_icon_source_get_pixbuf));
  zxv_export("gtk_icon_source_get_size", zxv_callback(api_icon_source_get_size));
  zxv_export("gtk_icon_source_get_size_wildcarded",
             zxv_callback(api_icon_source_get_size_wildcarded));
  zxv_export("gtk_icon_source_get_state", zxv_callback(api_icon_source_get_state));
  zxv_export("gtk_icon_source_get_state_wildcarded",
             zxv_callback(api_icon_source_get_state_wildcarded));
  zxv_export("gtk_icon_source_new", zxv_callback(api_icon_source_new));
  zxv_export("gtk_icon_source_set_direction",
             zxv_callback(api_icon_source_set_direction));
  zxv_export("gtk_icon_source_set_direction_wildcarded",
             zxv_callback(api_icon_source_set_direction_wildcarded));
  zxv_export("gtk_icon_source_set_filename",
             zxv_callback(api_icon_source_set_filename));
  zxv_export("gtk_icon_source_set_icon_name",
             zxv_callback(api_icon_source_set_icon_name));
  zxv_export("gtk_icon_source_set_pixbuf", zxv_callback(api_icon_source_set_pixbuf));
  zxv_export("gtk_icon_source_set_size", zxv_callback(api_icon_source_set_size));
  zxv_export("gtk_icon_source_set_size_wildcarded",
             zxv_callback(api_icon_source_set_size_wildcarded));
  zxv_export("gtk_icon_source_set_state", zxv_callback(api_icon_source_set_state));
  zxv_export("gtk_icon_source_set_state_wildcarded",
             zxv_callback(api_icon_source_set_state_wildcarded));
  zxv_export("gtk_icon_theme_add_builtin_icon",
             zxv_callback(api_icon_theme_add_builtin_icon));
  zxv_export("gtk_icon_theme_add_resource_path",
             zxv_callback(api_icon_theme_add_resource_path));
  zxv_export("gtk_icon_theme_append_search_path",
             zxv_callback(api_icon_theme_append_search_path));
  zxv_export("gtk_icon_theme_choose_icon", zxv_callback(api_icon_theme_choose_icon));
  zxv_export("gtk_icon_theme_choose_icon_for_scale",
             zxv_callback(api_icon_theme_choose_icon_for_scale));
  zxv_export("gtk_icon_theme_error_quark", zxv_callback(api_icon_theme_error_quark));
  zxv_export("gtk_icon_theme_get_default", zxv_callback(api_icon_theme_get_default));
  zxv_export("gtk_icon_theme_get_example_icon_name",
             zxv_callback(api_icon_theme_get_example_icon_name));
  zxv_export("gtk_icon_theme_get_for_screen",
             zxv_callback(api_icon_theme_get_for_screen));
  zxv_export("gtk_icon_theme_get_icon_sizes",
             zxv_callback(api_icon_theme_get_icon_sizes));
  zxv_export("gtk_icon_theme_get_search_path",
             zxv_callback(api_icon_theme_get_search_path));
  zxv_export("gtk_icon_theme_has_icon", zxv_callback(api_icon_theme_has_icon));
  zxv_export("gtk_icon_theme_list_contexts",
             zxv_callback(api_icon_theme_list_contexts));
  zxv_export("gtk_icon_theme_list_icons", zxv_callback(api_icon_theme_list_icons));
  zxv_export("gtk_icon_theme_load_icon", zxv_callback(api_icon_theme_load_icon));
  zxv_export("gtk_icon_theme_load_icon_for_scale",
             zxv_callback(api_icon_theme_load_icon_for_scale));
  zxv_export("gtk_icon_theme_load_surface", zxv_callback(api_icon_theme_load_surface));
  zxv_export("gtk_icon_theme_lookup_by_gicon",
             zxv_callback(api_icon_theme_lookup_by_gicon));
  zxv_export("gtk_icon_theme_lookup_by_gicon_for_scale",
             zxv_callback(api_icon_theme_lookup_by_gicon_for_scale));
  zxv_export("gtk_icon_theme_lookup_icon", zxv_callback(api_icon_theme_lookup_icon));
  zxv_export("gtk_icon_theme_lookup_icon_for_scale",
             zxv_callback(api_icon_theme_lookup_icon_for_scale));
  zxv_export("gtk_icon_theme_new", zxv_callback(api_icon_theme_new));
  zxv_export("gtk_icon_theme_prepend_search_path",
             zxv_callback(api_icon_theme_prepend_search_path));
  zxv_export("gtk_icon_theme_rescan_if_needed",
             zxv_callback(api_icon_theme_rescan_if_needed));
  zxv_export("gtk_icon_theme_set_custom_theme",
             zxv_callback(api_icon_theme_set_custom_theme));
  zxv_export("gtk_icon_theme_set_screen", zxv_callback(api_icon_theme_set_screen));
  zxv_export("gtk_icon_theme_set_search_path",
             zxv_callback(api_icon_theme_set_search_path));
  zxv_export("gtk_icon_view_enable_model_drag_dest",
             zxv_callback(api_icon_view_enable_model_drag_dest));
  zxv_export("gtk_icon_view_enable_model_drag_source",
             zxv_callback(api_icon_view_enable_model_drag_source));
  zxv_export("gtk_icon_view_get_dest_item_at_pos",
             zxv_callback(api_icon_view_get_dest_item_at_pos));
  zxv_export("gtk_icon_view_get_drag_dest_item",
             zxv_callback(api_icon_view_get_drag_dest_item));
  zxv_export("gtk_icon_view_get_item_orientation",
             zxv_callback(api_icon_view_get_item_orientation));
  zxv_export("gtk_icon_view_get_markup_column",
             zxv_callback(api_icon_view_get_markup_column));
  zxv_export("gtk_icon_view_get_reorderable",
             zxv_callback(api_icon_view_get_reorderable));
  zxv_export("gtk_icon_view_get_tooltip_column",
             zxv_callback(api_icon_view_get_tooltip_column));
  zxv_export("gtk_icon_view_get_tooltip_context",
             zxv_callback(api_icon_view_get_tooltip_context));
  zxv_export("gtk_icon_view_new_with_area", zxv_callback(api_icon_view_new_with_area));
  zxv_export("gtk_icon_view_set_drag_dest_item",
             zxv_callback(api_icon_view_set_drag_dest_item));
  zxv_export("gtk_icon_view_set_item_orientation",
             zxv_callback(api_icon_view_set_item_orientation));
  zxv_export("gtk_icon_view_set_markup_column",
             zxv_callback(api_icon_view_set_markup_column));
  zxv_export("gtk_icon_view_set_reorderable",
             zxv_callback(api_icon_view_set_reorderable));
  zxv_export("gtk_icon_view_set_tooltip_cell",
             zxv_callback(api_icon_view_set_tooltip_cell));
  zxv_export("gtk_icon_view_set_tooltip_column",
             zxv_callback(api_icon_view_set_tooltip_column));
  zxv_export("gtk_icon_view_set_tooltip_item",
             zxv_callback(api_icon_view_set_tooltip_item));
  zxv_export("gtk_icon_view_unset_model_drag_dest",
             zxv_callback(api_icon_view_unset_model_drag_dest));
  zxv_export("gtk_icon_view_unset_model_drag_source",
             zxv_callback(api_icon_view_unset_model_drag_source));
  zxv_export("gtk_im_context_delete_surrounding",
             zxv_callback(api_im_context_delete_surrounding));
  zxv_export("gtk_im_context_filter_keypress",
             zxv_callback(api_im_context_filter_keypress));
  zxv_export("gtk_im_context_focus_in", zxv_callback(api_im_context_focus_in));
  zxv_export("gtk_im_context_focus_out", zxv_callback(api_im_context_focus_out));
  zxv_export("gtk_im_context_get_preedit_string",
             zxv_callback(api_im_context_get_preedit_string));
  zxv_export("gtk_im_context_get_surrounding",
             zxv_callback(api_im_context_get_surrounding));
  zxv_export("gtk_im_context_reset", zxv_callback(api_im_context_reset));
  zxv_export("gtk_im_context_set_client_window",
             zxv_callback(api_im_context_set_client_window));
  zxv_export("gtk_im_context_set_cursor_location",
             zxv_callback(api_im_context_set_cursor_location));
  zxv_export("gtk_im_context_set_surrounding",
             zxv_callback(api_im_context_set_surrounding));
  zxv_export("gtk_im_context_set_use_preedit",
             zxv_callback(api_im_context_set_use_preedit));
  zxv_export("gtk_im_context_simple_add_compose_file",
             zxv_callback(api_im_context_simple_add_compose_file));
  zxv_export("gtk_im_context_simple_add_table",
             zxv_callback(api_im_context_simple_add_table));
  zxv_export("gtk_im_context_simple_new", zxv_callback(api_im_context_simple_new));
  zxv_export("gtk_im_multicontext_append_menuitems",
             zxv_callback(api_im_multicontext_append_menuitems));
  zxv_export("gtk_im_multicontext_get_context_id",
             zxv_callback(api_im_multicontext_get_context_id));
  zxv_export("gtk_im_multicontext_new", zxv_callback(api_im_multicontext_new));
  zxv_export("gtk_im_multicontext_set_context_id",
             zxv_callback(api_im_multicontext_set_context_id));
  zxv_export("gtk_image_clear", zxv_callback(api_image_clear));
  zxv_export("gtk_image_get_animation", zxv_callback(api_image_get_animation));
  zxv_export("gtk_image_get_gicon", zxv_callback(api_image_get_gicon));
  zxv_export("gtk_image_get_icon_name", zxv_callback(api_image_get_icon_name));
  zxv_export("gtk_image_get_icon_set", zxv_callback(api_image_get_icon_set));
  zxv_export("gtk_image_get_pixbuf", zxv_callback(api_image_get_pixbuf));
  zxv_export("gtk_image_get_pixel_size", zxv_callback(api_image_get_pixel_size));
  zxv_export("gtk_image_get_stock", zxv_callback(api_image_get_stock));
  zxv_export("gtk_image_get_storage_type", zxv_callback(api_image_get_storage_type));
  zxv_export("gtk_image_menu_item_get_always_show_image",
             zxv_callback(api_image_menu_item_get_always_show_image));
  zxv_export("gtk_image_menu_item_get_image",
             zxv_callback(api_image_menu_item_get_image));
  zxv_export("gtk_image_menu_item_get_use_stock",
             zxv_callback(api_image_menu_item_get_use_stock));
  zxv_export("gtk_image_menu_item_new", zxv_callback(api_image_menu_item_new));
  zxv_export("gtk_image_menu_item_new_from_stock",
             zxv_callback(api_image_menu_item_new_from_stock));
  zxv_export("gtk_image_menu_item_new_with_label",
             zxv_callback(api_image_menu_item_new_with_label));
  zxv_export("gtk_image_menu_item_new_with_mnemonic",
             zxv_callback(api_image_menu_item_new_with_mnemonic));
  zxv_export("gtk_image_menu_item_set_accel_group",
             zxv_callback(api_image_menu_item_set_accel_group));
  zxv_export("gtk_image_menu_item_set_always_show_image",
             zxv_callback(api_image_menu_item_set_always_show_image));
  zxv_export("gtk_image_menu_item_set_image",
             zxv_callback(api_image_menu_item_set_image));
  zxv_export("gtk_image_menu_item_set_use_stock",
             zxv_callback(api_image_menu_item_set_use_stock));
  zxv_export("gtk_image_new", zxv_callback(api_image_new));
  zxv_export("gtk_image_new_from_animation",
             zxv_callback(api_image_new_from_animation));
  zxv_export("gtk_image_new_from_gicon", zxv_callback(api_image_new_from_gicon));
  zxv_export("gtk_image_new_from_icon_name",
             zxv_callback(api_image_new_from_icon_name));
  zxv_export("gtk_image_new_from_icon_set", zxv_callback(api_image_new_from_icon_set));
  zxv_export("gtk_image_new_from_pixbuf", zxv_callback(api_image_new_from_pixbuf));
  zxv_export("gtk_image_new_from_stock", zxv_callback(api_image_new_from_stock));
  zxv_export("gtk_image_new_from_surface", zxv_callback(api_image_new_from_surface));
  zxv_export("gtk_image_set_from_animation",
             zxv_callback(api_image_set_from_animation));
  zxv_export("gtk_image_set_from_gicon", zxv_callback(api_image_set_from_gicon));
  zxv_export("gtk_image_set_from_icon_name",
             zxv_callback(api_image_set_from_icon_name));
  zxv_export("gtk_image_set_from_icon_set", zxv_callback(api_image_set_from_icon_set));
  zxv_export("gtk_image_set_from_pixbuf", zxv_callback(api_image_set_from_pixbuf));
  zxv_export("gtk_image_set_from_stock", zxv_callback(api_image_set_from_stock));
  zxv_export("gtk_image_set_from_surface", zxv_callback(api_image_set_from_surface));
  zxv_export("gtk_image_set_pixel_size", zxv_callback(api_image_set_pixel_size));
  zxv_export("gtk_info_bar_add_action_widget",
             zxv_callback(api_info_bar_add_action_widget));
  zxv_export("gtk_info_bar_add_button", zxv_callback(api_info_bar_add_button));
  zxv_export("gtk_info_bar_add_buttons", zxv_callback(api_info_bar_add_buttons));
  zxv_export("gtk_info_bar_get_action_area",
             zxv_callback(api_info_bar_get_action_area));
  zxv_export("gtk_info_bar_get_content_area",
             zxv_callback(api_info_bar_get_content_area));
  zxv_export("gtk_info_bar_get_message_type",
             zxv_callback(api_info_bar_get_message_type));
  zxv_export("gtk_info_bar_get_revealed", zxv_callback(api_info_bar_get_revealed));
  zxv_export("gtk_info_bar_get_show_close_button",
             zxv_callback(api_info_bar_get_show_close_button));
  zxv_export("gtk_info_bar_new", zxv_callback(api_info_bar_new));
  zxv_export("gtk_info_bar_new_with_buttons",
             zxv_callback(api_info_bar_new_with_buttons));
  zxv_export("gtk_info_bar_response", zxv_callback(api_info_bar_response));
  zxv_export("gtk_info_bar_set_default_response",
             zxv_callback(api_info_bar_set_default_response));
  zxv_export("gtk_info_bar_set_message_type",
             zxv_callback(api_info_bar_set_message_type));
  zxv_export("gtk_info_bar_set_response_sensitive",
             zxv_callback(api_info_bar_set_response_sensitive));
  zxv_export("gtk_info_bar_set_revealed", zxv_callback(api_info_bar_set_revealed));
  zxv_export("gtk_info_bar_set_show_close_button",
             zxv_callback(api_info_bar_set_show_close_button));
  zxv_export("gtk_label_get_angle", zxv_callback(api_label_get_angle));
  zxv_export("gtk_label_get_attributes", zxv_callback(api_label_get_attributes));
  zxv_export("gtk_label_get_current_uri", zxv_callback(api_label_get_current_uri));
  zxv_export("gtk_label_get_ellipsize", zxv_callback(api_label_get_ellipsize));
  zxv_export("gtk_label_get_justify", zxv_callback(api_label_get_justify));
  zxv_export("gtk_label_get_label", zxv_callback(api_label_get_label));
  zxv_export("gtk_label_get_line_wrap", zxv_callback(api_label_get_line_wrap));
  zxv_export("gtk_label_get_line_wrap_mode",
             zxv_callback(api_label_get_line_wrap_mode));
  zxv_export("gtk_label_get_lines", zxv_callback(api_label_get_lines));
  zxv_export("gtk_label_get_max_width_chars",
             zxv_callback(api_label_get_max_width_chars));
  zxv_export("gtk_label_get_mnemonic_keyval",
             zxv_callback(api_label_get_mnemonic_keyval));
  zxv_export("gtk_label_get_selectable", zxv_callback(api_label_get_selectable));
  zxv_export("gtk_label_get_selection_bounds",
             zxv_callback(api_label_get_selection_bounds));
  zxv_export("gtk_label_get_single_line_mode",
             zxv_callback(api_label_get_single_line_mode));
  zxv_export("gtk_label_get_track_visited_links",
             zxv_callback(api_label_get_track_visited_links));
  zxv_export("gtk_label_get_use_markup", zxv_callback(api_label_get_use_markup));
  zxv_export("gtk_label_get_use_underline", zxv_callback(api_label_get_use_underline));
  zxv_export("gtk_label_get_width_chars", zxv_callback(api_label_get_width_chars));
  zxv_export("gtk_label_get_xalign", zxv_callback(api_label_get_xalign));
  zxv_export("gtk_label_get_yalign", zxv_callback(api_label_get_yalign));
  zxv_export("gtk_label_new_with_mnemonic", zxv_callback(api_label_new_with_mnemonic));
  zxv_export("gtk_label_select_region", zxv_callback(api_label_select_region));
  zxv_export("gtk_label_set_angle", zxv_callback(api_label_set_angle));
  zxv_export("gtk_label_set_attributes", zxv_callback(api_label_set_attributes));
  zxv_export("gtk_label_set_ellipsize", zxv_callback(api_label_set_ellipsize));
  zxv_export("gtk_label_set_justify", zxv_callback(api_label_set_justify));
  zxv_export("gtk_label_set_label", zxv_callback(api_label_set_label));
  zxv_export("gtk_label_set_line_wrap", zxv_callback(api_label_set_line_wrap));
  zxv_export("gtk_label_set_line_wrap_mode",
             zxv_callback(api_label_set_line_wrap_mode));
  zxv_export("gtk_label_set_lines", zxv_callback(api_label_set_lines));
  zxv_export("gtk_label_set_markup", zxv_callback(api_label_set_markup));
  zxv_export("gtk_label_set_markup_with_mnemonic",
             zxv_callback(api_label_set_markup_with_mnemonic));
  zxv_export("gtk_label_set_max_width_chars",
             zxv_callback(api_label_set_max_width_chars));
  zxv_export("gtk_label_set_pattern", zxv_callback(api_label_set_pattern));
  zxv_export("gtk_label_set_selectable", zxv_callback(api_label_set_selectable));
  zxv_export("gtk_label_set_single_line_mode",
             zxv_callback(api_label_set_single_line_mode));
  zxv_export("gtk_label_set_text_with_mnemonic",
             zxv_callback(api_label_set_text_with_mnemonic));
  zxv_export("gtk_label_set_track_visited_links",
             zxv_callback(api_label_set_track_visited_links));
  zxv_export("gtk_label_set_use_markup", zxv_callback(api_label_set_use_markup));
  zxv_export("gtk_label_set_use_underline", zxv_callback(api_label_set_use_underline));
  zxv_export("gtk_label_set_width_chars", zxv_callback(api_label_set_width_chars));
  zxv_export("gtk_label_set_xalign", zxv_callback(api_label_set_xalign));
  zxv_export("gtk_label_set_yalign", zxv_callback(api_label_set_yalign));
  zxv_export("gtk_layout_get_bin_window", zxv_callback(api_layout_get_bin_window));
  zxv_export("gtk_layout_get_hadjustment", zxv_callback(api_layout_get_hadjustment));
  zxv_export("gtk_layout_get_size", zxv_callback(api_layout_get_size));
  zxv_export("gtk_layout_get_vadjustment", zxv_callback(api_layout_get_vadjustment));
  zxv_export("gtk_layout_move", zxv_callback(api_layout_move));
  zxv_export("gtk_layout_new", zxv_callback(api_layout_new));
  zxv_export("gtk_layout_put", zxv_callback(api_layout_put));
  zxv_export("gtk_layout_set_hadjustment", zxv_callback(api_layout_set_hadjustment));
  zxv_export("gtk_layout_set_size", zxv_callback(api_layout_set_size));
  zxv_export("gtk_layout_set_vadjustment", zxv_callback(api_layout_set_vadjustment));
  zxv_export("gtk_level_bar_add_offset_value",
             zxv_callback(api_level_bar_add_offset_value));
  zxv_export("gtk_level_bar_get_inverted", zxv_callback(api_level_bar_get_inverted));
  zxv_export("gtk_level_bar_get_max_value", zxv_callback(api_level_bar_get_max_value));
  zxv_export("gtk_level_bar_get_min_value", zxv_callback(api_level_bar_get_min_value));
  zxv_export("gtk_level_bar_get_mode", zxv_callback(api_level_bar_get_mode));
  zxv_export("gtk_level_bar_get_offset_value",
             zxv_callback(api_level_bar_get_offset_value));
  zxv_export("gtk_level_bar_get_value", zxv_callback(api_level_bar_get_value));
  zxv_export("gtk_level_bar_new", zxv_callback(api_level_bar_new));
  zxv_export("gtk_level_bar_new_for_interval",
             zxv_callback(api_level_bar_new_for_interval));
  zxv_export("gtk_level_bar_remove_offset_value",
             zxv_callback(api_level_bar_remove_offset_value));
  zxv_export("gtk_level_bar_set_inverted", zxv_callback(api_level_bar_set_inverted));
  zxv_export("gtk_level_bar_set_max_value", zxv_callback(api_level_bar_set_max_value));
  zxv_export("gtk_level_bar_set_min_value", zxv_callback(api_level_bar_set_min_value));
  zxv_export("gtk_level_bar_set_mode", zxv_callback(api_level_bar_set_mode));
  zxv_export("gtk_level_bar_set_value", zxv_callback(api_level_bar_set_value));
  zxv_export("gtk_link_button_get_uri", zxv_callback(api_link_button_get_uri));
  zxv_export("gtk_link_button_get_visited", zxv_callback(api_link_button_get_visited));
  zxv_export("gtk_link_button_new", zxv_callback(api_link_button_new));
  zxv_export("gtk_link_button_new_with_label",
             zxv_callback(api_link_button_new_with_label));
  zxv_export("gtk_link_button_set_uri", zxv_callback(api_link_button_set_uri));
  zxv_export("gtk_link_button_set_visited", zxv_callback(api_link_button_set_visited));
  zxv_export("gtk_list_box_bind_model", zxv_callback(api_list_box_bind_model));
  zxv_export("gtk_list_box_drag_highlight_row",
             zxv_callback(api_list_box_drag_highlight_row));
  zxv_export("gtk_list_box_drag_unhighlight_row",
             zxv_callback(api_list_box_drag_unhighlight_row));
  zxv_export("gtk_list_box_get_activate_on_single_click",
             zxv_callback(api_list_box_get_activate_on_single_click));
  zxv_export("gtk_list_box_get_adjustment", zxv_callback(api_list_box_get_adjustment));
  zxv_export("gtk_list_box_get_row_at_index", zxv_callback(child_at));
  zxv_export("gtk_list_box_get_row_at_y", zxv_callback(api_list_box_get_row_at_y));
  zxv_export("gtk_list_box_get_selected_row",
             zxv_callback(api_list_box_get_selected_row));
  zxv_export("gtk_list_box_get_selected_rows", zxv_callback(list_selection));
  zxv_export("gtk_list_box_get_selection_mode",
             zxv_callback(api_list_box_get_selection_mode));
  zxv_export("gtk_list_box_insert", zxv_callback(list_insert_child));
  zxv_export("gtk_list_box_invalidate_filter",
             zxv_callback(api_list_box_invalidate_filter));
  zxv_export("gtk_list_box_invalidate_headers",
             zxv_callback(api_list_box_invalidate_headers));
  zxv_export("gtk_list_box_invalidate_sort",
             zxv_callback(api_list_box_invalidate_sort));
  zxv_export("gtk_list_box_new", zxv_callback(api_list_box_new));
  zxv_export("gtk_list_box_prepend", zxv_callback(api_list_box_prepend));
  zxv_export("gtk_list_box_row_changed", zxv_callback(api_list_box_row_changed));
  zxv_export("gtk_list_box_row_get_activatable",
             zxv_callback(api_list_box_row_get_activatable));
  zxv_export("gtk_list_box_row_get_header", zxv_callback(api_list_box_row_get_header));
  zxv_export("gtk_list_box_row_get_index", zxv_callback(list_child_index));
  zxv_export("gtk_list_box_row_get_selectable",
             zxv_callback(api_list_box_row_get_selectable));
  zxv_export("gtk_list_box_row_is_selected", zxv_callback(list_child_selected));
  zxv_export("gtk_list_box_row_new", zxv_callback(api_list_box_row_new));
  zxv_export("gtk_list_box_row_set_activatable",
             zxv_callback(api_list_box_row_set_activatable));
  zxv_export("gtk_list_box_row_set_header", zxv_callback(api_list_box_row_set_header));
  zxv_export("gtk_list_box_row_set_selectable",
             zxv_callback(api_list_box_row_set_selectable));
  zxv_export("gtk_list_box_select_all", zxv_callback(api_list_box_select_all));
  zxv_export("gtk_list_box_select_row", zxv_callback(api_list_box_select_row));
  zxv_export("gtk_list_box_selected_foreach", zxv_callback(list_foreach_selected));
  zxv_export("gtk_list_box_set_activate_on_single_click",
             zxv_callback(api_list_box_set_activate_on_single_click));
  zxv_export("gtk_list_box_set_adjustment", zxv_callback(api_list_box_set_adjustment));
  zxv_export("gtk_list_box_set_filter_func",
             zxv_callback(api_list_box_set_filter_func));
  zxv_export("gtk_list_box_set_header_func",
             zxv_callback(api_list_box_set_header_func));
  zxv_export("gtk_list_box_set_placeholder",
             zxv_callback(api_list_box_set_placeholder));
  zxv_export("gtk_list_box_set_selection_mode", zxv_callback(list_mode));
  zxv_export("gtk_list_box_set_sort_func", zxv_callback(api_list_box_set_sort_func));
  zxv_export("gtk_list_box_unselect_all", zxv_callback(api_list_box_unselect_all));
  zxv_export("gtk_list_box_unselect_row", zxv_callback(api_list_box_unselect_row));
  zxv_export("gtk_list_store_insert_with_values",
             zxv_callback(api_list_store_insert_with_values));
  zxv_export("gtk_list_store_new", zxv_callback(api_list_store_new));
  zxv_export("gtk_list_store_set", zxv_callback(api_list_store_set));
  zxv_export("gtk_list_store_set_valist", zxv_callback(api_list_store_set_valist));
  zxv_export("gtk_lock_button_get_permission",
             zxv_callback(api_lock_button_get_permission));
  zxv_export("gtk_lock_button_new", zxv_callback(api_lock_button_new));
  zxv_export("gtk_lock_button_set_permission",
             zxv_callback(api_lock_button_set_permission));
  zxv_export("gtk_main_do_event", zxv_callback(api_main_do_event));
  zxv_export("gtk_menu_attach", zxv_callback(api_menu_attach));
  zxv_export("gtk_menu_attach_to_widget", zxv_callback(api_menu_attach_to_widget));
  zxv_export("gtk_menu_bar_get_child_pack_direction",
             zxv_callback(api_menu_bar_get_child_pack_direction));
  zxv_export("gtk_menu_bar_get_pack_direction",
             zxv_callback(api_menu_bar_get_pack_direction));
  zxv_export("gtk_menu_bar_new", zxv_callback(api_menu_bar_new));
  zxv_export("gtk_menu_bar_new_from_model", zxv_callback(api_menu_bar_new_from_model));
  zxv_export("gtk_menu_bar_set_child_pack_direction",
             zxv_callback(api_menu_bar_set_child_pack_direction));
  zxv_export("gtk_menu_bar_set_pack_direction",
             zxv_callback(api_menu_bar_set_pack_direction));
  zxv_export("gtk_menu_button_get_align_widget",
             zxv_callback(api_menu_button_get_align_widget));
  zxv_export("gtk_menu_button_get_direction",
             zxv_callback(api_menu_button_get_direction));
  zxv_export("gtk_menu_button_get_menu_model",
             zxv_callback(api_menu_button_get_menu_model));
  zxv_export("gtk_menu_button_get_popover", zxv_callback(api_menu_button_get_popover));
  zxv_export("gtk_menu_button_get_popup", zxv_callback(api_menu_button_get_popup));
  zxv_export("gtk_menu_button_get_use_popover",
             zxv_callback(api_menu_button_get_use_popover));
  zxv_export("gtk_menu_button_new", zxv_callback(api_menu_button_new));
  zxv_export("gtk_menu_button_set_align_widget",
             zxv_callback(api_menu_button_set_align_widget));
  zxv_export("gtk_menu_button_set_direction",
             zxv_callback(api_menu_button_set_direction));
  zxv_export("gtk_menu_button_set_menu_model",
             zxv_callback(api_menu_button_set_menu_model));
  zxv_export("gtk_menu_button_set_popover", zxv_callback(api_menu_button_set_popover));
  zxv_export("gtk_menu_button_set_popup", zxv_callback(api_menu_button_set_popup));
  zxv_export("gtk_menu_button_set_use_popover",
             zxv_callback(api_menu_button_set_use_popover));
  zxv_export("gtk_menu_detach", zxv_callback(api_menu_detach));
  zxv_export("gtk_menu_get_accel_group", zxv_callback(api_menu_get_accel_group));
  zxv_export("gtk_menu_get_accel_path", zxv_callback(api_menu_get_accel_path));
  zxv_export("gtk_menu_get_active", zxv_callback(api_menu_get_active));
  zxv_export("gtk_menu_get_attach_widget", zxv_callback(api_menu_get_attach_widget));
  zxv_export("gtk_menu_get_for_attach_widget",
             zxv_callback(api_menu_get_for_attach_widget));
  zxv_export("gtk_menu_get_monitor", zxv_callback(api_menu_get_monitor));
  zxv_export("gtk_menu_get_reserve_toggle_size",
             zxv_callback(api_menu_get_reserve_toggle_size));
  zxv_export("gtk_menu_get_tearoff_state", zxv_callback(api_menu_get_tearoff_state));
  zxv_export("gtk_menu_get_title", zxv_callback(api_menu_get_title));
  zxv_export("gtk_menu_item_activate", zxv_callback(api_menu_item_activate));
  zxv_export("gtk_menu_item_deselect", zxv_callback(api_menu_item_deselect));
  zxv_export("gtk_menu_item_get_accel_path",
             zxv_callback(api_menu_item_get_accel_path));
  zxv_export("gtk_menu_item_get_label", zxv_callback(api_menu_item_get_label));
  zxv_export("gtk_menu_item_get_reserve_indicator",
             zxv_callback(api_menu_item_get_reserve_indicator));
  zxv_export("gtk_menu_item_get_right_justified",
             zxv_callback(api_menu_item_get_right_justified));
  zxv_export("gtk_menu_item_get_submenu", zxv_callback(api_menu_item_get_submenu));
  zxv_export("gtk_menu_item_get_use_underline",
             zxv_callback(api_menu_item_get_use_underline));
  zxv_export("gtk_menu_item_new", zxv_callback(api_menu_item_new));
  zxv_export("gtk_menu_item_new_with_label",
             zxv_callback(api_menu_item_new_with_label));
  zxv_export("gtk_menu_item_new_with_mnemonic",
             zxv_callback(api_menu_item_new_with_mnemonic));
  zxv_export("gtk_menu_item_select", zxv_callback(api_menu_item_select));
  zxv_export("gtk_menu_item_set_accel_path",
             zxv_callback(api_menu_item_set_accel_path));
  zxv_export("gtk_menu_item_set_label", zxv_callback(api_menu_item_set_label));
  zxv_export("gtk_menu_item_set_reserve_indicator",
             zxv_callback(api_menu_item_set_reserve_indicator));
  zxv_export("gtk_menu_item_set_right_justified",
             zxv_callback(api_menu_item_set_right_justified));
  zxv_export("gtk_menu_item_set_submenu", zxv_callback(api_menu_item_set_submenu));
  zxv_export("gtk_menu_item_set_use_underline",
             zxv_callback(api_menu_item_set_use_underline));
  zxv_export("gtk_menu_item_toggle_size_allocate",
             zxv_callback(api_menu_item_toggle_size_allocate));
  zxv_export("gtk_menu_item_toggle_size_request",
             zxv_callback(api_menu_item_toggle_size_request));
  zxv_export("gtk_menu_new", zxv_callback(api_menu_new));
  zxv_export("gtk_menu_new_from_model", zxv_callback(api_menu_new_from_model));
  zxv_export("gtk_menu_popdown", zxv_callback(api_menu_popdown));
  zxv_export("gtk_menu_popup", zxv_callback(api_menu_popup));
  zxv_export("gtk_menu_popup_at_pointer", zxv_callback(api_menu_popup_at_pointer));
  zxv_export("gtk_menu_popup_at_rect", zxv_callback(api_menu_popup_at_rect));
  zxv_export("gtk_menu_popup_at_widget", zxv_callback(api_menu_popup_at_widget));
  zxv_export("gtk_menu_popup_for_device", zxv_callback(api_menu_popup_for_device));
  zxv_export("gtk_menu_reorder_child", zxv_callback(api_menu_reorder_child));
  zxv_export("gtk_menu_reposition", zxv_callback(api_menu_reposition));
  zxv_export("gtk_menu_set_accel_group", zxv_callback(api_menu_set_accel_group));
  zxv_export("gtk_menu_set_accel_path", zxv_callback(api_menu_set_accel_path));
  zxv_export("gtk_menu_set_active", zxv_callback(api_menu_set_active));
  zxv_export("gtk_menu_set_monitor", zxv_callback(api_menu_set_monitor));
  zxv_export("gtk_menu_set_reserve_toggle_size",
             zxv_callback(api_menu_set_reserve_toggle_size));
  zxv_export("gtk_menu_set_screen", zxv_callback(api_menu_set_screen));
  zxv_export("gtk_menu_set_tearoff_state", zxv_callback(api_menu_set_tearoff_state));
  zxv_export("gtk_menu_set_title", zxv_callback(api_menu_set_title));
  zxv_export("gtk_menu_shell_activate_item",
             zxv_callback(api_menu_shell_activate_item));
  zxv_export("gtk_menu_shell_append", zxv_callback(api_menu_shell_append));
  zxv_export("gtk_menu_shell_bind_model", zxv_callback(api_menu_shell_bind_model));
  zxv_export("gtk_menu_shell_cancel", zxv_callback(api_menu_shell_cancel));
  zxv_export("gtk_menu_shell_deactivate", zxv_callback(api_menu_shell_deactivate));
  zxv_export("gtk_menu_shell_deselect", zxv_callback(api_menu_shell_deselect));
  zxv_export("gtk_menu_shell_get_parent_shell",
             zxv_callback(api_menu_shell_get_parent_shell));
  zxv_export("gtk_menu_shell_get_selected_item",
             zxv_callback(api_menu_shell_get_selected_item));
  zxv_export("gtk_menu_shell_get_take_focus",
             zxv_callback(api_menu_shell_get_take_focus));
  zxv_export("gtk_menu_shell_insert", zxv_callback(api_menu_shell_insert));
  zxv_export("gtk_menu_shell_prepend", zxv_callback(api_menu_shell_prepend));
  zxv_export("gtk_menu_shell_select_first", zxv_callback(api_menu_shell_select_first));
  zxv_export("gtk_menu_shell_select_item", zxv_callback(api_menu_shell_select_item));
  zxv_export("gtk_menu_shell_set_take_focus",
             zxv_callback(api_menu_shell_set_take_focus));
  zxv_export("gtk_menu_tool_button_get_menu",
             zxv_callback(api_menu_tool_button_get_menu));
  zxv_export("gtk_menu_tool_button_new", zxv_callback(api_menu_tool_button_new));
  zxv_export("gtk_menu_tool_button_new_from_stock",
             zxv_callback(api_menu_tool_button_new_from_stock));
  zxv_export("gtk_menu_tool_button_set_arrow_tooltip_markup",
             zxv_callback(api_menu_tool_button_set_arrow_tooltip_markup));
  zxv_export("gtk_menu_tool_button_set_arrow_tooltip_text",
             zxv_callback(api_menu_tool_button_set_arrow_tooltip_text));
  zxv_export("gtk_menu_tool_button_set_menu",
             zxv_callback(api_menu_tool_button_set_menu));
  zxv_export("gtk_message_dialog_format_secondary_markup",
             zxv_callback(api_message_dialog_format_secondary_markup));
  zxv_export("gtk_message_dialog_format_secondary_text",
             zxv_callback(api_message_dialog_format_secondary_text));
  zxv_export("gtk_message_dialog_get_image",
             zxv_callback(api_message_dialog_get_image));
  zxv_export("gtk_message_dialog_get_message_area",
             zxv_callback(api_message_dialog_get_message_area));
  zxv_export("gtk_message_dialog_new", zxv_callback(api_message_dialog_new));
  zxv_export("gtk_message_dialog_new_with_markup",
             zxv_callback(api_message_dialog_new_with_markup));
  zxv_export("gtk_message_dialog_set_image",
             zxv_callback(api_message_dialog_set_image));
  zxv_export("gtk_message_dialog_set_markup",
             zxv_callback(api_message_dialog_set_markup));
  zxv_export("gtk_misc_get_alignment", zxv_callback(api_misc_get_alignment));
  zxv_export("gtk_misc_get_padding", zxv_callback(api_misc_get_padding));
  zxv_export("gtk_misc_set_alignment", zxv_callback(api_misc_set_alignment));
  zxv_export("gtk_misc_set_padding", zxv_callback(api_misc_set_padding));
  zxv_export("gtk_mount_operation_get_parent",
             zxv_callback(api_mount_operation_get_parent));
  zxv_export("gtk_mount_operation_new", zxv_callback(api_mount_operation_new));
  zxv_export("gtk_mount_operation_set_parent",
             zxv_callback(api_mount_operation_set_parent));
  zxv_export("gtk_native_dialog_destroy", zxv_callback(api_native_dialog_destroy));
  zxv_export("gtk_native_dialog_get_modal", zxv_callback(api_native_dialog_get_modal));
  zxv_export("gtk_native_dialog_get_title", zxv_callback(api_native_dialog_get_title));
  zxv_export("gtk_native_dialog_get_transient_for",
             zxv_callback(api_native_dialog_get_transient_for));
  zxv_export("gtk_native_dialog_get_visible",
             zxv_callback(api_native_dialog_get_visible));
  zxv_export("gtk_native_dialog_hide", zxv_callback(api_native_dialog_hide));
  zxv_export("gtk_native_dialog_set_modal", zxv_callback(api_native_dialog_set_modal));
  zxv_export("gtk_native_dialog_set_title", zxv_callback(api_native_dialog_set_title));
  zxv_export("gtk_native_dialog_set_transient_for",
             zxv_callback(api_native_dialog_set_transient_for));
  zxv_export("gtk_native_dialog_show", zxv_callback(api_native_dialog_show));
  zxv_export("gtk_notebook_append_page", zxv_callback(api_notebook_append_page));
  zxv_export("gtk_notebook_append_page_menu",
             zxv_callback(api_notebook_append_page_menu));
  zxv_export("gtk_notebook_detach_tab", zxv_callback(api_notebook_detach_tab));
  zxv_export("gtk_notebook_get_action_widget",
             zxv_callback(api_notebook_get_action_widget));
  zxv_export("gtk_notebook_get_current_page", zxv_callback(page_index));
  zxv_export("gtk_notebook_get_group_name", zxv_callback(api_notebook_get_group_name));
  zxv_export("gtk_notebook_get_menu_label", zxv_callback(api_notebook_get_menu_label));
  zxv_export("gtk_notebook_get_menu_label_text",
             zxv_callback(api_notebook_get_menu_label_text));
  zxv_export("gtk_notebook_get_n_pages", zxv_callback(child_count));
  zxv_export("gtk_notebook_get_nth_page", zxv_callback(page_child));
  zxv_export("gtk_notebook_get_scrollable", zxv_callback(api_notebook_get_scrollable));
  zxv_export("gtk_notebook_get_show_border",
             zxv_callback(api_notebook_get_show_border));
  zxv_export("gtk_notebook_get_show_tabs", zxv_callback(api_notebook_get_show_tabs));
  zxv_export("gtk_notebook_get_tab_detachable",
             zxv_callback(api_notebook_get_tab_detachable));
  zxv_export("gtk_notebook_get_tab_label", zxv_callback(api_notebook_get_tab_label));
  zxv_export("gtk_notebook_get_tab_label_text",
             zxv_callback(api_notebook_get_tab_label_text));
  zxv_export("gtk_notebook_get_tab_pos", zxv_callback(api_notebook_get_tab_pos));
  zxv_export("gtk_notebook_get_tab_reorderable",
             zxv_callback(api_notebook_get_tab_reorderable));
  zxv_export("gtk_notebook_insert_page", zxv_callback(api_notebook_insert_page));
  zxv_export("gtk_notebook_insert_page_menu",
             zxv_callback(api_notebook_insert_page_menu));
  zxv_export("gtk_notebook_new", zxv_callback(api_notebook_new));
  zxv_export("gtk_notebook_next_page", zxv_callback(api_notebook_next_page));
  zxv_export("gtk_notebook_page_accessible_invalidate",
             zxv_callback(api_notebook_page_accessible_invalidate));
  zxv_export("gtk_notebook_page_accessible_new",
             zxv_callback(api_notebook_page_accessible_new));
  zxv_export("gtk_notebook_page_num", zxv_callback(api_notebook_page_num));
  zxv_export("gtk_notebook_popup_disable", zxv_callback(api_notebook_popup_disable));
  zxv_export("gtk_notebook_popup_enable", zxv_callback(api_notebook_popup_enable));
  zxv_export("gtk_notebook_prepend_page", zxv_callback(api_notebook_prepend_page));
  zxv_export("gtk_notebook_prepend_page_menu",
             zxv_callback(api_notebook_prepend_page_menu));
  zxv_export("gtk_notebook_prev_page", zxv_callback(api_notebook_prev_page));
  zxv_export("gtk_notebook_remove_page", zxv_callback(remove_page));
  zxv_export("gtk_notebook_reorder_child", zxv_callback(api_notebook_reorder_child));
  zxv_export("gtk_notebook_set_action_widget",
             zxv_callback(api_notebook_set_action_widget));
  zxv_export("gtk_notebook_set_current_page", zxv_callback(switch_page));
  zxv_export("gtk_notebook_set_group_name", zxv_callback(api_notebook_set_group_name));
  zxv_export("gtk_notebook_set_menu_label", zxv_callback(api_notebook_set_menu_label));
  zxv_export("gtk_notebook_set_menu_label_text",
             zxv_callback(api_notebook_set_menu_label_text));
  zxv_export("gtk_notebook_set_scrollable", zxv_callback(api_notebook_set_scrollable));
  zxv_export("gtk_notebook_set_show_border",
             zxv_callback(api_notebook_set_show_border));
  zxv_export("gtk_notebook_set_show_tabs", zxv_callback(api_notebook_set_show_tabs));
  zxv_export("gtk_notebook_set_tab_detachable",
             zxv_callback(api_notebook_set_tab_detachable));
  zxv_export("gtk_notebook_set_tab_label", zxv_callback(api_notebook_set_tab_label));
  zxv_export("gtk_notebook_set_tab_label_text",
             zxv_callback(api_notebook_set_tab_label_text));
  zxv_export("gtk_notebook_set_tab_pos", zxv_callback(api_notebook_set_tab_pos));
  zxv_export("gtk_notebook_set_tab_reorderable",
             zxv_callback(api_notebook_set_tab_reorderable));
  zxv_export("gtk_numerable_icon_get_background_gicon",
             zxv_callback(api_numerable_icon_get_background_gicon));
  zxv_export("gtk_numerable_icon_get_background_icon_name",
             zxv_callback(api_numerable_icon_get_background_icon_name));
  zxv_export("gtk_numerable_icon_get_count",
             zxv_callback(api_numerable_icon_get_count));
  zxv_export("gtk_numerable_icon_get_label",
             zxv_callback(api_numerable_icon_get_label));
  zxv_export("gtk_numerable_icon_get_style_context",
             zxv_callback(api_numerable_icon_get_style_context));
  zxv_export("gtk_numerable_icon_new", zxv_callback(api_numerable_icon_new));
  zxv_export("gtk_numerable_icon_new_with_style_context",
             zxv_callback(api_numerable_icon_new_with_style_context));
  zxv_export("gtk_numerable_icon_set_background_gicon",
             zxv_callback(api_numerable_icon_set_background_gicon));
  zxv_export("gtk_numerable_icon_set_background_icon_name",
             zxv_callback(api_numerable_icon_set_background_icon_name));
  zxv_export("gtk_numerable_icon_set_count",
             zxv_callback(api_numerable_icon_set_count));
  zxv_export("gtk_numerable_icon_set_label",
             zxv_callback(api_numerable_icon_set_label));
  zxv_export("gtk_numerable_icon_set_style_context",
             zxv_callback(api_numerable_icon_set_style_context));
  zxv_export("gtk_offscreen_window_new", zxv_callback(api_offscreen_window_new));
  zxv_export("gtk_overlay_add_overlay", zxv_callback(api_overlay_add_overlay));
  zxv_export("gtk_overlay_get_overlay_pass_through",
             zxv_callback(api_overlay_get_overlay_pass_through));
  zxv_export("gtk_overlay_new", zxv_callback(api_overlay_new));
  zxv_export("gtk_overlay_reorder_overlay", zxv_callback(api_overlay_reorder_overlay));
  zxv_export("gtk_overlay_set_overlay_pass_through",
             zxv_callback(api_overlay_set_overlay_pass_through));
  zxv_export("gtk_pad_controller_new", zxv_callback(api_pad_controller_new));
  zxv_export("gtk_pad_controller_set_action",
             zxv_callback(api_pad_controller_set_action));
  zxv_export("gtk_pad_controller_set_action_entries",
             zxv_callback(api_pad_controller_set_action_entries));
  zxv_export("gtk_page_setup_copy", zxv_callback(api_page_setup_copy));
  zxv_export("gtk_page_setup_get_bottom_margin",
             zxv_callback(api_page_setup_get_bottom_margin));
  zxv_export("gtk_page_setup_get_left_margin",
             zxv_callback(api_page_setup_get_left_margin));
  zxv_export("gtk_page_setup_get_orientation",
             zxv_callback(api_page_setup_get_orientation));
  zxv_export("gtk_page_setup_get_page_height",
             zxv_callback(api_page_setup_get_page_height));
  zxv_export("gtk_page_setup_get_page_width",
             zxv_callback(api_page_setup_get_page_width));
  zxv_export("gtk_page_setup_get_paper_height",
             zxv_callback(api_page_setup_get_paper_height));
  zxv_export("gtk_page_setup_get_paper_size",
             zxv_callback(api_page_setup_get_paper_size));
  zxv_export("gtk_page_setup_get_paper_width",
             zxv_callback(api_page_setup_get_paper_width));
  zxv_export("gtk_page_setup_get_right_margin",
             zxv_callback(api_page_setup_get_right_margin));
  zxv_export("gtk_page_setup_get_top_margin",
             zxv_callback(api_page_setup_get_top_margin));
  zxv_export("gtk_page_setup_load_file", zxv_callback(api_page_setup_load_file));
  zxv_export("gtk_page_setup_load_key_file",
             zxv_callback(api_page_setup_load_key_file));
  zxv_export("gtk_page_setup_new", zxv_callback(api_page_setup_new));
  zxv_export("gtk_page_setup_new_from_file",
             zxv_callback(api_page_setup_new_from_file));
  zxv_export("gtk_page_setup_new_from_gvariant",
             zxv_callback(api_page_setup_new_from_gvariant));
  zxv_export("gtk_page_setup_new_from_key_file",
             zxv_callback(api_page_setup_new_from_key_file));
  zxv_export("gtk_page_setup_set_bottom_margin",
             zxv_callback(api_page_setup_set_bottom_margin));
  zxv_export("gtk_page_setup_set_left_margin",
             zxv_callback(api_page_setup_set_left_margin));
  zxv_export("gtk_page_setup_set_orientation",
             zxv_callback(api_page_setup_set_orientation));
  zxv_export("gtk_page_setup_set_paper_size",
             zxv_callback(api_page_setup_set_paper_size));
  zxv_export("gtk_page_setup_set_paper_size_and_default_margins",
             zxv_callback(api_page_setup_set_paper_size_and_default_margins));
  zxv_export("gtk_page_setup_set_right_margin",
             zxv_callback(api_page_setup_set_right_margin));
  zxv_export("gtk_page_setup_set_top_margin",
             zxv_callback(api_page_setup_set_top_margin));
  zxv_export("gtk_page_setup_to_file", zxv_callback(api_page_setup_to_file));
  zxv_export("gtk_page_setup_to_gvariant", zxv_callback(api_page_setup_to_gvariant));
  zxv_export("gtk_page_setup_to_key_file", zxv_callback(api_page_setup_to_key_file));
  zxv_export("gtk_paned_add1", zxv_callback(api_paned_add1));
  zxv_export("gtk_paned_add2", zxv_callback(api_paned_add2));
  zxv_export("gtk_paned_get_child1", zxv_callback(api_paned_get_child1));
  zxv_export("gtk_paned_get_child2", zxv_callback(api_paned_get_child2));
  zxv_export("gtk_paned_get_position", zxv_callback(api_paned_get_position));
  zxv_export("gtk_paned_get_wide_handle", zxv_callback(api_paned_get_wide_handle));
  zxv_export("gtk_paned_new", zxv_callback(api_paned_new));
  zxv_export("gtk_paned_pack1", zxv_callback(api_paned_pack1));
  zxv_export("gtk_paned_pack2", zxv_callback(api_paned_pack2));
  zxv_export("gtk_paned_set_position", zxv_callback(api_paned_set_position));
  zxv_export("gtk_paned_set_wide_handle", zxv_callback(api_paned_set_wide_handle));
  zxv_export("gtk_paper_size_copy", zxv_callback(api_paper_size_copy));
  zxv_export("gtk_paper_size_free", zxv_callback(api_paper_size_free));
  zxv_export("gtk_paper_size_get_default", zxv_callback(api_paper_size_get_default));
  zxv_export("gtk_paper_size_get_default_bottom_margin",
             zxv_callback(api_paper_size_get_default_bottom_margin));
  zxv_export("gtk_paper_size_get_default_left_margin",
             zxv_callback(api_paper_size_get_default_left_margin));
  zxv_export("gtk_paper_size_get_default_right_margin",
             zxv_callback(api_paper_size_get_default_right_margin));
  zxv_export("gtk_paper_size_get_default_top_margin",
             zxv_callback(api_paper_size_get_default_top_margin));
  zxv_export("gtk_paper_size_get_display_name",
             zxv_callback(api_paper_size_get_display_name));
  zxv_export("gtk_paper_size_get_height", zxv_callback(api_paper_size_get_height));
  zxv_export("gtk_paper_size_get_name", zxv_callback(api_paper_size_get_name));
  zxv_export("gtk_paper_size_get_paper_sizes",
             zxv_callback(api_paper_size_get_paper_sizes));
  zxv_export("gtk_paper_size_get_ppd_name", zxv_callback(api_paper_size_get_ppd_name));
  zxv_export("gtk_paper_size_get_width", zxv_callback(api_paper_size_get_width));
  zxv_export("gtk_paper_size_is_custom", zxv_callback(api_paper_size_is_custom));
  zxv_export("gtk_paper_size_is_equal", zxv_callback(api_paper_size_is_equal));
  zxv_export("gtk_paper_size_is_ipp", zxv_callback(api_paper_size_is_ipp));
  zxv_export("gtk_paper_size_new", zxv_callback(api_paper_size_new));
  zxv_export("gtk_paper_size_new_custom", zxv_callback(api_paper_size_new_custom));
  zxv_export("gtk_paper_size_new_from_gvariant",
             zxv_callback(api_paper_size_new_from_gvariant));
  zxv_export("gtk_paper_size_new_from_ipp", zxv_callback(api_paper_size_new_from_ipp));
  zxv_export("gtk_paper_size_new_from_key_file",
             zxv_callback(api_paper_size_new_from_key_file));
  zxv_export("gtk_paper_size_new_from_ppd", zxv_callback(api_paper_size_new_from_ppd));
  zxv_export("gtk_paper_size_set_size", zxv_callback(api_paper_size_set_size));
  zxv_export("gtk_paper_size_to_gvariant", zxv_callback(api_paper_size_to_gvariant));
  zxv_export("gtk_paper_size_to_key_file", zxv_callback(api_paper_size_to_key_file));
  zxv_export("gtk_places_sidebar_get_local_only",
             zxv_callback(api_places_sidebar_get_local_only));
  zxv_export("gtk_places_sidebar_get_location",
             zxv_callback(api_places_sidebar_get_location));
  zxv_export("gtk_places_sidebar_get_open_flags",
             zxv_callback(api_places_sidebar_get_open_flags));
  zxv_export("gtk_places_sidebar_get_show_connect_to_server",
             zxv_callback(api_places_sidebar_get_show_connect_to_server));
  zxv_export("gtk_places_sidebar_get_show_desktop",
             zxv_callback(api_places_sidebar_get_show_desktop));
  zxv_export("gtk_places_sidebar_get_show_enter_location",
             zxv_callback(api_places_sidebar_get_show_enter_location));
  zxv_export("gtk_places_sidebar_get_show_other_locations",
             zxv_callback(api_places_sidebar_get_show_other_locations));
  zxv_export("gtk_places_sidebar_get_show_recent",
             zxv_callback(api_places_sidebar_get_show_recent));
  zxv_export("gtk_places_sidebar_get_show_starred_location",
             zxv_callback(api_places_sidebar_get_show_starred_location));
  zxv_export("gtk_places_sidebar_get_show_trash",
             zxv_callback(api_places_sidebar_get_show_trash));
  zxv_export("gtk_places_sidebar_new", zxv_callback(api_places_sidebar_new));
  zxv_export("gtk_places_sidebar_set_local_only",
             zxv_callback(api_places_sidebar_set_local_only));
  zxv_export("gtk_places_sidebar_set_location",
             zxv_callback(api_places_sidebar_set_location));
  zxv_export("gtk_places_sidebar_set_open_flags",
             zxv_callback(api_places_sidebar_set_open_flags));
  zxv_export("gtk_places_sidebar_set_show_connect_to_server",
             zxv_callback(api_places_sidebar_set_show_connect_to_server));
  zxv_export("gtk_places_sidebar_set_show_desktop",
             zxv_callback(api_places_sidebar_set_show_desktop));
  zxv_export("gtk_places_sidebar_set_show_enter_location",
             zxv_callback(api_places_sidebar_set_show_enter_location));
  zxv_export("gtk_places_sidebar_set_show_other_locations",
             zxv_callback(api_places_sidebar_set_show_other_locations));
  zxv_export("gtk_places_sidebar_set_show_recent",
             zxv_callback(api_places_sidebar_set_show_recent));
  zxv_export("gtk_places_sidebar_set_show_starred_location",
             zxv_callback(api_places_sidebar_set_show_starred_location));
  zxv_export("gtk_places_sidebar_set_show_trash",
             zxv_callback(api_places_sidebar_set_show_trash));
  zxv_export("gtk_popover_bind_model", zxv_callback(api_popover_bind_model));
  zxv_export("gtk_popover_get_constrain_to",
             zxv_callback(api_popover_get_constrain_to));
  zxv_export("gtk_popover_get_default_widget",
             zxv_callback(api_popover_get_default_widget));
  zxv_export("gtk_popover_get_modal", zxv_callback(api_popover_get_modal));
  zxv_export("gtk_popover_get_pointing_to", zxv_callback(api_popover_get_pointing_to));
  zxv_export("gtk_popover_get_position", zxv_callback(api_popover_get_position));
  zxv_export("gtk_popover_get_relative_to", zxv_callback(api_popover_get_relative_to));
  zxv_export("gtk_popover_get_transitions_enabled",
             zxv_callback(api_popover_get_transitions_enabled));
  zxv_export("gtk_popover_menu_new", zxv_callback(api_popover_menu_new));
  zxv_export("gtk_popover_new", zxv_callback(api_popover_new));
  zxv_export("gtk_popover_new_from_model", zxv_callback(api_popover_new_from_model));
  zxv_export("gtk_popover_popdown", zxv_callback(api_popover_popdown));
  zxv_export("gtk_popover_popup", zxv_callback(api_popover_popup));
  zxv_export("gtk_popover_set_constrain_to",
             zxv_callback(api_popover_set_constrain_to));
  zxv_export("gtk_popover_set_default_widget",
             zxv_callback(api_popover_set_default_widget));
  zxv_export("gtk_popover_set_modal", zxv_callback(api_popover_set_modal));
  zxv_export("gtk_popover_set_pointing_to", zxv_callback(api_popover_set_pointing_to));
  zxv_export("gtk_popover_set_position", zxv_callback(api_popover_set_position));
  zxv_export("gtk_popover_set_relative_to", zxv_callback(api_popover_set_relative_to));
  zxv_export("gtk_popover_set_transitions_enabled",
             zxv_callback(api_popover_set_transitions_enabled));
  zxv_export("gtk_print_context_create_pango_context",
             zxv_callback(api_print_context_create_pango_context));
  zxv_export("gtk_print_context_create_pango_layout",
             zxv_callback(api_print_context_create_pango_layout));
  zxv_export("gtk_print_context_get_cairo_context",
             zxv_callback(api_print_context_get_cairo_context));
  zxv_export("gtk_print_context_get_dpi_x", zxv_callback(api_print_context_get_dpi_x));
  zxv_export("gtk_print_context_get_dpi_y", zxv_callback(api_print_context_get_dpi_y));
  zxv_export("gtk_print_context_get_hard_margins",
             zxv_callback(api_print_context_get_hard_margins));
  zxv_export("gtk_print_context_get_height",
             zxv_callback(api_print_context_get_height));
  zxv_export("gtk_print_context_get_page_setup",
             zxv_callback(api_print_context_get_page_setup));
  zxv_export("gtk_print_context_get_pango_fontmap",
             zxv_callback(api_print_context_get_pango_fontmap));
  zxv_export("gtk_print_context_get_width", zxv_callback(api_print_context_get_width));
  zxv_export("gtk_print_context_set_cairo_context",
             zxv_callback(api_print_context_set_cairo_context));
  zxv_export("gtk_print_error_quark", zxv_callback(api_print_error_quark));
  zxv_export("gtk_print_operation_cancel", zxv_callback(api_print_operation_cancel));
  zxv_export("gtk_print_operation_draw_page_finish",
             zxv_callback(api_print_operation_draw_page_finish));
  zxv_export("gtk_print_operation_get_default_page_setup",
             zxv_callback(api_print_operation_get_default_page_setup));
  zxv_export("gtk_print_operation_get_embed_page_setup",
             zxv_callback(api_print_operation_get_embed_page_setup));
  zxv_export("gtk_print_operation_get_error",
             zxv_callback(api_print_operation_get_error));
  zxv_export("gtk_print_operation_get_has_selection",
             zxv_callback(api_print_operation_get_has_selection));
  zxv_export("gtk_print_operation_get_n_pages_to_print",
             zxv_callback(api_print_operation_get_n_pages_to_print));
  zxv_export("gtk_print_operation_get_print_settings",
             zxv_callback(api_print_operation_get_print_settings));
  zxv_export("gtk_print_operation_get_status",
             zxv_callback(api_print_operation_get_status));
  zxv_export("gtk_print_operation_get_status_string",
             zxv_callback(api_print_operation_get_status_string));
  zxv_export("gtk_print_operation_get_support_selection",
             zxv_callback(api_print_operation_get_support_selection));
  zxv_export("gtk_print_operation_is_finished",
             zxv_callback(api_print_operation_is_finished));
  zxv_export("gtk_print_operation_new", zxv_callback(api_print_operation_new));
  zxv_export("gtk_print_operation_preview_end_preview",
             zxv_callback(api_print_operation_preview_end_preview));
  zxv_export("gtk_print_operation_preview_is_selected",
             zxv_callback(api_print_operation_preview_is_selected));
  zxv_export("gtk_print_operation_preview_render_page",
             zxv_callback(api_print_operation_preview_render_page));
  zxv_export("gtk_print_operation_run", zxv_callback(api_print_operation_run));
  zxv_export("gtk_print_operation_set_allow_async",
             zxv_callback(api_print_operation_set_allow_async));
  zxv_export("gtk_print_operation_set_current_page",
             zxv_callback(api_print_operation_set_current_page));
  zxv_export("gtk_print_operation_set_custom_tab_label",
             zxv_callback(api_print_operation_set_custom_tab_label));
  zxv_export("gtk_print_operation_set_default_page_setup",
             zxv_callback(api_print_operation_set_default_page_setup));
  zxv_export("gtk_print_operation_set_defer_drawing",
             zxv_callback(api_print_operation_set_defer_drawing));
  zxv_export("gtk_print_operation_set_embed_page_setup",
             zxv_callback(api_print_operation_set_embed_page_setup));
  zxv_export("gtk_print_operation_set_export_filename",
             zxv_callback(api_print_operation_set_export_filename));
  zxv_export("gtk_print_operation_set_has_selection",
             zxv_callback(api_print_operation_set_has_selection));
  zxv_export("gtk_print_operation_set_job_name",
             zxv_callback(api_print_operation_set_job_name));
  zxv_export("gtk_print_operation_set_n_pages",
             zxv_callback(api_print_operation_set_n_pages));
  zxv_export("gtk_print_operation_set_print_settings",
             zxv_callback(api_print_operation_set_print_settings));
  zxv_export("gtk_print_operation_set_show_progress",
             zxv_callback(api_print_operation_set_show_progress));
  zxv_export("gtk_print_operation_set_support_selection",
             zxv_callback(api_print_operation_set_support_selection));
  zxv_export("gtk_print_operation_set_track_print_status",
             zxv_callback(api_print_operation_set_track_print_status));
  zxv_export("gtk_print_operation_set_unit",
             zxv_callback(api_print_operation_set_unit));
  zxv_export("gtk_print_operation_set_use_full_page",
             zxv_callback(api_print_operation_set_use_full_page));
  zxv_export("gtk_print_settings_copy", zxv_callback(api_print_settings_copy));
  zxv_export("gtk_print_settings_foreach", zxv_callback(api_print_settings_foreach));
  zxv_export("gtk_print_settings_get", zxv_callback(api_print_settings_get));
  zxv_export("gtk_print_settings_get_bool", zxv_callback(api_print_settings_get_bool));
  zxv_export("gtk_print_settings_get_collate",
             zxv_callback(api_print_settings_get_collate));
  zxv_export("gtk_print_settings_get_default_source",
             zxv_callback(api_print_settings_get_default_source));
  zxv_export("gtk_print_settings_get_dither",
             zxv_callback(api_print_settings_get_dither));
  zxv_export("gtk_print_settings_get_double",
             zxv_callback(api_print_settings_get_double));
  zxv_export("gtk_print_settings_get_double_with_default",
             zxv_callback(api_print_settings_get_double_with_default));
  zxv_export("gtk_print_settings_get_duplex",
             zxv_callback(api_print_settings_get_duplex));
  zxv_export("gtk_print_settings_get_finishings",
             zxv_callback(api_print_settings_get_finishings));
  zxv_export("gtk_print_settings_get_int", zxv_callback(api_print_settings_get_int));
  zxv_export("gtk_print_settings_get_int_with_default",
             zxv_callback(api_print_settings_get_int_with_default));
  zxv_export("gtk_print_settings_get_length",
             zxv_callback(api_print_settings_get_length));
  zxv_export("gtk_print_settings_get_media_type",
             zxv_callback(api_print_settings_get_media_type));
  zxv_export("gtk_print_settings_get_n_copies",
             zxv_callback(api_print_settings_get_n_copies));
  zxv_export("gtk_print_settings_get_number_up",
             zxv_callback(api_print_settings_get_number_up));
  zxv_export("gtk_print_settings_get_number_up_layout",
             zxv_callback(api_print_settings_get_number_up_layout));
  zxv_export("gtk_print_settings_get_orientation",
             zxv_callback(api_print_settings_get_orientation));
  zxv_export("gtk_print_settings_get_output_bin",
             zxv_callback(api_print_settings_get_output_bin));
  zxv_export("gtk_print_settings_get_page_ranges",
             zxv_callback(api_print_settings_get_page_ranges));
  zxv_export("gtk_print_settings_get_page_set",
             zxv_callback(api_print_settings_get_page_set));
  zxv_export("gtk_print_settings_get_paper_height",
             zxv_callback(api_print_settings_get_paper_height));
  zxv_export("gtk_print_settings_get_paper_size",
             zxv_callback(api_print_settings_get_paper_size));
  zxv_export("gtk_print_settings_get_paper_width",
             zxv_callback(api_print_settings_get_paper_width));
  zxv_export("gtk_print_settings_get_print_pages",
             zxv_callback(api_print_settings_get_print_pages));
  zxv_export("gtk_print_settings_get_printer",
             zxv_callback(api_print_settings_get_printer));
  zxv_export("gtk_print_settings_get_printer_lpi",
             zxv_callback(api_print_settings_get_printer_lpi));
  zxv_export("gtk_print_settings_get_quality",
             zxv_callback(api_print_settings_get_quality));
  zxv_export("gtk_print_settings_get_resolution",
             zxv_callback(api_print_settings_get_resolution));
  zxv_export("gtk_print_settings_get_resolution_x",
             zxv_callback(api_print_settings_get_resolution_x));
  zxv_export("gtk_print_settings_get_resolution_y",
             zxv_callback(api_print_settings_get_resolution_y));
  zxv_export("gtk_print_settings_get_reverse",
             zxv_callback(api_print_settings_get_reverse));
  zxv_export("gtk_print_settings_get_scale",
             zxv_callback(api_print_settings_get_scale));
  zxv_export("gtk_print_settings_get_use_color",
             zxv_callback(api_print_settings_get_use_color));
  zxv_export("gtk_print_settings_has_key", zxv_callback(api_print_settings_has_key));
  zxv_export("gtk_print_settings_load_file",
             zxv_callback(api_print_settings_load_file));
  zxv_export("gtk_print_settings_load_key_file",
             zxv_callback(api_print_settings_load_key_file));
  zxv_export("gtk_print_settings_new", zxv_callback(api_print_settings_new));
  zxv_export("gtk_print_settings_new_from_file",
             zxv_callback(api_print_settings_new_from_file));
  zxv_export("gtk_print_settings_new_from_gvariant",
             zxv_callback(api_print_settings_new_from_gvariant));
  zxv_export("gtk_print_settings_new_from_key_file",
             zxv_callback(api_print_settings_new_from_key_file));
  zxv_export("gtk_print_settings_set", zxv_callback(api_print_settings_set));
  zxv_export("gtk_print_settings_set_bool", zxv_callback(api_print_settings_set_bool));
  zxv_export("gtk_print_settings_set_collate",
             zxv_callback(api_print_settings_set_collate));
  zxv_export("gtk_print_settings_set_default_source",
             zxv_callback(api_print_settings_set_default_source));
  zxv_export("gtk_print_settings_set_dither",
             zxv_callback(api_print_settings_set_dither));
  zxv_export("gtk_print_settings_set_double",
             zxv_callback(api_print_settings_set_double));
  zxv_export("gtk_print_settings_set_duplex",
             zxv_callback(api_print_settings_set_duplex));
  zxv_export("gtk_print_settings_set_finishings",
             zxv_callback(api_print_settings_set_finishings));
  zxv_export("gtk_print_settings_set_int", zxv_callback(api_print_settings_set_int));
  zxv_export("gtk_print_settings_set_length",
             zxv_callback(api_print_settings_set_length));
  zxv_export("gtk_print_settings_set_media_type",
             zxv_callback(api_print_settings_set_media_type));
  zxv_export("gtk_print_settings_set_n_copies",
             zxv_callback(api_print_settings_set_n_copies));
  zxv_export("gtk_print_settings_set_number_up",
             zxv_callback(api_print_settings_set_number_up));
  zxv_export("gtk_print_settings_set_number_up_layout",
             zxv_callback(api_print_settings_set_number_up_layout));
  zxv_export("gtk_print_settings_set_orientation",
             zxv_callback(api_print_settings_set_orientation));
  zxv_export("gtk_print_settings_set_output_bin",
             zxv_callback(api_print_settings_set_output_bin));
  zxv_export("gtk_print_settings_set_page_ranges",
             zxv_callback(api_print_settings_set_page_ranges));
  zxv_export("gtk_print_settings_set_page_set",
             zxv_callback(api_print_settings_set_page_set));
  zxv_export("gtk_print_settings_set_paper_height",
             zxv_callback(api_print_settings_set_paper_height));
  zxv_export("gtk_print_settings_set_paper_size",
             zxv_callback(api_print_settings_set_paper_size));
  zxv_export("gtk_print_settings_set_paper_width",
             zxv_callback(api_print_settings_set_paper_width));
  zxv_export("gtk_print_settings_set_print_pages",
             zxv_callback(api_print_settings_set_print_pages));
  zxv_export("gtk_print_settings_set_printer",
             zxv_callback(api_print_settings_set_printer));
  zxv_export("gtk_print_settings_set_printer_lpi",
             zxv_callback(api_print_settings_set_printer_lpi));
  zxv_export("gtk_print_settings_set_quality",
             zxv_callback(api_print_settings_set_quality));
  zxv_export("gtk_print_settings_set_resolution",
             zxv_callback(api_print_settings_set_resolution));
  zxv_export("gtk_print_settings_set_resolution_xy",
             zxv_callback(api_print_settings_set_resolution_xy));
  zxv_export("gtk_print_settings_set_reverse",
             zxv_callback(api_print_settings_set_reverse));
  zxv_export("gtk_print_settings_set_scale",
             zxv_callback(api_print_settings_set_scale));
  zxv_export("gtk_print_settings_set_use_color",
             zxv_callback(api_print_settings_set_use_color));
  zxv_export("gtk_print_settings_to_file", zxv_callback(api_print_settings_to_file));
  zxv_export("gtk_print_settings_to_gvariant",
             zxv_callback(api_print_settings_to_gvariant));
  zxv_export("gtk_print_settings_to_key_file",
             zxv_callback(api_print_settings_to_key_file));
  zxv_export("gtk_print_settings_unset", zxv_callback(api_print_settings_unset));
  zxv_export("gtk_progress_bar_get_ellipsize",
             zxv_callback(api_progress_bar_get_ellipsize));
  zxv_export("gtk_progress_bar_get_fraction",
             zxv_callback(api_progress_bar_get_fraction));
  zxv_export("gtk_progress_bar_get_inverted",
             zxv_callback(api_progress_bar_get_inverted));
  zxv_export("gtk_progress_bar_get_pulse_step",
             zxv_callback(api_progress_bar_get_pulse_step));
  zxv_export("gtk_progress_bar_get_show_text",
             zxv_callback(api_progress_bar_get_show_text));
  zxv_export("gtk_progress_bar_get_text", zxv_callback(api_progress_bar_get_text));
  zxv_export("gtk_progress_bar_new", zxv_callback(api_progress_bar_new));
  zxv_export("gtk_progress_bar_pulse", zxv_callback(api_progress_bar_pulse));
  zxv_export("gtk_progress_bar_set_ellipsize",
             zxv_callback(api_progress_bar_set_ellipsize));
  zxv_export("gtk_progress_bar_set_fraction",
             zxv_callback(api_progress_bar_set_fraction));
  zxv_export("gtk_progress_bar_set_inverted",
             zxv_callback(api_progress_bar_set_inverted));
  zxv_export("gtk_progress_bar_set_pulse_step",
             zxv_callback(api_progress_bar_set_pulse_step));
  zxv_export("gtk_progress_bar_set_show_text",
             zxv_callback(api_progress_bar_set_show_text));
  zxv_export("gtk_progress_bar_set_text", zxv_callback(api_progress_bar_set_text));
  zxv_export("gtk_propagate_event", zxv_callback(api_propagate_event));
  zxv_export("gtk_radio_action_get_current_value",
             zxv_callback(api_radio_action_get_current_value));
  zxv_export("gtk_radio_action_get_group", zxv_callback(api_radio_action_get_group));
  zxv_export("gtk_radio_action_join_group", zxv_callback(api_radio_action_join_group));
  zxv_export("gtk_radio_action_new", zxv_callback(api_radio_action_new));
  zxv_export("gtk_radio_action_set_current_value",
             zxv_callback(api_radio_action_set_current_value));
  zxv_export("gtk_radio_action_set_group", zxv_callback(api_radio_action_set_group));
  zxv_export("gtk_radio_button_get_group", zxv_callback(api_radio_button_get_group));
  zxv_export("gtk_radio_button_new", zxv_callback(api_radio_button_new));
  zxv_export("gtk_radio_button_new_from_widget",
             zxv_callback(api_radio_button_new_from_widget));
  zxv_export("gtk_radio_button_new_with_label",
             zxv_callback(api_radio_button_new_with_label));
  zxv_export("gtk_radio_button_new_with_label_from_widget",
             zxv_callback(api_radio_button_new_with_label_from_widget));
  zxv_export("gtk_radio_button_new_with_mnemonic",
             zxv_callback(api_radio_button_new_with_mnemonic));
  zxv_export("gtk_radio_button_new_with_mnemonic_from_widget",
             zxv_callback(api_radio_button_new_with_mnemonic_from_widget));
  zxv_export("gtk_radio_button_set_group", zxv_callback(api_radio_button_set_group));
  zxv_export("gtk_radio_menu_item_get_group",
             zxv_callback(api_radio_menu_item_get_group));
  zxv_export("gtk_radio_menu_item_join_group",
             zxv_callback(api_radio_menu_item_join_group));
  zxv_export("gtk_radio_menu_item_new", zxv_callback(api_radio_menu_item_new));
  zxv_export("gtk_radio_menu_item_new_from_widget",
             zxv_callback(api_radio_menu_item_new_from_widget));
  zxv_export("gtk_radio_menu_item_new_with_label",
             zxv_callback(api_radio_menu_item_new_with_label));
  zxv_export("gtk_radio_menu_item_new_with_label_from_widget",
             zxv_callback(api_radio_menu_item_new_with_label_from_widget));
  zxv_export("gtk_radio_menu_item_new_with_mnemonic",
             zxv_callback(api_radio_menu_item_new_with_mnemonic));
  zxv_export("gtk_radio_menu_item_new_with_mnemonic_from_widget",
             zxv_callback(api_radio_menu_item_new_with_mnemonic_from_widget));
  zxv_export("gtk_radio_menu_item_set_group",
             zxv_callback(api_radio_menu_item_set_group));
  zxv_export("gtk_radio_tool_button_get_group",
             zxv_callback(api_radio_tool_button_get_group));
  zxv_export("gtk_radio_tool_button_new", zxv_callback(api_radio_tool_button_new));
  zxv_export("gtk_radio_tool_button_new_from_stock",
             zxv_callback(api_radio_tool_button_new_from_stock));
  zxv_export("gtk_radio_tool_button_new_from_widget",
             zxv_callback(api_radio_tool_button_new_from_widget));
  zxv_export("gtk_radio_tool_button_new_with_stock_from_widget",
             zxv_callback(api_radio_tool_button_new_with_stock_from_widget));
  zxv_export("gtk_radio_tool_button_set_group",
             zxv_callback(api_radio_tool_button_set_group));
  zxv_export("gtk_range_get_adjustment", zxv_callback(adjustment_for));
  zxv_export("gtk_range_get_fill_level", zxv_callback(api_range_get_fill_level));
  zxv_export("gtk_range_get_flippable", zxv_callback(api_range_get_flippable));
  zxv_export("gtk_range_get_inverted", zxv_callback(api_range_get_inverted));
  zxv_export("gtk_range_get_lower_stepper_sensitivity",
             zxv_callback(api_range_get_lower_stepper_sensitivity));
  zxv_export("gtk_range_get_min_slider_size",
             zxv_callback(api_range_get_min_slider_size));
  zxv_export("gtk_range_get_range_rect", zxv_callback(api_range_get_range_rect));
  zxv_export("gtk_range_get_restrict_to_fill_level",
             zxv_callback(api_range_get_restrict_to_fill_level));
  zxv_export("gtk_range_get_round_digits", zxv_callback(api_range_get_round_digits));
  zxv_export("gtk_range_get_show_fill_level",
             zxv_callback(api_range_get_show_fill_level));
  zxv_export("gtk_range_get_slider_range", zxv_callback(api_range_get_slider_range));
  zxv_export("gtk_range_get_slider_size_fixed",
             zxv_callback(api_range_get_slider_size_fixed));
  zxv_export("gtk_range_get_upper_stepper_sensitivity",
             zxv_callback(api_range_get_upper_stepper_sensitivity));
  zxv_export("gtk_range_get_value", zxv_callback(range_read));
  zxv_export("gtk_range_set_adjustment", zxv_callback(api_range_set_adjustment));
  zxv_export("gtk_range_set_fill_level", zxv_callback(api_range_set_fill_level));
  zxv_export("gtk_range_set_flippable", zxv_callback(api_range_set_flippable));
  zxv_export("gtk_range_set_increments", zxv_callback(range_steps));
  zxv_export("gtk_range_set_inverted", zxv_callback(api_range_set_inverted));
  zxv_export("gtk_range_set_lower_stepper_sensitivity",
             zxv_callback(api_range_set_lower_stepper_sensitivity));
  zxv_export("gtk_range_set_min_slider_size",
             zxv_callback(api_range_set_min_slider_size));
  zxv_export("gtk_range_set_range", zxv_callback(range_limits));
  zxv_export("gtk_range_set_restrict_to_fill_level",
             zxv_callback(api_range_set_restrict_to_fill_level));
  zxv_export("gtk_range_set_round_digits", zxv_callback(api_range_set_round_digits));
  zxv_export("gtk_range_set_show_fill_level",
             zxv_callback(api_range_set_show_fill_level));
  zxv_export("gtk_range_set_slider_size_fixed",
             zxv_callback(api_range_set_slider_size_fixed));
  zxv_export("gtk_range_set_upper_stepper_sensitivity",
             zxv_callback(api_range_set_upper_stepper_sensitivity));
  zxv_export("gtk_range_set_value", zxv_callback(range_write));
  zxv_export("gtk_rc_style_copy", zxv_callback(api_rc_style_copy));
  zxv_export("gtk_recent_action_get_show_numbers",
             zxv_callback(api_recent_action_get_show_numbers));
  zxv_export("gtk_recent_action_new", zxv_callback(api_recent_action_new));
  zxv_export("gtk_recent_action_new_for_manager",
             zxv_callback(api_recent_action_new_for_manager));
  zxv_export("gtk_recent_action_set_show_numbers",
             zxv_callback(api_recent_action_set_show_numbers));
  zxv_export("gtk_recent_chooser_add_filter",
             zxv_callback(api_recent_chooser_add_filter));
  zxv_export("gtk_recent_chooser_dialog_new",
             zxv_callback(api_recent_chooser_dialog_new));
  zxv_export("gtk_recent_chooser_dialog_new_for_manager",
             zxv_callback(api_recent_chooser_dialog_new_for_manager));
  zxv_export("gtk_recent_chooser_error_quark",
             zxv_callback(api_recent_chooser_error_quark));
  zxv_export("gtk_recent_chooser_get_current_item",
             zxv_callback(api_recent_chooser_get_current_item));
  zxv_export("gtk_recent_chooser_get_current_uri",
             zxv_callback(api_recent_chooser_get_current_uri));
  zxv_export("gtk_recent_chooser_get_filter",
             zxv_callback(api_recent_chooser_get_filter));
  zxv_export("gtk_recent_chooser_get_items",
             zxv_callback(api_recent_chooser_get_items));
  zxv_export("gtk_recent_chooser_get_limit",
             zxv_callback(api_recent_chooser_get_limit));
  zxv_export("gtk_recent_chooser_get_local_only",
             zxv_callback(api_recent_chooser_get_local_only));
  zxv_export("gtk_recent_chooser_get_select_multiple",
             zxv_callback(api_recent_chooser_get_select_multiple));
  zxv_export("gtk_recent_chooser_get_show_icons",
             zxv_callback(api_recent_chooser_get_show_icons));
  zxv_export("gtk_recent_chooser_get_show_not_found",
             zxv_callback(api_recent_chooser_get_show_not_found));
  zxv_export("gtk_recent_chooser_get_show_private",
             zxv_callback(api_recent_chooser_get_show_private));
  zxv_export("gtk_recent_chooser_get_show_tips",
             zxv_callback(api_recent_chooser_get_show_tips));
  zxv_export("gtk_recent_chooser_get_sort_type",
             zxv_callback(api_recent_chooser_get_sort_type));
  zxv_export("gtk_recent_chooser_get_uris", zxv_callback(api_recent_chooser_get_uris));
  zxv_export("gtk_recent_chooser_list_filters",
             zxv_callback(api_recent_chooser_list_filters));
  zxv_export("gtk_recent_chooser_menu_get_show_numbers",
             zxv_callback(api_recent_chooser_menu_get_show_numbers));
  zxv_export("gtk_recent_chooser_menu_new", zxv_callback(api_recent_chooser_menu_new));
  zxv_export("gtk_recent_chooser_menu_new_for_manager",
             zxv_callback(api_recent_chooser_menu_new_for_manager));
  zxv_export("gtk_recent_chooser_menu_set_show_numbers",
             zxv_callback(api_recent_chooser_menu_set_show_numbers));
  zxv_export("gtk_recent_chooser_remove_filter",
             zxv_callback(api_recent_chooser_remove_filter));
  zxv_export("gtk_recent_chooser_select_all",
             zxv_callback(api_recent_chooser_select_all));
  zxv_export("gtk_recent_chooser_select_uri",
             zxv_callback(api_recent_chooser_select_uri));
  zxv_export("gtk_recent_chooser_set_current_uri",
             zxv_callback(api_recent_chooser_set_current_uri));
  zxv_export("gtk_recent_chooser_set_filter",
             zxv_callback(api_recent_chooser_set_filter));
  zxv_export("gtk_recent_chooser_set_limit",
             zxv_callback(api_recent_chooser_set_limit));
  zxv_export("gtk_recent_chooser_set_local_only",
             zxv_callback(api_recent_chooser_set_local_only));
  zxv_export("gtk_recent_chooser_set_select_multiple",
             zxv_callback(api_recent_chooser_set_select_multiple));
  zxv_export("gtk_recent_chooser_set_show_icons",
             zxv_callback(api_recent_chooser_set_show_icons));
  zxv_export("gtk_recent_chooser_set_show_not_found",
             zxv_callback(api_recent_chooser_set_show_not_found));
  zxv_export("gtk_recent_chooser_set_show_private",
             zxv_callback(api_recent_chooser_set_show_private));
  zxv_export("gtk_recent_chooser_set_show_tips",
             zxv_callback(api_recent_chooser_set_show_tips));
  zxv_export("gtk_recent_chooser_set_sort_func",
             zxv_callback(api_recent_chooser_set_sort_func));
  zxv_export("gtk_recent_chooser_set_sort_type",
             zxv_callback(api_recent_chooser_set_sort_type));
  zxv_export("gtk_recent_chooser_unselect_all",
             zxv_callback(api_recent_chooser_unselect_all));
  zxv_export("gtk_recent_chooser_unselect_uri",
             zxv_callback(api_recent_chooser_unselect_uri));
  zxv_export("gtk_recent_chooser_widget_new",
             zxv_callback(api_recent_chooser_widget_new));
  zxv_export("gtk_recent_chooser_widget_new_for_manager",
             zxv_callback(api_recent_chooser_widget_new_for_manager));
  zxv_export("gtk_recent_filter_add_age", zxv_callback(api_recent_filter_add_age));
  zxv_export("gtk_recent_filter_add_application",
             zxv_callback(api_recent_filter_add_application));
  zxv_export("gtk_recent_filter_add_custom",
             zxv_callback(api_recent_filter_add_custom));
  zxv_export("gtk_recent_filter_add_group", zxv_callback(api_recent_filter_add_group));
  zxv_export("gtk_recent_filter_add_mime_type",
             zxv_callback(api_recent_filter_add_mime_type));
  zxv_export("gtk_recent_filter_add_pattern",
             zxv_callback(api_recent_filter_add_pattern));
  zxv_export("gtk_recent_filter_add_pixbuf_formats",
             zxv_callback(api_recent_filter_add_pixbuf_formats));
  zxv_export("gtk_recent_filter_filter", zxv_callback(api_recent_filter_filter));
  zxv_export("gtk_recent_filter_get_name", zxv_callback(api_recent_filter_get_name));
  zxv_export("gtk_recent_filter_get_needed",
             zxv_callback(api_recent_filter_get_needed));
  zxv_export("gtk_recent_filter_new", zxv_callback(api_recent_filter_new));
  zxv_export("gtk_recent_filter_set_name", zxv_callback(api_recent_filter_set_name));
  zxv_export("gtk_recent_info_exists", zxv_callback(api_recent_info_exists));
  zxv_export("gtk_recent_info_get_added", zxv_callback(api_recent_info_get_added));
  zxv_export("gtk_recent_info_get_age", zxv_callback(api_recent_info_get_age));
  zxv_export("gtk_recent_info_get_application_info",
             zxv_callback(api_recent_info_get_application_info));
  zxv_export("gtk_recent_info_get_applications",
             zxv_callback(api_recent_info_get_applications));
  zxv_export("gtk_recent_info_get_description",
             zxv_callback(api_recent_info_get_description));
  zxv_export("gtk_recent_info_get_display_name",
             zxv_callback(api_recent_info_get_display_name));
  zxv_export("gtk_recent_info_get_groups", zxv_callback(api_recent_info_get_groups));
  zxv_export("gtk_recent_info_get_mime_type",
             zxv_callback(api_recent_info_get_mime_type));
  zxv_export("gtk_recent_info_get_modified",
             zxv_callback(api_recent_info_get_modified));
  zxv_export("gtk_recent_info_get_private_hint",
             zxv_callback(api_recent_info_get_private_hint));
  zxv_export("gtk_recent_info_get_short_name",
             zxv_callback(api_recent_info_get_short_name));
  zxv_export("gtk_recent_info_get_uri", zxv_callback(api_recent_info_get_uri));
  zxv_export("gtk_recent_info_get_uri_display",
             zxv_callback(api_recent_info_get_uri_display));
  zxv_export("gtk_recent_info_get_visited", zxv_callback(api_recent_info_get_visited));
  zxv_export("gtk_recent_info_has_application",
             zxv_callback(api_recent_info_has_application));
  zxv_export("gtk_recent_info_has_group", zxv_callback(api_recent_info_has_group));
  zxv_export("gtk_recent_info_is_local", zxv_callback(api_recent_info_is_local));
  zxv_export("gtk_recent_info_last_application",
             zxv_callback(api_recent_info_last_application));
  zxv_export("gtk_recent_info_match", zxv_callback(api_recent_info_match));
  zxv_export("gtk_recent_info_ref", zxv_callback(api_recent_info_ref));
  zxv_export("gtk_recent_info_unref", zxv_callback(api_recent_info_unref));
  zxv_export("gtk_recent_manager_add_full", zxv_callback(api_recent_manager_add_full));
  zxv_export("gtk_recent_manager_error_quark",
             zxv_callback(api_recent_manager_error_quark));
  zxv_export("gtk_recent_manager_get_default",
             zxv_callback(api_recent_manager_get_default));
  zxv_export("gtk_recent_manager_get_items",
             zxv_callback(api_recent_manager_get_items));
  zxv_export("gtk_recent_manager_has_item", zxv_callback(api_recent_manager_has_item));
  zxv_export("gtk_recent_manager_lookup_item",
             zxv_callback(api_recent_manager_lookup_item));
  zxv_export("gtk_recent_manager_move_item",
             zxv_callback(api_recent_manager_move_item));
  zxv_export("gtk_recent_manager_new", zxv_callback(api_recent_manager_new));
  zxv_export("gtk_recent_manager_purge_items",
             zxv_callback(api_recent_manager_purge_items));
  zxv_export("gtk_recent_manager_remove_item",
             zxv_callback(api_recent_manager_remove_item));
  zxv_export("gtk_renderer_cell_accessible_new",
             zxv_callback(api_renderer_cell_accessible_new));
  zxv_export("gtk_requisition_copy", zxv_callback(api_requisition_copy));
  zxv_export("gtk_requisition_free", zxv_callback(api_requisition_free));
  zxv_export("gtk_requisition_new", zxv_callback(api_requisition_new));
  zxv_export("gtk_revealer_get_child_revealed",
             zxv_callback(api_revealer_get_child_revealed));
  zxv_export("gtk_revealer_get_reveal_child",
             zxv_callback(api_revealer_get_reveal_child));
  zxv_export("gtk_revealer_get_transition_duration",
             zxv_callback(api_revealer_get_transition_duration));
  zxv_export("gtk_revealer_get_transition_type",
             zxv_callback(api_revealer_get_transition_type));
  zxv_export("gtk_revealer_new", zxv_callback(api_revealer_new));
  zxv_export("gtk_revealer_set_reveal_child",
             zxv_callback(api_revealer_set_reveal_child));
  zxv_export("gtk_revealer_set_transition_duration",
             zxv_callback(api_revealer_set_transition_duration));
  zxv_export("gtk_revealer_set_transition_type",
             zxv_callback(api_revealer_set_transition_type));
  zxv_export("gtk_rgb_to_hsv", zxv_callback(api_rgb_to_hsv));
  zxv_export("gtk_scale_add_mark", zxv_callback(api_scale_add_mark));
  zxv_export("gtk_scale_button_get_adjustment", zxv_callback(adjustment_for));
  zxv_export("gtk_scale_button_get_value", zxv_callback(range_read));
  zxv_export("gtk_scale_button_new", zxv_callback(api_scale_button_new));
  zxv_export("gtk_scale_button_set_adjustment",
             zxv_callback(api_scale_button_set_adjustment));
  zxv_export("gtk_scale_button_set_value", zxv_callback(range_write));
  zxv_export("gtk_scale_clear_marks", zxv_callback(api_scale_clear_marks));
  zxv_export("gtk_scale_get_digits", zxv_callback(api_scale_get_digits));
  zxv_export("gtk_scale_get_draw_value", zxv_callback(api_scale_get_draw_value));
  zxv_export("gtk_scale_get_has_origin", zxv_callback(api_scale_get_has_origin));
  zxv_export("gtk_scale_get_value_pos", zxv_callback(api_scale_get_value_pos));
  zxv_export("gtk_scale_new", zxv_callback(api_scale_new));
  zxv_export("gtk_scale_new_with_range", zxv_callback(api_scale_new_with_range));
  zxv_export("gtk_scale_set_digits", zxv_callback(api_scale_set_digits));
  zxv_export("gtk_scale_set_draw_value", zxv_callback(api_scale_set_draw_value));
  zxv_export("gtk_scale_set_has_origin", zxv_callback(api_scale_set_has_origin));
  zxv_export("gtk_scale_set_value_pos", zxv_callback(api_scale_set_value_pos));
  zxv_export("gtk_scrollable_get_hadjustment",
             zxv_callback(api_scrollable_get_hadjustment));
  zxv_export("gtk_scrollable_get_hscroll_policy",
             zxv_callback(api_scrollable_get_hscroll_policy));
  zxv_export("gtk_scrollable_get_vadjustment",
             zxv_callback(api_scrollable_get_vadjustment));
  zxv_export("gtk_scrollable_get_vscroll_policy",
             zxv_callback(api_scrollable_get_vscroll_policy));
  zxv_export("gtk_scrollable_set_hadjustment",
             zxv_callback(api_scrollable_set_hadjustment));
  zxv_export("gtk_scrollable_set_hscroll_policy",
             zxv_callback(api_scrollable_set_hscroll_policy));
  zxv_export("gtk_scrollable_set_vadjustment",
             zxv_callback(api_scrollable_set_vadjustment));
  zxv_export("gtk_scrollable_set_vscroll_policy",
             zxv_callback(api_scrollable_set_vscroll_policy));
  zxv_export("gtk_scrollbar_new", zxv_callback(api_scrollbar_new));
  zxv_export("gtk_scrolled_window_add_with_viewport",
             zxv_callback(api_scrolled_window_add_with_viewport));
  zxv_export("gtk_scrolled_window_get_capture_button_press",
             zxv_callback(api_scrolled_window_get_capture_button_press));
  zxv_export("gtk_scrolled_window_get_hadjustment",
             zxv_callback(api_scrolled_window_get_hadjustment));
  zxv_export("gtk_scrolled_window_get_hscrollbar",
             zxv_callback(api_scrolled_window_get_hscrollbar));
  zxv_export("gtk_scrolled_window_get_kinetic_scrolling",
             zxv_callback(api_scrolled_window_get_kinetic_scrolling));
  zxv_export("gtk_scrolled_window_get_max_content_height",
             zxv_callback(api_scrolled_window_get_max_content_height));
  zxv_export("gtk_scrolled_window_get_max_content_width",
             zxv_callback(api_scrolled_window_get_max_content_width));
  zxv_export("gtk_scrolled_window_get_min_content_height",
             zxv_callback(api_scrolled_window_get_min_content_height));
  zxv_export("gtk_scrolled_window_get_min_content_width",
             zxv_callback(api_scrolled_window_get_min_content_width));
  zxv_export("gtk_scrolled_window_get_overlay_scrolling",
             zxv_callback(api_scrolled_window_get_overlay_scrolling));
  zxv_export("gtk_scrolled_window_get_placement",
             zxv_callback(api_scrolled_window_get_placement));
  zxv_export("gtk_scrolled_window_get_policy",
             zxv_callback(api_scrolled_window_get_policy));
  zxv_export("gtk_scrolled_window_get_propagate_natural_height",
             zxv_callback(api_scrolled_window_get_propagate_natural_height));
  zxv_export("gtk_scrolled_window_get_propagate_natural_width",
             zxv_callback(api_scrolled_window_get_propagate_natural_width));
  zxv_export("gtk_scrolled_window_get_shadow_type",
             zxv_callback(api_scrolled_window_get_shadow_type));
  zxv_export("gtk_scrolled_window_get_vadjustment",
             zxv_callback(api_scrolled_window_get_vadjustment));
  zxv_export("gtk_scrolled_window_get_vscrollbar",
             zxv_callback(api_scrolled_window_get_vscrollbar));
  zxv_export("gtk_scrolled_window_new", zxv_callback(api_scrolled_window_new));
  zxv_export("gtk_scrolled_window_set_capture_button_press",
             zxv_callback(api_scrolled_window_set_capture_button_press));
  zxv_export("gtk_scrolled_window_set_hadjustment",
             zxv_callback(api_scrolled_window_set_hadjustment));
  zxv_export("gtk_scrolled_window_set_kinetic_scrolling",
             zxv_callback(api_scrolled_window_set_kinetic_scrolling));
  zxv_export("gtk_scrolled_window_set_max_content_height",
             zxv_callback(api_scrolled_window_set_max_content_height));
  zxv_export("gtk_scrolled_window_set_max_content_width",
             zxv_callback(api_scrolled_window_set_max_content_width));
  zxv_export("gtk_scrolled_window_set_min_content_height",
             zxv_callback(api_scrolled_window_set_min_content_height));
  zxv_export("gtk_scrolled_window_set_min_content_width",
             zxv_callback(api_scrolled_window_set_min_content_width));
  zxv_export("gtk_scrolled_window_set_overlay_scrolling",
             zxv_callback(api_scrolled_window_set_overlay_scrolling));
  zxv_export("gtk_scrolled_window_set_placement",
             zxv_callback(api_scrolled_window_set_placement));
  zxv_export("gtk_scrolled_window_set_policy",
             zxv_callback(api_scrolled_window_set_policy));
  zxv_export("gtk_scrolled_window_set_propagate_natural_height",
             zxv_callback(api_scrolled_window_set_propagate_natural_height));
  zxv_export("gtk_scrolled_window_set_propagate_natural_width",
             zxv_callback(api_scrolled_window_set_propagate_natural_width));
  zxv_export("gtk_scrolled_window_set_shadow_type",
             zxv_callback(api_scrolled_window_set_shadow_type));
  zxv_export("gtk_scrolled_window_set_vadjustment",
             zxv_callback(api_scrolled_window_set_vadjustment));
  zxv_export("gtk_scrolled_window_unset_placement",
             zxv_callback(api_scrolled_window_unset_placement));
  zxv_export("gtk_search_bar_get_search_mode",
             zxv_callback(api_search_bar_get_search_mode));
  zxv_export("gtk_search_bar_get_show_close_button",
             zxv_callback(api_search_bar_get_show_close_button));
  zxv_export("gtk_search_bar_new", zxv_callback(api_search_bar_new));
  zxv_export("gtk_search_bar_set_search_mode",
             zxv_callback(api_search_bar_set_search_mode));
  zxv_export("gtk_search_bar_set_show_close_button",
             zxv_callback(api_search_bar_set_show_close_button));
  zxv_export("gtk_search_entry_new", zxv_callback(api_search_entry_new));
  zxv_export("gtk_selection_data_copy", zxv_callback(api_selection_data_copy));
  zxv_export("gtk_selection_data_free", zxv_callback(api_selection_data_free));
  zxv_export("gtk_selection_data_get_data", zxv_callback(api_selection_data_get_data));
  zxv_export("gtk_selection_data_get_data_type",
             zxv_callback(api_selection_data_get_data_type));
  zxv_export("gtk_selection_data_get_data_with_length",
             zxv_callback(api_selection_data_get_data_with_length));
  zxv_export("gtk_selection_data_get_display",
             zxv_callback(api_selection_data_get_display));
  zxv_export("gtk_selection_data_get_format",
             zxv_callback(api_selection_data_get_format));
  zxv_export("gtk_selection_data_get_length",
             zxv_callback(api_selection_data_get_length));
  zxv_export("gtk_selection_data_get_pixbuf",
             zxv_callback(api_selection_data_get_pixbuf));
  zxv_export("gtk_selection_data_get_selection",
             zxv_callback(api_selection_data_get_selection));
  zxv_export("gtk_selection_data_get_target",
             zxv_callback(api_selection_data_get_target));
  zxv_export("gtk_selection_data_get_targets",
             zxv_callback(api_selection_data_get_targets));
  zxv_export("gtk_selection_data_get_text", zxv_callback(api_selection_data_get_text));
  zxv_export("gtk_selection_data_get_uris", zxv_callback(api_selection_data_get_uris));
  zxv_export("gtk_selection_data_set", zxv_callback(api_selection_data_set));
  zxv_export("gtk_selection_data_set_pixbuf",
             zxv_callback(api_selection_data_set_pixbuf));
  zxv_export("gtk_selection_data_set_text", zxv_callback(api_selection_data_set_text));
  zxv_export("gtk_selection_data_set_uris", zxv_callback(api_selection_data_set_uris));
  zxv_export("gtk_selection_data_targets_include_image",
             zxv_callback(api_selection_data_targets_include_image));
  zxv_export("gtk_selection_data_targets_include_rich_text",
             zxv_callback(api_selection_data_targets_include_rich_text));
  zxv_export("gtk_selection_data_targets_include_text",
             zxv_callback(api_selection_data_targets_include_text));
  zxv_export("gtk_selection_data_targets_include_uri",
             zxv_callback(api_selection_data_targets_include_uri));
  zxv_export("gtk_separator_menu_item_new", zxv_callback(api_separator_menu_item_new));
  zxv_export("gtk_separator_new", zxv_callback(api_separator_new));
  zxv_export("gtk_separator_tool_item_get_draw",
             zxv_callback(api_separator_tool_item_get_draw));
  zxv_export("gtk_separator_tool_item_new", zxv_callback(api_separator_tool_item_new));
  zxv_export("gtk_separator_tool_item_set_draw",
             zxv_callback(api_separator_tool_item_set_draw));
  zxv_export("gtk_set_debug_flags", zxv_callback(api_set_debug_flags));
  zxv_export("gtk_settings_get_default", zxv_callback(api_settings_get_default));
  zxv_export("gtk_settings_get_for_screen", zxv_callback(api_settings_get_for_screen));
  zxv_export("gtk_settings_reset_property", zxv_callback(api_settings_reset_property));
  zxv_export("gtk_settings_set_double_property",
             zxv_callback(api_settings_set_double_property));
  zxv_export("gtk_settings_set_long_property",
             zxv_callback(api_settings_set_long_property));
  zxv_export("gtk_settings_set_property_value",
             zxv_callback(api_settings_set_property_value));
  zxv_export("gtk_settings_set_string_property",
             zxv_callback(api_settings_set_string_property));
  zxv_export("gtk_shortcut_label_get_accelerator",
             zxv_callback(api_shortcut_label_get_accelerator));
  zxv_export("gtk_shortcut_label_get_disabled_text",
             zxv_callback(api_shortcut_label_get_disabled_text));
  zxv_export("gtk_shortcut_label_new", zxv_callback(api_shortcut_label_new));
  zxv_export("gtk_shortcut_label_set_accelerator",
             zxv_callback(api_shortcut_label_set_accelerator));
  zxv_export("gtk_shortcut_label_set_disabled_text",
             zxv_callback(api_shortcut_label_set_disabled_text));
  zxv_export("gtk_size_group_add_widget", zxv_callback(api_size_group_add_widget));
  zxv_export("gtk_size_group_get_ignore_hidden",
             zxv_callback(api_size_group_get_ignore_hidden));
  zxv_export("gtk_size_group_get_mode", zxv_callback(api_size_group_get_mode));
  zxv_export("gtk_size_group_get_widgets", zxv_callback(api_size_group_get_widgets));
  zxv_export("gtk_size_group_new", zxv_callback(api_size_group_new));
  zxv_export("gtk_size_group_remove_widget",
             zxv_callback(api_size_group_remove_widget));
  zxv_export("gtk_size_group_set_ignore_hidden",
             zxv_callback(api_size_group_set_ignore_hidden));
  zxv_export("gtk_size_group_set_mode", zxv_callback(api_size_group_set_mode));
  zxv_export("gtk_spin_button_configure", zxv_callback(api_spin_button_configure));
  zxv_export("gtk_spin_button_get_adjustment", zxv_callback(adjustment_for));
  zxv_export("gtk_spin_button_get_digits", zxv_callback(api_spin_button_get_digits));
  zxv_export("gtk_spin_button_get_increments",
             zxv_callback(api_spin_button_get_increments));
  zxv_export("gtk_spin_button_get_numeric", zxv_callback(api_spin_button_get_numeric));
  zxv_export("gtk_spin_button_get_range", zxv_callback(api_spin_button_get_range));
  zxv_export("gtk_spin_button_get_snap_to_ticks",
             zxv_callback(api_spin_button_get_snap_to_ticks));
  zxv_export("gtk_spin_button_get_update_policy",
             zxv_callback(api_spin_button_get_update_policy));
  zxv_export("gtk_spin_button_get_value", zxv_callback(range_read));
  zxv_export("gtk_spin_button_get_value_as_int",
             zxv_callback(api_spin_button_get_value_as_int));
  zxv_export("gtk_spin_button_get_wrap", zxv_callback(api_spin_button_get_wrap));
  zxv_export("gtk_spin_button_new", zxv_callback(api_spin_button_new));
  zxv_export("gtk_spin_button_new_with_range",
             zxv_callback(api_spin_button_new_with_range));
  zxv_export("gtk_spin_button_set_adjustment",
             zxv_callback(api_spin_button_set_adjustment));
  zxv_export("gtk_spin_button_set_digits", zxv_callback(api_spin_button_set_digits));
  zxv_export("gtk_spin_button_set_increments", zxv_callback(range_steps));
  zxv_export("gtk_spin_button_set_numeric", zxv_callback(api_spin_button_set_numeric));
  zxv_export("gtk_spin_button_set_range", zxv_callback(range_limits));
  zxv_export("gtk_spin_button_set_snap_to_ticks",
             zxv_callback(api_spin_button_set_snap_to_ticks));
  zxv_export("gtk_spin_button_set_update_policy",
             zxv_callback(api_spin_button_set_update_policy));
  zxv_export("gtk_spin_button_set_value", zxv_callback(range_write));
  zxv_export("gtk_spin_button_set_wrap", zxv_callback(api_spin_button_set_wrap));
  zxv_export("gtk_spin_button_spin", zxv_callback(api_spin_button_spin));
  zxv_export("gtk_spin_button_update", zxv_callback(api_spin_button_update));
  zxv_export("gtk_spinner_new", zxv_callback(api_spinner_new));
  zxv_export("gtk_spinner_start", zxv_callback(api_spinner_start));
  zxv_export("gtk_spinner_stop", zxv_callback(api_spinner_stop));
  zxv_export("gtk_stack_add_named", zxv_callback(api_stack_add_named));
  zxv_export("gtk_stack_add_titled", zxv_callback(api_stack_add_titled));
  zxv_export("gtk_stack_get_child_by_name", zxv_callback(api_stack_get_child_by_name));
  zxv_export("gtk_stack_get_hhomogeneous", zxv_callback(api_stack_get_hhomogeneous));
  zxv_export("gtk_stack_get_homogeneous", zxv_callback(api_stack_get_homogeneous));
  zxv_export("gtk_stack_get_interpolate_size",
             zxv_callback(api_stack_get_interpolate_size));
  zxv_export("gtk_stack_get_transition_duration",
             zxv_callback(api_stack_get_transition_duration));
  zxv_export("gtk_stack_get_transition_type",
             zxv_callback(api_stack_get_transition_type));
  zxv_export("gtk_stack_get_vhomogeneous", zxv_callback(api_stack_get_vhomogeneous));
  zxv_export("gtk_stack_get_visible_child", zxv_callback(api_stack_get_visible_child));
  zxv_export("gtk_stack_get_visible_child_name",
             zxv_callback(api_stack_get_visible_child_name));
  zxv_export("gtk_stack_new", zxv_callback(api_stack_new));
  zxv_export("gtk_stack_set_hhomogeneous", zxv_callback(api_stack_set_hhomogeneous));
  zxv_export("gtk_stack_set_homogeneous", zxv_callback(api_stack_set_homogeneous));
  zxv_export("gtk_stack_set_interpolate_size",
             zxv_callback(api_stack_set_interpolate_size));
  zxv_export("gtk_stack_set_transition_duration",
             zxv_callback(api_stack_set_transition_duration));
  zxv_export("gtk_stack_set_transition_type",
             zxv_callback(api_stack_set_transition_type));
  zxv_export("gtk_stack_set_vhomogeneous", zxv_callback(api_stack_set_vhomogeneous));
  zxv_export("gtk_stack_set_visible_child", zxv_callback(api_stack_set_visible_child));
  zxv_export("gtk_stack_set_visible_child_full",
             zxv_callback(api_stack_set_visible_child_full));
  zxv_export("gtk_stack_set_visible_child_name",
             zxv_callback(api_stack_set_visible_child_name));
  zxv_export("gtk_stack_sidebar_get_stack", zxv_callback(api_stack_sidebar_get_stack));
  zxv_export("gtk_stack_sidebar_new", zxv_callback(api_stack_sidebar_new));
  zxv_export("gtk_stack_sidebar_set_stack", zxv_callback(api_stack_sidebar_set_stack));
  zxv_export("gtk_stack_switcher_get_stack",
             zxv_callback(api_stack_switcher_get_stack));
  zxv_export("gtk_stack_switcher_new", zxv_callback(api_stack_switcher_new));
  zxv_export("gtk_stack_switcher_set_stack",
             zxv_callback(api_stack_switcher_set_stack));
  zxv_export("gtk_status_icon_get_gicon", zxv_callback(api_status_icon_get_gicon));
  zxv_export("gtk_status_icon_get_has_tooltip",
             zxv_callback(api_status_icon_get_has_tooltip));
  zxv_export("gtk_status_icon_get_icon_name",
             zxv_callback(api_status_icon_get_icon_name));
  zxv_export("gtk_status_icon_get_pixbuf", zxv_callback(api_status_icon_get_pixbuf));
  zxv_export("gtk_status_icon_get_stock", zxv_callback(api_status_icon_get_stock));
  zxv_export("gtk_status_icon_get_storage_type",
             zxv_callback(api_status_icon_get_storage_type));
  zxv_export("gtk_status_icon_get_title", zxv_callback(api_status_icon_get_title));
  zxv_export("gtk_status_icon_get_tooltip_markup",
             zxv_callback(api_status_icon_get_tooltip_markup));
  zxv_export("gtk_status_icon_get_tooltip_text",
             zxv_callback(api_status_icon_get_tooltip_text));
  zxv_export("gtk_status_icon_get_visible", zxv_callback(api_status_icon_get_visible));
  zxv_export("gtk_status_icon_new", zxv_callback(api_status_icon_new));
  zxv_export("gtk_status_icon_new_from_gicon",
             zxv_callback(api_status_icon_new_from_gicon));
  zxv_export("gtk_status_icon_new_from_icon_name",
             zxv_callback(api_status_icon_new_from_icon_name));
  zxv_export("gtk_status_icon_new_from_pixbuf",
             zxv_callback(api_status_icon_new_from_pixbuf));
  zxv_export("gtk_status_icon_new_from_stock",
             zxv_callback(api_status_icon_new_from_stock));
  zxv_export("gtk_status_icon_set_from_gicon",
             zxv_callback(api_status_icon_set_from_gicon));
  zxv_export("gtk_status_icon_set_from_icon_name",
             zxv_callback(api_status_icon_set_from_icon_name));
  zxv_export("gtk_status_icon_set_from_pixbuf",
             zxv_callback(api_status_icon_set_from_pixbuf));
  zxv_export("gtk_status_icon_set_from_stock",
             zxv_callback(api_status_icon_set_from_stock));
  zxv_export("gtk_status_icon_set_has_tooltip",
             zxv_callback(api_status_icon_set_has_tooltip));
  zxv_export("gtk_status_icon_set_title", zxv_callback(api_status_icon_set_title));
  zxv_export("gtk_status_icon_set_tooltip_markup",
             zxv_callback(api_status_icon_set_tooltip_markup));
  zxv_export("gtk_status_icon_set_tooltip_text",
             zxv_callback(api_status_icon_set_tooltip_text));
  zxv_export("gtk_status_icon_set_visible", zxv_callback(api_status_icon_set_visible));
  zxv_export("gtk_statusbar_get_context_id",
             zxv_callback(api_statusbar_get_context_id));
  zxv_export("gtk_statusbar_get_message_area",
             zxv_callback(api_statusbar_get_message_area));
  zxv_export("gtk_statusbar_new", zxv_callback(api_statusbar_new));
  zxv_export("gtk_statusbar_pop", zxv_callback(api_statusbar_pop));
  zxv_export("gtk_statusbar_push", zxv_callback(api_statusbar_push));
  zxv_export("gtk_statusbar_remove", zxv_callback(api_statusbar_remove));
  zxv_export("gtk_statusbar_remove_all", zxv_callback(api_statusbar_remove_all));
  zxv_export("gtk_stock_add", zxv_callback(api_stock_add));
  zxv_export("gtk_stock_add_static", zxv_callback(api_stock_add_static));
  zxv_export("gtk_stock_item_copy", zxv_callback(api_stock_item_copy));
  zxv_export("gtk_stock_item_free", zxv_callback(api_stock_item_free));
  zxv_export("gtk_stock_list_ids", zxv_callback(api_stock_list_ids));
  zxv_export("gtk_stock_lookup", zxv_callback(api_stock_lookup));
  zxv_export("gtk_stock_set_translate_func",
             zxv_callback(api_stock_set_translate_func));
  zxv_export("gtk_style_context_add_class", zxv_callback(api_style_context_add_class));
  zxv_export("gtk_style_context_add_provider",
             zxv_callback(api_style_context_add_provider));
  zxv_export("gtk_style_context_add_provider_for_screen",
             zxv_callback(api_style_context_add_provider_for_screen));
  zxv_export("gtk_style_context_add_region",
             zxv_callback(api_style_context_add_region));
  zxv_export("gtk_style_context_get", zxv_callback(api_style_context_get));
  zxv_export("gtk_style_context_get_background_color",
             zxv_callback(api_style_context_get_background_color));
  zxv_export("gtk_style_context_get_border",
             zxv_callback(api_style_context_get_border));
  zxv_export("gtk_style_context_get_border_color",
             zxv_callback(api_style_context_get_border_color));
  zxv_export("gtk_style_context_get_color", zxv_callback(api_style_context_get_color));
  zxv_export("gtk_style_context_get_direction",
             zxv_callback(api_style_context_get_direction));
  zxv_export("gtk_style_context_get_font", zxv_callback(api_style_context_get_font));
  zxv_export("gtk_style_context_get_frame_clock",
             zxv_callback(api_style_context_get_frame_clock));
  zxv_export("gtk_style_context_get_junction_sides",
             zxv_callback(api_style_context_get_junction_sides));
  zxv_export("gtk_style_context_get_margin",
             zxv_callback(api_style_context_get_margin));
  zxv_export("gtk_style_context_get_padding",
             zxv_callback(api_style_context_get_padding));
  zxv_export("gtk_style_context_get_parent",
             zxv_callback(api_style_context_get_parent));
  zxv_export("gtk_style_context_get_path", zxv_callback(api_style_context_get_path));
  zxv_export("gtk_style_context_get_property",
             zxv_callback(api_style_context_get_property));
  zxv_export("gtk_style_context_get_scale", zxv_callback(api_style_context_get_scale));
  zxv_export("gtk_style_context_get_screen",
             zxv_callback(api_style_context_get_screen));
  zxv_export("gtk_style_context_get_section",
             zxv_callback(api_style_context_get_section));
  zxv_export("gtk_style_context_get_state", zxv_callback(api_style_context_get_state));
  zxv_export("gtk_style_context_get_style", zxv_callback(api_style_context_get_style));
  zxv_export("gtk_style_context_get_style_property",
             zxv_callback(api_style_context_get_style_property));
  zxv_export("gtk_style_context_get_style_valist",
             zxv_callback(api_style_context_get_style_valist));
  zxv_export("gtk_style_context_get_valist",
             zxv_callback(api_style_context_get_valist));
  zxv_export("gtk_style_context_has_class", zxv_callback(api_style_context_has_class));
  zxv_export("gtk_style_context_has_region",
             zxv_callback(api_style_context_has_region));
  zxv_export("gtk_style_context_invalidate",
             zxv_callback(api_style_context_invalidate));
  zxv_export("gtk_style_context_list_classes",
             zxv_callback(api_style_context_list_classes));
  zxv_export("gtk_style_context_list_regions",
             zxv_callback(api_style_context_list_regions));
  zxv_export("gtk_style_context_lookup_color",
             zxv_callback(api_style_context_lookup_color));
  zxv_export("gtk_style_context_new", zxv_callback(api_style_context_new));
  zxv_export("gtk_style_context_remove_class",
             zxv_callback(api_style_context_remove_class));
  zxv_export("gtk_style_context_remove_provider",
             zxv_callback(api_style_context_remove_provider));
  zxv_export("gtk_style_context_remove_provider_for_screen",
             zxv_callback(api_style_context_remove_provider_for_screen));
  zxv_export("gtk_style_context_remove_region",
             zxv_callback(api_style_context_remove_region));
  zxv_export("gtk_style_context_reset_widgets",
             zxv_callback(api_style_context_reset_widgets));
  zxv_export("gtk_style_context_restore", zxv_callback(api_style_context_restore));
  zxv_export("gtk_style_context_save", zxv_callback(api_style_context_save));
  zxv_export("gtk_style_context_set_background",
             zxv_callback(api_style_context_set_background));
  zxv_export("gtk_style_context_set_direction",
             zxv_callback(api_style_context_set_direction));
  zxv_export("gtk_style_context_set_frame_clock",
             zxv_callback(api_style_context_set_frame_clock));
  zxv_export("gtk_style_context_set_junction_sides",
             zxv_callback(api_style_context_set_junction_sides));
  zxv_export("gtk_style_context_set_parent",
             zxv_callback(api_style_context_set_parent));
  zxv_export("gtk_style_context_set_path", zxv_callback(api_style_context_set_path));
  zxv_export("gtk_style_context_set_scale", zxv_callback(api_style_context_set_scale));
  zxv_export("gtk_style_context_set_screen",
             zxv_callback(api_style_context_set_screen));
  zxv_export("gtk_style_context_set_state", zxv_callback(api_style_context_set_state));
  zxv_export("gtk_style_properties_clear", zxv_callback(api_style_properties_clear));
  zxv_export("gtk_style_properties_get", zxv_callback(api_style_properties_get));
  zxv_export("gtk_style_properties_get_property",
             zxv_callback(api_style_properties_get_property));
  zxv_export("gtk_style_properties_get_valist",
             zxv_callback(api_style_properties_get_valist));
  zxv_export("gtk_style_properties_lookup_color",
             zxv_callback(api_style_properties_lookup_color));
  zxv_export("gtk_style_properties_map_color",
             zxv_callback(api_style_properties_map_color));
  zxv_export("gtk_style_properties_merge", zxv_callback(api_style_properties_merge));
  zxv_export("gtk_style_properties_new", zxv_callback(api_style_properties_new));
  zxv_export("gtk_style_properties_set", zxv_callback(api_style_properties_set));
  zxv_export("gtk_style_properties_set_property",
             zxv_callback(api_style_properties_set_property));
  zxv_export("gtk_style_properties_set_valist",
             zxv_callback(api_style_properties_set_valist));
  zxv_export("gtk_style_properties_unset_property",
             zxv_callback(api_style_properties_unset_property));
  zxv_export("gtk_style_provider_get_style_property",
             zxv_callback(api_style_provider_get_style_property));
  zxv_export("gtk_switch_get_active", zxv_callback(api_switch_get_active));
  zxv_export("gtk_switch_get_state", zxv_callback(api_switch_get_state));
  zxv_export("gtk_switch_new", zxv_callback(api_switch_new));
  zxv_export("gtk_switch_set_active", zxv_callback(api_switch_set_active));
  zxv_export("gtk_switch_set_state", zxv_callback(api_switch_set_state));
  zxv_export("gtk_symbolic_color_new_alpha",
             zxv_callback(api_symbolic_color_new_alpha));
  zxv_export("gtk_symbolic_color_new_literal",
             zxv_callback(api_symbolic_color_new_literal));
  zxv_export("gtk_symbolic_color_new_mix", zxv_callback(api_symbolic_color_new_mix));
  zxv_export("gtk_symbolic_color_new_name", zxv_callback(api_symbolic_color_new_name));
  zxv_export("gtk_symbolic_color_new_shade",
             zxv_callback(api_symbolic_color_new_shade));
  zxv_export("gtk_symbolic_color_ref", zxv_callback(api_symbolic_color_ref));
  zxv_export("gtk_symbolic_color_resolve", zxv_callback(api_symbolic_color_resolve));
  zxv_export("gtk_symbolic_color_to_string",
             zxv_callback(api_symbolic_color_to_string));
  zxv_export("gtk_symbolic_color_unref", zxv_callback(api_symbolic_color_unref));
  zxv_export("gtk_table_attach", zxv_callback(api_table_attach));
  zxv_export("gtk_table_attach_defaults", zxv_callback(api_table_attach_defaults));
  zxv_export("gtk_table_get_col_spacing", zxv_callback(api_table_get_col_spacing));
  zxv_export("gtk_table_get_default_col_spacing",
             zxv_callback(api_table_get_default_col_spacing));
  zxv_export("gtk_table_get_default_row_spacing",
             zxv_callback(api_table_get_default_row_spacing));
  zxv_export("gtk_table_get_homogeneous", zxv_callback(api_table_get_homogeneous));
  zxv_export("gtk_table_get_row_spacing", zxv_callback(api_table_get_row_spacing));
  zxv_export("gtk_table_get_size", zxv_callback(api_table_get_size));
  zxv_export("gtk_table_new", zxv_callback(api_table_new));
  zxv_export("gtk_table_resize", zxv_callback(api_table_resize));
  zxv_export("gtk_table_set_col_spacing", zxv_callback(api_table_set_col_spacing));
  zxv_export("gtk_table_set_col_spacings", zxv_callback(api_table_set_col_spacings));
  zxv_export("gtk_table_set_homogeneous", zxv_callback(api_table_set_homogeneous));
  zxv_export("gtk_table_set_row_spacing", zxv_callback(api_table_set_row_spacing));
  zxv_export("gtk_table_set_row_spacings", zxv_callback(api_table_set_row_spacings));
  zxv_export("gtk_target_entry_copy", zxv_callback(api_target_entry_copy));
  zxv_export("gtk_target_entry_free", zxv_callback(api_target_entry_free));
  zxv_export("gtk_target_entry_new", zxv_callback(api_target_entry_new));
  zxv_export("gtk_target_list_add", zxv_callback(api_target_list_add));
  zxv_export("gtk_target_list_add_image_targets",
             zxv_callback(api_target_list_add_image_targets));
  zxv_export("gtk_target_list_add_rich_text_targets",
             zxv_callback(api_target_list_add_rich_text_targets));
  zxv_export("gtk_target_list_add_table", zxv_callback(api_target_list_add_table));
  zxv_export("gtk_target_list_add_text_targets",
             zxv_callback(api_target_list_add_text_targets));
  zxv_export("gtk_target_list_add_uri_targets",
             zxv_callback(api_target_list_add_uri_targets));
  zxv_export("gtk_target_list_find", zxv_callback(api_target_list_find));
  zxv_export("gtk_target_list_new", zxv_callback(api_target_list_new));
  zxv_export("gtk_target_list_ref", zxv_callback(api_target_list_ref));
  zxv_export("gtk_target_list_remove", zxv_callback(api_target_list_remove));
  zxv_export("gtk_target_list_unref", zxv_callback(api_target_list_unref));
  zxv_export("gtk_target_table_free", zxv_callback(api_target_table_free));
  zxv_export("gtk_target_table_new_from_list",
             zxv_callback(api_target_table_new_from_list));
  zxv_export("gtk_targets_include_image", zxv_callback(api_targets_include_image));
  zxv_export("gtk_targets_include_rich_text",
             zxv_callback(api_targets_include_rich_text));
  zxv_export("gtk_targets_include_text", zxv_callback(api_targets_include_text));
  zxv_export("gtk_targets_include_uri", zxv_callback(api_targets_include_uri));
  zxv_export("gtk_text_attributes_copy", zxv_callback(api_text_attributes_copy));
  zxv_export("gtk_text_attributes_copy_values",
             zxv_callback(api_text_attributes_copy_values));
  zxv_export("gtk_text_attributes_new", zxv_callback(api_text_attributes_new));
  zxv_export("gtk_text_attributes_ref", zxv_callback(api_text_attributes_ref));
  zxv_export("gtk_text_attributes_unref", zxv_callback(api_text_attributes_unref));
  zxv_export("gtk_text_buffer_add_mark", zxv_callback(api_text_buffer_add_mark));
  zxv_export("gtk_text_buffer_add_selection_clipboard",
             zxv_callback(api_text_buffer_add_selection_clipboard));
  zxv_export("gtk_text_buffer_apply_tag", zxv_callback(api_text_buffer_apply_tag));
  zxv_export("gtk_text_buffer_apply_tag_by_name",
             zxv_callback(api_text_buffer_apply_tag_by_name));
  zxv_export("gtk_text_buffer_backspace", zxv_callback(api_text_buffer_backspace));
  zxv_export("gtk_text_buffer_begin_user_action",
             zxv_callback(api_text_buffer_begin_user_action));
  zxv_export("gtk_text_buffer_copy_clipboard",
             zxv_callback(api_text_buffer_copy_clipboard));
  zxv_export("gtk_text_buffer_create_child_anchor",
             zxv_callback(api_text_buffer_create_child_anchor));
  zxv_export("gtk_text_buffer_create_mark", zxv_callback(api_text_buffer_create_mark));
  zxv_export("gtk_text_buffer_create_tag", zxv_callback(api_text_buffer_create_tag));
  zxv_export("gtk_text_buffer_cut_clipboard",
             zxv_callback(api_text_buffer_cut_clipboard));
  zxv_export("gtk_text_buffer_delete", zxv_callback(api_text_buffer_delete));
  zxv_export("gtk_text_buffer_delete_interactive",
             zxv_callback(api_text_buffer_delete_interactive));
  zxv_export("gtk_text_buffer_delete_mark", zxv_callback(api_text_buffer_delete_mark));
  zxv_export("gtk_text_buffer_delete_mark_by_name",
             zxv_callback(api_text_buffer_delete_mark_by_name));
  zxv_export("gtk_text_buffer_delete_selection",
             zxv_callback(api_text_buffer_delete_selection));
  zxv_export("gtk_text_buffer_deserialize", zxv_callback(api_text_buffer_deserialize));
  zxv_export("gtk_text_buffer_deserialize_get_can_create_tags",
             zxv_callback(api_text_buffer_deserialize_get_can_create_tags));
  zxv_export("gtk_text_buffer_deserialize_set_can_create_tags",
             zxv_callback(api_text_buffer_deserialize_set_can_create_tags));
  zxv_export("gtk_text_buffer_end_user_action",
             zxv_callback(api_text_buffer_end_user_action));
  zxv_export("gtk_text_buffer_get_bounds", zxv_callback(api_text_buffer_get_bounds));
  zxv_export("gtk_text_buffer_get_char_count",
             zxv_callback(api_text_buffer_get_char_count));
  zxv_export("gtk_text_buffer_get_copy_target_list",
             zxv_callback(api_text_buffer_get_copy_target_list));
  zxv_export("gtk_text_buffer_get_deserialize_formats",
             zxv_callback(api_text_buffer_get_deserialize_formats));
  zxv_export("gtk_text_buffer_get_end_iter",
             zxv_callback(api_text_buffer_get_end_iter));
  zxv_export("gtk_text_buffer_get_has_selection",
             zxv_callback(api_text_buffer_get_has_selection));
  zxv_export("gtk_text_buffer_get_insert", zxv_callback(api_text_buffer_get_insert));
  zxv_export("gtk_text_buffer_get_iter_at_child_anchor",
             zxv_callback(api_text_buffer_get_iter_at_child_anchor));
  zxv_export("gtk_text_buffer_get_iter_at_line",
             zxv_callback(api_text_buffer_get_iter_at_line));
  zxv_export("gtk_text_buffer_get_iter_at_line_index",
             zxv_callback(api_text_buffer_get_iter_at_line_index));
  zxv_export("gtk_text_buffer_get_iter_at_line_offset",
             zxv_callback(api_text_buffer_get_iter_at_line_offset));
  zxv_export("gtk_text_buffer_get_iter_at_mark",
             zxv_callback(api_text_buffer_get_iter_at_mark));
  zxv_export("gtk_text_buffer_get_iter_at_offset",
             zxv_callback(api_text_buffer_get_iter_at_offset));
  zxv_export("gtk_text_buffer_get_line_count",
             zxv_callback(api_text_buffer_get_line_count));
  zxv_export("gtk_text_buffer_get_mark", zxv_callback(api_text_buffer_get_mark));
  zxv_export("gtk_text_buffer_get_modified",
             zxv_callback(api_text_buffer_get_modified));
  zxv_export("gtk_text_buffer_get_paste_target_list",
             zxv_callback(api_text_buffer_get_paste_target_list));
  zxv_export("gtk_text_buffer_get_selection_bound",
             zxv_callback(api_text_buffer_get_selection_bound));
  zxv_export("gtk_text_buffer_get_selection_bounds",
             zxv_callback(api_text_buffer_get_selection_bounds));
  zxv_export("gtk_text_buffer_get_serialize_formats",
             zxv_callback(api_text_buffer_get_serialize_formats));
  zxv_export("gtk_text_buffer_get_slice", zxv_callback(api_text_buffer_get_slice));
  zxv_export("gtk_text_buffer_get_start_iter",
             zxv_callback(api_text_buffer_get_start_iter));
  zxv_export("gtk_text_buffer_get_tag_table",
             zxv_callback(api_text_buffer_get_tag_table));
  zxv_export("gtk_text_buffer_get_text", zxv_callback(api_text_buffer_get_text));
  zxv_export("gtk_text_buffer_insert", zxv_callback(api_text_buffer_insert));
  zxv_export("gtk_text_buffer_insert_at_cursor",
             zxv_callback(api_text_buffer_insert_at_cursor));
  zxv_export("gtk_text_buffer_insert_child_anchor",
             zxv_callback(api_text_buffer_insert_child_anchor));
  zxv_export("gtk_text_buffer_insert_interactive",
             zxv_callback(api_text_buffer_insert_interactive));
  zxv_export("gtk_text_buffer_insert_interactive_at_cursor",
             zxv_callback(api_text_buffer_insert_interactive_at_cursor));
  zxv_export("gtk_text_buffer_insert_markup",
             zxv_callback(api_text_buffer_insert_markup));
  zxv_export("gtk_text_buffer_insert_pixbuf",
             zxv_callback(api_text_buffer_insert_pixbuf));
  zxv_export("gtk_text_buffer_insert_range",
             zxv_callback(api_text_buffer_insert_range));
  zxv_export("gtk_text_buffer_insert_range_interactive",
             zxv_callback(api_text_buffer_insert_range_interactive));
  zxv_export("gtk_text_buffer_insert_with_tags",
             zxv_callback(api_text_buffer_insert_with_tags));
  zxv_export("gtk_text_buffer_insert_with_tags_by_name",
             zxv_callback(api_text_buffer_insert_with_tags_by_name));
  zxv_export("gtk_text_buffer_move_mark", zxv_callback(api_text_buffer_move_mark));
  zxv_export("gtk_text_buffer_move_mark_by_name",
             zxv_callback(api_text_buffer_move_mark_by_name));
  zxv_export("gtk_text_buffer_new", zxv_callback(api_text_buffer_new));
  zxv_export("gtk_text_buffer_paste_clipboard",
             zxv_callback(api_text_buffer_paste_clipboard));
  zxv_export("gtk_text_buffer_place_cursor",
             zxv_callback(api_text_buffer_place_cursor));
  zxv_export("gtk_text_buffer_register_deserialize_format",
             zxv_callback(api_text_buffer_register_deserialize_format));
  zxv_export("gtk_text_buffer_register_deserialize_tagset",
             zxv_callback(api_text_buffer_register_deserialize_tagset));
  zxv_export("gtk_text_buffer_register_serialize_format",
             zxv_callback(api_text_buffer_register_serialize_format));
  zxv_export("gtk_text_buffer_register_serialize_tagset",
             zxv_callback(api_text_buffer_register_serialize_tagset));
  zxv_export("gtk_text_buffer_remove_all_tags",
             zxv_callback(api_text_buffer_remove_all_tags));
  zxv_export("gtk_text_buffer_remove_selection_clipboard",
             zxv_callback(api_text_buffer_remove_selection_clipboard));
  zxv_export("gtk_text_buffer_remove_tag", zxv_callback(api_text_buffer_remove_tag));
  zxv_export("gtk_text_buffer_remove_tag_by_name",
             zxv_callback(api_text_buffer_remove_tag_by_name));
  zxv_export("gtk_text_buffer_select_range",
             zxv_callback(api_text_buffer_select_range));
  zxv_export("gtk_text_buffer_serialize", zxv_callback(api_text_buffer_serialize));
  zxv_export("gtk_text_buffer_set_modified",
             zxv_callback(api_text_buffer_set_modified));
  zxv_export("gtk_text_buffer_set_text", zxv_callback(api_text_buffer_set_text));
  zxv_export("gtk_text_buffer_unregister_deserialize_format",
             zxv_callback(api_text_buffer_unregister_deserialize_format));
  zxv_export("gtk_text_buffer_unregister_serialize_format",
             zxv_callback(api_text_buffer_unregister_serialize_format));
  zxv_export("gtk_text_child_anchor_get_deleted",
             zxv_callback(api_text_child_anchor_get_deleted));
  zxv_export("gtk_text_child_anchor_get_widgets",
             zxv_callback(api_text_child_anchor_get_widgets));
  zxv_export("gtk_text_child_anchor_new", zxv_callback(api_text_child_anchor_new));
  zxv_export("gtk_text_iter_assign", zxv_callback(api_text_iter_assign));
  zxv_export("gtk_text_iter_backward_char", zxv_callback(api_text_iter_backward_char));
  zxv_export("gtk_text_iter_backward_chars",
             zxv_callback(api_text_iter_backward_chars));
  zxv_export("gtk_text_iter_backward_cursor_position",
             zxv_callback(api_text_iter_backward_cursor_position));
  zxv_export("gtk_text_iter_backward_cursor_positions",
             zxv_callback(api_text_iter_backward_cursor_positions));
  zxv_export("gtk_text_iter_backward_find_char",
             zxv_callback(api_text_iter_backward_find_char));
  zxv_export("gtk_text_iter_backward_line", zxv_callback(api_text_iter_backward_line));
  zxv_export("gtk_text_iter_backward_lines",
             zxv_callback(api_text_iter_backward_lines));
  zxv_export("gtk_text_iter_backward_search",
             zxv_callback(api_text_iter_backward_search));
  zxv_export("gtk_text_iter_backward_sentence_start",
             zxv_callback(api_text_iter_backward_sentence_start));
  zxv_export("gtk_text_iter_backward_sentence_starts",
             zxv_callback(api_text_iter_backward_sentence_starts));
  zxv_export("gtk_text_iter_backward_to_tag_toggle",
             zxv_callback(api_text_iter_backward_to_tag_toggle));
  zxv_export("gtk_text_iter_backward_visible_cursor_position",
             zxv_callback(api_text_iter_backward_visible_cursor_position));
  zxv_export("gtk_text_iter_backward_visible_cursor_positions",
             zxv_callback(api_text_iter_backward_visible_cursor_positions));
  zxv_export("gtk_text_iter_backward_visible_line",
             zxv_callback(api_text_iter_backward_visible_line));
  zxv_export("gtk_text_iter_backward_visible_lines",
             zxv_callback(api_text_iter_backward_visible_lines));
  zxv_export("gtk_text_iter_backward_visible_word_start",
             zxv_callback(api_text_iter_backward_visible_word_start));
  zxv_export("gtk_text_iter_backward_visible_word_starts",
             zxv_callback(api_text_iter_backward_visible_word_starts));
  zxv_export("gtk_text_iter_backward_word_start",
             zxv_callback(api_text_iter_backward_word_start));
  zxv_export("gtk_text_iter_backward_word_starts",
             zxv_callback(api_text_iter_backward_word_starts));
  zxv_export("gtk_text_iter_begins_tag", zxv_callback(api_text_iter_begins_tag));
  zxv_export("gtk_text_iter_can_insert", zxv_callback(api_text_iter_can_insert));
  zxv_export("gtk_text_iter_compare", zxv_callback(api_text_iter_compare));
  zxv_export("gtk_text_iter_copy", zxv_callback(api_text_iter_copy));
  zxv_export("gtk_text_iter_editable", zxv_callback(api_text_iter_editable));
  zxv_export("gtk_text_iter_ends_line", zxv_callback(api_text_iter_ends_line));
  zxv_export("gtk_text_iter_ends_sentence", zxv_callback(api_text_iter_ends_sentence));
  zxv_export("gtk_text_iter_ends_tag", zxv_callback(api_text_iter_ends_tag));
  zxv_export("gtk_text_iter_ends_word", zxv_callback(api_text_iter_ends_word));
  zxv_export("gtk_text_iter_equal", zxv_callback(api_text_iter_equal));
  zxv_export("gtk_text_iter_forward_char", zxv_callback(api_text_iter_forward_char));
  zxv_export("gtk_text_iter_forward_chars", zxv_callback(api_text_iter_forward_chars));
  zxv_export("gtk_text_iter_forward_cursor_position",
             zxv_callback(api_text_iter_forward_cursor_position));
  zxv_export("gtk_text_iter_forward_cursor_positions",
             zxv_callback(api_text_iter_forward_cursor_positions));
  zxv_export("gtk_text_iter_forward_find_char",
             zxv_callback(api_text_iter_forward_find_char));
  zxv_export("gtk_text_iter_forward_line", zxv_callback(api_text_iter_forward_line));
  zxv_export("gtk_text_iter_forward_lines", zxv_callback(api_text_iter_forward_lines));
  zxv_export("gtk_text_iter_forward_search",
             zxv_callback(api_text_iter_forward_search));
  zxv_export("gtk_text_iter_forward_sentence_end",
             zxv_callback(api_text_iter_forward_sentence_end));
  zxv_export("gtk_text_iter_forward_sentence_ends",
             zxv_callback(api_text_iter_forward_sentence_ends));
  zxv_export("gtk_text_iter_forward_to_end",
             zxv_callback(api_text_iter_forward_to_end));
  zxv_export("gtk_text_iter_forward_to_line_end",
             zxv_callback(api_text_iter_forward_to_line_end));
  zxv_export("gtk_text_iter_forward_to_tag_toggle",
             zxv_callback(api_text_iter_forward_to_tag_toggle));
  zxv_export("gtk_text_iter_forward_visible_cursor_position",
             zxv_callback(api_text_iter_forward_visible_cursor_position));
  zxv_export("gtk_text_iter_forward_visible_cursor_positions",
             zxv_callback(api_text_iter_forward_visible_cursor_positions));
  zxv_export("gtk_text_iter_forward_visible_line",
             zxv_callback(api_text_iter_forward_visible_line));
  zxv_export("gtk_text_iter_forward_visible_lines",
             zxv_callback(api_text_iter_forward_visible_lines));
  zxv_export("gtk_text_iter_forward_visible_word_end",
             zxv_callback(api_text_iter_forward_visible_word_end));
  zxv_export("gtk_text_iter_forward_visible_word_ends",
             zxv_callback(api_text_iter_forward_visible_word_ends));
  zxv_export("gtk_text_iter_forward_word_end",
             zxv_callback(api_text_iter_forward_word_end));
  zxv_export("gtk_text_iter_forward_word_ends",
             zxv_callback(api_text_iter_forward_word_ends));
  zxv_export("gtk_text_iter_free", zxv_callback(api_text_iter_free));
  zxv_export("gtk_text_iter_get_attributes",
             zxv_callback(api_text_iter_get_attributes));
  zxv_export("gtk_text_iter_get_buffer", zxv_callback(api_text_iter_get_buffer));
  zxv_export("gtk_text_iter_get_bytes_in_line",
             zxv_callback(api_text_iter_get_bytes_in_line));
  zxv_export("gtk_text_iter_get_char", zxv_callback(api_text_iter_get_char));
  zxv_export("gtk_text_iter_get_chars_in_line",
             zxv_callback(api_text_iter_get_chars_in_line));
  zxv_export("gtk_text_iter_get_child_anchor",
             zxv_callback(api_text_iter_get_child_anchor));
  zxv_export("gtk_text_iter_get_language", zxv_callback(api_text_iter_get_language));
  zxv_export("gtk_text_iter_get_line", zxv_callback(api_text_iter_get_line));
  zxv_export("gtk_text_iter_get_line_index",
             zxv_callback(api_text_iter_get_line_index));
  zxv_export("gtk_text_iter_get_line_offset",
             zxv_callback(api_text_iter_get_line_offset));
  zxv_export("gtk_text_iter_get_marks", zxv_callback(api_text_iter_get_marks));
  zxv_export("gtk_text_iter_get_offset", zxv_callback(api_text_iter_get_offset));
  zxv_export("gtk_text_iter_get_pixbuf", zxv_callback(api_text_iter_get_pixbuf));
  zxv_export("gtk_text_iter_get_slice", zxv_callback(api_text_iter_get_slice));
  zxv_export("gtk_text_iter_get_tags", zxv_callback(api_text_iter_get_tags));
  zxv_export("gtk_text_iter_get_text", zxv_callback(api_text_iter_get_text));
  zxv_export("gtk_text_iter_get_toggled_tags",
             zxv_callback(api_text_iter_get_toggled_tags));
  zxv_export("gtk_text_iter_get_visible_line_index",
             zxv_callback(api_text_iter_get_visible_line_index));
  zxv_export("gtk_text_iter_get_visible_line_offset",
             zxv_callback(api_text_iter_get_visible_line_offset));
  zxv_export("gtk_text_iter_get_visible_slice",
             zxv_callback(api_text_iter_get_visible_slice));
  zxv_export("gtk_text_iter_get_visible_text",
             zxv_callback(api_text_iter_get_visible_text));
  zxv_export("gtk_text_iter_has_tag", zxv_callback(api_text_iter_has_tag));
  zxv_export("gtk_text_iter_in_range", zxv_callback(api_text_iter_in_range));
  zxv_export("gtk_text_iter_inside_sentence",
             zxv_callback(api_text_iter_inside_sentence));
  zxv_export("gtk_text_iter_inside_word", zxv_callback(api_text_iter_inside_word));
  zxv_export("gtk_text_iter_is_cursor_position",
             zxv_callback(api_text_iter_is_cursor_position));
  zxv_export("gtk_text_iter_is_end", zxv_callback(api_text_iter_is_end));
  zxv_export("gtk_text_iter_is_start", zxv_callback(api_text_iter_is_start));
  zxv_export("gtk_text_iter_order", zxv_callback(api_text_iter_order));
  zxv_export("gtk_text_iter_set_line", zxv_callback(api_text_iter_set_line));
  zxv_export("gtk_text_iter_set_line_index",
             zxv_callback(api_text_iter_set_line_index));
  zxv_export("gtk_text_iter_set_line_offset",
             zxv_callback(api_text_iter_set_line_offset));
  zxv_export("gtk_text_iter_set_offset", zxv_callback(api_text_iter_set_offset));
  zxv_export("gtk_text_iter_set_visible_line_index",
             zxv_callback(api_text_iter_set_visible_line_index));
  zxv_export("gtk_text_iter_set_visible_line_offset",
             zxv_callback(api_text_iter_set_visible_line_offset));
  zxv_export("gtk_text_iter_starts_line", zxv_callback(api_text_iter_starts_line));
  zxv_export("gtk_text_iter_starts_sentence",
             zxv_callback(api_text_iter_starts_sentence));
  zxv_export("gtk_text_iter_starts_tag", zxv_callback(api_text_iter_starts_tag));
  zxv_export("gtk_text_iter_starts_word", zxv_callback(api_text_iter_starts_word));
  zxv_export("gtk_text_iter_toggles_tag", zxv_callback(api_text_iter_toggles_tag));
  zxv_export("gtk_text_mark_get_buffer", zxv_callback(api_text_mark_get_buffer));
  zxv_export("gtk_text_mark_get_deleted", zxv_callback(api_text_mark_get_deleted));
  zxv_export("gtk_text_mark_get_left_gravity",
             zxv_callback(api_text_mark_get_left_gravity));
  zxv_export("gtk_text_mark_get_name", zxv_callback(api_text_mark_get_name));
  zxv_export("gtk_text_mark_get_visible", zxv_callback(api_text_mark_get_visible));
  zxv_export("gtk_text_mark_new", zxv_callback(api_text_mark_new));
  zxv_export("gtk_text_mark_set_visible", zxv_callback(api_text_mark_set_visible));
  zxv_export("gtk_text_tag_changed", zxv_callback(api_text_tag_changed));
  zxv_export("gtk_text_tag_event", zxv_callback(api_text_tag_event));
  zxv_export("gtk_text_tag_get_priority", zxv_callback(api_text_tag_get_priority));
  zxv_export("gtk_text_tag_new", zxv_callback(api_text_tag_new));
  zxv_export("gtk_text_tag_set_priority", zxv_callback(api_text_tag_set_priority));
  zxv_export("gtk_text_tag_table_add", zxv_callback(api_text_tag_table_add));
  zxv_export("gtk_text_tag_table_foreach", zxv_callback(api_text_tag_table_foreach));
  zxv_export("gtk_text_tag_table_get_size", zxv_callback(api_text_tag_table_get_size));
  zxv_export("gtk_text_tag_table_lookup", zxv_callback(api_text_tag_table_lookup));
  zxv_export("gtk_text_tag_table_new", zxv_callback(api_text_tag_table_new));
  zxv_export("gtk_text_tag_table_remove", zxv_callback(api_text_tag_table_remove));
  zxv_export("gtk_text_view_add_child_at_anchor",
             zxv_callback(api_text_view_add_child_at_anchor));
  zxv_export("gtk_text_view_add_child_in_window",
             zxv_callback(api_text_view_add_child_in_window));
  zxv_export("gtk_text_view_backward_display_line",
             zxv_callback(api_text_view_backward_display_line));
  zxv_export("gtk_text_view_backward_display_line_start",
             zxv_callback(api_text_view_backward_display_line_start));
  zxv_export("gtk_text_view_buffer_to_window_coords",
             zxv_callback(api_text_view_buffer_to_window_coords));
  zxv_export("gtk_text_view_forward_display_line",
             zxv_callback(api_text_view_forward_display_line));
  zxv_export("gtk_text_view_forward_display_line_end",
             zxv_callback(api_text_view_forward_display_line_end));
  zxv_export("gtk_text_view_get_accepts_tab",
             zxv_callback(api_text_view_get_accepts_tab));
  zxv_export("gtk_text_view_get_border_window_size",
             zxv_callback(api_text_view_get_border_window_size));
  zxv_export("gtk_text_view_get_bottom_margin",
             zxv_callback(api_text_view_get_bottom_margin));
  zxv_export("gtk_text_view_get_buffer", zxv_callback(api_text_view_get_buffer));
  zxv_export("gtk_text_view_get_cursor_locations",
             zxv_callback(api_text_view_get_cursor_locations));
  zxv_export("gtk_text_view_get_cursor_visible",
             zxv_callback(api_text_view_get_cursor_visible));
  zxv_export("gtk_text_view_get_default_attributes",
             zxv_callback(api_text_view_get_default_attributes));
  zxv_export("gtk_text_view_get_editable", zxv_callback(api_text_view_get_editable));
  zxv_export("gtk_text_view_get_hadjustment",
             zxv_callback(api_text_view_get_hadjustment));
  zxv_export("gtk_text_view_get_indent", zxv_callback(api_text_view_get_indent));
  zxv_export("gtk_text_view_get_input_hints",
             zxv_callback(api_text_view_get_input_hints));
  zxv_export("gtk_text_view_get_input_purpose",
             zxv_callback(api_text_view_get_input_purpose));
  zxv_export("gtk_text_view_get_iter_at_location",
             zxv_callback(api_text_view_get_iter_at_location));
  zxv_export("gtk_text_view_get_iter_at_position",
             zxv_callback(api_text_view_get_iter_at_position));
  zxv_export("gtk_text_view_get_iter_location",
             zxv_callback(api_text_view_get_iter_location));
  zxv_export("gtk_text_view_get_justification",
             zxv_callback(api_text_view_get_justification));
  zxv_export("gtk_text_view_get_left_margin",
             zxv_callback(api_text_view_get_left_margin));
  zxv_export("gtk_text_view_get_line_at_y", zxv_callback(api_text_view_get_line_at_y));
  zxv_export("gtk_text_view_get_line_yrange",
             zxv_callback(api_text_view_get_line_yrange));
  zxv_export("gtk_text_view_get_monospace", zxv_callback(api_text_view_get_monospace));
  zxv_export("gtk_text_view_get_overwrite", zxv_callback(api_text_view_get_overwrite));
  zxv_export("gtk_text_view_get_pixels_above_lines",
             zxv_callback(api_text_view_get_pixels_above_lines));
  zxv_export("gtk_text_view_get_pixels_below_lines",
             zxv_callback(api_text_view_get_pixels_below_lines));
  zxv_export("gtk_text_view_get_pixels_inside_wrap",
             zxv_callback(api_text_view_get_pixels_inside_wrap));
  zxv_export("gtk_text_view_get_right_margin",
             zxv_callback(api_text_view_get_right_margin));
  zxv_export("gtk_text_view_get_tabs", zxv_callback(api_text_view_get_tabs));
  zxv_export("gtk_text_view_get_top_margin",
             zxv_callback(api_text_view_get_top_margin));
  zxv_export("gtk_text_view_get_vadjustment",
             zxv_callback(api_text_view_get_vadjustment));
  zxv_export("gtk_text_view_get_visible_rect",
             zxv_callback(api_text_view_get_visible_rect));
  zxv_export("gtk_text_view_get_window", zxv_callback(api_text_view_get_window));
  zxv_export("gtk_text_view_get_window_type",
             zxv_callback(api_text_view_get_window_type));
  zxv_export("gtk_text_view_get_wrap_mode", zxv_callback(api_text_view_get_wrap_mode));
  zxv_export("gtk_text_view_im_context_filter_keypress",
             zxv_callback(api_text_view_im_context_filter_keypress));
  zxv_export("gtk_text_view_move_child", zxv_callback(api_text_view_move_child));
  zxv_export("gtk_text_view_move_mark_onscreen",
             zxv_callback(api_text_view_move_mark_onscreen));
  zxv_export("gtk_text_view_move_visually", zxv_callback(api_text_view_move_visually));
  zxv_export("gtk_text_view_new", zxv_callback(api_text_view_new));
  zxv_export("gtk_text_view_new_with_buffer",
             zxv_callback(api_text_view_new_with_buffer));
  zxv_export("gtk_text_view_place_cursor_onscreen",
             zxv_callback(api_text_view_place_cursor_onscreen));
  zxv_export("gtk_text_view_reset_im_context",
             zxv_callback(api_text_view_reset_im_context));
  zxv_export("gtk_text_view_scroll_mark_onscreen",
             zxv_callback(api_text_view_scroll_mark_onscreen));
  zxv_export("gtk_text_view_scroll_to_iter",
             zxv_callback(api_text_view_scroll_to_iter));
  zxv_export("gtk_text_view_scroll_to_mark",
             zxv_callback(api_text_view_scroll_to_mark));
  zxv_export("gtk_text_view_set_accepts_tab",
             zxv_callback(api_text_view_set_accepts_tab));
  zxv_export("gtk_text_view_set_border_window_size",
             zxv_callback(api_text_view_set_border_window_size));
  zxv_export("gtk_text_view_set_bottom_margin",
             zxv_callback(api_text_view_set_bottom_margin));
  zxv_export("gtk_text_view_set_buffer", zxv_callback(api_text_view_set_buffer));
  zxv_export("gtk_text_view_set_cursor_visible",
             zxv_callback(api_text_view_set_cursor_visible));
  zxv_export("gtk_text_view_set_editable", zxv_callback(api_text_view_set_editable));
  zxv_export("gtk_text_view_set_indent", zxv_callback(api_text_view_set_indent));
  zxv_export("gtk_text_view_set_input_hints",
             zxv_callback(api_text_view_set_input_hints));
  zxv_export("gtk_text_view_set_input_purpose",
             zxv_callback(api_text_view_set_input_purpose));
  zxv_export("gtk_text_view_set_justification",
             zxv_callback(api_text_view_set_justification));
  zxv_export("gtk_text_view_set_left_margin",
             zxv_callback(api_text_view_set_left_margin));
  zxv_export("gtk_text_view_set_monospace", zxv_callback(api_text_view_set_monospace));
  zxv_export("gtk_text_view_set_overwrite", zxv_callback(api_text_view_set_overwrite));
  zxv_export("gtk_text_view_set_pixels_above_lines",
             zxv_callback(api_text_view_set_pixels_above_lines));
  zxv_export("gtk_text_view_set_pixels_below_lines",
             zxv_callback(api_text_view_set_pixels_below_lines));
  zxv_export("gtk_text_view_set_pixels_inside_wrap",
             zxv_callback(api_text_view_set_pixels_inside_wrap));
  zxv_export("gtk_text_view_set_right_margin",
             zxv_callback(api_text_view_set_right_margin));
  zxv_export("gtk_text_view_set_tabs", zxv_callback(api_text_view_set_tabs));
  zxv_export("gtk_text_view_set_top_margin",
             zxv_callback(api_text_view_set_top_margin));
  zxv_export("gtk_text_view_set_wrap_mode", zxv_callback(api_text_view_set_wrap_mode));
  zxv_export("gtk_text_view_starts_display_line",
             zxv_callback(api_text_view_starts_display_line));
  zxv_export("gtk_text_view_window_to_buffer_coords",
             zxv_callback(api_text_view_window_to_buffer_coords));
  zxv_export("gtk_toggle_action_get_active",
             zxv_callback(api_toggle_action_get_active));
  zxv_export("gtk_toggle_action_get_draw_as_radio",
             zxv_callback(api_toggle_action_get_draw_as_radio));
  zxv_export("gtk_toggle_action_new", zxv_callback(api_toggle_action_new));
  zxv_export("gtk_toggle_action_set_active",
             zxv_callback(api_toggle_action_set_active));
  zxv_export("gtk_toggle_action_set_draw_as_radio",
             zxv_callback(api_toggle_action_set_draw_as_radio));
  zxv_export("gtk_toggle_action_toggled", zxv_callback(api_toggle_action_toggled));
  zxv_export("gtk_toggle_button_get_inconsistent",
             zxv_callback(api_toggle_button_get_inconsistent));
  zxv_export("gtk_toggle_button_get_mode", zxv_callback(api_toggle_button_get_mode));
  zxv_export("gtk_toggle_button_new_with_mnemonic",
             zxv_callback(api_toggle_button_new_with_mnemonic));
  zxv_export("gtk_toggle_button_set_inconsistent",
             zxv_callback(api_toggle_button_set_inconsistent));
  zxv_export("gtk_toggle_button_set_mode", zxv_callback(api_toggle_button_set_mode));
  zxv_export("gtk_toggle_tool_button_get_active",
             zxv_callback(api_toggle_tool_button_get_active));
  zxv_export("gtk_toggle_tool_button_new", zxv_callback(api_toggle_tool_button_new));
  zxv_export("gtk_toggle_tool_button_new_from_stock",
             zxv_callback(api_toggle_tool_button_new_from_stock));
  zxv_export("gtk_toggle_tool_button_set_active",
             zxv_callback(api_toggle_tool_button_set_active));
  zxv_export("gtk_tool_button_get_icon_name",
             zxv_callback(api_tool_button_get_icon_name));
  zxv_export("gtk_tool_button_get_icon_widget",
             zxv_callback(api_tool_button_get_icon_widget));
  zxv_export("gtk_tool_button_get_label", zxv_callback(api_tool_button_get_label));
  zxv_export("gtk_tool_button_get_label_widget",
             zxv_callback(api_tool_button_get_label_widget));
  zxv_export("gtk_tool_button_get_stock_id",
             zxv_callback(api_tool_button_get_stock_id));
  zxv_export("gtk_tool_button_get_use_underline",
             zxv_callback(api_tool_button_get_use_underline));
  zxv_export("gtk_tool_button_new", zxv_callback(api_tool_button_new));
  zxv_export("gtk_tool_button_new_from_stock",
             zxv_callback(api_tool_button_new_from_stock));
  zxv_export("gtk_tool_button_set_icon_name",
             zxv_callback(api_tool_button_set_icon_name));
  zxv_export("gtk_tool_button_set_icon_widget",
             zxv_callback(api_tool_button_set_icon_widget));
  zxv_export("gtk_tool_button_set_label", zxv_callback(api_tool_button_set_label));
  zxv_export("gtk_tool_button_set_label_widget",
             zxv_callback(api_tool_button_set_label_widget));
  zxv_export("gtk_tool_button_set_stock_id",
             zxv_callback(api_tool_button_set_stock_id));
  zxv_export("gtk_tool_button_set_use_underline",
             zxv_callback(api_tool_button_set_use_underline));
  zxv_export("gtk_tool_item_get_ellipsize_mode",
             zxv_callback(api_tool_item_get_ellipsize_mode));
  zxv_export("gtk_tool_item_get_expand", zxv_callback(api_tool_item_get_expand));
  zxv_export("gtk_tool_item_get_homogeneous",
             zxv_callback(api_tool_item_get_homogeneous));
  zxv_export("gtk_tool_item_get_icon_size", zxv_callback(api_tool_item_get_icon_size));
  zxv_export("gtk_tool_item_get_is_important",
             zxv_callback(api_tool_item_get_is_important));
  zxv_export("gtk_tool_item_get_orientation",
             zxv_callback(api_tool_item_get_orientation));
  zxv_export("gtk_tool_item_get_proxy_menu_item",
             zxv_callback(api_tool_item_get_proxy_menu_item));
  zxv_export("gtk_tool_item_get_relief_style",
             zxv_callback(api_tool_item_get_relief_style));
  zxv_export("gtk_tool_item_get_text_alignment",
             zxv_callback(api_tool_item_get_text_alignment));
  zxv_export("gtk_tool_item_get_text_orientation",
             zxv_callback(api_tool_item_get_text_orientation));
  zxv_export("gtk_tool_item_get_text_size_group",
             zxv_callback(api_tool_item_get_text_size_group));
  zxv_export("gtk_tool_item_get_toolbar_style",
             zxv_callback(api_tool_item_get_toolbar_style));
  zxv_export("gtk_tool_item_get_use_drag_window",
             zxv_callback(api_tool_item_get_use_drag_window));
  zxv_export("gtk_tool_item_get_visible_horizontal",
             zxv_callback(api_tool_item_get_visible_horizontal));
  zxv_export("gtk_tool_item_get_visible_vertical",
             zxv_callback(api_tool_item_get_visible_vertical));
  zxv_export("gtk_tool_item_group_get_collapsed",
             zxv_callback(api_tool_item_group_get_collapsed));
  zxv_export("gtk_tool_item_group_get_drop_item",
             zxv_callback(api_tool_item_group_get_drop_item));
  zxv_export("gtk_tool_item_group_get_ellipsize",
             zxv_callback(api_tool_item_group_get_ellipsize));
  zxv_export("gtk_tool_item_group_get_header_relief",
             zxv_callback(api_tool_item_group_get_header_relief));
  zxv_export("gtk_tool_item_group_get_item_position", zxv_callback(child_number));
  zxv_export("gtk_tool_item_group_get_label",
             zxv_callback(api_tool_item_group_get_label));
  zxv_export("gtk_tool_item_group_get_label_widget",
             zxv_callback(api_tool_item_group_get_label_widget));
  zxv_export("gtk_tool_item_group_get_n_items", zxv_callback(child_count));
  zxv_export("gtk_tool_item_group_get_nth_item", zxv_callback(child_at));
  zxv_export("gtk_tool_item_group_insert", zxv_callback(api_tool_item_group_insert));
  zxv_export("gtk_tool_item_group_new", zxv_callback(api_tool_item_group_new));
  zxv_export("gtk_tool_item_group_set_collapsed",
             zxv_callback(api_tool_item_group_set_collapsed));
  zxv_export("gtk_tool_item_group_set_ellipsize",
             zxv_callback(api_tool_item_group_set_ellipsize));
  zxv_export("gtk_tool_item_group_set_header_relief",
             zxv_callback(api_tool_item_group_set_header_relief));
  zxv_export("gtk_tool_item_group_set_item_position",
             zxv_callback(api_tool_item_group_set_item_position));
  zxv_export("gtk_tool_item_group_set_label",
             zxv_callback(api_tool_item_group_set_label));
  zxv_export("gtk_tool_item_group_set_label_widget",
             zxv_callback(api_tool_item_group_set_label_widget));
  zxv_export("gtk_tool_item_new", zxv_callback(api_tool_item_new));
  zxv_export("gtk_tool_item_rebuild_menu", zxv_callback(api_tool_item_rebuild_menu));
  zxv_export("gtk_tool_item_retrieve_proxy_menu_item",
             zxv_callback(api_tool_item_retrieve_proxy_menu_item));
  zxv_export("gtk_tool_item_set_expand", zxv_callback(api_tool_item_set_expand));
  zxv_export("gtk_tool_item_set_homogeneous",
             zxv_callback(api_tool_item_set_homogeneous));
  zxv_export("gtk_tool_item_set_is_important",
             zxv_callback(api_tool_item_set_is_important));
  zxv_export("gtk_tool_item_set_proxy_menu_item",
             zxv_callback(api_tool_item_set_proxy_menu_item));
  zxv_export("gtk_tool_item_set_tooltip_markup",
             zxv_callback(api_tool_item_set_tooltip_markup));
  zxv_export("gtk_tool_item_set_tooltip_text",
             zxv_callback(api_tool_item_set_tooltip_text));
  zxv_export("gtk_tool_item_set_use_drag_window",
             zxv_callback(api_tool_item_set_use_drag_window));
  zxv_export("gtk_tool_item_set_visible_horizontal",
             zxv_callback(api_tool_item_set_visible_horizontal));
  zxv_export("gtk_tool_item_set_visible_vertical",
             zxv_callback(api_tool_item_set_visible_vertical));
  zxv_export("gtk_tool_item_toolbar_reconfigured",
             zxv_callback(api_tool_item_toolbar_reconfigured));
  zxv_export("gtk_tool_palette_add_drag_dest",
             zxv_callback(api_tool_palette_add_drag_dest));
  zxv_export("gtk_tool_palette_get_drag_item",
             zxv_callback(api_tool_palette_get_drag_item));
  zxv_export("gtk_tool_palette_get_drag_target_group",
             zxv_callback(api_tool_palette_get_drag_target_group));
  zxv_export("gtk_tool_palette_get_drag_target_item",
             zxv_callback(api_tool_palette_get_drag_target_item));
  zxv_export("gtk_tool_palette_get_drop_group",
             zxv_callback(api_tool_palette_get_drop_group));
  zxv_export("gtk_tool_palette_get_drop_item",
             zxv_callback(api_tool_palette_get_drop_item));
  zxv_export("gtk_tool_palette_get_exclusive",
             zxv_callback(api_tool_palette_get_exclusive));
  zxv_export("gtk_tool_palette_get_expand", zxv_callback(api_tool_palette_get_expand));
  zxv_export("gtk_tool_palette_get_group_position",
             zxv_callback(api_tool_palette_get_group_position));
  zxv_export("gtk_tool_palette_get_hadjustment",
             zxv_callback(api_tool_palette_get_hadjustment));
  zxv_export("gtk_tool_palette_get_icon_size",
             zxv_callback(api_tool_palette_get_icon_size));
  zxv_export("gtk_tool_palette_get_style", zxv_callback(api_tool_palette_get_style));
  zxv_export("gtk_tool_palette_get_vadjustment",
             zxv_callback(api_tool_palette_get_vadjustment));
  zxv_export("gtk_tool_palette_new", zxv_callback(api_tool_palette_new));
  zxv_export("gtk_tool_palette_set_drag_source",
             zxv_callback(api_tool_palette_set_drag_source));
  zxv_export("gtk_tool_palette_set_exclusive",
             zxv_callback(api_tool_palette_set_exclusive));
  zxv_export("gtk_tool_palette_set_expand", zxv_callback(api_tool_palette_set_expand));
  zxv_export("gtk_tool_palette_set_group_position",
             zxv_callback(api_tool_palette_set_group_position));
  zxv_export("gtk_tool_palette_set_icon_size",
             zxv_callback(api_tool_palette_set_icon_size));
  zxv_export("gtk_tool_palette_set_style", zxv_callback(api_tool_palette_set_style));
  zxv_export("gtk_tool_palette_unset_icon_size",
             zxv_callback(api_tool_palette_unset_icon_size));
  zxv_export("gtk_tool_palette_unset_style",
             zxv_callback(api_tool_palette_unset_style));
  zxv_export("gtk_tool_shell_get_ellipsize_mode",
             zxv_callback(api_tool_shell_get_ellipsize_mode));
  zxv_export("gtk_tool_shell_get_icon_size",
             zxv_callback(api_tool_shell_get_icon_size));
  zxv_export("gtk_tool_shell_get_orientation",
             zxv_callback(api_tool_shell_get_orientation));
  zxv_export("gtk_tool_shell_get_relief_style",
             zxv_callback(api_tool_shell_get_relief_style));
  zxv_export("gtk_tool_shell_get_style", zxv_callback(api_tool_shell_get_style));
  zxv_export("gtk_tool_shell_get_text_alignment",
             zxv_callback(api_tool_shell_get_text_alignment));
  zxv_export("gtk_tool_shell_get_text_orientation",
             zxv_callback(api_tool_shell_get_text_orientation));
  zxv_export("gtk_tool_shell_get_text_size_group",
             zxv_callback(api_tool_shell_get_text_size_group));
  zxv_export("gtk_tool_shell_rebuild_menu", zxv_callback(api_tool_shell_rebuild_menu));
  zxv_export("gtk_toolbar_get_drop_index", zxv_callback(api_toolbar_get_drop_index));
  zxv_export("gtk_toolbar_get_icon_size", zxv_callback(api_toolbar_get_icon_size));
  zxv_export("gtk_toolbar_get_item_index", zxv_callback(child_number));
  zxv_export("gtk_toolbar_get_n_items", zxv_callback(child_count));
  zxv_export("gtk_toolbar_get_nth_item", zxv_callback(child_at));
  zxv_export("gtk_toolbar_get_relief_style",
             zxv_callback(api_toolbar_get_relief_style));
  zxv_export("gtk_toolbar_get_show_arrow", zxv_callback(api_toolbar_get_show_arrow));
  zxv_export("gtk_toolbar_get_style", zxv_callback(api_toolbar_get_style));
  zxv_export("gtk_toolbar_insert", zxv_callback(api_toolbar_insert));
  zxv_export("gtk_toolbar_new", zxv_callback(api_toolbar_new));
  zxv_export("gtk_toolbar_set_drop_highlight_item",
             zxv_callback(api_toolbar_set_drop_highlight_item));
  zxv_export("gtk_toolbar_set_icon_size", zxv_callback(api_toolbar_set_icon_size));
  zxv_export("gtk_toolbar_set_show_arrow", zxv_callback(api_toolbar_set_show_arrow));
  zxv_export("gtk_toolbar_set_style", zxv_callback(api_toolbar_set_style));
  zxv_export("gtk_toolbar_unset_icon_size", zxv_callback(api_toolbar_unset_icon_size));
  zxv_export("gtk_toolbar_unset_style", zxv_callback(api_toolbar_unset_style));
  zxv_export("gtk_tooltip_set_custom", zxv_callback(api_tooltip_set_custom));
  zxv_export("gtk_tooltip_set_icon", zxv_callback(api_tooltip_set_icon));
  zxv_export("gtk_tooltip_set_icon_from_gicon",
             zxv_callback(api_tooltip_set_icon_from_gicon));
  zxv_export("gtk_tooltip_set_icon_from_icon_name",
             zxv_callback(api_tooltip_set_icon_from_icon_name));
  zxv_export("gtk_tooltip_set_icon_from_stock",
             zxv_callback(api_tooltip_set_icon_from_stock));
  zxv_export("gtk_tooltip_set_markup", zxv_callback(api_tooltip_set_markup));
  zxv_export("gtk_tooltip_set_text", zxv_callback(api_tooltip_set_text));
  zxv_export("gtk_tooltip_set_tip_area", zxv_callback(api_tooltip_set_tip_area));
  zxv_export("gtk_tooltip_trigger_tooltip_query",
             zxv_callback(api_tooltip_trigger_tooltip_query));
  zxv_export("gtk_toplevel_accessible_get_children",
             zxv_callback(api_toplevel_accessible_get_children));
  zxv_export("gtk_tree_drag_dest_drag_data_received",
             zxv_callback(api_tree_drag_dest_drag_data_received));
  zxv_export("gtk_tree_drag_dest_row_drop_possible",
             zxv_callback(api_tree_drag_dest_row_drop_possible));
  zxv_export("gtk_tree_drag_source_drag_data_delete",
             zxv_callback(api_tree_drag_source_drag_data_delete));
  zxv_export("gtk_tree_drag_source_drag_data_get",
             zxv_callback(api_tree_drag_source_drag_data_get));
  zxv_export("gtk_tree_drag_source_row_draggable",
             zxv_callback(api_tree_drag_source_row_draggable));
  zxv_export("gtk_tree_get_row_drag_data", zxv_callback(api_tree_get_row_drag_data));
  zxv_export("gtk_tree_model_filter_clear_cache",
             zxv_callback(api_tree_model_filter_clear_cache));
  zxv_export("gtk_tree_model_filter_convert_child_iter_to_iter",
             zxv_callback(api_tree_model_filter_convert_child_iter_to_iter));
  zxv_export("gtk_tree_model_filter_convert_child_path_to_path",
             zxv_callback(api_tree_model_filter_convert_child_path_to_path));
  zxv_export("gtk_tree_model_filter_convert_iter_to_child_iter",
             zxv_callback(api_tree_model_filter_convert_iter_to_child_iter));
  zxv_export("gtk_tree_model_filter_convert_path_to_child_path",
             zxv_callback(api_tree_model_filter_convert_path_to_child_path));
  zxv_export("gtk_tree_model_filter_get_model",
             zxv_callback(api_tree_model_filter_get_model));
  zxv_export("gtk_tree_model_filter_new", zxv_callback(api_tree_model_filter_new));
  zxv_export("gtk_tree_model_filter_refilter",
             zxv_callback(api_tree_model_filter_refilter));
  zxv_export("gtk_tree_model_filter_set_modify_func",
             zxv_callback(api_tree_model_filter_set_modify_func));
  zxv_export("gtk_tree_model_filter_set_visible_column",
             zxv_callback(api_tree_model_filter_set_visible_column));
  zxv_export("gtk_tree_model_filter_set_visible_func",
             zxv_callback(api_tree_model_filter_set_visible_func));
  zxv_export("gtk_tree_model_get", zxv_callback(api_tree_model_get));
  zxv_export("gtk_tree_model_get_flags", zxv_callback(api_tree_model_get_flags));
  zxv_export("gtk_tree_model_get_valist", zxv_callback(api_tree_model_get_valist));
  zxv_export("gtk_tree_model_ref_node", zxv_callback(api_tree_model_ref_node));
  zxv_export("gtk_tree_model_rows_reordered_with_length",
             zxv_callback(api_tree_model_rows_reordered_with_length));
  zxv_export("gtk_tree_model_sort_clear_cache",
             zxv_callback(api_tree_model_sort_clear_cache));
  zxv_export("gtk_tree_model_sort_convert_child_iter_to_iter",
             zxv_callback(api_tree_model_sort_convert_child_iter_to_iter));
  zxv_export("gtk_tree_model_sort_convert_child_path_to_path",
             zxv_callback(api_tree_model_sort_convert_child_path_to_path));
  zxv_export("gtk_tree_model_sort_convert_iter_to_child_iter",
             zxv_callback(api_tree_model_sort_convert_iter_to_child_iter));
  zxv_export("gtk_tree_model_sort_convert_path_to_child_path",
             zxv_callback(api_tree_model_sort_convert_path_to_child_path));
  zxv_export("gtk_tree_model_sort_get_model",
             zxv_callback(api_tree_model_sort_get_model));
  zxv_export("gtk_tree_model_sort_iter_is_valid",
             zxv_callback(api_tree_model_sort_iter_is_valid));
  zxv_export("gtk_tree_model_sort_new_with_model",
             zxv_callback(api_tree_model_sort_new_with_model));
  zxv_export("gtk_tree_model_sort_reset_default_sort_func",
             zxv_callback(api_tree_model_sort_reset_default_sort_func));
  zxv_export("gtk_tree_model_unref_node", zxv_callback(api_tree_model_unref_node));
  zxv_export("gtk_tree_path_free", zxv_callback(api_tree_path_free));
  zxv_export("gtk_tree_path_new_from_indices",
             zxv_callback(api_tree_path_new_from_indices));
  zxv_export("gtk_tree_row_reference_free", zxv_callback(api_tree_row_reference_free));
  zxv_export("gtk_tree_selection_get_select_function",
             zxv_callback(api_tree_selection_get_select_function));
  zxv_export("gtk_tree_selection_get_user_data",
             zxv_callback(api_tree_selection_get_user_data));
  zxv_export("gtk_tree_selection_set_select_function",
             zxv_callback(api_tree_selection_set_select_function));
  zxv_export("gtk_tree_set_row_drag_data", zxv_callback(api_tree_set_row_drag_data));
  zxv_export("gtk_tree_sortable_has_default_sort_func",
             zxv_callback(api_tree_sortable_has_default_sort_func));
  zxv_export("gtk_tree_store_insert_with_values",
             zxv_callback(api_tree_store_insert_with_values));
  zxv_export("gtk_tree_store_new", zxv_callback(api_tree_store_new));
  zxv_export("gtk_tree_store_set", zxv_callback(api_tree_store_set));
  zxv_export("gtk_tree_store_set_valist", zxv_callback(api_tree_store_set_valist));
  zxv_export("gtk_tree_view_column_cell_get_position",
             zxv_callback(api_tree_view_column_cell_get_position));
  zxv_export("gtk_tree_view_column_cell_get_size",
             zxv_callback(api_tree_view_column_cell_get_size));
  zxv_export("gtk_tree_view_column_cell_is_visible",
             zxv_callback(api_tree_view_column_cell_is_visible));
  zxv_export("gtk_tree_view_column_focus_cell",
             zxv_callback(api_tree_view_column_focus_cell));
  zxv_export("gtk_tree_view_column_new_with_area",
             zxv_callback(api_tree_view_column_new_with_area));
  zxv_export("gtk_tree_view_column_queue_resize",
             zxv_callback(api_tree_view_column_queue_resize));
  zxv_export("gtk_tree_view_column_set_attributes",
             zxv_callback(api_tree_view_column_set_attributes));
  zxv_export("gtk_tree_view_columns_autosize",
             zxv_callback(api_tree_view_columns_autosize));
  zxv_export("gtk_tree_view_enable_model_drag_dest",
             zxv_callback(api_tree_view_enable_model_drag_dest));
  zxv_export("gtk_tree_view_enable_model_drag_source",
             zxv_callback(api_tree_view_enable_model_drag_source));
  zxv_export("gtk_tree_view_get_bin_window",
             zxv_callback(api_tree_view_get_bin_window));
  zxv_export("gtk_tree_view_get_cell_area", zxv_callback(api_tree_view_get_cell_area));
  zxv_export("gtk_tree_view_get_dest_row_at_pos",
             zxv_callback(api_tree_view_get_dest_row_at_pos));
  zxv_export("gtk_tree_view_get_drag_dest_row",
             zxv_callback(api_tree_view_get_drag_dest_row));
  zxv_export("gtk_tree_view_get_enable_search",
             zxv_callback(api_tree_view_get_enable_search));
  zxv_export("gtk_tree_view_get_enable_tree_lines",
             zxv_callback(api_tree_view_get_enable_tree_lines));
  zxv_export("gtk_tree_view_get_fixed_height_mode",
             zxv_callback(api_tree_view_get_fixed_height_mode));
  zxv_export("gtk_tree_view_get_grid_lines",
             zxv_callback(api_tree_view_get_grid_lines));
  zxv_export("gtk_tree_view_get_hadjustment",
             zxv_callback(api_tree_view_get_hadjustment));
  zxv_export("gtk_tree_view_get_hover_expand",
             zxv_callback(api_tree_view_get_hover_expand));
  zxv_export("gtk_tree_view_get_hover_selection",
             zxv_callback(api_tree_view_get_hover_selection));
  zxv_export("gtk_tree_view_get_level_indentation",
             zxv_callback(api_tree_view_get_level_indentation));
  zxv_export("gtk_tree_view_get_reorderable",
             zxv_callback(api_tree_view_get_reorderable));
  zxv_export("gtk_tree_view_get_row_separator_func",
             zxv_callback(api_tree_view_get_row_separator_func));
  zxv_export("gtk_tree_view_get_rubber_banding",
             zxv_callback(api_tree_view_get_rubber_banding));
  zxv_export("gtk_tree_view_get_rules_hint",
             zxv_callback(api_tree_view_get_rules_hint));
  zxv_export("gtk_tree_view_get_search_column",
             zxv_callback(api_tree_view_get_search_column));
  zxv_export("gtk_tree_view_get_search_entry",
             zxv_callback(api_tree_view_get_search_entry));
  zxv_export("gtk_tree_view_get_search_equal_func",
             zxv_callback(api_tree_view_get_search_equal_func));
  zxv_export("gtk_tree_view_get_search_position_func",
             zxv_callback(api_tree_view_get_search_position_func));
  zxv_export("gtk_tree_view_get_show_expanders",
             zxv_callback(api_tree_view_get_show_expanders));
  zxv_export("gtk_tree_view_get_tooltip_column",
             zxv_callback(api_tree_view_get_tooltip_column));
  zxv_export("gtk_tree_view_get_tooltip_context",
             zxv_callback(api_tree_view_get_tooltip_context));
  zxv_export("gtk_tree_view_get_vadjustment",
             zxv_callback(api_tree_view_get_vadjustment));
  zxv_export("gtk_tree_view_get_visible_rect",
             zxv_callback(api_tree_view_get_visible_rect));
  zxv_export("gtk_tree_view_insert_column_with_attributes",
             zxv_callback(api_tree_view_insert_column_with_attributes));
  zxv_export("gtk_tree_view_insert_column_with_data_func",
             zxv_callback(api_tree_view_insert_column_with_data_func));
  zxv_export("gtk_tree_view_is_blank_at_pos",
             zxv_callback(api_tree_view_is_blank_at_pos));
  zxv_export("gtk_tree_view_is_rubber_banding_active",
             zxv_callback(api_tree_view_is_rubber_banding_active));
  zxv_export("gtk_tree_view_map_expanded_rows",
             zxv_callback(api_tree_view_map_expanded_rows));
  zxv_export("gtk_tree_view_scroll_to_cell",
             zxv_callback(api_tree_view_scroll_to_cell));
  zxv_export("gtk_tree_view_scroll_to_point",
             zxv_callback(api_tree_view_scroll_to_point));
  zxv_export("gtk_tree_view_set_column_drag_function",
             zxv_callback(api_tree_view_set_column_drag_function));
  zxv_export("gtk_tree_view_set_destroy_count_func",
             zxv_callback(api_tree_view_set_destroy_count_func));
  zxv_export("gtk_tree_view_set_drag_dest_row",
             zxv_callback(api_tree_view_set_drag_dest_row));
  zxv_export("gtk_tree_view_set_enable_search",
             zxv_callback(api_tree_view_set_enable_search));
  zxv_export("gtk_tree_view_set_enable_tree_lines",
             zxv_callback(api_tree_view_set_enable_tree_lines));
  zxv_export("gtk_tree_view_set_fixed_height_mode",
             zxv_callback(api_tree_view_set_fixed_height_mode));
  zxv_export("gtk_tree_view_set_grid_lines",
             zxv_callback(api_tree_view_set_grid_lines));
  zxv_export("gtk_tree_view_set_hadjustment",
             zxv_callback(api_tree_view_set_hadjustment));
  zxv_export("gtk_tree_view_set_hover_expand",
             zxv_callback(api_tree_view_set_hover_expand));
  zxv_export("gtk_tree_view_set_hover_selection",
             zxv_callback(api_tree_view_set_hover_selection));
  zxv_export("gtk_tree_view_set_level_indentation",
             zxv_callback(api_tree_view_set_level_indentation));
  zxv_export("gtk_tree_view_set_reorderable",
             zxv_callback(api_tree_view_set_reorderable));
  zxv_export("gtk_tree_view_set_row_separator_func",
             zxv_callback(api_tree_view_set_row_separator_func));
  zxv_export("gtk_tree_view_set_rubber_banding",
             zxv_callback(api_tree_view_set_rubber_banding));
  zxv_export("gtk_tree_view_set_rules_hint",
             zxv_callback(api_tree_view_set_rules_hint));
  zxv_export("gtk_tree_view_set_search_column",
             zxv_callback(api_tree_view_set_search_column));
  zxv_export("gtk_tree_view_set_search_entry",
             zxv_callback(api_tree_view_set_search_entry));
  zxv_export("gtk_tree_view_set_search_equal_func",
             zxv_callback(api_tree_view_set_search_equal_func));
  zxv_export("gtk_tree_view_set_search_position_func",
             zxv_callback(api_tree_view_set_search_position_func));
  zxv_export("gtk_tree_view_set_show_expanders",
             zxv_callback(api_tree_view_set_show_expanders));
  zxv_export("gtk_tree_view_set_tooltip_cell",
             zxv_callback(api_tree_view_set_tooltip_cell));
  zxv_export("gtk_tree_view_set_tooltip_column",
             zxv_callback(api_tree_view_set_tooltip_column));
  zxv_export("gtk_tree_view_set_tooltip_row",
             zxv_callback(api_tree_view_set_tooltip_row));
  zxv_export("gtk_tree_view_set_vadjustment",
             zxv_callback(api_tree_view_set_vadjustment));
  zxv_export("gtk_tree_view_unset_rows_drag_dest",
             zxv_callback(api_tree_view_unset_rows_drag_dest));
  zxv_export("gtk_tree_view_unset_rows_drag_source",
             zxv_callback(api_tree_view_unset_rows_drag_source));
  zxv_export("gtk_true", zxv_callback(api_true));
  zxv_export("gtk_ui_manager_add_ui", zxv_callback(api_ui_manager_add_ui));
  zxv_export("gtk_ui_manager_add_ui_from_file",
             zxv_callback(api_ui_manager_add_ui_from_file));
  zxv_export("gtk_ui_manager_add_ui_from_string",
             zxv_callback(api_ui_manager_add_ui_from_string));
  zxv_export("gtk_ui_manager_ensure_update",
             zxv_callback(api_ui_manager_ensure_update));
  zxv_export("gtk_ui_manager_get_accel_group",
             zxv_callback(api_ui_manager_get_accel_group));
  zxv_export("gtk_ui_manager_get_action", zxv_callback(api_ui_manager_get_action));
  zxv_export("gtk_ui_manager_get_action_groups",
             zxv_callback(api_ui_manager_get_action_groups));
  zxv_export("gtk_ui_manager_get_add_tearoffs",
             zxv_callback(api_ui_manager_get_add_tearoffs));
  zxv_export("gtk_ui_manager_get_toplevels",
             zxv_callback(api_ui_manager_get_toplevels));
  zxv_export("gtk_ui_manager_get_ui", zxv_callback(api_ui_manager_get_ui));
  zxv_export("gtk_ui_manager_get_widget", zxv_callback(api_ui_manager_get_widget));
  zxv_export("gtk_ui_manager_insert_action_group",
             zxv_callback(api_ui_manager_insert_action_group));
  zxv_export("gtk_ui_manager_new", zxv_callback(api_ui_manager_new));
  zxv_export("gtk_ui_manager_new_merge_id", zxv_callback(api_ui_manager_new_merge_id));
  zxv_export("gtk_ui_manager_remove_action_group",
             zxv_callback(api_ui_manager_remove_action_group));
  zxv_export("gtk_ui_manager_remove_ui", zxv_callback(api_ui_manager_remove_ui));
  zxv_export("gtk_ui_manager_set_add_tearoffs",
             zxv_callback(api_ui_manager_set_add_tearoffs));
  zxv_export("gtk_vbox_new", zxv_callback(api_vbox_new));
  zxv_export("gtk_vbutton_box_new", zxv_callback(api_vbutton_box_new));
  zxv_export("gtk_viewport_get_hadjustment",
             zxv_callback(api_viewport_get_hadjustment));
  zxv_export("gtk_viewport_get_shadow_type",
             zxv_callback(api_viewport_get_shadow_type));
  zxv_export("gtk_viewport_get_vadjustment",
             zxv_callback(api_viewport_get_vadjustment));
  zxv_export("gtk_viewport_new", zxv_callback(api_viewport_new));
  zxv_export("gtk_viewport_set_hadjustment",
             zxv_callback(api_viewport_set_hadjustment));
  zxv_export("gtk_viewport_set_shadow_type",
             zxv_callback(api_viewport_set_shadow_type));
  zxv_export("gtk_viewport_set_vadjustment",
             zxv_callback(api_viewport_set_vadjustment));
  zxv_export("gtk_volume_button_new", zxv_callback(api_volume_button_new));
  zxv_export("gtk_vpaned_new", zxv_callback(api_vpaned_new));
  zxv_export("gtk_vscale_new", zxv_callback(api_vscale_new));
  zxv_export("gtk_vscale_new_with_range", zxv_callback(api_vscale_new_with_range));
  zxv_export("gtk_vscrollbar_new", zxv_callback(api_vscrollbar_new));
  zxv_export("gtk_vseparator_new", zxv_callback(api_vseparator_new));
  zxv_export("gtk_widget_add_accelerator", zxv_callback(api_widget_add_accelerator));
  zxv_export("gtk_widget_add_device_events",
             zxv_callback(api_widget_add_device_events));
  zxv_export("gtk_widget_add_events", zxv_callback(api_widget_add_events));
  zxv_export("gtk_widget_add_mnemonic_label",
             zxv_callback(api_widget_add_mnemonic_label));
  zxv_export("gtk_widget_can_activate_accel",
             zxv_callback(api_widget_can_activate_accel));
  zxv_export("gtk_widget_child_focus", zxv_callback(api_widget_child_focus));
  zxv_export("gtk_widget_child_notify", zxv_callback(api_widget_child_notify));
  zxv_export("gtk_widget_class_path", zxv_callback(api_widget_class_path));
  zxv_export("gtk_widget_destroy", zxv_callback(api_widget_destroy));
  zxv_export("gtk_widget_event", zxv_callback(api_widget_event));
  zxv_export("gtk_widget_freeze_child_notify",
             zxv_callback(api_widget_freeze_child_notify));
  zxv_export("gtk_widget_get_action_group", zxv_callback(api_widget_get_action_group));
  zxv_export("gtk_widget_get_allocated_baseline",
             zxv_callback(api_widget_get_allocated_baseline));
  zxv_export("gtk_widget_get_allocated_size",
             zxv_callback(api_widget_get_allocated_size));
  zxv_export("gtk_widget_get_ancestor", zxv_callback(api_widget_get_ancestor));
  zxv_export("gtk_widget_get_app_paintable",
             zxv_callback(api_widget_get_app_paintable));
  zxv_export("gtk_widget_get_can_default", zxv_callback(api_widget_get_can_default));
  zxv_export("gtk_widget_get_can_focus", zxv_callback(api_widget_get_can_focus));
  zxv_export("gtk_widget_get_child_requisition",
             zxv_callback(api_widget_get_child_requisition));
  zxv_export("gtk_widget_get_child_visible",
             zxv_callback(api_widget_get_child_visible));
  zxv_export("gtk_widget_get_clip", zxv_callback(api_widget_get_clip));
  zxv_export("gtk_widget_get_clipboard", zxv_callback(api_widget_get_clipboard));
  zxv_export("gtk_widget_get_composite_name",
             zxv_callback(api_widget_get_composite_name));
  zxv_export("gtk_widget_get_default_direction",
             zxv_callback(api_widget_get_default_direction));
  zxv_export("gtk_widget_get_device_enabled",
             zxv_callback(api_widget_get_device_enabled));
  zxv_export("gtk_widget_get_device_events",
             zxv_callback(api_widget_get_device_events));
  zxv_export("gtk_widget_get_direction", zxv_callback(api_widget_get_direction));
  zxv_export("gtk_widget_get_display", zxv_callback(api_widget_get_display));
  zxv_export("gtk_widget_get_double_buffered",
             zxv_callback(api_widget_get_double_buffered));
  zxv_export("gtk_widget_get_events", zxv_callback(api_widget_get_events));
  zxv_export("gtk_widget_get_focus_on_click",
             zxv_callback(api_widget_get_focus_on_click));
  zxv_export("gtk_widget_get_font_map", zxv_callback(api_widget_get_font_map));
  zxv_export("gtk_widget_get_font_options", zxv_callback(api_widget_get_font_options));
  zxv_export("gtk_widget_get_has_tooltip", zxv_callback(api_widget_get_has_tooltip));
  zxv_export("gtk_widget_get_has_window", zxv_callback(api_widget_get_has_window));
  zxv_export("gtk_widget_get_hexpand_set", zxv_callback(api_widget_get_hexpand_set));
  zxv_export("gtk_widget_get_mapped", zxv_callback(api_widget_get_mapped));
  zxv_export("gtk_widget_get_margin_left", zxv_callback(api_widget_get_margin_left));
  zxv_export("gtk_widget_get_margin_right", zxv_callback(api_widget_get_margin_right));
  zxv_export("gtk_widget_get_name", zxv_callback(api_widget_get_name));
  zxv_export("gtk_widget_get_parent_window",
             zxv_callback(api_widget_get_parent_window));
  zxv_export("gtk_widget_get_path", zxv_callback(api_widget_get_path));
  zxv_export("gtk_widget_get_pointer", zxv_callback(api_widget_get_pointer));
  zxv_export("gtk_widget_get_preferred_height_and_baseline_for_width",
             zxv_callback(api_widget_get_preferred_height_and_baseline_for_width));
  zxv_export("gtk_widget_get_preferred_height_for_width",
             zxv_callback(api_widget_get_preferred_height_for_width));
  zxv_export("gtk_widget_get_preferred_width_for_height",
             zxv_callback(api_widget_get_preferred_width_for_height));
  zxv_export("gtk_widget_get_realized", zxv_callback(api_widget_get_realized));
  zxv_export("gtk_widget_get_receives_default",
             zxv_callback(api_widget_get_receives_default));
  zxv_export("gtk_widget_get_request_mode", zxv_callback(api_widget_get_request_mode));
  zxv_export("gtk_widget_get_root_window", zxv_callback(api_widget_get_root_window));
  zxv_export("gtk_widget_get_scale_factor", zxv_callback(api_widget_get_scale_factor));
  zxv_export("gtk_widget_get_screen", zxv_callback(api_widget_get_screen));
  zxv_export("gtk_widget_get_settings", zxv_callback(api_widget_get_settings));
  zxv_export("gtk_widget_get_state", zxv_callback(api_widget_get_state));
  zxv_export("gtk_widget_get_state_flags", zxv_callback(api_widget_get_state_flags));
  zxv_export("gtk_widget_get_style_context",
             zxv_callback(api_widget_get_style_context));
  zxv_export("gtk_widget_get_support_multidevice",
             zxv_callback(api_widget_get_support_multidevice));
  zxv_export("gtk_widget_get_tooltip_markup",
             zxv_callback(api_widget_get_tooltip_markup));
  zxv_export("gtk_widget_get_tooltip_text", zxv_callback(api_widget_get_tooltip_text));
  zxv_export("gtk_widget_get_tooltip_window",
             zxv_callback(api_widget_get_tooltip_window));
  zxv_export("gtk_widget_get_valign_with_baseline",
             zxv_callback(api_widget_get_valign_with_baseline));
  zxv_export("gtk_widget_get_vexpand_set", zxv_callback(api_widget_get_vexpand_set));
  zxv_export("gtk_widget_get_visual", zxv_callback(api_widget_get_visual));
  zxv_export("gtk_widget_get_window", zxv_callback(api_widget_get_window));
  zxv_export("gtk_widget_grab_default", zxv_callback(api_widget_grab_default));
  zxv_export("gtk_widget_grab_focus", zxv_callback(api_widget_grab_focus));
  zxv_export("gtk_widget_has_default", zxv_callback(api_widget_has_default));
  zxv_export("gtk_widget_has_focus", zxv_callback(api_widget_has_focus));
  zxv_export("gtk_widget_has_grab", zxv_callback(api_widget_has_grab));
  zxv_export("gtk_widget_has_screen", zxv_callback(api_widget_has_screen));
  zxv_export("gtk_widget_has_visible_focus",
             zxv_callback(api_widget_has_visible_focus));
  zxv_export("gtk_widget_hide_on_delete", zxv_callback(api_widget_hide_on_delete));
  zxv_export("gtk_widget_in_destruction", zxv_callback(api_widget_in_destruction));
  zxv_export("gtk_widget_input_shape_combine_region",
             zxv_callback(api_widget_input_shape_combine_region));
  zxv_export("gtk_widget_insert_action_group",
             zxv_callback(api_widget_insert_action_group));
  zxv_export("gtk_widget_intersect", zxv_callback(api_widget_intersect));
  zxv_export("gtk_widget_is_composited", zxv_callback(api_widget_is_composited));
  zxv_export("gtk_widget_is_drawable", zxv_callback(api_widget_is_drawable));
  zxv_export("gtk_widget_is_focus", zxv_callback(api_widget_is_focus));
  zxv_export("gtk_widget_is_toplevel", zxv_callback(api_widget_is_toplevel));
  zxv_export("gtk_widget_list_accel_closures",
             zxv_callback(api_widget_list_accel_closures));
  zxv_export("gtk_widget_list_action_prefixes",
             zxv_callback(api_widget_list_action_prefixes));
  zxv_export("gtk_widget_list_mnemonic_labels",
             zxv_callback(api_widget_list_mnemonic_labels));
  zxv_export("gtk_widget_map", zxv_callback(api_widget_map));
  zxv_export("gtk_widget_mnemonic_activate",
             zxv_callback(api_widget_mnemonic_activate));
  zxv_export("gtk_widget_path", zxv_callback(api_widget_path));
  zxv_export("gtk_widget_path_append_for_widget",
             zxv_callback(api_widget_path_append_for_widget));
  zxv_export("gtk_widget_path_append_type", zxv_callback(api_widget_path_append_type));
  zxv_export("gtk_widget_path_append_with_siblings",
             zxv_callback(api_widget_path_append_with_siblings));
  zxv_export("gtk_widget_path_copy", zxv_callback(api_widget_path_copy));
  zxv_export("gtk_widget_path_free", zxv_callback(api_widget_path_free));
  zxv_export("gtk_widget_path_get_object_type",
             zxv_callback(api_widget_path_get_object_type));
  zxv_export("gtk_widget_path_has_parent", zxv_callback(api_widget_path_has_parent));
  zxv_export("gtk_widget_path_is_type", zxv_callback(api_widget_path_is_type));
  zxv_export("gtk_widget_path_iter_add_class",
             zxv_callback(api_widget_path_iter_add_class));
  zxv_export("gtk_widget_path_iter_add_region",
             zxv_callback(api_widget_path_iter_add_region));
  zxv_export("gtk_widget_path_iter_clear_classes",
             zxv_callback(api_widget_path_iter_clear_classes));
  zxv_export("gtk_widget_path_iter_clear_regions",
             zxv_callback(api_widget_path_iter_clear_regions));
  zxv_export("gtk_widget_path_iter_get_name",
             zxv_callback(api_widget_path_iter_get_name));
  zxv_export("gtk_widget_path_iter_get_object_name",
             zxv_callback(api_widget_path_iter_get_object_name));
  zxv_export("gtk_widget_path_iter_get_object_type",
             zxv_callback(api_widget_path_iter_get_object_type));
  zxv_export("gtk_widget_path_iter_get_sibling_index",
             zxv_callback(api_widget_path_iter_get_sibling_index));
  zxv_export("gtk_widget_path_iter_get_siblings",
             zxv_callback(api_widget_path_iter_get_siblings));
  zxv_export("gtk_widget_path_iter_get_state",
             zxv_callback(api_widget_path_iter_get_state));
  zxv_export("gtk_widget_path_iter_has_class",
             zxv_callback(api_widget_path_iter_has_class));
  zxv_export("gtk_widget_path_iter_has_name",
             zxv_callback(api_widget_path_iter_has_name));
  zxv_export("gtk_widget_path_iter_has_qclass",
             zxv_callback(api_widget_path_iter_has_qclass));
  zxv_export("gtk_widget_path_iter_has_qname",
             zxv_callback(api_widget_path_iter_has_qname));
  zxv_export("gtk_widget_path_iter_has_qregion",
             zxv_callback(api_widget_path_iter_has_qregion));
  zxv_export("gtk_widget_path_iter_has_region",
             zxv_callback(api_widget_path_iter_has_region));
  zxv_export("gtk_widget_path_iter_list_classes",
             zxv_callback(api_widget_path_iter_list_classes));
  zxv_export("gtk_widget_path_iter_list_regions",
             zxv_callback(api_widget_path_iter_list_regions));
  zxv_export("gtk_widget_path_iter_remove_class",
             zxv_callback(api_widget_path_iter_remove_class));
  zxv_export("gtk_widget_path_iter_remove_region",
             zxv_callback(api_widget_path_iter_remove_region));
  zxv_export("gtk_widget_path_iter_set_name",
             zxv_callback(api_widget_path_iter_set_name));
  zxv_export("gtk_widget_path_iter_set_object_name",
             zxv_callback(api_widget_path_iter_set_object_name));
  zxv_export("gtk_widget_path_iter_set_object_type",
             zxv_callback(api_widget_path_iter_set_object_type));
  zxv_export("gtk_widget_path_iter_set_state",
             zxv_callback(api_widget_path_iter_set_state));
  zxv_export("gtk_widget_path_length", zxv_callback(api_widget_path_length));
  zxv_export("gtk_widget_path_new", zxv_callback(api_widget_path_new));
  zxv_export("gtk_widget_path_prepend_type",
             zxv_callback(api_widget_path_prepend_type));
  zxv_export("gtk_widget_path_ref", zxv_callback(api_widget_path_ref));
  zxv_export("gtk_widget_path_to_string", zxv_callback(api_widget_path_to_string));
  zxv_export("gtk_widget_path_unref", zxv_callback(api_widget_path_unref));
  zxv_export("gtk_widget_queue_allocate", zxv_callback(api_widget_queue_allocate));
  zxv_export("gtk_widget_queue_compute_expand",
             zxv_callback(api_widget_queue_compute_expand));
  zxv_export("gtk_widget_queue_draw_area", zxv_callback(api_widget_queue_draw_area));
  zxv_export("gtk_widget_queue_draw_region",
             zxv_callback(api_widget_queue_draw_region));
  zxv_export("gtk_widget_queue_resize", zxv_callback(api_widget_queue_resize));
  zxv_export("gtk_widget_queue_resize_no_redraw",
             zxv_callback(api_widget_queue_resize_no_redraw));
  zxv_export("gtk_widget_realize", zxv_callback(api_widget_realize));
  zxv_export("gtk_widget_register_window", zxv_callback(api_widget_register_window));
  zxv_export("gtk_widget_remove_accelerator",
             zxv_callback(api_widget_remove_accelerator));
  zxv_export("gtk_widget_remove_mnemonic_label",
             zxv_callback(api_widget_remove_mnemonic_label));
  zxv_export("gtk_widget_reparent", zxv_callback(api_widget_reparent));
  zxv_export("gtk_widget_reset_style", zxv_callback(api_widget_reset_style));
  zxv_export("gtk_widget_set_allocation", zxv_callback(api_widget_set_allocation));
  zxv_export("gtk_widget_set_app_paintable",
             zxv_callback(api_widget_set_app_paintable));
  zxv_export("gtk_widget_set_can_default", zxv_callback(api_widget_set_can_default));
  zxv_export("gtk_widget_set_can_focus", zxv_callback(api_widget_set_can_focus));
  zxv_export("gtk_widget_set_child_visible",
             zxv_callback(api_widget_set_child_visible));
  zxv_export("gtk_widget_set_clip", zxv_callback(api_widget_set_clip));
  zxv_export("gtk_widget_set_composite_name",
             zxv_callback(api_widget_set_composite_name));
  zxv_export("gtk_widget_set_default_direction",
             zxv_callback(api_widget_set_default_direction));
  zxv_export("gtk_widget_set_device_enabled",
             zxv_callback(api_widget_set_device_enabled));
  zxv_export("gtk_widget_set_device_events",
             zxv_callback(api_widget_set_device_events));
  zxv_export("gtk_widget_set_direction", zxv_callback(api_widget_set_direction));
  zxv_export("gtk_widget_set_double_buffered",
             zxv_callback(api_widget_set_double_buffered));
  zxv_export("gtk_widget_set_events", zxv_callback(api_widget_set_events));
  zxv_export("gtk_widget_set_focus_on_click",
             zxv_callback(api_widget_set_focus_on_click));
  zxv_export("gtk_widget_set_font_map", zxv_callback(api_widget_set_font_map));
  zxv_export("gtk_widget_set_font_options", zxv_callback(api_widget_set_font_options));
  zxv_export("gtk_widget_set_has_tooltip", zxv_callback(api_widget_set_has_tooltip));
  zxv_export("gtk_widget_set_has_window", zxv_callback(api_widget_set_has_window));
  zxv_export("gtk_widget_set_hexpand_set", zxv_callback(api_widget_set_hexpand_set));
  zxv_export("gtk_widget_set_mapped", zxv_callback(api_widget_set_mapped));
  zxv_export("gtk_widget_set_margin_left", zxv_callback(api_widget_set_margin_left));
  zxv_export("gtk_widget_set_margin_right", zxv_callback(api_widget_set_margin_right));
  zxv_export("gtk_widget_set_name", zxv_callback(api_widget_set_name));
  zxv_export("gtk_widget_set_parent", zxv_callback(api_widget_set_parent));
  zxv_export("gtk_widget_set_parent_window",
             zxv_callback(api_widget_set_parent_window));
  zxv_export("gtk_widget_set_realized", zxv_callback(api_widget_set_realized));
  zxv_export("gtk_widget_set_receives_default",
             zxv_callback(api_widget_set_receives_default));
  zxv_export("gtk_widget_set_redraw_on_allocate",
             zxv_callback(api_widget_set_redraw_on_allocate));
  zxv_export("gtk_widget_set_state", zxv_callback(api_widget_set_state));
  zxv_export("gtk_widget_set_state_flags", zxv_callback(api_widget_set_state_flags));
  zxv_export("gtk_widget_set_support_multidevice",
             zxv_callback(api_widget_set_support_multidevice));
  zxv_export("gtk_widget_set_tooltip_markup",
             zxv_callback(api_widget_set_tooltip_markup));
  zxv_export("gtk_widget_set_tooltip_text", zxv_callback(api_widget_set_tooltip_text));
  zxv_export("gtk_widget_set_tooltip_window",
             zxv_callback(api_widget_set_tooltip_window));
  zxv_export("gtk_widget_set_vexpand_set", zxv_callback(api_widget_set_vexpand_set));
  zxv_export("gtk_widget_set_visual", zxv_callback(api_widget_set_visual));
  zxv_export("gtk_widget_set_window", zxv_callback(api_widget_set_window));
  zxv_export("gtk_widget_shape_combine_region",
             zxv_callback(api_widget_shape_combine_region));
  zxv_export("gtk_widget_show_now", zxv_callback(api_widget_show_now));
  zxv_export("gtk_widget_size_allocate_with_baseline",
             zxv_callback(api_widget_size_allocate_with_baseline));
  zxv_export("gtk_widget_size_request", zxv_callback(api_widget_size_request));
  zxv_export("gtk_widget_style_get", zxv_callback(api_widget_style_get));
  zxv_export("gtk_widget_style_get_property",
             zxv_callback(api_widget_style_get_property));
  zxv_export("gtk_widget_style_get_valist", zxv_callback(api_widget_style_get_valist));
  zxv_export("gtk_widget_thaw_child_notify",
             zxv_callback(api_widget_thaw_child_notify));
  zxv_export("gtk_widget_translate_coordinates",
             zxv_callback(api_widget_translate_coordinates));
  zxv_export("gtk_widget_trigger_tooltip_query",
             zxv_callback(api_widget_trigger_tooltip_query));
  zxv_export("gtk_widget_unmap", zxv_callback(api_widget_unmap));
  zxv_export("gtk_widget_unparent", zxv_callback(api_widget_unparent));
  zxv_export("gtk_widget_unrealize", zxv_callback(api_widget_unrealize));
  zxv_export("gtk_widget_unregister_window",
             zxv_callback(api_widget_unregister_window));
  zxv_export("gtk_widget_unset_state_flags",
             zxv_callback(api_widget_unset_state_flags));
  zxv_export("gtk_window_activate_default", zxv_callback(api_window_activate_default));
  zxv_export("gtk_window_activate_focus", zxv_callback(api_window_activate_focus));
  zxv_export("gtk_window_activate_key", zxv_callback(api_window_activate_key));
  zxv_export("gtk_window_add_accel_group", zxv_callback(api_window_add_accel_group));
  zxv_export("gtk_window_add_mnemonic", zxv_callback(api_window_add_mnemonic));
  zxv_export("gtk_window_close", zxv_callback(api_window_close));
  zxv_export("gtk_window_deiconify", zxv_callback(api_window_deiconify));
  zxv_export("gtk_window_fullscreen", zxv_callback(api_window_fullscreen));
  zxv_export("gtk_window_fullscreen_on_monitor",
             zxv_callback(api_window_fullscreen_on_monitor));
  zxv_export("gtk_window_get_accept_focus", zxv_callback(api_window_get_accept_focus));
  zxv_export("gtk_window_get_application", zxv_callback(api_window_get_application));
  zxv_export("gtk_window_get_attached_to", zxv_callback(api_window_get_attached_to));
  zxv_export("gtk_window_get_decorated", zxv_callback(api_window_get_decorated));
  zxv_export("gtk_window_get_default_icon_list",
             zxv_callback(api_window_get_default_icon_list));
  zxv_export("gtk_window_get_default_icon_name",
             zxv_callback(api_window_get_default_icon_name));
  zxv_export("gtk_window_get_default_widget",
             zxv_callback(api_window_get_default_widget));
  zxv_export("gtk_window_get_deletable", zxv_callback(api_window_get_deletable));
  zxv_export("gtk_window_get_destroy_with_parent",
             zxv_callback(api_window_get_destroy_with_parent));
  zxv_export("gtk_window_get_focus", zxv_callback(api_window_get_focus));
  zxv_export("gtk_window_get_focus_on_map", zxv_callback(api_window_get_focus_on_map));
  zxv_export("gtk_window_get_focus_visible",
             zxv_callback(api_window_get_focus_visible));
  zxv_export("gtk_window_get_gravity", zxv_callback(api_window_get_gravity));
  zxv_export("gtk_window_get_group", zxv_callback(api_window_get_group));
  zxv_export("gtk_window_get_has_resize_grip",
             zxv_callback(api_window_get_has_resize_grip));
  zxv_export("gtk_window_get_hide_titlebar_when_maximized",
             zxv_callback(api_window_get_hide_titlebar_when_maximized));
  zxv_export("gtk_window_get_icon", zxv_callback(api_window_get_icon));
  zxv_export("gtk_window_get_icon_list", zxv_callback(api_window_get_icon_list));
  zxv_export("gtk_window_get_icon_name", zxv_callback(api_window_get_icon_name));
  zxv_export("gtk_window_get_mnemonic_modifier",
             zxv_callback(api_window_get_mnemonic_modifier));
  zxv_export("gtk_window_get_mnemonics_visible",
             zxv_callback(api_window_get_mnemonics_visible));
  zxv_export("gtk_window_get_modal", zxv_callback(api_window_get_modal));
  zxv_export("gtk_window_get_opacity", zxv_callback(api_window_get_opacity));
  zxv_export("gtk_window_get_position", zxv_callback(api_window_get_position));
  zxv_export("gtk_window_get_resizable", zxv_callback(api_window_get_resizable));
  zxv_export("gtk_window_get_role", zxv_callback(api_window_get_role));
  zxv_export("gtk_window_get_screen", zxv_callback(api_window_get_screen));
  zxv_export("gtk_window_get_size", zxv_callback(api_window_get_size));
  zxv_export("gtk_window_get_skip_pager_hint",
             zxv_callback(api_window_get_skip_pager_hint));
  zxv_export("gtk_window_get_skip_taskbar_hint",
             zxv_callback(api_window_get_skip_taskbar_hint));
  zxv_export("gtk_window_get_titlebar", zxv_callback(api_window_get_titlebar));
  zxv_export("gtk_window_get_transient_for",
             zxv_callback(api_window_get_transient_for));
  zxv_export("gtk_window_get_type_hint", zxv_callback(api_window_get_type_hint));
  zxv_export("gtk_window_get_urgency_hint", zxv_callback(api_window_get_urgency_hint));
  zxv_export("gtk_window_group_add_window", zxv_callback(api_window_group_add_window));
  zxv_export("gtk_window_group_get_current_grab",
             zxv_callback(api_window_group_get_current_grab));
  zxv_export("gtk_window_group_list_windows",
             zxv_callback(api_window_group_list_windows));
  zxv_export("gtk_window_group_new", zxv_callback(api_window_group_new));
  zxv_export("gtk_window_group_remove_window",
             zxv_callback(api_window_group_remove_window));
  zxv_export("gtk_window_has_group", zxv_callback(api_window_has_group));
  zxv_export("gtk_window_has_toplevel_focus",
             zxv_callback(api_window_has_toplevel_focus));
  zxv_export("gtk_window_iconify", zxv_callback(api_window_iconify));
  zxv_export("gtk_window_is_active", zxv_callback(api_window_is_active));
  zxv_export("gtk_window_is_maximized", zxv_callback(api_window_is_maximized));
  zxv_export("gtk_window_list_toplevels", zxv_callback(api_window_list_toplevels));
  zxv_export("gtk_window_maximize", zxv_callback(api_window_maximize));
  zxv_export("gtk_window_mnemonic_activate",
             zxv_callback(api_window_mnemonic_activate));
  zxv_export("gtk_window_move", zxv_callback(api_window_move));
  zxv_export("gtk_window_present", zxv_callback(api_window_present));
  zxv_export("gtk_window_present_with_time",
             zxv_callback(api_window_present_with_time));
  zxv_export("gtk_window_propagate_key_event",
             zxv_callback(api_window_propagate_key_event));
  zxv_export("gtk_window_remove_accel_group",
             zxv_callback(api_window_remove_accel_group));
  zxv_export("gtk_window_remove_mnemonic", zxv_callback(api_window_remove_mnemonic));
  zxv_export("gtk_window_resize", zxv_callback(api_window_resize));
  zxv_export("gtk_window_set_accept_focus", zxv_callback(api_window_set_accept_focus));
  zxv_export("gtk_window_set_application", zxv_callback(api_window_set_application));
  zxv_export("gtk_window_set_attached_to", zxv_callback(api_window_set_attached_to));
  zxv_export("gtk_window_set_decorated", zxv_callback(api_window_set_decorated));
  zxv_export("gtk_window_set_default", zxv_callback(api_window_set_default));
  zxv_export("gtk_window_set_default_icon", zxv_callback(api_window_set_default_icon));
  zxv_export("gtk_window_set_default_icon_list",
             zxv_callback(api_window_set_default_icon_list));
  zxv_export("gtk_window_set_default_icon_name",
             zxv_callback(api_window_set_default_icon_name));
  zxv_export("gtk_window_set_deletable", zxv_callback(api_window_set_deletable));
  zxv_export("gtk_window_set_destroy_with_parent",
             zxv_callback(api_window_set_destroy_with_parent));
  zxv_export("gtk_window_set_focus", zxv_callback(api_window_set_focus));
  zxv_export("gtk_window_set_focus_on_map", zxv_callback(api_window_set_focus_on_map));
  zxv_export("gtk_window_set_focus_visible",
             zxv_callback(api_window_set_focus_visible));
  zxv_export("gtk_window_set_gravity", zxv_callback(api_window_set_gravity));
  zxv_export("gtk_window_set_has_resize_grip",
             zxv_callback(api_window_set_has_resize_grip));
  zxv_export("gtk_window_set_has_user_ref_count",
             zxv_callback(api_window_set_has_user_ref_count));
  zxv_export("gtk_window_set_hide_titlebar_when_maximized",
             zxv_callback(api_window_set_hide_titlebar_when_maximized));
  zxv_export("gtk_window_set_icon", zxv_callback(api_window_set_icon));
  zxv_export("gtk_window_set_icon_list", zxv_callback(api_window_set_icon_list));
  zxv_export("gtk_window_set_icon_name", zxv_callback(api_window_set_icon_name));
  zxv_export("gtk_window_set_keep_above", zxv_callback(api_window_set_keep_above));
  zxv_export("gtk_window_set_keep_below", zxv_callback(api_window_set_keep_below));
  zxv_export("gtk_window_set_mnemonic_modifier",
             zxv_callback(api_window_set_mnemonic_modifier));
  zxv_export("gtk_window_set_mnemonics_visible",
             zxv_callback(api_window_set_mnemonics_visible));
  zxv_export("gtk_window_set_modal", zxv_callback(api_window_set_modal));
  zxv_export("gtk_window_set_opacity", zxv_callback(api_window_set_opacity));
  zxv_export("gtk_window_set_position", zxv_callback(api_window_set_position));
  zxv_export("gtk_window_set_resizable", zxv_callback(api_window_set_resizable));
  zxv_export("gtk_window_set_role", zxv_callback(api_window_set_role));
  zxv_export("gtk_window_set_screen", zxv_callback(api_window_set_screen));
  zxv_export("gtk_window_set_skip_pager_hint",
             zxv_callback(api_window_set_skip_pager_hint));
  zxv_export("gtk_window_set_skip_taskbar_hint",
             zxv_callback(api_window_set_skip_taskbar_hint));
  zxv_export("gtk_window_set_startup_id", zxv_callback(api_window_set_startup_id));
  zxv_export("gtk_window_set_titlebar", zxv_callback(api_window_set_titlebar));
  zxv_export("gtk_window_set_transient_for",
             zxv_callback(api_window_set_transient_for));
  zxv_export("gtk_window_set_type_hint", zxv_callback(api_window_set_type_hint));
  zxv_export("gtk_window_set_urgency_hint", zxv_callback(api_window_set_urgency_hint));
  zxv_export("gtk_window_set_wmclass", zxv_callback(api_window_set_wmclass));
  zxv_export("gtk_window_stick", zxv_callback(api_window_stick));
  zxv_export("gtk_window_unfullscreen", zxv_callback(api_window_unfullscreen));
  zxv_export("gtk_window_unmaximize", zxv_callback(api_window_unmaximize));
  zxv_export("gtk_window_unstick", zxv_callback(api_window_unstick));
  // End registrations
  zxv_export("ATK_ROLE_DRAWING_AREA", zxv_number(18));
  zxv_export("ATK_ROLE_FILLER", zxv_number(20));
  zxv_export("ATK_ROLE_FRAME", zxv_number(22));
  zxv_export("ATK_ROLE_ICON", zxv_number(25));
  zxv_export("ATK_ROLE_LABEL", zxv_number(28));
  zxv_export("ATK_ROLE_LAYERED_PANE", zxv_number(29));
  zxv_export("ATK_ROLE_PUSH_BUTTON", zxv_number(42));
  zxv_export("ATK_ROLE_TABLE", zxv_number(54));
  zxv_export("ATK_ROLE_TABLE_CELL", zxv_number(55));
  zxv_export("ATK_ROLE_TABLE_COLUMN_HEADER", zxv_number(56));
  zxv_export("ATK_ROLE_TEXT", zxv_number(60));
  zxv_export("ATK_ROLE_TOGGLE_BUTTON", zxv_number(61));
  zxv_export("ATK_ROLE_TREE_TABLE", zxv_number(65));
  zxv_export("ATK_STATE_CHECKED", zxv_number(4));
  zxv_export("ATK_STATE_DEFUNCT", zxv_number(5));
  zxv_export("ATK_STATE_EDITABLE", zxv_number(6));
  zxv_export("ATK_STATE_ENABLED", zxv_number(7));
  zxv_export("ATK_STATE_EXPANDABLE", zxv_number(8));
  zxv_export("ATK_STATE_EXPANDED", zxv_number(9));
  zxv_export("ATK_STATE_FOCUSABLE", zxv_number(10));
  zxv_export("ATK_STATE_FOCUSED", zxv_number(11));
  zxv_export("ATK_STATE_HORIZONTAL", zxv_number(12));
  zxv_export("ATK_STATE_MULTI_LINE", zxv_number(15));
  zxv_export("ATK_STATE_RESIZABLE", zxv_number(19));
  zxv_export("ATK_STATE_SELECTABLE", zxv_number(20));
  zxv_export("ATK_STATE_SELECTED", zxv_number(21));
  zxv_export("ATK_STATE_SENSITIVE", zxv_number(22));
  zxv_export("ATK_STATE_SHOWING", zxv_number(23));
  zxv_export("ATK_STATE_SINGLE_LINE", zxv_number(24));
  zxv_export("ATK_STATE_TRANSIENT", zxv_number(26));
  zxv_export("ATK_STATE_VERTICAL", zxv_number(27));
  zxv_export("ATK_STATE_VISIBLE", zxv_number(28));
  zxv_export("ATK_STATE_MANAGES_DESCENDANTS", zxv_number(29));
  zxv_export("ATK_RELATION_LABEL_FOR", zxv_number(3));
  zxv_export("ATK_RELATION_LABELLED_BY", zxv_number(4));
  zxv_export("ATK_RELATION_NODE_CHILD_OF", zxv_number(6));
  zxv_export("ATK_RELATION_NODE_PARENT_OF", zxv_number(16));
  zxv_export("gtk_widget_get_accessible", zxv_callback(accessible));
  zxv_export("gtk_accessible_get_widget", zxv_callback(am_accessible_widget));
  zxv_export("gtk_label_set_mnemonic_widget", zxv_callback(set_mnemonic_widget));
  zxv_export("gtk_label_get_mnemonic_widget", zxv_callback(mnemonic_widget));
  zxv_export("atk_get_root", zxv_callback(am_atk_get_root));
  zxv_export("atk_relation_new", zxv_callback(relation_new));
  zxv_export("atk_relation_set_add", zxv_callback(relation_set_add));
  zxv_export("atk_relation_set_new", zxv_callback(am_atk_relation_set_new));
  zxv_export("atk_table_cell_get_position",
             zxv_callback(am_atk_table_cell_get_position));
  zxv_export("atk_table_cell_get_column_header_cells",
             zxv_callback(am_atk_table_cell_get_column_header_cells));
  zxv_export("atk_table_cell_get_row_header_cells",
             zxv_callback(am_atk_table_cell_get_row_header_cells));
  zxv_export("atk_table_cell_get_table", zxv_callback(am_atk_table_cell_get_table));
  zxv_export("atk_table_cell_get_row_span",
             zxv_callback(am_atk_table_cell_get_row_span));
  zxv_export("atk_table_cell_get_column_span",
             zxv_callback(am_atk_table_cell_get_column_span));
  zxv_export("atk_table_cell_get_row_column_span",
             zxv_callback(am_atk_table_cell_get_row_column_span));
  zxv_export("atk_object_set_parent", zxv_callback(am_atk_object_set_parent));
  zxv_export("atk_object_get_name", zxv_callback(am_a_name));
  zxv_export("atk_object_set_name", zxv_callback(set_a_name));
  zxv_export("atk_object_get_description", zxv_callback(a_description));
  zxv_export("atk_object_set_description", zxv_callback(set_a_desc));
  zxv_export("atk_object_get_role", zxv_callback(a_role));
  zxv_export("atk_object_set_role", zxv_callback(set_a_role));
  zxv_export("atk_object_get_parent", zxv_callback(am_a_parent));
  zxv_export("atk_object_get_index_in_parent", zxv_callback(am_a_index));
  zxv_export("atk_object_get_n_accessible_children", zxv_callback(am_a_count));
  zxv_export("atk_object_ref_accessible_child", zxv_callback(am_a_child));
  zxv_export("atk_object_ref_state_set", zxv_callback(am_a_states));
  zxv_export("atk_object_ref_relation_set", zxv_callback(a_relations));
  zxv_export("atk_state_set_contains_state", zxv_callback(has_state));
  zxv_export("atk_text_get_text", zxv_callback(a_text));
  zxv_export("atk_text_get_character_count", zxv_callback(a_chars));
  zxv_export("atk_relation_set_get_n_relations", zxv_callback(relation_count));
  zxv_export("atk_relation_set_get_relation", zxv_callback(relation_at));
  zxv_export("atk_relation_set_get_relation_by_type", zxv_callback(relation_by_type));
  zxv_export("atk_relation_set_contains", zxv_callback(relation_has));
  zxv_export("atk_relation_get_target", zxv_callback(relation_targets));
  zxv_export("atk_relation_get_relation_type", zxv_callback(relation_type));
  zxv_export("atk_table_get_n_rows", zxv_callback(a_rows));
  zxv_export("atk_table_get_n_columns", zxv_callback(a_columns));
  zxv_export("atk_table_get_index_at", zxv_callback(table_index));
  zxv_export("atk_table_get_row_at_index", zxv_callback(table_row));
  zxv_export("atk_table_get_column_at_index", zxv_callback(table_col));
  zxv_export("atk_table_ref_at", zxv_callback(table_ref));
  zxv_export("atk_table_get_column_header", zxv_callback(table_header));
  zxv_export("atk_table_is_row_selected", zxv_callback(table_selected));
  zxv_export("atk_table_add_row_selection", zxv_callback(table_add));
  zxv_export("atk_table_remove_row_selection", zxv_callback(table_remove));
  zxv_export("atk_selection_get_selection_count", zxv_callback(selection_size));
  zxv_export("atk_selection_ref_selection", zxv_callback(selection_ref));
  zxv_export("atk_selection_is_child_selected", zxv_callback(selection_has));
  zxv_export("atk_selection_add_selection", zxv_callback(selection_add));
  zxv_export("atk_selection_remove_selection", zxv_callback(selection_remove));
  zxv_export("atk_selection_clear_selection", zxv_callback(selection_clear));
  zxv_export("atk_selection_select_all_selection", zxv_callback(selection_all));

  zxv_export("gtk3_cell_renderer_text_set_editable", zxv_callback(set_cell_editable));
  zxv_export("gtk3_get_cell_editor", zxv_callback(active_editor));
  zxv_export("gtk_cell_renderer_is_activatable", zxv_callback(can_activate_cell));
  zxv_export("gtk_cell_renderer_start_editing", zxv_callback(start_text_edit));
  zxv_export("gtk_cell_renderer_stop_editing", zxv_callback(stop_cell));
  zxv_export("gtk_cell_editable_start_editing", zxv_callback(start_entry));
  zxv_export("gtk_cell_editable_editing_done", zxv_callback(editor_done));
  zxv_export("gtk_cell_editable_remove_widget", zxv_callback(remove_editor));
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
  zxv_export("gtk_icon_view_select_path", zxv_callback(select_bound));
  zxv_export("gtk_icon_view_unselect_path", zxv_callback(unselect_bound));
  zxv_export("gtk_icon_view_select_all", zxv_callback(select_all));
  zxv_export("gtk_icon_view_unselect_all", zxv_callback(unselect_all));
  zxv_export("gtk_icon_view_get_selected_items", zxv_callback(paths));
  zxv_export("gtk_icon_view_path_is_selected", zxv_callback(selected_bound));
  zxv_export("gtk_icon_view_get_selection_mode", zxv_callback(mode));
  zxv_export("gtk_icon_view_set_selection_mode", zxv_callback(set_mode));
  zxv_export("gtk_tree_selection_select_path", zxv_callback(select_bound));
  zxv_export("gtk_tree_selection_unselect_path", zxv_callback(unselect_bound));
  zxv_export("gtk_tree_selection_select_all", zxv_callback(select_all));
  zxv_export("gtk_tree_selection_unselect_all", zxv_callback(unselect_all));
  zxv_export("gtk_tree_selection_get_selected_rows", zxv_callback(paths));
  zxv_export("gtk_tree_selection_path_is_selected", zxv_callback(selected_bound));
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
  zxv_export("gtk_tree_selection_select_range", zxv_callback(select_span));
  zxv_export("gtk_tree_selection_unselect_range", zxv_callback(unselect_span));
  zxv_export("gtk_tree_selection_get_selected", zxv_callback(get_selected));
  zxv_export("gtk_tree_selection_get_tree_view", zxv_callback(selection));
  zxv_export("gtk3_set_row_cells", zxv_callback(replace_bound));
  zxv_export("gtk3_clear_rows", zxv_callback(clear_rows));
  zxv_export("gtk3_rubberband_begin", zxv_callback(begin_band));
  zxv_export("gtk3_rubberband_update", zxv_callback(update_band));
  zxv_export("gtk3_rubberband_end", zxv_callback(end_band));
  zxv_export("gtk3_set_scroll_offsets", zxv_callback(set_scroll));
  zxv_export("gtk_icon_view_convert_widget_to_bin_window_coords",
             zxv_callback(widget_to_bin));
  zxv_export("gtk_tree_view_get_background_area", zxv_callback(bound_area));
  zxv_export("gtk_icon_view_get_cell_rect", zxv_callback(bound_rect));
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
  zxv_export("gtk_widget_get_parent", zxv_callback(parent));
  zxv_export("gtk_widget_get_toplevel", zxv_callback(top_level));
  zxv_export("gtk_widget_is_ancestor", zxv_callback(ancestor));
  zxv_export("gtk_widget_is_sensitive", zxv_callback(is_sensitive));
  zxv_export("gtk_widget_is_visible", zxv_callback(is_visible));
  zxv_export("gtk_container_get_children", zxv_callback(box_children));
  zxv_export("gtk_container_add", zxv_callback(add_child));
  zxv_export("gtk_container_remove", zxv_callback(remove_child));
  zxv_export("gtk_widget_show_all", zxv_callback(show_all));
  zxv_export("gtk_widget_get_no_show_all", zxv_callback(no_show));
  zxv_export("gtk_widget_set_no_show_all", zxv_callback(set_no_show));
  zxv_export("gtk_widget_set_opacity", zxv_callback(set_opacity));
  zxv_export("gtk_widget_get_opacity", zxv_callback(opacity));
  zxv_export("gtk_box_new", zxv_callback(box_new));
  zxv_export("gtk_label_new", zxv_callback(label_new));
  zxv_export("gtk_entry_new", zxv_callback(entry_new));
  zxv_export("gtk_button_new", zxv_callback(button_new));
  zxv_export("gtk_button_new_with_label", zxv_callback(button_label));
  zxv_export("gtk_toggle_button_new", zxv_callback(toggle_new));
  zxv_export("gtk_toggle_button_new_with_label", zxv_callback(toggle_label));
  zxv_export("gtk_button_clicked", zxv_callback(click));
  zxv_export("gtk_adjustment_new", zxv_callback(adjustment_new));
  zxv_export("gtk_adjustment_configure", zxv_callback(configure));
  zxv_export("gtk_adjustment_set_value", zxv_callback(set_value));
  zxv_export("gtk_adjustment_clamp_page", zxv_callback(clamp_page));
  zxv_export("gtk_adjustment_get_minimum_increment", zxv_callback(minimum_increment));
  zxv_export("gtk_label_get_text", zxv_callback(text_of));
  zxv_export("gtk_label_set_text", zxv_callback(set_text));
  zxv_export("gtk_entry_get_text", zxv_callback(text_of));
  zxv_export("gtk_entry_set_text", zxv_callback(set_text));
  zxv_export("gtk_button_get_label", zxv_callback(text_of));
  zxv_export("gtk_button_set_label", zxv_callback(set_text));
  zxv_export("gtk_box_get_spacing", zxv_callback(get_spacing));
  zxv_export("gtk_box_set_spacing", zxv_callback(set_spacing));
  zxv_export("gtk_box_get_homogeneous", zxv_callback(get_homogeneous));
  zxv_export("gtk_box_set_homogeneous", zxv_callback(set_homogeneous));
  zxv_export("gtk_orientable_get_orientation", zxv_callback(get_orientation));
  zxv_export("gtk_orientable_set_orientation", zxv_callback(set_orientation));
  zxv_export("gtk_toggle_button_get_active", zxv_callback(get_active));
  zxv_export("gtk_toggle_button_set_active", zxv_callback(set_active));
  zxv_export("gtk_adjustment_get_lower", zxv_callback(get_lower));
  zxv_export("gtk_adjustment_set_lower", zxv_callback(set_lower));
  zxv_export("gtk_adjustment_get_upper", zxv_callback(get_upper));
  zxv_export("gtk_adjustment_set_upper", zxv_callback(set_upper));
  zxv_export("gtk_adjustment_get_value", zxv_callback(get_value));
  zxv_export("gtk_adjustment_get_page_size", zxv_callback(get_page_size));
  zxv_export("gtk_adjustment_set_page_size", zxv_callback(set_page_size));
  zxv_export("gtk_adjustment_get_page_increment", zxv_callback(get_page_increment));
  zxv_export("gtk_adjustment_set_page_increment", zxv_callback(set_page_increment));
  zxv_export("gtk_adjustment_get_step_increment", zxv_callback(get_step_increment));
  zxv_export("gtk_adjustment_set_step_increment", zxv_callback(set_step_increment));
  zxv_export("GTK_ORIENTATION_HORIZONTAL", zxv_number(0));
  zxv_export("GTK_ORIENTATION_VERTICAL", zxv_number(1));
  zxv_export("gtk_tree_path_new", zxv_callback(path_new));
  zxv_export("gtk_tree_path_new_first", zxv_callback(path_first));
  zxv_export("gtk_tree_path_copy", zxv_callback(path_copy));
  zxv_export("gtk_tree_path_get_indices", zxv_callback(path_copy));
  zxv_export("gtk_tree_path_get_depth", zxv_callback(path_depth));
  zxv_export("gtk_tree_path_new_from_indicesv", zxv_callback(path_indices));
  zxv_export("gtk_tree_path_new_from_string", zxv_callback(path_parse));
  zxv_export("gtk_tree_path_to_string", zxv_callback(path_string));
  zxv_export("gtk_tree_path_append_index", zxv_callback(path_append));
  zxv_export("gtk_tree_path_prepend_index", zxv_callback(path_prepend));
  zxv_export("gtk_tree_path_next", zxv_callback(path_next));
  zxv_export("gtk_tree_path_prev", zxv_callback(path_prev));
  zxv_export("gtk_tree_path_up", zxv_callback(path_up));
  zxv_export("gtk_tree_path_down", zxv_callback(path_down));
  zxv_export("gtk_tree_path_compare", zxv_callback(path_compare));
  zxv_export("gtk_tree_path_is_ancestor", zxv_callback(path_ancestor));
  zxv_export("gtk_tree_path_is_descendant", zxv_callback(path_descendant));
  zxv_export("gtk_tree_iter_copy", zxv_callback(iter_copy));
  zxv_export("gtk_tree_row_reference_new", zxv_callback(model_iter));
  zxv_export("gtk_tree_row_reference_copy", zxv_callback(iter_copy));
  zxv_export("gtk_tree_row_reference_get_path", zxv_callback(reference_path));
  zxv_export("gtk_tree_row_reference_get_model", zxv_callback(reference_model));
  zxv_export("gtk_tree_row_reference_valid", zxv_callback(reference_valid));
  zxv_export("gtk_tree_model_get_iter", zxv_callback(model_iter));
  zxv_export("gtk_tree_model_get_iter_from_string", zxv_callback(iter_from_string));
  zxv_export("gtk_tree_model_get_iter_first", zxv_callback(iter_first));
  zxv_export("gtk_tree_model_get_value", zxv_callback(model_value));
  zxv_export("gtk_tree_model_get_path", zxv_callback(model_path));
  zxv_export("gtk_tree_model_get_string_from_iter", zxv_callback(iter_string));
  zxv_export("gtk_tree_model_get_column_type", zxv_callback(column_type));
  zxv_export("gtk_tree_model_get_n_columns", zxv_callback(model_columns));
  zxv_export("gtk_tree_model_iter_children", zxv_callback(iter_children));
  zxv_export("gtk_tree_model_iter_n_children", zxv_callback(iter_count));
  zxv_export("gtk_tree_model_iter_nth_child", zxv_callback(iter_nth));
  zxv_export("gtk_tree_model_iter_has_child", zxv_callback(iter_has));
  zxv_export("gtk_tree_model_iter_parent", zxv_callback(iter_parent));
  zxv_export("gtk_tree_model_iter_previous", zxv_callback(iter_previous));
  zxv_export("gtk_tree_model_iter_next", zxv_callback(iter_next));
  zxv_export("gtk_tree_store_set_value", zxv_callback(store_set));
  zxv_export("gtk_tree_store_set_valuesv", zxv_callback(store_values));
  zxv_export("gtk_tree_store_iter_is_valid", zxv_callback(valid_iter));
  zxv_export("gtk_tree_store_remove", zxv_callback(store_remove));
  zxv_export("gtk_tree_store_clear", zxv_callback(store_clear));
  zxv_export("gtk_tree_store_swap", zxv_callback(store_swap));
  zxv_export("gtk_tree_store_append", zxv_callback(tree_append));
  zxv_export("gtk_tree_store_prepend", zxv_callback(tree_prepend));
  zxv_export("gtk_tree_store_reorder", zxv_callback(tree_reorder));
  zxv_export("gtk_list_store_set_value", zxv_callback(store_set));
  zxv_export("gtk_list_store_set_valuesv", zxv_callback(store_values));
  zxv_export("gtk_list_store_iter_is_valid", zxv_callback(valid_iter));
  zxv_export("gtk_list_store_remove", zxv_callback(store_remove));
  zxv_export("gtk_list_store_clear", zxv_callback(store_clear));
  zxv_export("gtk_list_store_swap", zxv_callback(store_swap));
  zxv_export("gtk_list_store_append", zxv_callback(list_append));
  zxv_export("gtk_list_store_prepend", zxv_callback(list_prepend));
  zxv_export("gtk_list_store_reorder", zxv_callback(list_reorder));
  zxv_export("gtk_tree_store_newv", zxv_callback(tree_store_new));
  zxv_export("gtk_tree_store_insert", zxv_callback(store_insert));
  zxv_export("gtk_tree_store_is_ancestor", zxv_callback(store_ancestor));
  zxv_export("gtk_tree_store_iter_depth", zxv_callback(iter_depth));
  zxv_export("gtk_list_store_newv", zxv_callback(list_new));
  zxv_export("gtk_list_store_insert", zxv_callback(list_insert));
  zxv_export("gtk_tree_view_new_with_model", zxv_callback(tree_with_model));
  zxv_export("gtk_tree_view_get_model", zxv_callback(view_model));
  zxv_export("gtk_tree_view_set_model", zxv_callback(bind_model));
  zxv_export("gtk_icon_view_new_with_model", zxv_callback(icon_with_model));
  zxv_export("gtk_icon_view_get_model", zxv_callback(view_model));
  zxv_export("gtk_icon_view_set_model", zxv_callback(bind_model));
  zxv_export("gtk_tree_view_expand_all", zxv_callback(expand_all));
  zxv_export("gtk_tree_view_collapse_all", zxv_callback(collapse_all));
  zxv_export("gtk_tree_view_expand_to_path", zxv_callback(expand_to));
  zxv_export("gtk_tree_view_expand_row", zxv_callback(expand_row));
  zxv_export("gtk_tree_view_collapse_row", zxv_callback(collapse_row));
  zxv_export("gtk_tree_view_row_expanded", zxv_callback(expanded_row));
  zxv_export("gtk_tree_selection_select_iter", zxv_callback(select_iter));
  zxv_export("gtk_tree_selection_unselect_iter", zxv_callback(unselect_iter));
  zxv_export("gtk_tree_selection_iter_is_selected", zxv_callback(selected_iter));
  zxv_export("GTK_TREE_MODEL_ITERS_PERSIST", zxv_number(1));
  zxv_export("GTK_TREE_MODEL_LIST_ONLY", zxv_number(2));
  zxv_export("gtk_tree_model_foreach", zxv_callback(model_foreach));
  zxv_export("gtk_tree_selection_selected_foreach", zxv_callback(selected_foreach));
  zxv_export("gtk_icon_view_selected_foreach", zxv_callback(icon_foreach));
  zxv_export("gtk_tree_path_get_indices_with_depth", zxv_callback(path_with_depth));
  zxv_export("gtk_tree_store_insert_before", zxv_callback(tree_before));
  zxv_export("gtk_tree_store_insert_after", zxv_callback(tree_after));
  zxv_export("gtk_tree_store_insert_with_valuesv", zxv_callback(tree_insert_values));
  zxv_export("gtk_tree_store_move_before", zxv_callback(move_before));
  zxv_export("gtk_tree_store_move_after", zxv_callback(move_after));
  zxv_export("gtk_tree_store_set_column_types", zxv_callback(column_types));
  zxv_export("gtk_list_store_insert_before", zxv_callback(list_before));
  zxv_export("gtk_list_store_insert_after", zxv_callback(list_after));
  zxv_export("gtk_list_store_insert_with_valuesv", zxv_callback(list_insert_values));
  zxv_export("gtk_list_store_move_before", zxv_callback(move_before));
  zxv_export("gtk_list_store_move_after", zxv_callback(move_after));
  zxv_export("gtk_list_store_set_column_types", zxv_callback(column_types));
  zxv_export("gtk_tree_view_column_new", zxv_callback(column_new));
  zxv_export("gtk_tree_view_column_get_title", zxv_callback(col_get_title));
  zxv_export("gtk_tree_view_column_set_title", zxv_callback(col_set_title));
  zxv_export("gtk_tree_view_column_get_alignment", zxv_callback(col_get_alignment));
  zxv_export("gtk_tree_view_column_set_alignment", zxv_callback(col_set_alignment));
  zxv_export("gtk_tree_view_column_get_visible", zxv_callback(col_get_visible));
  zxv_export("gtk_tree_view_column_set_visible", zxv_callback(col_set_visible));
  zxv_export("gtk_tree_view_column_get_expand", zxv_callback(col_get_expand));
  zxv_export("gtk_tree_view_column_set_expand", zxv_callback(col_set_expand));
  zxv_export("gtk_tree_view_column_get_resizable", zxv_callback(col_get_resizable));
  zxv_export("gtk_tree_view_column_set_resizable", zxv_callback(col_set_resizable));
  zxv_export("gtk_tree_view_column_get_sizing", zxv_callback(col_get_sizing));
  zxv_export("gtk_tree_view_column_set_sizing", zxv_callback(col_set_sizing));
  zxv_export("gtk_tree_view_column_get_clickable", zxv_callback(col_get_clickable));
  zxv_export("gtk_tree_view_column_set_clickable", zxv_callback(col_set_clickable));
  zxv_export("gtk_tree_view_column_get_reorderable", zxv_callback(col_get_reorderable));
  zxv_export("gtk_tree_view_column_set_reorderable", zxv_callback(col_set_reorderable));
  zxv_export("gtk_tree_view_column_get_sort_indicator",
             zxv_callback(col_get_sort_indicator));
  zxv_export("gtk_tree_view_column_set_sort_indicator",
             zxv_callback(col_set_sort_indicator));
  zxv_export("gtk_tree_view_column_get_sort_order", zxv_callback(col_get_sort_order));
  zxv_export("gtk_tree_view_column_set_sort_order", zxv_callback(col_set_sort_order));
  zxv_export("gtk_tree_view_column_get_sort_column_id",
             zxv_callback(col_get_sort_column_id));
  zxv_export("gtk_tree_view_column_set_sort_column_id",
             zxv_callback(col_set_sort_column_id));
  zxv_export("gtk_tree_view_column_get_min_width", zxv_callback(col_get_min_width));
  zxv_export("gtk_tree_view_column_set_min_width", zxv_callback(col_set_min_width));
  zxv_export("gtk_tree_view_column_get_max_width", zxv_callback(col_get_max_width));
  zxv_export("gtk_tree_view_column_set_max_width", zxv_callback(col_set_max_width));
  zxv_export("gtk_tree_view_column_get_fixed_width", zxv_callback(col_get_fixed_width));
  zxv_export("gtk_tree_view_column_set_fixed_width", zxv_callback(col_set_fixed_width));
  zxv_export("gtk_tree_view_column_get_spacing", zxv_callback(col_get_spacing));
  zxv_export("gtk_tree_view_column_set_spacing", zxv_callback(col_set_spacing));
  zxv_export("gtk_tree_view_column_get_tree_view", zxv_callback(col_get_tree_view));
  zxv_export("gtk_tree_view_column_get_widget", zxv_callback(col_get_widget));
  zxv_export("gtk_tree_view_column_set_widget", zxv_callback(col_set_widget));
  zxv_export("gtk_tree_view_get_n_columns", zxv_callback(n_columns));
  zxv_export("gtk_tree_view_get_column", zxv_callback(get_column));
  zxv_export("gtk_tree_view_get_columns", zxv_callback(column_list));
  zxv_export("gtk_tree_view_insert_column", zxv_callback(insert_column));
  zxv_export("gtk_tree_view_append_column", zxv_callback(append_column));
  zxv_export("gtk_tree_view_remove_column", zxv_callback(remove_column));
  zxv_export("gtk_tree_view_move_column_after", zxv_callback(move_column));
  zxv_export("gtk_tree_view_set_expander_column", zxv_callback(set_expander));
  zxv_export("gtk_tree_view_get_expander_column", zxv_callback(expander));
  zxv_export("gtk_tree_view_get_headers_visible", zxv_callback(headers));
  zxv_export("gtk_tree_view_set_headers_visible", zxv_callback(set_headers));
  zxv_export("gtk_tree_view_get_headers_clickable", zxv_callback(clickable_headers));
  zxv_export("gtk_tree_view_set_headers_clickable",
             zxv_callback(set_clickable_headers));
  zxv_export("gtk_tree_view_get_cursor", zxv_callback(cursor));
  zxv_export("gtk_tree_view_set_cursor", zxv_callback(tree_cursor));
  zxv_export("gtk_tree_view_set_cursor_on_cell", zxv_callback(set_cursor_cell));
  zxv_export("gtk_icon_view_set_cursor", zxv_callback(focus_icon));
  zxv_export("gtk_icon_view_get_cursor", zxv_callback(cursor));
  zxv_export("GTK_TREE_VIEW_COLUMN_GROW_ONLY", zxv_number(0));
  zxv_export("GTK_TREE_VIEW_COLUMN_AUTOSIZE", zxv_number(1));
  zxv_export("GTK_TREE_VIEW_COLUMN_FIXED", zxv_number(2));
  zxv_export("GTK_SORT_ASCENDING", zxv_number(0));
  zxv_export("GTK_SORT_DESCENDING", zxv_number(1));
  zxv_export("gtk_tree_sortable_get_sort_column_id", zxv_callback(sort_info));
  zxv_export("gtk_tree_sortable_set_sort_column_id", zxv_callback(set_sort));
  zxv_export("gtk_tree_sortable_set_sort_func", zxv_callback(register_compare));
  zxv_export("gtk_tree_sortable_set_default_sort_func", zxv_callback(default_compare));
  zxv_export("gtk_tree_view_column_clicked", zxv_callback(column_clicked));
  zxv_export("GTK_TREE_SORTABLE_DEFAULT_SORT_COLUMN_ID", zxv_number(-1));
  zxv_export("GTK_TREE_SORTABLE_UNSORTED_SORT_COLUMN_ID", zxv_number(-2));
  zxv_export("g_signal_connect", zxv_callback(signal_connect));
  zxv_export("g_signal_connect_after", zxv_callback(signal_after));
  zxv_export("g_signal_handler_is_connected", zxv_callback(connected));
  zxv_export("g_signal_handler_disconnect", zxv_callback(disconnect_handler));
  zxv_export("g_signal_handler_block", zxv_callback(signal_block));
  zxv_export("g_signal_handler_unblock", zxv_callback(signal_unblock));
  zxv_export("gtk_adjustment_changed", zxv_callback(adjustment_changed));
  zxv_export("gtk_adjustment_value_changed", zxv_callback(value_changed));
  zxv_export("gtk_toggle_button_toggled", zxv_callback(toggled));
  zxv_export("gtk_tree_sortable_sort_column_changed", zxv_callback(sort_changed));
  zxv_export("gtk_icon_view_item_activated", zxv_callback(item_activated));
  zxv_export("gtk_tree_view_row_activated", zxv_callback(row_activated));
  zxv_export("gtk_tree_model_row_changed", zxv_callback(row_changed));
  zxv_export("gtk_tree_model_row_inserted", zxv_callback(row_inserted));
  zxv_export("gtk_tree_model_row_deleted", zxv_callback(row_deleted));
  zxv_export("gtk_tree_model_row_has_child_toggled", zxv_callback(child_toggled));
  zxv_export("gtk_tree_model_rows_reordered", zxv_callback(rows_reordered));
  zxv_export("gtk_box_pack_start", zxv_callback(pack_start));
  zxv_export("gtk_box_pack_end", zxv_callback(pack_end));
  zxv_export("gtk_box_query_child_packing", zxv_callback(packing));
  zxv_export("gtk_box_set_child_packing", zxv_callback(set_packing));
  zxv_export("gtk_box_reorder_child", zxv_callback(reorder_child));
  zxv_export("gtk_container_get_border_width", zxv_callback(border));
  zxv_export("gtk_container_set_border_width", zxv_callback(set_border));
  zxv_export("gtk_bin_get_child", zxv_callback(bin_child));
  zxv_export("gtk_window_new", zxv_callback(window_new));
  zxv_export("gtk_window_set_title", zxv_callback(window_title));
  zxv_export("gtk_window_get_title", zxv_callback(get_title));
  zxv_export("gtk_window_get_window_type", zxv_callback(window_type));
  zxv_export("gtk_window_set_default_size", zxv_callback(default_size));
  zxv_export("gtk_window_get_default_size", zxv_callback(get_default_size));
  zxv_export("gtk_widget_get_preferred_width", zxv_callback(pref_width));
  zxv_export("gtk_widget_get_preferred_height", zxv_callback(pref_height));
  zxv_export("gtk_widget_get_preferred_size", zxv_callback(pref_size));
  zxv_export("gtk_widget_get_requisition", zxv_callback(requisition));
  zxv_export("gtk_widget_get_allocation", zxv_callback(bounds));
  zxv_export("gtk_widget_get_allocated_width", zxv_callback(alloc_width));
  zxv_export("gtk_widget_get_allocated_height", zxv_callback(alloc_height));
  zxv_export("gtk_widget_size_allocate", zxv_callback(allocate));
  zxv_export("gtk_widget_compute_expand", zxv_callback(expands));
  zxv_export("gtk_widget_activate", zxv_callback(activate));
  zxv_export("gtk_widget_queue_draw", zxv_callback(redraw));
  zxv_export("gtk3_set_intrinsic_size", zxv_callback(intrinsic));
  zxv_export("gtk3_render_widget", zxv_callback(render_widget));
  zxv_export("gtk3_render_window", zxv_callback(render_window));
  zxv_export("gtk_drawing_area_new", zxv_callback(drawing_area));
  zxv_export("gtk_widget_set_margin_start", zxv_callback(set_margin_start));
  zxv_export("gtk_widget_get_margin_start", zxv_callback(get_margin_start));
  zxv_export("gtk_widget_set_margin_end", zxv_callback(set_margin_end));
  zxv_export("gtk_widget_get_margin_end", zxv_callback(get_margin_end));
  zxv_export("gtk_widget_set_margin_top", zxv_callback(set_margin_top));
  zxv_export("gtk_widget_get_margin_top", zxv_callback(get_margin_top));
  zxv_export("gtk_widget_set_margin_bottom", zxv_callback(set_margin_bottom));
  zxv_export("gtk_widget_get_margin_bottom", zxv_callback(get_margin_bottom));
  zxv_export("gtk_widget_set_halign", zxv_callback(set_halign));
  zxv_export("gtk_widget_get_halign", zxv_callback(get_halign));
  zxv_export("gtk_widget_set_valign", zxv_callback(set_valign));
  zxv_export("gtk_widget_get_valign", zxv_callback(get_valign));
  zxv_export("gtk_widget_set_hexpand", zxv_callback(set_hexpand));
  zxv_export("gtk_widget_get_hexpand", zxv_callback(get_hexpand));
  zxv_export("gtk_widget_set_vexpand", zxv_callback(set_vexpand));
  zxv_export("gtk_widget_get_vexpand", zxv_callback(get_vexpand));
  zxv_export("GTK_ALIGN_FILL", zxv_number(0));
  zxv_export("GTK_ALIGN_START", zxv_number(1));
  zxv_export("GTK_ALIGN_END", zxv_number(2));
  zxv_export("GTK_ALIGN_CENTER", zxv_number(3));
  zxv_export("GTK_ALIGN_BASELINE", zxv_number(4));
  zxv_export("GTK_PACK_START", zxv_number(0));
  zxv_export("GTK_PACK_END", zxv_number(1));
  zxv_export("GTK_WINDOW_TOPLEVEL", zxv_number(0));
  zxv_export("GTK_WINDOW_POPUP", zxv_number(1));
  zxv_export("gtk_cell_renderer_text_new", zxv_callback(text_cell));
  zxv_export("gtk_cell_renderer_pixbuf_new", zxv_callback(image_cell));
  zxv_export("gtk_cell_renderer_toggle_new", zxv_callback(toggle_cell));
  zxv_export("gtk_cell_renderer_set_fixed_size", zxv_callback(fixed_cell));
  zxv_export("gtk_cell_renderer_get_fixed_size", zxv_callback(fixed_size));
  zxv_export("gtk_cell_renderer_set_padding", zxv_callback(cell_pad));
  zxv_export("gtk_cell_renderer_get_padding", zxv_callback(cell_padding));
  zxv_export("gtk_cell_layout_get_cells", zxv_callback(list_cells));
  zxv_export("gtk_cell_layout_pack_start", zxv_callback(cell_start));
  zxv_export("gtk_cell_layout_pack_end", zxv_callback(cell_end));
  zxv_export("gtk_cell_layout_reorder", zxv_callback(cell_reorder));
  zxv_export("gtk_cell_layout_clear", zxv_callback(clear_cells));
  zxv_export("gtk_cell_layout_add_attribute", zxv_callback(add_attr));
  zxv_export("gtk_cell_layout_clear_attributes", zxv_callback(clear_attrs));
  zxv_export("gtk_cell_layout_set_cell_data_func", zxv_callback(data_func));
  zxv_export("gtk_tree_view_column_pack_start", zxv_callback(cell_start));
  zxv_export("gtk_tree_view_column_pack_end", zxv_callback(cell_end));
  zxv_export("gtk_tree_view_column_clear", zxv_callback(clear_cells));
  zxv_export("gtk_tree_view_column_add_attribute", zxv_callback(add_attr));
  zxv_export("gtk_tree_view_column_clear_attributes", zxv_callback(clear_attrs));
  zxv_export("gtk_tree_view_column_set_cell_data_func", zxv_callback(data_func));
  zxv_export("gtk_tree_view_column_cell_set_cell_data", zxv_callback(apply_cells));
  zxv_export("gtk_tree_view_column_new_with_attributes", zxv_callback(with_attr));
  zxv_export("gtk_tree_view_column_get_width", zxv_callback(column_width));
  zxv_export("gtk_tree_view_column_get_x_offset", zxv_callback(column_offset));
  zxv_export("gtk_icon_view_get_item_row", zxv_callback(item_row));
  zxv_export("gtk_icon_view_get_item_column", zxv_callback(item_col));
  zxv_export("gtk_icon_view_set_text_column", zxv_callback(icon_text));
  zxv_export("gtk_icon_view_set_pixbuf_column", zxv_callback(icon_image));
  zxv_export("gtk_icon_view_get_visible_range", zxv_callback(visible_range));
  zxv_export("gtk_tree_view_get_visible_range", zxv_callback(visible_range));
  zxv_export("gtk_icon_view_get_text_column", zxv_callback(icon_get_text_column));
  zxv_export("gtk_icon_view_get_pixbuf_column", zxv_callback(icon_get_pixbuf_column));
  zxv_export("gtk_icon_view_get_columns", zxv_callback(icon_get_columns));
  zxv_export("gtk_icon_view_set_columns", zxv_callback(icon_set_columns));
  zxv_export("gtk_icon_view_get_item_width", zxv_callback(icon_get_item_width));
  zxv_export("gtk_icon_view_set_item_width", zxv_callback(icon_set_item_width));
  zxv_export("gtk_icon_view_get_margin", zxv_callback(icon_get_margin));
  zxv_export("gtk_icon_view_set_margin", zxv_callback(icon_set_margin));
  zxv_export("gtk_icon_view_get_row_spacing", zxv_callback(icon_get_row_spacing));
  zxv_export("gtk_icon_view_set_row_spacing", zxv_callback(icon_set_row_spacing));
  zxv_export("gtk_icon_view_get_column_spacing", zxv_callback(icon_get_column_spacing));
  zxv_export("gtk_icon_view_set_column_spacing", zxv_callback(icon_set_column_spacing));
  zxv_export("gtk_icon_view_get_spacing", zxv_callback(icon_get_spacing));
  zxv_export("gtk_icon_view_set_spacing", zxv_callback(icon_set_spacing));
  zxv_export("gtk_icon_view_set_activate_on_single_click",
             zxv_callback(renderer_set_singleClick));
  zxv_export("gtk_tree_view_set_activate_on_single_click",
             zxv_callback(renderer_set_singleClick));
  zxv_export("gtk_icon_view_scroll_to_path", zxv_callback(scroll_path));
  zxv_export("gtk_icon_view_get_activate_on_single_click",
             zxv_callback(renderer_get_singleClick));
  zxv_export("gtk_tree_view_get_activate_on_single_click",
             zxv_callback(renderer_get_singleClick));
  zxv_export("gtk_cell_renderer_set_visible", zxv_callback(renderer_set_visible));
  zxv_export("gtk_cell_renderer_get_visible", zxv_callback(renderer_get_visible));
  zxv_export("gtk_cell_renderer_set_sensitive", zxv_callback(renderer_set_sensitive));
  zxv_export("gtk_cell_renderer_get_sensitive", zxv_callback(renderer_get_sensitive));
  zxv_export("gtk_cell_renderer_toggle_set_active", zxv_callback(renderer_set_active));
  zxv_export("gtk_cell_renderer_toggle_get_active", zxv_callback(renderer_get_active));
  zxv_export("gtk_cell_renderer_toggle_set_activatable",
             zxv_callback(renderer_set_activatable));
  zxv_export("gtk_cell_renderer_toggle_get_activatable",
             zxv_callback(renderer_get_activatable));
}
