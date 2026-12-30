#ifndef GTK3_NAVIGATION_H
#define GTK3_NAVIGATION_H

// GTK extends icon selection over a rectangle of grid positions. Tree rows
// use the same calculation with one column.
static void select_target(Value v, int i, int ctrl, int shift) {
  if (mode(v) == 0) {
    return;
  }
  int anchor = metric(v, zx("anchor")),
      range = mode(v) == 3 && shift && valid(v, anchor);
  int across = larger(1, metric(v, zx("across"))), changed = 0;
  int toggle = ctrl && (mode(v) == 1 || mode(v) == 3);
  for (int j = 0; j < count(v); j++) {
    int old = zxv_truth(selected(v, j)),
        next = j == i ? (!toggle || !old) : (mode(v) == 3 && ctrl && old);
    if (range) {
      int a = anchor % across, b = i % across, x = j % across;
      if (((a <= x && x <= b) || (b <= x && x <= a)) &&
          j / across >= (anchor < i ? anchor : i) / across &&
          j / across <= (anchor > i ? anchor : i) / across) {
        next = 1;
      }
    }
    if (next != old && can_mark(v, j)) {
      zx_set(row(v, j), "selected", next);
      changed = 1;
    }
  }
  if (!range) {
    zx_set(v, "anchor", i);
  }
  if (changed) {
    selection_changed(v);
  }
}

static double clamp_axis(double x, double limit) {
  return x < 0 ? 0 : x > limit ? limit : x;
}

static int scroll_by(Value v, double dx, double dy) {
  double x = metric(v, zx("scrollX")), y = metric(v, zx("scrollY"));
  double nx = clamp_axis(x + dx, metric(v, zx("maxX"))),
         ny = clamp_axis(y + dy, metric(v, zx("maxY")));
  if (x == nx && y == ny) {
    return 0;
  }
  set_scroll(v, nx, ny, 0);
  return 1;
}

static double reveal_axis(double start, double size, double page, int align,
                          double ratio) {
  if (align) {
    return start - (page - size) * ratio;
  }
  if (start < 0) {
    return start;
  }
  return larger(0, start + size - page);
}

static void scroll_path(Value v, Value path, Value align, double ry, double rx) {
  int i = position_of(v, path);
  if (!valid(v, i) || ry < 0 || ry > 1 || rx < 0 || rx > 1) {
    return;
  }
  Value r = icon_rect(v, i, zx_null());
  if (!zxv_truth(r) || !zxv_truth(zx_get(v, "painted"))) {
    zx_set(v, "pendingScroll",
           zx_props("state", row(v, i), "align", align, "rx", rx, "ry", ry));
    return;
  }
  double dx = reveal_axis(metric(r, zx("x")), metric(r, zx("width")), alloc_width(v),
                          zxv_truth(align), rx);
  double dy = reveal_axis(metric(r, zx("y")), metric(r, zx("height")), alloc_height(v),
                          zxv_truth(align), ry);
  scroll_by(v, (int)(metric(v, zx("scrollX")) + dx) - metric(v, zx("scrollX")),
            (int)(metric(v, zx("scrollY")) + dy) - metric(v, zx("scrollY")));
}

static void focus_icon(Value v, Value path, Value cell, Value edit) {
  icon_cursor(v, path, cell, edit);
  scroll_path(v, path, zx_bool(0), 0, 0);
  invalidate_paint(v);
}

static Value grid_key(Value v, Value e) {
  if (!zxv_truth(is_sensitive(v)) || !zxv_truth(is_visible(v)) || !count(v)) {
    return zx_bool(0);
  }
  if (zxv_truth(active_editor(v)) || zx_equal(zx_get(e, "key"), "F2")) {
    return edit_key(v, e);
  }
  Value key = zx_get(e, "key"), focus = cursor(v);
  int ctrl = zxv_truth(zx_get(e, "ctrlKey")), shift = zxv_truth(zx_get(e, "shiftKey"));
  int i = zxv_truth(focus) ? position_of(v, zx_get(focus, "path")) : -1, n = count(v),
      across = larger(1, metric(v, zx("across"))), next = i;
  if (ctrl && (zx_equal(key, "a") || zx_equal(key, "A"))) {
    if (shift) {
      unselect_all(v);
    } else {
      select_all(v);
    }
    return zx_bool(1);
  }
  if (zx_equal(key, "Enter") && i >= 0) {
    item_activated(v, visible_path(v, i));
    redraw(v);
    return zx_bool(1);
  }
  if (zx_equal(key, " ") && i >= 0) {
    if (ctrl || mode(v) == 3) {
      select_target(v, i, 1, 0);
    } else {
      item_activated(v, visible_path(v, i));
    }
    redraw(v);
    return zx_bool(1);
  }
  if (zx_equal(key, "Home")) {
    next = 0;
  } else if (zx_equal(key, "End")) {
    next = n - 1;
  } else if (zx_equal(key, "ArrowRight")) {
    next = i + 1;
  } else if (zx_equal(key, "ArrowLeft")) {
    next = i - 1;
  } else if (zx_equal(key, "ArrowDown")) {
    next = i + across;
  } else if (zx_equal(key, "ArrowUp")) {
    next = i - across;
  } else if (zx_equal(key, "PageDown") || zx_equal(key, "PageUp")) {
    int step = zx_equal(key, "PageDown") ? across : -across;
    if (i >= 0) {
      Value area = icon_rect(v, i, zx_null());
      double y = metric(area, zx("y"));
      while (valid(v, next + step)) {
        Value r = icon_rect(v, next + step, zx_null());
        double d = metric(r, zx("y")) - y;
        if (next != i && (d > alloc_height(v) || d < -alloc_height(v))) {
          break;
        }
        next += step;
      }
    }
  } else {
    return zx_bool(0);
  }
  if (i < 0) {
    next = next < 0 ? n - 1 : 0;
  }
  if (!valid(v, next)) {
    return zx_bool(0);
  }
  focus_icon(v, visible_path(v, next), zx_null(), zx_bool(0));
  if (!ctrl) {
    select_target(v, next, 0, shift);
  } else {
    zx_set(v, "anchor", next);
  }
  return zx_bool(1);
}

static Value grid_wheel(Value v, Value e) {
  return zx_bool(zxv_truth(is_sensitive(v)) &&
                 scroll_by(v, metric(e, zx("deltaX")), metric(e, zx("deltaY"))));
}

static void grid_down(Value v, Value e) {
  if (!zxv_truth(is_sensitive(v)) || metric(e, zx("button")) != 0) {
    return;
  }
  Value b = zx_get(e, "box");
  if (!zxv_truth(b)) {
    b = bounds(v);
  }
  zx_set(v, "dragLeft", metric(b, zx("x")));
  zx_set(v, "dragTop", metric(b, zx("y")));
  double x = metric(e, zx("clientX")) - metric(v, zx("dragLeft")) +
             metric(v, zx("scrollX")),
         y = metric(e, zx("clientY")) - metric(v, zx("dragTop")) +
             metric(v, zx("scrollY"));
  if (zxv_truth(hit(v, x, y))) {
    return;
  }
  int ctrl = zxv_truth(zx_get(e, "ctrlKey"));
  if (mode(v) == 3) {
    begin_band(v, x, y, zx_bool(ctrl));
    zx_set(v, "bandX", x);
    zx_set(v, "bandY", y);
  } else if (!ctrl) {
    unselect_all(v);
  }
}

static void grid_move(Value v, Value e) {
  if (!zxv_truth(zx_get(v, "drag"))) {
    return;
  }
  double x = metric(e, zx("clientX")) - metric(v, zx("dragLeft")),
         y = metric(e, zx("clientY")) - metric(v, zx("dragTop"));
  scroll_by(v, x - clamp_axis(x, alloc_width(v)), y - clamp_axis(y, alloc_height(v)));
  x += metric(v, zx("scrollX"));
  y += metric(v, zx("scrollY"));
  zx_set(v, "bandX", x);
  zx_set(v, "bandY", y);
  update_band(v, x, y);
  invalidate_paint(v);
}

static void grid_cancel(Value v) {
  end_band(v);
  invalidate_paint(v);
}

static void grid_up(Value v, Value e) {
  grid_move(v, e);
  grid_cancel(v);
}

static void grid_input(Value v, Value props, Value nodes) {
  zx_set(props, "tabIndex", 0);
  zx_set(props, "onKeyDown", zx_bind(grid_key, v));
  zx_set(props, "onWheel", zx_bind(grid_wheel, v));
  zx_set(props, "onPointerDown", zx_bind(grid_down, v));
  zx_set(props, "onPointerMove", zx_bind(grid_move, v));
  zx_set(props, "onPointerUp", zx_bind(grid_up, v));
  zx_set(props, "onPointerCancel", zx_bind(grid_cancel, v));
  if (zxv_truth(zx_get(v, "drag"))) {
    double x = metric(v, zx("originX")), y = metric(v, zx("originY")),
           a = metric(v, zx("bandX")), b = metric(v, zx("bandY"));
    if (a != x && b != y) {
      Value style = zx_join(position_css((x < a ? x : a) - metric(v, zx("scrollX")),
                                         (y < b ? y : b) - metric(v, zx("scrollY")),
                                         a > x ? a - x : x - a, b > y ? b - y : y - b),
                            "pointer-events:none;border:1px solid "
                            "#3584e4;background-color:rgba(53,132,228,0.18);");
      zxv_append(nodes, zx_element("div", zx_props("style", style), zx_array()));
    }
  }
}
#endif
