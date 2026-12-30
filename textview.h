// GtkTextView uses buffer coordinates. Paragraph ranges include the spacing
// above and below, while cursor rectangles cover just one display line.
static double api_text_view_get_border_window_size(Value v, double side) {
  return metric(record_field(v, zx("textBorders")), zxv_to_string(zx(side)));
}

static void api_text_view_set_border_window_size(Value v, double side, double size) {
  if (side >= 3 && side <= 6 && size >= 0) {
    Value key = zxv_to_string(zx(side));
    zx_set(record_field(v, zx("textBorders")), key, size);
    if (!size) {
      zx_set(record_field(v, zx("textWindows")), key, zx_null());
    }
    redraw(v);
  }
}

static Value api_text_view_get_window(Value v, double type) {
  if (!zxv_truth(zx_get(v, "realized")) || type < 1 || type > 6 ||
      (type > 2 && !api_text_view_get_border_window_size(v, type))) {
    return zx_null();
  }
  if (type == 1) {
    return zx_get(v, "nativeWindow");
  }
  Value window =
      record_field(record_field(v, zx("textWindows")), zxv_to_string(zx(type)));
  zx_set(window, "widget", v);
  zx_set(window, "textWindowType", type);
  return window;
}

static double api_text_view_get_window_type(Value v, Value window) {
  if (!zxv_truth(window)) {
    return 0;
  }
  if (zx_equal(window, zx_get(v, "nativeWindow"))) {
    return 1;
  }
  return zx_equal(zx_get(window, "widget"), v) ? metric(window, zx("textWindowType"))
                                               : 0;
}

static Value tv_adjustment(Value v, int vertical) {
  Value key = vertical ? zx("gtk_vadjustment") : zx("gtk_hadjustment"),
        a = zx_get(v, key);
  if (!zxv_truth(a)) {
    a = adjustment_new(0, 0, 0, 0, 0, 0);
    zx_set(v, key, a);
  }
  return a;
}

static Value api_text_view_get_hadjustment(Value v) {
  return tv_adjustment(v, 0);
}

static Value api_text_view_get_vadjustment(Value v) {
  return tv_adjustment(v, 1);
}

static Value api_text_view_get_visible_rect(Value v) {
  int allocated = zxv_truth(zx_get(v, "allocation"));
  double w = allocated ? alloc_width(v) - api_text_view_get_border_window_size(v, 3) -
                             api_text_view_get_border_window_size(v, 4)
                       : 200;
  double h = allocated ? alloc_height(v) - api_text_view_get_border_window_size(v, 5) -
                             api_text_view_get_border_window_size(v, 6)
                       : 200;
  return rect(metric(tv_adjustment(v, 0), zx("value")),
              metric(tv_adjustment(v, 1), zx("value")) -
                  api_text_view_get_top_margin(v),
              larger(1, w), larger(1, h));
}

static Value tv_coords(Value v, int type, double x, double y, int dir) {
  Value area = api_text_view_get_visible_rect(v);
  double dx = -metric(area, zx("x")), dy = -metric(area, zx("y"));
  if (zxv_truth(zx_get(v, "allocation"))) {
    if (type == 1 || type == 3) {
      dx += api_text_view_get_border_window_size(v, 3);
    }
    if (type == 1 || type == 5) {
      dy += api_text_view_get_border_window_size(v, 5);
    }
    if (type == 4) {
      dx -= metric(area, zx("width"));
    }
    if (type == 6) {
      dy -= metric(area, zx("height"));
    }
  }
  return zx_props("x", x + dir * dx, "y", y + dir * dy);
}

static Value api_text_view_buffer_to_window_coords(Value v, double type, double x,
                                                   double y) {
  return tv_coords(v, type, x, y, 1);
}

static Value api_text_view_window_to_buffer_coords(Value v, double type, double x,
                                                   double y) {
  return tv_coords(v, type, x, y, -1);
}

static Value api_text_view_get_default_attributes(Value v) {
  Value a = zx_props("editable", api_text_view_get_editable(v), "wrap_mode",
                     api_text_view_get_wrap_mode(v), "justification",
                     api_text_view_get_justification(v), "indent",
                     api_text_view_get_indent(v));
  zx_set(a, "left_margin", api_text_view_get_left_margin(v));
  zx_set(a, "right_margin", api_text_view_get_right_margin(v));
  zx_set(a, "pixels_above_lines", api_text_view_get_pixels_above_lines(v));
  zx_set(a, "pixels_below_lines", api_text_view_get_pixels_below_lines(v));
  zx_set(a, "pixels_inside_wrap", api_text_view_get_pixels_inside_wrap(v));
  zx_set(a, "tabs", api_text_view_get_tabs(v));
  return a;
}

// The portable renderer uses integer advances. Keep one cell per grapheme,
// including surrogate pairs, and let the shared Unicode module order the cells.
static int tv_advance(int c, int x, int mono) {
  if (c == 9) {
    return 64 - x % 64;
  }
  if (c == 8203 || c == 173) {
    return 0;
  }
  if ((c >= 0x2e80 && c <= 0xa4cf) || (c >= 0xac00 && c <= 0xd7a3) ||
      (c >= 0xd800 && c <= 0xdbff)) {
    return 16;
  }
  if (mono) {
    return 8;
  }
  if (c == 32 || c == 105 || c == 108 || c == 46 || c == 44) {
    return 4;
  }
  if (c == 109 || c == 119 || c == 87) {
    return 11;
  }
  return c >= 65 && c <= 90 ? 9 : 8;
}

static int tv_point(Value points, int i) {
  return zx_number(zx_get(points, i));
}

static Value tv_rows(Value v) {
  Value b = api_text_view_get_buffer(v), text = text_of(b), points = tm_breaks(b, 0),
        rows = zx_array();
  int n = zxv_length(points) - 1, wrap = api_text_view_get_wrap_mode(v),
      mono = zxv_truth(api_text_view_get_monospace(v));
  int left = api_text_view_get_left_margin(v), indent = api_text_view_get_indent(v),
      available = metric(api_text_view_get_visible_rect(v), zx("width")) - left -
                  api_text_view_get_right_margin(v) - 1;
  int above = api_text_view_get_pixels_above_lines(v),
      below = api_text_view_get_pixels_below_lines(v),
      gap = api_text_view_get_pixels_inside_wrap(v),
      lineHeight = zxv_truth(zx_get(v, "allocation")) ? 17 : 19;
  Value breaks = wrap > 1 ? tm_breaks(b, 3) : zx_array(), codes = zx_array();
  int unit = 0, scalar = 0;
  for (int i = 0; i < n; i++) {
    zxv_append(codes, zx(zxv_char_code(text, unit)));
    while (scalar < tv_point(points, i + 1)) {
      int c = zxv_char_code(text, unit);
      unit += c >= 55296 && c <= 56319 ? 2 : 1;
      scalar++;
    }
  }
  int first = 0, y = 0;
  while (first <= n) {
    int end = first, top = y, startRow = zxv_length(rows);
    while (end < n) {
      int c = tv_point(codes, end);
      if (c == 10 || c == 13 || c == 8233) {
        break;
      }
      end++;
    }
    int start = first;
    y += above;
    do {
      int offset = larger(0, start == first ? indent : -indent),
          limit = larger(1, available - offset), width = 0, last = -1, stop = start,
          hyphen = 0;
      Value widths = zx_array();
      while (stop < end) {
        int c = tv_point(codes, stop), advance = tm_hidden(b, tv_point(points, stop))
                                                     ? 0
                                                     : tv_advance(c, width, mono);
        if (stop > start && zxv_index(breaks, zx_get(points, stop), 0) >= 0) {
          last = stop;
        }
        if (wrap && stop > start && width + advance > limit && !tm_space(c)) {
          if (last > start) {
            stop = last;
            break;
          }
          if (wrap != 2) {
            if (stop > start + 1 && c > 64 && tv_point(codes, stop - 1) > 64 &&
                tm_word(text, tv_point(points, stop - 1)) &&
                tm_word(text, tv_point(points, stop)) && width + 8 > limit) {
              stop--;
              hyphen = 8;
            }
            break;
          }
        }
        zxv_append(widths, zx(advance));
        width += advance;
        stop++;
        if (c == 8232) {
          break;
        }
      }
      int a = tv_point(points, start), z = tv_point(points, stop), soft = stop < end;
      Value cells = zx_array(),
            order = zx_call(zx_import("ziran/text/standards.c", "visualOrder"),
                            character_slice(text, a, z), -1),
            indices = zx_array();
      for (int j = start; j < stop; j++) {
        int k = tv_point(points, j) - a;
        zx_set(indices, k, j);
      }
      width = 0;
      for (int j = 0; j < zxv_length(order); j++) {
        Value index = zx_get(indices, tv_point(order, j));
        if (!zxv_is_number(index)) {
          continue;
        }
        int k = zx_number(index), w = tv_point(widths, k - start);
        if (k == stop - 1 && soft) {
          w = tm_space(tv_point(codes, k)) ? 0 : w + hyphen;
        }
        if (w) {
          zxv_append(cells, zx_props("p", tv_point(points, k), "next",
                                     tv_point(points, k + 1), "x", width, "width", w));
          width += w;
        }
      }
      int align = api_text_view_get_justification(v), extra = larger(0, limit - width);
      int x = left + offset + (align == 1 ? extra : align == 2 ? extra / 2 : 0);
      Value row = rect(x, y, width, lineHeight);
      zx_set(row, "start", a);
      zx_set(row, "end", soft ? tv_point(points, stop - 1) : z);
      zx_set(row, "cells", cells);
      zx_set(row, "paragraph", tv_point(points, first));
      zx_set(row, "top", top);
      zxv_append(rows, row);
      y += lineHeight + (soft ? gap : below);
      start = stop;
    } while (start < end);
    for (int i = startRow; i < zxv_length(rows); i++) {
      zx_set(zx_get(rows, i), "bottom", y);
    }
    first = end + 1;
  }
  return rows;
}

static int tv_index(Value rows, int p) {
  int i = 0;
  while (i + 1 < zxv_length(rows) && metric(zx_get(rows, i + 1), zx("start")) <= p) {
    i++;
  }
  return i;
}

static Value tv_row(Value v, Value it) {
  Value rows = tv_rows(v);
  return zx_get(rows, tv_index(rows, api_text_iter_get_offset(it)));
}

static Value tv_move(Value v, Value it, int direction, int edge) {
  Value rows = tv_rows(v);
  int p = api_text_iter_get_offset(it), i = tv_index(rows, p), target = p;
  Value row = zx_get(rows, i);
  if (edge) {
    target = metric(row, direction > 0 ? zx("end") : zx("start"));
  } else if (direction > 0) {
    target = i + 1 < zxv_length(rows)
                 ? metric(zx_get(rows, i + 1), zx("start"))
                 : api_text_buffer_get_char_count(api_text_iter_get_buffer(it));
  } else if (i) {
    Value prev = zx_get(rows, i - 1);
    target = metric(prev, metric(prev, zx("paragraph")) == metric(row, zx("paragraph"))
                              ? zx("start")
                              : zx("end"));
  }
  api_text_iter_set_offset(it, target);
  return zx_bool(target != p && !zxv_truth(api_text_iter_is_end(it)));
}

static Value api_text_view_forward_display_line(Value v, Value it) {
  return tv_move(v, it, 1, 0);
}

static Value api_text_view_backward_display_line(Value v, Value it) {
  return tv_move(v, it, -1, 0);
}

static Value api_text_view_forward_display_line_end(Value v, Value it) {
  return tv_move(v, it, 1, 1);
}

static Value api_text_view_backward_display_line_start(Value v, Value it) {
  return tv_move(v, it, -1, 1);
}

static Value api_text_view_starts_display_line(Value v, Value it) {
  return zx_bool(metric(tv_row(v, it), zx("start")) == api_text_iter_get_offset(it));
}

static Value api_text_view_move_visually(Value v, Value it, double count) {
  Value rows = tv_rows(v), positions = zx_array();
  int p = api_text_iter_get_offset(it);
  for (int i = 0; i < zxv_length(rows); i++) {
    Value row = zx_get(rows, i), cells = zx_get(row, "cells");
    for (int j = 0; j < zxv_length(cells); j++) {
      zxv_append(positions, zx_get(zx_get(cells, j), "p"));
    }
    if (!zxv_length(cells) ||
        !zx_equal(zx_get(zx_get(cells, zxv_length(cells) - 1), "p"),
                  zx_get(row, "end"))) {
      zxv_append(positions, zx_get(row, "end"));
    }
  }
  int k = zxv_index(positions, zx(p), 0);
  if (k < 0) {
    return tm_motion(it, 0, count, 1);
  }
  int q = tv_point(positions, clamp(k + count, 0, zxv_length(positions) - 1));
  api_text_iter_set_offset(it, q);
  return zx_bool(q != p && !zxv_truth(api_text_iter_is_end(it)));
}

static Value api_text_view_get_iter_location(Value v, Value it) {
  Value row = tv_row(v, it), cells = zx_get(row, "cells");
  int p = api_text_iter_get_offset(it), x = metric(row, zx("x")), w = 0,
      dx = metric(row, zx("width"));
  for (int i = 0; i < zxv_length(cells); i++) {
    Value c = zx_get(cells, i);
    if (p >= metric(c, zx("p")) && p < metric(c, zx("next"))) {
      dx = metric(c, zx("x"));
      w = metric(c, zx("width"));
      break;
    }
  }
  return rect(x + dx, metric(row, zx("y")), w, metric(row, zx("height")));
}

static Value api_text_view_get_cursor_locations(Value v, Value it) {
  Value r = api_text_view_get_iter_location(
      v, zxv_truth(it) ? it : tm_cursor(api_text_view_get_buffer(v)));
  zx_set(r, "width", 0);
  return zx_props("strong", r, "weak", record_copy(r));
}

static Value api_text_view_get_line_yrange(Value v, Value it) {
  Value row = tv_row(v, it);
  int top = metric(row, zx("top"));
  if (!zxv_truth(zx_get(v, "allocation"))) {
    return zx_props("y", 0, "height", 0);
  }
  return zx_props("y", top, "height", metric(row, zx("bottom")) - top);
}

static Value tv_at_y(Value v, double y) {
  Value rows = tv_rows(v);
  int i = 0;
  while (i + 1 < zxv_length(rows)) {
    Value r = zx_get(rows, i), next = zx_get(rows, i + 1);
    double boundary = metric(next, zx("top"));
    if (boundary == metric(r, zx("top"))) {
      boundary = metric(next, zx("y")) - api_text_view_get_pixels_inside_wrap(v) / 2;
    }
    if (y < boundary) {
      break;
    }
    i++;
  }
  return zx_get(rows, i);
}

static Value api_text_view_get_line_at_y(Value v, double y) {
  Value row = tv_at_y(v, y);
  return zx_props("iter",
                  api_text_buffer_get_iter_at_offset(api_text_view_get_buffer(v),
                                                     metric(row, zx("paragraph"))),
                  "line_top", zx_get(row, "top"));
}

static Value tv_hit(Value v, double x, double y, int position) {
  Value row = tv_at_y(v, y), cells = zx_get(row, "cells"),
        b = api_text_view_get_buffer(v);
  x -= metric(row, zx("x"));
  int p = metric(row, zx("start")), trailing = 0;
  int inside =
      x >= 0 && x < metric(row, zx("width")) && y >= 0 && y < metric(row, zx("bottom"));
  if (y >= metric(row, zx("bottom"))) {
    p = api_text_buffer_get_char_count(b);
  } else {
    for (int i = 0; i < zxv_length(cells); i++) {
      Value c = zx_get(cells, i);
      int dx = metric(c, zx("x")), w = metric(c, zx("width"));
      p = metric(c, zx("p"));
      trailing = x - dx >= w / 2.0 && p < metric(row, zx("end"))
                     ? metric(c, zx("next")) - p
                     : 0;
      if (x < dx + w) {
        break;
      }
    }
  }
  Value it = api_text_buffer_get_iter_at_offset(b, p + (position ? 0 : trailing));
  zx_set(it, "inside", zx_bool(inside));
  if (position) {
    zx_set(it, "trailing", trailing);
  }
  return it;
}

static Value api_text_view_get_iter_at_location(Value v, double x, double y) {
  return tv_hit(v, x, y, 0);
}

static Value api_text_view_get_iter_at_position(Value v, double x, double y) {
  return tv_hit(v, x, y, 1);
}

static Value api_text_view_scroll_to_iter(Value v, Value it, double margin, Value align,
                                          double xa, double ya) {
  if (margin < 0 || margin >= 0.5 || xa < 0 || xa > 1 || ya < 0 || ya > 1) {
    return zx_bool(0);
  }
  Value rows = tv_rows(v), area = api_text_view_get_visible_rect(v),
        r = api_text_view_get_iter_location(v, it);
  double width = 0, top = api_text_view_get_top_margin(v);
  int changed = 0;
  for (int i = 0; i < zxv_length(rows); i++) {
    Value row = zx_get(rows, i);
    width = larger(width, metric(row, zx("x")) + metric(row, zx("width")));
  }
  for (int axis = 0; axis < 2; axis++) {
    Value a = tv_adjustment(v, axis), dim = axis ? zx("height") : zx("width");
    double extent = axis ? metric(zx_get(rows, zxv_length(rows) - 1), zx("bottom")) +
                               top + api_text_view_get_bottom_margin(v)
                         : width + 1 + api_text_view_get_right_margin(v);
    double size = metric(area, dim), pad = (int)(size * margin),
           start = metric(r, axis ? zx("y") : zx("x")) + (axis ? top : 0),
           length = axis ? metric(r, dim) : 1;
    double old = metric(a, zx("value")), target = old;
    if (zxv_truth(align)) {
      target = start - pad - (axis ? ya : xa) * (size - 2 * pad - length);
    } else if (start < old + pad) {
      target = start - pad;
    } else if (start + length > old + size - pad) {
      target = start + length - size + pad;
    }
    configure(a, target, 0, larger(extent, size), size / 10, size * 0.9, size);
    if (metric(a, zx("value")) != old) {
      changed = 1;
    }
  }
  if (changed) {
    redraw(v);
  }
  return zx_bool(changed);
}

static void api_text_view_scroll_to_mark(Value v, Value mark, double margin,
                                         Value align, double x, double y) {
  api_text_view_scroll_to_iter(
      v, api_text_buffer_get_iter_at_mark(api_text_view_get_buffer(v), mark), margin,
      align, x, y);
}

static void api_text_view_scroll_mark_onscreen(Value v, Value mark) {
  api_text_view_scroll_to_mark(v, mark, 0, zx_bool(0), 0, 0);
}

static Value tv_onscreen(Value v, Value mark, int cursor) {
  Value b = api_text_view_get_buffer(v), it = api_text_buffer_get_iter_at_mark(b, mark),
        r = api_text_view_get_iter_location(v, it),
        area = api_text_view_get_visible_rect(v);
  double x = metric(r, zx("x")), y = metric(r, zx("y")), left = metric(area, zx("x")),
         top = metric(area, zx("y"));
  Value target = tv_hit(v, clamp(x, left, left + metric(area, zx("width")) - 1),
                        clamp(y, top, top + metric(area, zx("height")) - 1), 0);
  if (zxv_truth(api_text_iter_equal(target, it))) {
    return zx_bool(0);
  }
  if (cursor) {
    api_text_buffer_place_cursor(b, target);
  } else {
    api_text_buffer_move_mark(b, mark, target);
  }
  return zx_bool(1);
}

static Value api_text_view_move_mark_onscreen(Value v, Value mark) {
  return tv_onscreen(v, mark, 0);
}

static Value api_text_view_place_cursor_onscreen(Value v) {
  return tv_onscreen(v, api_text_buffer_get_insert(api_text_view_get_buffer(v)), 1);
}

static void api_text_view_add_child_at_anchor(Value v, Value child, Value anchor) {
  if (zxv_truth(parent(child)) ||
      zxv_truth(api_text_child_anchor_get_deleted(anchor))) {
    return;
  }
  add_child(v, child);
  zx_set(child, "textAnchor", anchor);
  member_add(anchor, zx("widgets"), child);
}

static void api_text_view_move_child(Value v, Value child, double x, double y) {
  if (!zx_equal(parent(child), v) || !zxv_truth(zx_get(child, "textWindowType"))) {
    return;
  }
  zx_set(child, "x", x);
  zx_set(child, "y", y);
  allocate(child, rect(x, y, preferred(child, 0), preferred(child, 1)));
  redraw(v);
}

static void api_text_view_add_child_in_window(Value v, Value child, double type,
                                              double x, double y) {
  if (zxv_truth(parent(child)) || type < 1 || type > 6) {
    return;
  }
  add_child(v, child);
  zx_set(child, "textWindowType", type);
  api_text_view_move_child(v, child, x, y);
}
