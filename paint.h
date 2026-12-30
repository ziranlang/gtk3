#ifndef GTK3_PAINT_H
#define GTK3_PAINT_H

static Value position_css(double x, double y, double w, double h) {
  return zx_join("position:absolute;box-sizing:border-box;overflow:hidden;white-space:"
                 "nowrap;left:",
                 zxv_to_string(zx(x)), "px;top:", zxv_to_string(zx(y)),
                 "px;width:", zxv_to_string(zx(w)), "px;height:", zxv_to_string(zx(h)),
                 "px;line-height:", zxv_to_string(zx(h)), "px;");
}

#include "navigation.h"

// Event targets keep node identity across reorders. Ignore removed or rebound rows.
static void cell_click(Value target, Value event) {
  Value v = zx_get(target, "view"), state = zx_get(target, "state"),
        cell = zx_get(target, "cell"), column = zx_get(target, "column");
  if (!zxv_truth(is_sensitive(v)) || !zxv_truth(is_visible(v))) {
    return;
  }
  cancel_view_edit(v);
  refresh(v);
  int i = metric(state, zx("pos"));
  if (!valid(v, i) || !zx_equal(row(v, i), state)) {
    return;
  }
  Value path = visible_path(v, i);
  if (zxv_truth(zx_get(target, "expander"))) {
    if (zxv_truth(expanded_row(v, path))) {
      collapse_row(v, path);
    } else {
      expand_row(v, path, zx_bool(0));
    }
    redraw(v);
    return;
  }
  int ctrl = zxv_truth(event) && zxv_truth(zx_get(event, "ctrlKey")),
      shift = zxv_truth(event) && zxv_truth(zx_get(event, "shiftKey"));

  zx_set(v, "focusRow", state);
  zx_set(v, "focusColumn", column);
  zx_set(v, "focusCell", cell);
  select_target(v, i, ctrl, shift);
  if (!valid(v, i) || !zx_equal(row(v, i), state)) {
    redraw(v);
    return;
  }
  if (zxv_truth(cell) && zx_equal(zx_get(cell, "kind"), "active") &&
      zxv_truth(zx_get(target, "activatable"))) {
    dispatch(cell, zx("toggled"), 1, path_string(path), zx_null(), zx_null());
  } else if (zxv_truth(zx_get(v, "singleClick")) ||
             (zxv_truth(event) && metric(event, zx("detail")) == 2)) {
    if (zxv_truth(zx_get(v, "tree"))) {
      row_activated(v, path, column);
    } else {
      item_activated(v, path);
    }
  }
  redraw(v);
}

static void header_click(Value c) {
  Value v = col_get_tree_view(c);
  if (zxv_truth(v) && zxv_truth(is_sensitive(v))) {
    column_clicked(c);
    redraw(v);
  }
}

static void paint_pixbuf(Value kids, Value value, double w, double h) {
  if (zxv_truth(value)) {
    Value src = zxv_is_string(value) ? value : zx_get(value, "src");
    if (!zxv_is_string(value) && (zxv_is_number(zx_get(value, "__ziranResource")) ||
                                  zxv_is_number(zx_get(value, "__ziranImage")))) {
      src = value;
    }
    if (zxv_truth(src)) {
      double iw = zxv_is_string(value) ? h : metric(value, zx("width")),
             ih = zxv_is_string(value) ? h : metric(value, zx("height"));
      if (iw <= 0 || iw > w) {
        iw = w;
      }
      if (ih <= 0 || ih > h) {
        ih = h;
      }
      Value css =
          zx_join(position_css((int)((w - iw) / 2), (int)((h - ih) / 2), iw, ih),
                  "pointer-events:none;object-fit:contain;");
      zxv_append(kids,
                 zx_element("img", zx_props("src", src, "style", css), zx_array()));
    }
  }
}

static Value cell_node(Value v, Value state, Value column, Value cell, Value area,
                       int disclosure) {
  double x = metric(area, zx("x")), y = metric(area, zx("y")),
         w = metric(area, zx("width")), h = metric(area, zx("height"));
  int tree = zxv_truth(zx_get(v, "tree"));
  if (!tree) {
    x -= metric(v, zx("scrollX"));
    y -= metric(v, zx("scrollY"));
  } else {
    y += metric(v, zx("header"));
  }
  Value style = position_css(x, y, w, h), kids = zx_array(), props = zx_object();
  Value editor = active_editor(v);
  if (zxv_truth(editor) && zx_equal(zx_get(editor, "state"), state) &&
      zx_equal(zx_get(editor, "renderer"), cell)) {
    Value id = zx_get(editor, "inputId");
    if (!zxv_truth(id)) {
      Value root = top_level(v);
      double serial = metric(root, zx("editorSerial")) + 1;
      zx_set(root, "editorSerial", serial);
      id = zx_join("gtk3-edit-", zxv_to_string(zx(serial)));
      zx_set(editor, "inputId", id);
    }
    zx_set(props, "id", id);
    zx_set(props, "value", text_of(editor));
    zx_set(props, "style",
           zx_join(style, "border:1px solid "
                          "#3584e4;background-color:white;color:#222222;padding:1px;"));
    zx_set(props, "onInput", zx_bind(edit_input, editor));
    zx_set(props, "onSubmit", zx_bind(edit_submit, editor));
    zx_set(props, "onBlur", zx_bind(edit_blur, editor));
    if (zxv_truth(zx_get(editor, "focusPending")) &&
        zxv_truth(zx_get(top_level(v), "redraw"))) {
      zx_set(editor, "focusPending", 0);
      zxv_focus(id);
    }
    return zx_element("input", props, kids);
  }
  item_semantics(v, state, column, cell, disclosure, props);
  Value target = zx_props("view", v, "state", state, "cell", cell, "column", column,
                          "expander", disclosure);
  zx_set(props, "tabIndex", -1);
  zx_set(props, "onClick", zx_bind(cell_click, target));
  if (zxv_truth(zx_get(state, "selected"))) {
    style = zx_join(style, "background-color:#3584e4;color:#ffffff;");
  }
  if (!tree || disclosure) {
    style = zx_join(style, "text-align:center;");
  }
  if (disclosure) {
    zxv_append(kids,
               zxv_truth(expanded_row(v, visible_path(v, metric(state, zx("pos")))))
                   ? zx("▾")
                   : zx("▸"));
  } else if (zxv_truth(cell)) {
    Value kind = zx_get(cell, "kind"), value = zx_get(cell, kind);
    if (zx_equal(kind, "pixbuf")) {
      paint_pixbuf(kids, value, w, h);
    } else if (zx_equal(kind, "active")) {
      zx_set(target, "activatable",
             zxv_truth(zx_get(cell, "activatable")) &&
                 zxv_truth(zx_get(cell, "sensitive")));
      zxv_append(kids, zxv_truth(value) ? zx("☑") : zx("☐"));
    } else {
      if (tree) {
        style = zx_join(style, "padding-left:4px;");
      }
      if (!zx_equal(value, zx_null()) && !zx_equal(value, zxv_undefined())) {
        zxv_append(kids, zxv_to_string(value));
      }
    }
  }
  zx_set(props, "style", style);
  return zx_element("div", props, kids);
}

static void mark_visible(Value v, int i) {
  if (metric(v, zx("firstVisible")) < 0) {
    zx_set(v, "firstVisible", i);
  }
  zx_set(v, "lastVisible", i);
}

static double cell_extent(Value c, int vertical) {
  double n = metric(c, vertical ? zx("fixedH") : zx("fixedW"));
  if (n >= 0) {
    return n;
  }
  if (zx_equal(zx_get(c, "kind"), "pixbuf")) {
    Value image = zx_get(c, "pixbuf");
    if (zxv_truth(image) && !zxv_is_string(image)) {
      n = metric(image, vertical ? zx("height") : zx("width"));
      if (n > 0) {
        return n;
      }
    }
    return 24;
  }
  if (zx_equal(zx_get(c, "kind"), "active")) {
    return 20;
  }
  return vertical ? 19 + 2 * metric(c, zx("ypad"))
                  : 8 * zxv_length(zxv_to_string(zx_get(c, "text"))) +
                        2 * metric(c, zx("xpad"));
}

static void paint_icons(Value v, Value nodes) {
  Value cells = renderers(v), model = view_model(v);
  double pad = padding(v), margin = metric(v, zx("iconMargin")),
         gap = metric(v, zx("columnGap")), width = metric(v, zx("itemWidth"));
  if (width < 0) {
    width = 100;
  }
  double pitch = width + 2 * pad + gap;
  int across = metric(v, zx("iconColumns"));
  if (across <= 0) {
    across = larger(1, (int)((alloc_width(v) - 2 * margin + gap) / larger(1, pitch)));
  }
  zx_set(v, "across", across);
  double y = margin + pad;
  int n = count(v);
  for (int first = 0; first < n; first += across) {
    Value heights = zx_array();
    double total = 0;
    for (int j = 0; j < zxv_length(cells); j++) {
      Value c = zx_get(cells, j);
      double h = 0;
      for (int i = first; i < n && i < first + across; i++) {
        Value node = zx_get(row(v, i), "node");
        if (zx_equal(zx_get(c, "kind"), "pixbuf")) {
          Value col = zx_get(zx_get(c, "attributes"), "pixbuf");
          if (zxv_is_number(col)) {
            zx_set(c, "pixbuf", zx_get(zx_get(node, "data"), zx_number(col)));
          }
        }
        h = larger(h, cell_extent(c, 1));
      }
      zxv_append(heights, zx(h));
      total += h;
    }
    for (int i = first; i < n && i < first + across; i++) {
      Value state = row(v, i), areas = zx_array();
      double x = margin + pad + (i - first) * pitch, top = y;
      for (int j = 0; j < zxv_length(cells); j++) {
        Value cell = zx_get(cells, j);
        double h = zx_number(zx_get(heights, j));
        Value area = rect(x, top, width, h);
        zx_set(area, "renderer", cell);
        zxv_append(areas, area);
        top += h;
      }
      zx_set(state, "cells", areas);
    }
    y += total + 2 * pad + metric(v, zx("rowGap"));
  }
  zx_set(v, "maxY",
         larger(0, y - pad - metric(v, zx("rowGap")) + margin - alloc_height(v)));
  zx_set(
      v, "maxX",
      larger(0, 2 * margin + (across < n ? across : n) * pitch - gap - alloc_width(v)));
  scroll_by(v, 0, 0);
  Value pending = zx_get(v, "pendingScroll");
  if (zxv_truth(pending)) {
    zx_set(v, "pendingScroll", zx_null());
    int k = zxv_index(zx_get(v, "rows"), zx_get(pending, "state"), 0);
    if (k >= 0) {
      scroll_path(v, visible_path(v, k), zx_get(pending, "align"),
                  metric(pending, zx("ry")), metric(pending, zx("rx")));
    }
  }
  for (int i = 0; i < n; i++) {
    Value state = row(v, i), areas = zx_get(state, "cells");
    if (!row_overlaps(state, metric(v, zx("scrollX")), metric(v, zx("scrollY")),
                      alloc_width(v), alloc_height(v))) {
      continue;
    }
    mark_visible(v, i);
    apply_cells(v, model, iter_for(model, zx_get(state, "node")), zx_bool(0),
                zx_bool(0));
    for (int j = 0; j < zxv_length(areas); j++) {
      Value area = zx_get(areas, j), cell = zx_get(area, "renderer");
      if (!zxv_truth(zx_get(cell, "visible"))) {
        zx_set(area, "width", 0);
      } else {
        zxv_append(nodes, cell_node(v, state, zx_null(), cell, area, 0));
      }
    }
  }
}

static double column_width(Value c) {
  return metric(c, zx("actualWidth"));
}

static double column_offset(Value c) {
  return metric(c, zx("offset"));
}

static double tree_indent(Value v, Value col, Value path) {
  if (!zx_equal(col, expander(v)) || !zxv_truth(view_model(v)) ||
      model_flags(view_model(v)) != 1) {
    return 0;
  }
  int depth = path_depth(path);
  return (depth - 1) * metric(v, zx("gtk_level_indentation")) +
         (zxv_truth(control_get(v, zx("gtk_show_expanders"), zx_bool(1))) ? 16 * depth
                                                                          : 0);
}

#include "tree.h"

static void paint_tree(Value v, Value nodes) {
  Value cols = zx_array(), m = view_model(v);
  double w = alloc_width(v), h = alloc_height(v), head = zxv_truth(headers(v)) ? 25 : 0,
         needed = 0, height = 1;
  int expand = 0;
  zx_set(v, "header", head);
  for (int j = 0; j < n_columns(v); j++) {
    Value c = get_column(v, j);
    if (!zxv_truth(col_get_visible(c))) {
      continue;
    }
    zxv_append(cols, c);
    Value cells = renderers(c);
    double natural = 0;
    for (int k = 0; k < zxv_length(cells); k++) {
      Value cell = zx_get(cells, k);
      height = larger(height, cell_extent(cell, 1) + 2);
      natural += zx_equal(zx_get(cell, "kind"), "text") ? 100 : cell_extent(cell, 0);
    }
    double width = col_get_fixed_width(c);
    if (width < 0) {
      width = larger(natural + 4, 8 * zxv_length(col_get_title(c)) + 21);
    }
    width = larger(width, col_get_min_width(c));
    if (col_get_max_width(c) >= 0 && width > col_get_max_width(c)) {
      width = col_get_max_width(c);
    }
    zx_set(c, "actualWidth", width);
    needed += width;
    if (zxv_truth(col_get_expand(c))) {
      expand++;
    }
  }
  double extra = larger(0, w - needed), left = -metric(v, zx("scrollX"));
  int stretch = expand;
  for (int j = 0; j < zxv_length(cols); j++) {
    Value c = zx_get(cols, j);
    double width = column_width(c);
    if (expand && zxv_truth(col_get_expand(c))) {
      int add = extra / stretch;
      width += add;
      extra -= add;
      stretch--;
    } else if (!expand && j + 1 == zxv_length(cols)) {
      width += extra;
    }
    zx_set(c, "offset", left);
    zx_set(c, "actualWidth", width);
    left += width;
  }
  zx_set(v, "rowHeight", height);
  zx_set(v, "maxX", larger(0, needed - w));
  zx_set(v, "maxY", larger(0, height * count(v) - h + head));
  Value pending = zx_get(v, "pendingTree");
  if (zxv_truth(pending)) {
    zx_set(v, "pendingTree", zx_null());
    api_tree_view_scroll_to_cell(v, zx_get(pending, "path"), zx_get(pending, "column"),
                                 zx_get(pending, "align"), metric(pending, zx("ry")),
                                 metric(pending, zx("rx")));
  }
  for (int i = 0; i < count(v); i++) {
    Value state = row(v, i), node = zx_get(state, "node"), areas = zx_array();
    double top = i * height - metric(v, zx("scrollY"));
    int shown = top + height > 0 && top < h - head;
    int branch = zxv_length(zx_get(node, "kids")) > 0;
    for (int j = 0; j < zxv_length(cols); j++) {
      Value c = zx_get(cols, j);
      double x = column_offset(c), width = column_width(c);
      Value area = rect(x, top, width, height);
      zxv_append(areas, area);
      if (!shown || x + width <= 0 || x >= w) {
        continue;
      }
      mark_visible(v, i);
      Value path = visible_path(v, i);
      int lead = zx_equal(c, expander(v));
      apply_cells(c, m, iter_for(m, node), zx_bool(branch && lead),
                  expanded_row(v, path));
      zxv_append(nodes, cell_node(v, state, c, zx_null(), area, 0));
      double start = x, limit = x + width;
      if (lead && model_flags(m) == 1) {
        start += tree_indent(v, c, path);
        if (branch && zxv_truth(control_get(v, zx("gtk_show_expanders"), zx_bool(1)))) {
          zxv_append(nodes, cell_node(v, state, c, zx_null(),
                                      rect(start - 16, top, 16, height), 1));
        }
      }
      Value cells = renderers(c);
      int flexible = 0;
      double remaining = limit - start;
      for (int k = 0; k < zxv_length(cells); k++) {
        Value cell = zx_get(cells, k);
        if (!zxv_truth(zx_get(cell, "visible"))) {
          continue;
        }
        if (zxv_truth(zx_get(cell, "expand"))) {
          flexible++;
        } else {
          remaining -= cell_extent(cell, 0);
        }
        if (k) {
          remaining -= col_get_spacing(c);
        }
      }
      for (int k = 0; k < zxv_length(cells) && start < limit; k++) {
        Value cell = zx_get(cells, k);
        if (!zxv_truth(zx_get(cell, "visible"))) {
          continue;
        }
        double span = cell_extent(cell, 0);
        if (zxv_truth(zx_get(cell, "expand"))) {
          span = larger(1, (int)(remaining / flexible));
          remaining -= span;
          flexible--;
        }
        if (start + span > limit) {
          span = limit - start;
        }
        zx_set(cell, "paintX", start - x);
        zx_set(cell, "paintWidth", span);
        zxv_append(nodes,
                   cell_node(v, state, c, cell, rect(start, top, span, height), 0));
        start += span + col_get_spacing(c);
      }
    }
    zx_set(state, "cells", areas);
  }
  if (head) {
    for (int j = 0; j < zxv_length(cols); j++) {
      Value c = zx_get(cols, j);
      Value style = zx_join(position_css(column_offset(c), 0, column_width(c), head),
                            "background-color:#eeeeec;color:#2e3436;font-weight:bold;"
                            "padding-left:5px;border-bottom:1px solid #b6b6b3;");
      Value props = zx_props("style", style, "onClick", zx_bind(header_click, c),
                             "role", "columnheader", "aria-label", col_get_title(c));
      zxv_append(nodes, zx_element("div", props, zx_list(col_get_title(c))));
    }
  }
}

static Value paint_view(Value v, Value props) {
  Value nodes = zx_array();
  zx_set(v, "viewId", semantic_id(v));
  zx_set(v, "activeDescendant", zx_null());
  zx_set(props, "style",
         zx_join(zx_get(props, "style"), "overflow:hidden;background-color:#ffffff;"));
  zx_set(v, "firstVisible", -1);
  zx_set(v, "lastVisible", -1);
  zx_set(v, "painted", 1);
  observe_paint(view_model(v));
  observe_paint(v);
  Value e = active_editor(v);
  if (zxv_truth(e) && !editor_valid(e)) {
    cancel_view_edit(v);
  }
  if (zxv_truth(zx_get(v, "tree"))) {
    zx_set(props, "tabIndex", 0);
    zx_set(props, "onKeyDown", zx_bind(tree_key, v));
    paint_tree(v, nodes);
  } else {
    paint_icons(v, nodes);
    grid_input(v, props, nodes);
  }
  if (zxv_truth(zx_get(v, "activeDescendant"))) {
    zx_set(props, "aria-activedescendant", zx_get(v, "activeDescendant"));
  }
  return zx_element("div", props, nodes);
}
#endif
