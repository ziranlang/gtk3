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

static int mark_all(Value v, int state) {
  int changed = 0;
  for (int i = 0; i < count(v); i++) {
    if (zxv_truth(selected(v, i)) != state) {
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
  if (!valid(v, i) || mode(v) == 0 || zxv_truth(selected(v, i))) {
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
  if (zxv_truth(selected(v, i)) && (mode(v) != 2 || zxv_truth(zx_get(v, "tree")))) {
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

static void show(Value v) {
  if (!zxv_truth(zx_get(v, "visible"))) {
    zx_set(v, "visible", zx_bool(1));
    emit_signal(v, zx("show"));
  }
}

static void hide(Value v) {
  if (zxv_truth(zx_get(v, "visible"))) {
    zx_set(v, "visible", zx_bool(0));
    emit_signal(v, zx("hide"));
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
    if (zxv_truth(selected(v, i)) != state) {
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

static void add_child(Value v, Value child) {
  if (zx_equal(v, child) || zxv_truth(parent(child)) || zxv_truth(ancestor(v, child))) {
    return;
  }
  Value items = zx_get(v, "children");
  if ((zxv_truth(zx_get(v, "window")) || zxv_truth(zx_get(v, "button"))) &&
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
  return v;
}

static Value label_new(Value text) {
  Value v = widget();
  zx_set(v, "text", zxv_is_string(text) ? zxv_to_string(text) : zx(""));
  return v;
}

static Value text_of(Value v) {
  return zx_get(v, "text");
}

static void set_text(Value v, Value text) {
  if (zxv_is_string(text)) {
    if (zx_equal(text, text_of(v))) {
      return;
    }
    zx_set(v, "text", zxv_to_string(text));
    if (zxv_truth(zx_get(v, "entry"))) {
      emit_signal(v, zx("changed"));
    }
  }
}

static Value entry_new(void) {
  Value v = label_new(zx(""));
  zx_set(v, "entry", 1);
  return v;
}

static Value button_new(void) {
  Value v = widget();
  zx_set(v, "button", 1);
  zx_set(v, "text", zx_null());
  return v;
}

static Value toggle_new(void) {
  Value v = button_new();
  zx_set(v, "toggle", zx_bool(1));
  zx_set(v, "active", zx_bool(0));
  return v;
}

static void click(Value v) {
  if (zxv_truth(zx_get(v, "toggle"))) {
    zx_set(v, "active", zx_bool(!zxv_truth(zx_get(v, "active"))));
    toggled(v);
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
  return zx_number(zx_get(v, "orientation"));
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
#include "render.h"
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
extern double gtk_tree_model_get_flags(zx_value m);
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
extern zx_value gtk_tree_sortable_has_default_sort_func(zx_value m);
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
  zxv_export("gtk_accessible_get_widget", zxv_callback(accessible_widget));
  zxv_export("gtk_label_set_mnemonic_widget", zxv_callback(set_mnemonic_widget));
  zxv_export("gtk_label_get_mnemonic_widget", zxv_callback(mnemonic_widget));
  zxv_export("atk_object_get_name", zxv_callback(a_name));
  zxv_export("atk_object_set_name", zxv_callback(set_a_name));
  zxv_export("atk_object_get_description", zxv_callback(a_description));
  zxv_export("atk_object_set_description", zxv_callback(set_a_desc));
  zxv_export("atk_object_get_role", zxv_callback(a_role));
  zxv_export("atk_object_set_role", zxv_callback(set_a_role));
  zxv_export("atk_object_get_parent", zxv_callback(a_parent));
  zxv_export("atk_object_get_index_in_parent", zxv_callback(a_index));
  zxv_export("atk_object_get_n_accessible_children", zxv_callback(a_count));
  zxv_export("atk_object_ref_accessible_child", zxv_callback(a_child));
  zxv_export("atk_object_ref_state_set", zxv_callback(a_states));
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
  zxv_export("gtk_tree_model_get_flags", zxv_callback(model_flags));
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
  zxv_export("gtk_tree_sortable_has_default_sort_func", zxv_callback(has_default_sort));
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
