// Reuse editing.h's character offsets and UTF-8 conversion. Intervals are
// half-open, in Unicode characters, and coalesced separately for each tag.
static Value tm_named(Value list, Value name) {
  for (int i = 0; i < zxv_length(list); i++) {
    Value item = zx_get(list, i);
    if (zx_equal(zx_get(item, "gtk_name"), name)) {
      return item;
    }
  }
  return zx_null();
}

static Value api_text_tag_table_lookup(Value table, Value name) {
  return tm_named(member_list(table, zx("tags")), name);
}

static double api_text_tag_table_get_size(Value table) {
  return zxv_length(member_list(table, zx("tags")));
}

static Value api_text_tag_table_add(Value table, Value tag) {
  Value name = zx_get(tag, "gtk_name");
  if (zxv_truth(zx_get(tag, "table")) ||
      (zxv_is_string(name) && zxv_truth(api_text_tag_table_lookup(table, name)))) {
    return zx_bool(0);
  }
  zx_set(tag, "table", table);
  zx_set(tag, "gtk_priority", api_text_tag_table_get_size(table));
  member_add(table, zx("tags"), tag);
  dispatch(table, zx("tag-added"), 1, tag, zx_null(), zx_null());
  return zx_bool(1);
}

static void api_text_tag_table_foreach(Value table, Value fn, Value data) {
  Value tags = member_copy(table, zx("tags"));
  for (int i = 0; i < zxv_length(tags); i++) {
    zx_call(fn, zx_get(tags, i), data);
  }
}

static void api_text_tag_changed(Value tag, Value size) {
  Value table = zx_get(tag, "table");
  if (zxv_truth(table)) {
    dispatch(table, zx("tag-changed"), 2, tag, size, zx_null());
  }
}

static void tm_span(Value spans, Value tag, int lo, int hi) {
  if (lo < hi) {
    zxv_append(spans, zx_props("tag", tag, "lo", lo, "hi", hi));
  }
}

static void tm_change(Value b, Value tag, int lo, int hi, int add) {
  if (lo >= hi) {
    return;
  }
  Value spans = member_list(b, zx("spans")), next = zx_array();
  for (int i = 0; i < zxv_length(spans); i++) {
    Value s = zx_get(spans, i), t = zx_get(s, "tag");
    int x = zx_number(zx_get(s, "lo")), y = zx_number(zx_get(s, "hi"));
    if ((zxv_truth(tag) && !zx_equal(t, tag)) || x > hi || y < lo) {
      zxv_append(next, s);
    } else if (add) {
      if (x < lo) {
        lo = x;
      }
      if (y > hi) {
        hi = y;
      }
    } else {
      tm_span(next, t, x, lo);
      tm_span(next, t, hi, y);
    }
  }
  if (add) {
    tm_span(next, tag, lo, hi);
    member_add(tag, zx("buffers"), b);
  }
  zx_set(b, "spans", next);
  invalidate_paint(b);
}

static void api_text_tag_table_remove(Value table, Value tag) {
  if (!zx_equal(table, zx_get(tag, "table"))) {
    return;
  }
  Value buffers = member_list(tag, zx("buffers"));
  for (int i = 0; i < zxv_length(buffers); i++) {
    Value b = zx_get(buffers, i);
    tm_change(b, tag, 0, api_text_buffer_get_char_count(b), 0);
  }
  zx_set(tag, "buffers", zx_array());
  zx_set(tag, "table", zx_null());
  member_remove(table, zx("tags"), tag);
  Value tags = zx_get(table, "tags");
  for (int i = 0; i < zxv_length(tags); i++) {
    zx_set(zx_get(tags, i), "gtk_priority", i);
  }
  dispatch(table, zx("tag-removed"), 1, tag, zx_null(), zx_null());
}

static void tm_apply(Value b, Value tag, Value a, Value end, int add) {
  if (!zx_equal(zx_get(tag, "table"), zx_get(b, "table"))) {
    return;
  }
  int x = api_text_iter_get_offset(a), y = api_text_iter_get_offset(end);
  tm_change(b, tag, x < y ? x : y, x < y ? y : x, add);
  dispatch(b, add ? zx("apply-tag") : zx("remove-tag"), 3, tag, a, end);
}

static void api_text_buffer_apply_tag(Value b, Value tag, Value a, Value end) {
  tm_apply(b, tag, a, end, 1);
}

static void api_text_buffer_remove_tag(Value b, Value tag, Value a, Value end) {
  tm_apply(b, tag, a, end, 0);
}

static void api_text_buffer_apply_tag_by_name(Value b, Value name, Value a, Value end) {
  Value tag = api_text_tag_table_lookup(zx_get(b, "table"), name);
  if (zxv_truth(tag)) {
    tm_apply(b, tag, a, end, 1);
  }
}

static void api_text_buffer_remove_tag_by_name(Value b, Value name, Value a,
                                               Value end) {
  Value tag = api_text_tag_table_lookup(zx_get(b, "table"), name);
  if (zxv_truth(tag)) {
    tm_apply(b, tag, a, end, 0);
  }
}

static void api_text_buffer_remove_all_tags(Value b, Value a, Value end) {
  int x = api_text_iter_get_offset(a), y = api_text_iter_get_offset(end);
  tm_change(b, zx_null(), x < y ? x : y, x < y ? y : x, 0);
}

// mode 0: coverage, 1: opening, 2: closing, 3: either edge.
static int tm_matches(Value b, int p, Value tag, int mode) {
  Value spans = member_list(b, zx("spans"));
  for (int i = 0; i < zxv_length(spans); i++) {
    Value s = zx_get(spans, i);
    if (zxv_truth(tag) && !zx_equal(zx_get(s, "tag"), tag)) {
      continue;
    }
    int x = zx_number(zx_get(s, "lo")), y = zx_number(zx_get(s, "hi"));
    if (mode == 0 ? (x <= p && p < y)
                  : ((mode != 2 && p == x) || (mode != 1 && p == y))) {
      return 1;
    }
  }
  return 0;
}

static Value tm_test(Value it, Value tag, int mode) {
  return zx_bool(tm_matches(api_text_iter_get_buffer(it), api_text_iter_get_offset(it),
                            tag, mode));
}

static Value api_text_iter_has_tag(Value it, Value tag) {
  return tm_test(it, tag, 0);
}

static Value api_text_iter_starts_tag(Value it, Value tag) {
  return tm_test(it, tag, 1);
}

static Value api_text_iter_begins_tag(Value it, Value tag) {
  return tm_test(it, tag, 1);
}

static Value api_text_iter_ends_tag(Value it, Value tag) {
  return tm_test(it, tag, 2);
}

static Value api_text_iter_toggles_tag(Value it, Value tag) {
  return tm_test(it, tag, 3);
}

static Value tm_tags(Value it, int mode) {
  Value b = api_text_iter_get_buffer(it),
        tags = member_list(zx_get(b, "table"), zx("tags")), out = zx_array();
  for (int i = 0; i < zxv_length(tags); i++) {
    Value t = zx_get(tags, i);
    if (zxv_truth(tm_test(it, t, mode))) {
      zxv_append(out, t);
    }
  }
  return out;
}

static Value api_text_iter_get_tags(Value it) {
  return tm_tags(it, 0);
}

static Value api_text_iter_get_toggled_tags(Value it, Value on) {
  return tm_tags(it, zxv_truth(on) ? 1 : 2);
}

static Value tm_toggle(Value it, Value tag, int dir) {
  Value b = api_text_iter_get_buffer(it);
  int n = api_text_buffer_get_char_count(b), p = api_text_iter_get_offset(it);
  int old = p;
  while (dir > 0 ? p < n : p > 0) {
    p += dir;
    if (tm_matches(b, p, tag, 3)) {
      break;
    }
  }
  api_text_iter_set_offset(it, p);
  return zx_bool(p < n && tm_matches(b, p, tag, 3) && p != old);
}

static Value api_text_iter_forward_to_tag_toggle(Value it, Value tag) {
  return tm_toggle(it, tag, 1);
}

static Value api_text_iter_backward_to_tag_toggle(Value it, Value tag) {
  return tm_toggle(it, tag, -1);
}

static Value tm_style(Value b, int p, Value key, Value initial) {
  Value spans = member_list(b, zx("spans"));
  int best = -1;
  for (int i = 0; i < zxv_length(spans); i++) {
    Value s = zx_get(spans, i);
    if (p < zx_number(zx_get(s, "lo")) || p >= zx_number(zx_get(s, "hi"))) {
      continue;
    }
    Value t = zx_get(s, "tag"), v = zx_get(t, key);
    int priority = api_text_tag_get_priority(t);
    if (priority > best && !zx_equal(v, zxv_undefined())) {
      initial = v;
      best = priority;
    }
  }
  return initial;
}

static Value api_text_iter_editable(Value it, Value def) {
  return tm_style(api_text_iter_get_buffer(it), api_text_iter_get_offset(it),
                  zx("gtk_editable"), def);
}

static Value api_text_iter_can_insert(Value it, Value def) {
  Value b = api_text_iter_get_buffer(it);
  int p = api_text_iter_get_offset(it);
  return zx_bool(zxv_truth(api_text_iter_editable(it, def)) ||
                 zxv_truth(p ? tm_style(b, p - 1, zx("gtk_editable"), def) : def));
}

static int tm_hidden(Value b, int p) {
  return zxv_truth(tm_style(b, p, zx("gtk_invisible"), zx_bool(0)));
}

static Value tm_object(Value b, int p) {
  Value objects = member_list(b, zx("embedded"));
  for (int i = 0; i < zxv_length(objects); i++) {
    Value obj = zx_get(objects, i);
    if (zx_number(zx_get(obj, "offset")) == p) {
      return obj;
    }
  }
  return zx_null();
}

static Value tm_extract(Value b, int x, int y, int visible, int text_only) {
  Value text = text_of(b), out = zx("");
  int start = x;
  for (int i = x; i < y; i++) {
    if ((visible && tm_hidden(b, i)) || (text_only && zxv_truth(tm_object(b, i)))) {
      if (start < i) {
        out = zx_join(out, character_slice(text, start, i));
      }
      start = i + 1;
    }
  }
  return zx_join(out, character_slice(text, start, y));
}

static Value tm_visible(Value b, int x, int y) {
  return tm_extract(b, x, y, 1, 0);
}

static Value api_text_iter_get_visible_text(Value a, Value end) {
  int x = api_text_iter_get_offset(a), y = api_text_iter_get_offset(end);
  return tm_extract(api_text_iter_get_buffer(a), x < y ? x : y, x < y ? y : x, 1, 1);
}

static Value api_text_buffer_get_slice(Value b, Value a, Value end, Value hidden) {
  int x = api_text_iter_get_offset(a), y = api_text_iter_get_offset(end);
  return tm_extract(b, x < y ? x : y, x < y ? y : x, !zxv_truth(hidden), 0);
}

static Value api_text_iter_get_slice(Value a, Value end) {
  return api_text_buffer_get_slice(api_text_iter_get_buffer(a), a, end, zx_bool(1));
}

static Value api_text_iter_get_visible_slice(Value a, Value end) {
  return api_text_buffer_get_slice(api_text_iter_get_buffer(a), a, end, zx_bool(0));
}

static Value api_text_mark_get_name(Value m) {
  return zx_get(m, "gtk_name");
}

static Value api_text_mark_get_left_gravity(Value m) {
  return zx_get(m, "gtk_left_gravity");
}

static Value api_text_mark_get_buffer(Value m) {
  return control_get(m, zx("buffer"), zx_null());
}

static Value api_text_mark_get_deleted(Value m) {
  return zx_bool(!zxv_truth(api_text_mark_get_buffer(m)));
}

static Value tm_mark(Value b, Value name, int p, Value left) {
  Value m = api_text_mark_new(name, left);
  zx_set(m, "buffer", b);
  zx_set(m, "offset", p);
  zxv_append(zx_get(b, "marks"), m);
  return m;
}

static void tm_init(Value b) {
  if (!zxv_truth(zx_get(b, "initMarks"))) {
    int n = api_text_buffer_get_char_count(b);
    tm_mark(b, zx("insert"), n, zx_bool(0));
    tm_mark(b, zx("selection_bound"), n, zx_bool(0));
    zx_set(b, "initMarks", zx_bool(1));
  }
}

static Value api_text_buffer_get_mark(Value b, Value name) {
  tm_init(b);
  return tm_named(zx_get(b, "marks"), name);
}

static Value api_text_buffer_get_insert(Value b) {
  return api_text_buffer_get_mark(b, zx("insert"));
}

static Value api_text_buffer_get_selection_bound(Value b) {
  return api_text_buffer_get_mark(b, zx("selection_bound"));
}

static Value api_text_buffer_get_iter_at_mark(Value b, Value m) {
  return api_text_buffer_get_iter_at_offset(b, zx_number(zx_get(m, "offset")));
}

static void tm_refresh(Value b);

static void api_text_buffer_move_mark(Value b, Value m, Value it) {
  if (zxv_truth(m) && zx_equal(api_text_mark_get_buffer(m), b)) {
    zx_set(m, "offset", api_text_iter_get_offset(it));
    dispatch(b, zx("mark-set"), 2, it, m, zx_null());
    tm_refresh(b);
  }
}

static void api_text_buffer_move_mark_by_name(Value b, Value name, Value it) {
  api_text_buffer_move_mark(b, api_text_buffer_get_mark(b, name), it);
}

static void api_text_buffer_add_mark(Value b, Value m, Value it) {
  tm_init(b);
  Value name = api_text_mark_get_name(m);
  if (zxv_truth(api_text_mark_get_buffer(m)) ||
      (zxv_is_string(name) && zxv_truth(api_text_buffer_get_mark(b, name)))) {
    return;
  }
  zx_set(m, "buffer", b);
  member_add(b, zx("marks"), m);
  api_text_buffer_move_mark(b, m, it);
}

static Value api_text_buffer_create_mark(Value b, Value name, Value it, Value left) {
  Value m = api_text_mark_new(name, left);
  api_text_buffer_add_mark(b, m, it);
  return zxv_truth(api_text_mark_get_buffer(m)) ? m : zx_null();
}

static void api_text_buffer_delete_mark(Value b, Value m) {
  if (!zxv_truth(m) || !zx_equal(b, api_text_mark_get_buffer(m)) ||
      zx_equal(m, api_text_buffer_get_insert(b)) ||
      zx_equal(m, api_text_buffer_get_selection_bound(b))) {
    return;
  }
  member_remove(b, zx("marks"), m);
  zx_set(m, "buffer", zx_null());
  emit_signal(m, zx("deleted"));
  dispatch(b, zx("mark-deleted"), 1, m, zx_null(), zx_null());
}

static void api_text_buffer_delete_mark_by_name(Value b, Value name) {
  api_text_buffer_delete_mark(b, api_text_buffer_get_mark(b, name));
}

static Value api_text_iter_get_marks(Value it) {
  Value b = api_text_iter_get_buffer(it), marks = zx_get(b, "marks"), out = zx_array();
  tm_init(b);
  for (int i = 0; i < zxv_length(marks); i++) {
    Value m = zx_get(marks, i);
    if (zx_number(zx_get(m, "offset")) == api_text_iter_get_offset(it)) {
      zxv_append(out, m);
    }
  }
  return out;
}

static void api_text_buffer_select_range(Value b, Value it, Value bound) {
  api_text_buffer_move_mark(b, api_text_buffer_get_insert(b), it);
  api_text_buffer_move_mark(b, api_text_buffer_get_selection_bound(b), bound);
}

static void api_text_buffer_place_cursor(Value b, Value it) {
  api_text_buffer_select_range(b, it, it);
}

static Value tm_cursor(Value b) {
  return api_text_buffer_get_iter_at_mark(b, api_text_buffer_get_insert(b));
}

static Value api_text_buffer_get_has_selection(Value b) {
  return zx_bool(!zx_equal(zx_get(api_text_buffer_get_insert(b), "offset"),
                           zx_get(api_text_buffer_get_selection_bound(b), "offset")));
}

static Value api_text_buffer_get_selection_bounds(Value b) {
  if (!zxv_truth(api_text_buffer_get_has_selection(b))) {
    return zx_null();
  }
  Value a = tm_cursor(b),
        end =
            api_text_buffer_get_iter_at_mark(b, api_text_buffer_get_selection_bound(b));
  api_text_iter_order(a, end);
  return zx_props("start", a, "end", end);
}

static int tm_shift(int p, int x, int removed, int added, int right) {
  if (p < x) {
    return p;
  }
  if (p > x + removed) {
    return p - removed + added;
  }
  return x + (right ? added : 0);
}

static void tm_edit(Value b, int start, int removed, int added) {
  Value objects = member_list(b, zx("embedded"));
  for (int i = zxv_length(objects) - 1; i >= 0; i--) {
    Value obj = zx_get(objects, i);
    int p = zx_number(zx_get(obj, "offset"));
    if (p >= start && p < start + removed) {
      zx_set(obj, "deleted", zx_bool(1));
      zxv_splice(objects, i, 1, zxv_undefined());
    } else if (p >= start) {
      zx_set(obj, "offset", p + added - removed);
    }
  }
  Value marks = zx_get(b, "marks");
  for (int i = 0; i < zxv_length(marks); i++) {
    Value m = zx_get(marks, i);
    zx_set(m, "offset",
           tm_shift(zx_number(zx_get(m, "offset")), start, removed, added,
                    !zxv_truth(api_text_mark_get_left_gravity(m))));
  }
  Value spans = member_list(b, zx("spans"));
  zx_set(b, "spans", zx_array());
  for (int i = 0; i < zxv_length(spans); i++) {
    Value s = zx_get(spans, i);
    int lo = tm_shift(zx_number(zx_get(s, "lo")), start, removed, added, 1),
        hi = tm_shift(zx_number(zx_get(s, "hi")), start, removed, added, 0);
    tm_change(b, zx_get(s, "tag"), lo, hi, 1);
  }
}

static void api_text_buffer_begin_user_action(Value b) {
  int n = zx_number(control_get(b, zx("actionsDepth"), zx(0)));
  zx_set(b, "actionsDepth", n + 1);
  if (!n) {
    emit_signal(b, zx("begin-user-action"));
  }
}

static void api_text_buffer_end_user_action(Value b) {
  int n = zx_number(control_get(b, zx("actionsDepth"), zx(0)));
  if (n > 0) {
    zx_set(b, "actionsDepth", n - 1);
  }
  if (n == 1) {
    emit_signal(b, zx("end-user-action"));
  }
}

static void api_text_buffer_insert_at_cursor(Value b, Value text, double len) {
  api_text_buffer_insert(b, tm_cursor(b), text, len);
}

static Value api_text_buffer_insert_interactive(Value b, Value it, Value text,
                                                double len, Value def) {
  if (!zxv_truth(api_text_iter_can_insert(it, def))) {
    return zx_bool(0);
  }
  api_text_buffer_begin_user_action(b);
  api_text_buffer_insert(b, it, text, len);
  api_text_buffer_end_user_action(b);
  return zx_bool(1);
}

static Value api_text_buffer_insert_interactive_at_cursor(Value b, Value text,
                                                          double len, Value def) {
  return api_text_buffer_insert_interactive(b, tm_cursor(b), text, len, def);
}

static Value api_text_buffer_delete_interactive(Value b, Value a, Value end,
                                                Value def) {
  api_text_iter_order(a, end);
  int x = api_text_iter_get_offset(a), y = api_text_iter_get_offset(end), changed = 0;
  api_text_buffer_begin_user_action(b);
  while (y > x) {
    if (!zxv_truth(tm_style(b, y - 1, zx("gtk_editable"), def))) {
      y--;
      continue;
    }
    int last = y;
    while (y > x && zxv_truth(tm_style(b, y - 1, zx("gtk_editable"), def))) {
      y--;
    }
    api_text_iter_set_offset(a, y);
    api_text_iter_set_offset(end, last);
    api_text_buffer_delete(b, a, end);
    changed = 1;
  }
  api_text_buffer_end_user_action(b);
  return zx_bool(changed);
}

static Value api_text_buffer_delete_selection(Value b, Value interactive, Value def) {
  Value sel = api_text_buffer_get_selection_bounds(b);
  if (!zxv_truth(sel)) {
    return zx_bool(0);
  }
  Value a = zx_get(sel, "start"), end = zx_get(sel, "end");
  if (zxv_truth(interactive)) {
    api_text_buffer_delete_interactive(b, a, end, def);
  } else {
    api_text_buffer_delete(b, a, end);
  }
  return zx_bool(1);
}

// GTK counts CRLF as two characters in a single paragraph delimiter.
static Value tm_lines(Value b) {
  Value text = text_of(b), lines = zx_list(0);
  int p = 0;
  for (int i = 0; i < zxv_length(text); i++) {
    int c = zxv_char_code(text, i);
    p++;
    if (c >= 55296 && c <= 56319 && i + 1 < zxv_length(text)) {
      int d = zxv_char_code(text, i + 1);
      if (d >= 56320 && d <= 57343) {
        i++;
      }
    }
    if (c == 10 || c == 8233 ||
        (c == 13 && (i + 1 == zxv_length(text) || zxv_char_code(text, i + 1) != 10))) {
      zxv_append(lines, zx(p));
    }
  }
  return lines;
}

static int tm_start(Value b, Value lines, int line) {
  if (line < 0 || line >= zxv_length(lines)) {
    return api_text_buffer_get_char_count(b);
  }
  return zx_number(zx_get(lines, line));
}

static double api_text_iter_get_line(Value it) {
  Value lines = tm_lines(api_text_iter_get_buffer(it));
  int i = 0;
  while (i + 1 < zxv_length(lines) &&
         zx_number(zx_get(lines, i + 1)) <= api_text_iter_get_offset(it)) {
    i++;
  }
  return i;
}

static int tm_first(Value it) {
  Value b = api_text_iter_get_buffer(it);
  return tm_start(b, tm_lines(b), api_text_iter_get_line(it));
}

static int tm_next(Value it) {
  Value b = api_text_iter_get_buffer(it);
  return tm_start(b, tm_lines(b), api_text_iter_get_line(it) + 1);
}

static Value api_text_buffer_get_iter_at_line(Value b, double line) {
  return api_text_buffer_get_iter_at_offset(b, tm_start(b, tm_lines(b), line));
}

static void api_text_iter_set_line(Value it, double line) {
  Value b = api_text_iter_get_buffer(it);
  api_text_iter_set_offset(it, tm_start(b, tm_lines(b), line));
}

static double api_text_iter_get_line_offset(Value it) {
  return api_text_iter_get_offset(it) - tm_first(it);
}

static double api_text_iter_get_chars_in_line(Value it) {
  return tm_next(it) - tm_first(it);
}

static double api_text_iter_get_bytes_in_line(Value it) {
  return utf8_extent(
      character_slice(text_of(api_text_iter_get_buffer(it)), tm_first(it), tm_next(it)),
      -1, 1);
}

static double api_text_iter_get_line_index(Value it) {
  return utf8_extent(character_slice(text_of(api_text_iter_get_buffer(it)),
                                     tm_first(it), api_text_iter_get_offset(it)),
                     -1, 1);
}

static double api_text_iter_get_visible_line_index(Value it) {
  return utf8_extent(tm_visible(api_text_iter_get_buffer(it), tm_first(it),
                                api_text_iter_get_offset(it)),
                     -1, 1);
}

static double api_text_iter_get_visible_line_offset(Value it) {
  return a_offset(tm_visible(api_text_iter_get_buffer(it), tm_first(it),
                             api_text_iter_get_offset(it)),
                  -1, 1);
}

static Value api_text_iter_starts_line(Value it) {
  return zx_bool(api_text_iter_get_line_offset(it) == 0);
}

static Value api_text_iter_ends_line(Value it) {
  int c = api_text_iter_get_char(it);
  if (c == 10 && api_text_iter_get_line_offset(it) > 0) {
    Value prev = api_text_iter_copy(it);
    api_text_iter_backward_char(prev);
    return zx_bool(api_text_iter_get_char(prev) != 13);
  }
  return zx_bool(!c || c == 10 || c == 13 || c == 8233);
}

static void tm_position(Value it, int count, int bytes, int visible) {
  Value b = api_text_iter_get_buffer(it);
  int p = tm_first(it), end = tm_next(it);
  while (p < end && count > 0) {
    if (!visible || !tm_hidden(b, p)) {
      count -= bytes ? utf8_extent(character_slice(text_of(b), p, p + 1), -1, 1) : 1;
    }
    p++;
  }
  api_text_iter_set_offset(it, p);
}

static void api_text_iter_set_line_offset(Value it, double n) {
  tm_position(it, n, 0, 0);
}

static void api_text_iter_set_line_index(Value it, double n) {
  tm_position(it, n, 1, 0);
}

static void api_text_iter_set_visible_line_offset(Value it, double n) {
  tm_position(it, n, 0, 1);
}

static void api_text_iter_set_visible_line_index(Value it, double n) {
  tm_position(it, n, 1, 1);
}

static Value api_text_buffer_get_iter_at_line_offset(Value b, double line, double n) {
  Value it = api_text_buffer_get_iter_at_line(b, line);
  if (!zxv_truth(api_text_iter_is_end(it))) {
    api_text_iter_set_line_offset(it, n);
  }
  return it;
}

static Value api_text_buffer_get_iter_at_line_index(Value b, double line, double n) {
  Value it = api_text_buffer_get_iter_at_line(b, line);
  if (!zxv_truth(api_text_iter_is_end(it))) {
    api_text_iter_set_line_index(it, n);
  }
  return it;
}

static Value tm_move_lines(Value it, int n, int visible) {
  Value b = api_text_iter_get_buffer(it), lines = tm_lines(b);
  int old = api_text_iter_get_offset(it), p = old, line = api_text_iter_get_line(it),
      dir = n > 0 ? 1 : -1;
  while (n) {
    line += dir;
    if (line < 0) {
      p = 0;
      break;
    }
    p = tm_start(b, lines, line);
    if (line >= zxv_length(lines)) {
      break;
    }
    if (visible) {
      int end = tm_start(b, lines, line + 1);
      while (p < end && tm_hidden(b, p)) {
        p++;
      }
      if (p == end) {
        continue;
      }
    }
    n -= dir;
  }
  api_text_iter_set_offset(it, p);
  return zx_bool(p != old && p < api_text_buffer_get_char_count(b));
}

static Value api_text_iter_forward_to_line_end(Value it) {
  if (zxv_truth(api_text_iter_ends_line(it))) {
    tm_move_lines(it, 1, 0);
  }
  while (!zxv_truth(api_text_iter_ends_line(it))) {
    api_text_iter_forward_char(it);
  }
  return zx_bool(!zxv_truth(api_text_iter_is_end(it)));
}

static Value api_text_iter_forward_line(Value it) {
  return tm_move_lines(it, 1, 0);
}

static Value api_text_iter_forward_lines(Value it, double n) {
  return tm_move_lines(it, n, 0);
}

static Value api_text_iter_forward_visible_line(Value it) {
  return tm_move_lines(it, 1, 1);
}

static Value api_text_iter_forward_visible_lines(Value it, double n) {
  return tm_move_lines(it, n, 1);
}

static Value api_text_iter_backward_line(Value it) {
  return tm_move_lines(it, -1, 0);
}

static Value api_text_iter_backward_lines(Value it, double n) {
  return tm_move_lines(it, -n, 0);
}

static Value api_text_iter_backward_visible_line(Value it) {
  return tm_move_lines(it, -1, 1);
}

static Value api_text_iter_backward_visible_lines(Value it, double n) {
  return tm_move_lines(it, -n, 1);
}

static Value api_text_buffer_create_tag(Value b, Value name, Value properties) {
  Value tag = api_text_tag_new(name);
  zx_set(tag, "attributes", properties);
  if (zxv_truth(properties)) {
    Value keys = zxv_property_keys(properties);
    for (int i = 0; i < zxv_length(keys); i++) {
      Value key = zx_get(keys, i);
      control_set(tag, zx_join(zx("gtk_"), key), zx_get(properties, key));
    }
  }
  return zxv_truth(api_text_tag_table_add(zx_get(b, "table"), tag)) ? tag : zx_null();
}

static void tm_insert_tags(Value b, Value it, Value text, int len, Value tags,
                           int names) {
  Value start = api_text_iter_copy(it);
  api_text_buffer_insert(b, it, text, len);
  for (int i = 0; i < zxv_length(tags); i++) {
    Value tag = zx_get(tags, i);
    if (names) {
      api_text_buffer_apply_tag_by_name(b, tag, start, it);
    } else {
      api_text_buffer_apply_tag(b, tag, start, it);
    }
  }
}

static void api_text_buffer_insert_with_tags(Value b, Value it, Value text, double len,
                                             Value tags) {
  tm_insert_tags(b, it, text, len, tags, 0);
}

static void api_text_buffer_insert_with_tags_by_name(Value b, Value it, Value text,
                                                     double len, Value names) {
  tm_insert_tags(b, it, text, len, names, 1);
}

static void api_text_buffer_insert_range(Value b, Value it, Value a, Value end) {
  Value src = api_text_iter_get_buffer(a);
  if (!zx_equal(zx_get(src, "table"), zx_get(b, "table"))) {
    return;
  }
  Value spans = member_copy(src, zx("spans"));
  int x = api_text_iter_get_offset(a), y = api_text_iter_get_offset(end),
      p = api_text_iter_get_offset(it);
  if (x > y) {
    int tmp = x;
    x = y;
    y = tmp;
  }
  api_text_buffer_insert(b, it, character_slice(text_of(src), x, y), -1);
  for (int i = 0; i < zxv_length(spans); i++) {
    Value s = zx_get(spans, i);
    int lo = zx_number(zx_get(s, "lo")), hi = zx_number(zx_get(s, "hi"));
    tm_change(b, zx_get(s, "tag"), p + (lo > x ? lo : x) - x, p + (hi < y ? hi : y) - x,
              1);
  }
}

static Value api_text_buffer_insert_range_interactive(Value b, Value it, Value a,
                                                      Value end, Value def) {
  if (!zxv_truth(api_text_iter_can_insert(it, def))) {
    return zx_bool(0);
  }
  api_text_buffer_begin_user_action(b);
  api_text_buffer_insert_range(b, it, a, end);
  api_text_buffer_end_user_action(b);
  return zx_bool(1);
}

// Scalar boundaries are supplied by the shared Unicode implementation. Keep
// GTK's directional movement and visible-character filtering in the adapter.
static Value tm_breaks(Value b, int mode) {
  return zx_call(zx_import("ziran/text/standards.c", "boundaries"), text_of(b), mode);
}

static int tm_space(int c) {
  return (c >= 9 && c <= 13) || c == 32 || c == 160 || c == 5760 ||
         (c >= 8192 && c <= 8202) || c == 8232 || c == 8233 || c == 8239 || c == 8287 ||
         c == 12288;
}

static int tm_code(Value text, int p) {
  return zxv_char_code(text, a_offset(text, p, 0));
}

static int tm_word(Value text, int p) {
  int c = tm_code(text, p);
  if (c < 128) {
    return (c >= 48 && c <= 57) || (c >= 65 && c <= 90) || (c >= 97 && c <= 122);
  }
  if (tm_space(c)) {
    return 0;
  }
  // Test whether Unicode joins this scalar to an adjacent letter or digit.
  Value sample = zx_join(zx("a"), character_slice(text, p, p + 1));
  Value breaks = zx_call(zx_import("ziran/text/standards.c", "boundaries"), sample, 1);
  return zxv_length(breaks) == 2 || (c >= 0x3400 && c <= 0x9fff) ||
         (c >= 0x3040 && c <= 0x30ff);
}

static Value tm_segments(Value b, int mode) {
  Value breaks = tm_breaks(b, mode), text = text_of(b), out = zx_array();
  for (int i = 1; i < zxv_length(breaks); i++) {
    int x = zx_number(zx_get(breaks, i - 1)), y = zx_number(zx_get(breaks, i));
    if (mode == 1) {
      if (!tm_word(text, x)) {
        continue;
      }
    } else {
      while (x < y && tm_space(tm_code(text, x))) {
        x++;
      }
      while (y > x && tm_space(tm_code(text, y - 1))) {
        y--;
      }
    }
    if (x < y) {
      zxv_append(out, zx_props("start", x, "end", y));
    }
  }
  return out;
}

static Value tm_boundary(Value it, int mode, int edge) {
  Value segments = tm_segments(api_text_iter_get_buffer(it), mode);
  int p = api_text_iter_get_offset(it);
  for (int i = 0; i < zxv_length(segments); i++) {
    Value s = zx_get(segments, i);
    int x = zx_number(zx_get(s, "start")), y = zx_number(zx_get(s, "end"));
    if (edge < 0 ? p == x : edge > 0 ? p == y : p >= x && p < y) {
      return zx_bool(1);
    }
  }
  return zx_bool(0);
}

static Value api_text_iter_is_cursor_position(Value it) {
  return zx_bool(zxv_index(tm_breaks(api_text_iter_get_buffer(it), 0),
                           zx(api_text_iter_get_offset(it)), 0) >= 0);
}

static Value tm_motion(Value it, int mode, int n, int visible) {
  Value b = api_text_iter_get_buffer(it),
        points = mode ? tm_segments(b, mode) : tm_breaks(b, 0);
  int dir = n > 0 ? 1 : -1, p = api_text_iter_get_offset(it), old = p,
      last = api_text_buffer_get_char_count(b);
  for (int i = dir > 0 ? 0 : zxv_length(points) - 1;
       n && i >= 0 && i < zxv_length(points); i += dir) {
    Value item = zx_get(points, i);
    int q = zx_number(mode ? zx_get(item, dir > 0 ? "end" : "start") : item);
    if ((dir > 0 ? q <= p : q >= p) || (visible && tm_hidden(b, q))) {
      continue;
    }
    p = q;
    n -= dir;
  }
  if (n && !mode) {
    p = dir > 0 ? last : 0;
  }
  api_text_iter_set_offset(it, p);
  return zx_bool(p != old && p < last);
}

static Value api_text_iter_forward_cursor_position(Value it) {
  return tm_motion(it, 0, 1, 0);
}

static Value api_text_iter_forward_cursor_positions(Value it, double n) {
  return tm_motion(it, 0, n, 0);
}

static Value api_text_iter_forward_visible_cursor_position(Value it) {
  return tm_motion(it, 0, 1, 1);
}

static Value api_text_iter_forward_visible_cursor_positions(Value it, double n) {
  return tm_motion(it, 0, n, 1);
}

static Value api_text_iter_backward_cursor_position(Value it) {
  return tm_motion(it, 0, -1, 0);
}

static Value api_text_iter_backward_cursor_positions(Value it, double n) {
  return tm_motion(it, 0, -n, 0);
}

static Value api_text_iter_backward_visible_cursor_position(Value it) {
  return tm_motion(it, 0, -1, 1);
}

static Value api_text_iter_backward_visible_cursor_positions(Value it, double n) {
  return tm_motion(it, 0, -n, 1);
}

static Value api_text_iter_starts_word(Value it) {
  return tm_boundary(it, 1, -1);
}

static Value api_text_iter_ends_word(Value it) {
  return tm_boundary(it, 1, 1);
}

static Value api_text_iter_inside_word(Value it) {
  return tm_boundary(it, 1, 0);
}

static Value api_text_iter_forward_word_end(Value it) {
  return tm_motion(it, 1, 1, 0);
}

static Value api_text_iter_forward_word_ends(Value it, double n) {
  return tm_motion(it, 1, n, 0);
}

static Value api_text_iter_forward_visible_word_end(Value it) {
  return tm_motion(it, 1, 1, 1);
}

static Value api_text_iter_forward_visible_word_ends(Value it, double n) {
  return tm_motion(it, 1, n, 1);
}

static Value api_text_iter_backward_word_start(Value it) {
  return tm_motion(it, 1, -1, 0);
}

static Value api_text_iter_backward_word_starts(Value it, double n) {
  return tm_motion(it, 1, -n, 0);
}

static Value api_text_iter_backward_visible_word_start(Value it) {
  return tm_motion(it, 1, -1, 1);
}

static Value api_text_iter_backward_visible_word_starts(Value it, double n) {
  return tm_motion(it, 1, -n, 1);
}

static Value api_text_iter_starts_sentence(Value it) {
  return tm_boundary(it, 2, -1);
}

static Value api_text_iter_ends_sentence(Value it) {
  return tm_boundary(it, 2, 1);
}

static Value api_text_iter_inside_sentence(Value it) {
  return tm_boundary(it, 2, 0);
}

static Value api_text_iter_forward_sentence_end(Value it) {
  return tm_motion(it, 2, 1, 0);
}

static Value api_text_iter_forward_sentence_ends(Value it, double n) {
  return tm_motion(it, 2, n, 0);
}

static Value api_text_iter_backward_sentence_start(Value it) {
  return tm_motion(it, 2, -1, 0);
}

static Value api_text_iter_backward_sentence_starts(Value it, double n) {
  return tm_motion(it, 2, -n, 0);
}

static Value api_text_buffer_backspace(Value b, Value it, Value interactive,
                                       Value def) {
  Value prev = api_text_iter_copy(it);
  if (!zxv_truth(api_text_iter_backward_cursor_position(prev))) {
    return zx_bool(0);
  }
  if (zxv_truth(interactive)) {
    return api_text_buffer_delete_interactive(b, prev, it, def);
  }
  api_text_buffer_delete(b, prev, it);
  return zx_bool(1);
}

static Value tm_find(Value it, Value fn, Value data, Value limit, int dir) {
  int stop = zxv_truth(limit) ? api_text_iter_get_offset(limit)
             : dir > 0 ? api_text_buffer_get_char_count(api_text_iter_get_buffer(it))
                       : 0;
  while (dir > 0 ? api_text_iter_get_offset(it) < stop
                 : api_text_iter_get_offset(it) > stop) {
    api_text_iter_forward_chars(it, dir);
    if (zxv_truth(api_text_iter_is_end(it))) {
      break;
    }
    if (zxv_truth(zx_call(fn, api_text_iter_get_char(it), data))) {
      return zx_bool(1);
    }
  }
  return zx_bool(0);
}

static Value api_text_iter_forward_find_char(Value it, Value fn, Value data,
                                             Value limit) {
  return tm_find(it, fn, data, limit, 1);
}

static Value api_text_iter_backward_find_char(Value it, Value fn, Value data,
                                              Value limit) {
  return tm_find(it, fn, data, limit, -1);
}

static Value tm_fold(Value text) {
  Value transform = zx_import("ziran/text/standards.c", "transform");
  return zx_call(transform, zx_call(transform, text, 4), 0);
}

static Value tm_search(Value it, Value needle, int flags, Value limit, int dir) {
  Value b = api_text_iter_get_buffer(it), text = text_of(b);
  int n = api_text_buffer_get_char_count(b), p = api_text_iter_get_offset(it),
      stop = zxv_truth(limit) ? api_text_iter_get_offset(limit)
             : dir > 0        ? n
                              : 0,
      lo = dir > 0 ? p : stop, hi = dir > 0 ? stop : p;
  if (!zxv_length(needle)) {
    int q = p + dir;
    if (q <= lo || q >= hi) {
      return zx_null();
    }
    return zx_props("start", api_text_buffer_get_iter_at_offset(b, q), "end",
                    api_text_buffer_get_iter_at_offset(b, q));
  }
  if (flags & 4) {
    needle = tm_fold(needle);
  }
  for (int x = dir > 0 ? lo : hi - 1; x >= lo && x < hi; x += dir) {
    if (((flags & 1) && tm_hidden(b, x)) ||
        ((flags & 2) && zxv_truth(tm_object(b, x)))) {
      continue;
    }
    Value part = zx("");
    for (int y = x; y < hi; y++) {
      if (((flags & 1) && tm_hidden(b, y)) ||
          ((flags & 2) && zxv_truth(tm_object(b, y)))) {
        continue;
      }
      part = zx_join(part, character_slice(text, y, y + 1));
      Value match = (flags & 4) ? tm_fold(part) : part;
      if (zx_equal(match, needle)) {
        return zx_props("start", api_text_buffer_get_iter_at_offset(b, x), "end",
                        api_text_buffer_get_iter_at_offset(b, y + 1));
      }
      if (zxv_length(match) >= zxv_length(needle)) {
        break;
      }
    }
  }
  return zx_null();
}

static Value api_text_iter_forward_search(Value it, Value needle, double flags,
                                          Value limit) {
  return tm_search(it, needle, flags, limit, 1);
}

static Value api_text_iter_backward_search(Value it, Value needle, double flags,
                                           Value limit) {
  return tm_search(it, needle, flags, limit, -1);
}

// Keep the replacement character in slices. A literal U+FFFC has no record
// and therefore also survives get_text and GTK_TEXT_SEARCH_TEXT_ONLY.
static Value api_text_child_anchor_new(void) {
  return zx_props("gtkClass", "GtkTextChildAnchor", "widgets", zx_array());
}

static Value api_text_child_anchor_get_deleted(Value anchor) {
  return control_get(anchor, zx("deleted"), zx_bool(0));
}

static Value api_text_child_anchor_get_widgets(Value anchor) {
  return member_copy(anchor, zx("widgets"));
}

static void tm_embed(Value b, Value it, Value obj) {
  int p = api_text_iter_get_offset(it);
  api_text_buffer_insert(b, it, zx("￼"), -1);
  zx_set(obj, "offset", p);
  zx_set(obj, "buffer", b);
  zxv_append(member_list(b, zx("embedded")), obj);
}

static void api_text_buffer_insert_child_anchor(Value b, Value it, Value anchor) {
  if (!zxv_truth(zx_get(anchor, "buffer"))) {
    tm_embed(b, it, anchor);
  }
}

static Value api_text_buffer_create_child_anchor(Value b, Value it) {
  Value anchor = api_text_child_anchor_new();
  api_text_buffer_insert_child_anchor(b, it, anchor);
  return anchor;
}

static Value api_text_buffer_get_iter_at_child_anchor(Value b, Value anchor) {
  if (!zx_equal(zx_get(anchor, "buffer"), b) ||
      zxv_truth(api_text_child_anchor_get_deleted(anchor))) {
    return zx_null();
  }
  return api_text_buffer_get_iter_at_offset(b, zx_number(zx_get(anchor, "offset")));
}

static void api_text_buffer_insert_pixbuf(Value b, Value it, Value image) {
  tm_embed(b, it, zx_props("pixbuf", image));
}

static Value api_text_iter_get_child_anchor(Value it) {
  Value obj = tm_object(api_text_iter_get_buffer(it), api_text_iter_get_offset(it));
  return zxv_truth(obj) && !zxv_truth(zx_get(obj, "pixbuf")) ? obj : zx_null();
}

static Value api_text_iter_get_pixbuf(Value it) {
  Value obj = tm_object(api_text_iter_get_buffer(it), api_text_iter_get_offset(it));
  return zxv_truth(obj) ? control_get(obj, zx("pixbuf"), zx_null()) : zx_null();
}

static Value api_text_iter_get_attributes(Value it, Value attrs) {
  Value tags = api_text_iter_get_tags(it);
  for (int i = 0; i < zxv_length(tags); i++) {
    Value props = zx_get(zx_get(tags, i), "attributes");
    if (!zxv_truth(props)) {
      continue;
    }
    Value keys = zxv_property_keys(props);
    for (int j = 0; j < zxv_length(keys); j++) {
      Value key = zx_get(keys, j);
      zx_set(attrs, key, zx_get(props, key));
    }
  }
  return zx_bool(zxv_length(tags) > 0);
}

static Value api_text_tag_event(Value tag, Value object, Value event, Value it) {
  Value handlers = member_copy(tag, zx("handlers"));
  for (int after = 0; after < 2; after++) {
    for (int i = 0; i < zxv_length(handlers); i++) {
      Value h = zx_get(handlers, i);
      if (zx_equal(zx_get(h, "name"), zx("event")) &&
          !zxv_truth(zx_get(h, "blocked")) && zxv_truth(zx_get(h, "after")) == after &&
          zxv_truth(zx_call(zx_get(h, "callback"), tag, object, event, it,
                            zx_get(h, "data")))) {
        return zx_bool(1);
      }
    }
  }
  return zx_bool(0);
}

// GTK's text buffer wire format starts with a 26-byte section identifier
// and a big-endian byte length. The XML body is UTF-8, not ZX string units.
static Value tm_mime(Value name) {
  Value base = zx("application/x-gtk-text-buffer-rich-text");
  return zxv_is_string(name) ? zx_join(base, ";format=", name) : base;
}

static Value tm_xml(Value s, int decode) {
  Value entities = zx_list("&amp;", "&lt;", "&gt;", "&quot;", "&apos;"),
        symbols = zx("&<>\"'"), out = zx("");
  int start = 0;
  for (int i = 0; i < zxv_length(s); i++) {
    if (decode && zxv_char_code(s, i) != 38) {
      continue;
    }
    for (int j = 0; j < 5; j++) {
      Value entity = zx_get(entities, j), symbol = zxv_units(symbols, j, 1),
            from = decode ? entity : symbol;
      if (i + zxv_length(from) <= zxv_length(s) &&
          zx_equal(zxv_units(s, i, zxv_length(from)), from)) {
        out = zx_join(out, zxv_units(s, start, i - start), decode ? symbol : entity);
        i += zxv_length(from) - 1;
        start = i + 1;
        break;
      }
    }
  }
  return zx_join(out, zxv_units(s, start, zxv_length(s) - start));
}

static Value tm_tag_xml(Value tag) {
  Value name = zx_get(tag, "gtk_name"), props = zx_get(tag, "attributes");
  if (!zxv_is_string(name)) {
    return zx_null();
  }
  Value xml = zx_join("  <tag name=\"", tm_xml(name, 0), "\" priority=\"",
                      zxv_to_string(zx_get(tag, "gtk_priority")), "\">\n");
  Value keys = zx_list("editable", "invisible");
  for (int i = 0; i < 2; i++) {
    Value key = zx_get(keys, i), v = zx_get(tag, zx_join("gtk_", key));
    if (!zx_equal(v, zxv_undefined())) {
      xml = zx_join(xml, "   <attr name=\"", key, "\" type=\"gboolean\" value=\"",
                    zxv_truth(v) ? zx("TRUE") : zx("FALSE"), "\" />\n");
    }
  }
  if (zxv_truth(props)) {
    Value fields = zxv_property_keys(props);
    for (int i = 0; i < zxv_length(fields); i++) {
      if (zxv_index(keys, zx_get(fields, i), 0) < 0) {
        return zx_null();
      }
    }
  }
  return zx_join(xml, "  </tag>\n");
}

static Value tm_encode(Value b, Value a, Value end) {
  int x = api_text_iter_get_offset(a), y = api_text_iter_get_offset(end);
  Value text = zx(""), defs = zx(""), used = zx_array(), open = zx_array(),
        it = api_text_iter_copy(a);
  int run = x;
  for (int p = x; p <= y; p++) {
    if (p < y && zxv_truth(tm_object(b, p))) {
      return zx_null();
    }
    api_text_iter_set_offset(it, p);
    Value tags = p == y ? zx_array() : api_text_iter_get_tags(it);
    int same = 0;
    while (same < zxv_length(tags) && same < zxv_length(open) &&
           zx_equal(zx_get(tags, same), zx_get(open, same))) {
      same++;
    }
    if (p < y && same == zxv_length(tags) && same == zxv_length(open)) {
      continue;
    }
    text = zx_join(text, tm_xml(character_slice(text_of(b), run, p), 0));
    run = p;
    for (int i = same; i < zxv_length(open); i++) {
      text = zx_join(text, "</apply_tag>");
    }
    for (int i = same; i < zxv_length(tags); i++) {
      Value tag = zx_get(tags, i);
      if (zxv_index(used, tag, 0) < 0) {
        Value declaration = tm_tag_xml(tag);
        if (!zxv_truth(declaration)) {
          return zx_null();
        }
        defs = zx_join(defs, declaration);
        zxv_append(used, tag);
      }
      text = zx_join(text, "<apply_tag name=\"", tm_xml(zx_get(tag, "gtk_name"), 0),
                     "\">");
    }
    open = tags;
  }
  Value xml = zx_join(" <text_view_markup>\n <tags>\n", defs, " </tags>\n<text>", text,
                      "</text>\n</text_view_markup>\n"),
        encode = zx_import("ziran/text/utf8.c", "encodeUtf8"),
        bytes = zx_call(encode, xml),
        out = zx_call(encode, "GTKTEXTBUFFERCONTENTS-0001");
  int size = zxv_length(bytes);
  for (int shift = 24; shift >= 0; shift -= 8) {
    zxv_append(out, zx((size >> shift) & 255));
  }
  for (int i = 0; i < size; i++) {
    zxv_append(out, zx_get(bytes, i));
  }
  return out;
}

static int tm_locate(Value s, Value needle, int start) {
  for (int i = start; i + zxv_length(needle) <= zxv_length(s); i++) {
    if (zxv_char_code(s, i) == zxv_char_code(needle, 0) &&
        zx_equal(zxv_units(s, i, zxv_length(needle)), needle)) {
      return i;
    }
  }
  return -1;
}

static Value tm_attr(Value element, Value key) {
  int i = tm_locate(element, zx_join(" ", key, "=\""), 0);
  if (i < 0) {
    return zx_null();
  }
  i += zxv_length(key) + 3;
  int end = tm_locate(element, zx("\""), i);
  return end < 0 ? zx_null() : tm_xml(zxv_units(element, i, end - i), 1);
}

static Value tm_decode(Value b, Value it, Value data, int length, int create) {
  if (length < 30 || length > zxv_length(data)) {
    return zx_bool(0);
  }
  Value decode = zx_import("ziran/text/utf8.c", "decodeUtf8");
  if (!zx_equal(zx_call(decode, zxv_range(data, 0, 26)),
                zx("GTKTEXTBUFFERCONTENTS-0001"))) {
    return zx_bool(0);
  }
  double size = 0;
  for (int i = 26; i < 30; i++) {
    size = size * 256 + zx_number(zx_get(data, i));
  }
  if (size != length - 30) {
    return zx_bool(0);
  }
  Value xml = zx_call(decode, zxv_range(data, 30, length));
  if (!zxv_is_string(xml)) {
    return zx_bool(0);
  }
  int pos = tm_locate(xml, zx("<text>"), 0), end = tm_locate(xml, zx("</text>"), 0);
  if (pos < 0 || end < pos) {
    return zx_bool(0);
  }
  Value props = zx_object(), pending = zx_array(), stack = zx_array(), text = zx(""),
        table = zx_get(b, "table");
  int def = tm_locate(xml, zx("<tag "), 0);
  while (def >= 0 && def < pos) {
    int close = tm_locate(xml, zx("</tag>"), def);
    if (close < 0 || close > pos) {
      return zx_bool(0);
    }
    Value body = zxv_units(xml, def, close - def), name = tm_attr(body, zx("name")),
          attrs = zx_object();
    if (!zxv_is_string(name)) {
      return zx_bool(0);
    }
    int attr = tm_locate(body, zx("<attr "), 0);
    while (attr >= 0) {
      int stop = tm_locate(body, zx("/>"), attr);
      if (stop < 0) {
        return zx_bool(0);
      }
      Value element = zxv_units(body, attr, stop - attr),
            key = tm_attr(element, zx("name")), v = tm_attr(element, zx("value"));
      if (!zx_equal(key, zx("invisible")) && !zx_equal(key, zx("editable"))) {
        return zx_bool(0);
      }
      zx_set(attrs, key, zx_bool(zx_equal(v, zx("TRUE"))));
      attr = tm_locate(body, zx("<attr "), stop);
    }
    zx_set(props, name, attrs);
    def = tm_locate(xml, zx("<tag "), close);
  }
  pos += 6;
  while (pos < end) {
    int next = tm_locate(xml, zx("<"), pos);
    if (next < 0 || next > end) {
      return zx_bool(0);
    }
    text = zx_join(text, tm_xml(zxv_units(xml, pos, next - pos), 1));
    if (next == end) {
      break;
    }
    int stop = tm_locate(xml, zx(">"), next);
    if (stop < 0 || stop >= end) {
      return zx_bool(0);
    }
    Value node = zxv_units(xml, next, stop - next + 1);
    int offset = a_offset(text, -1, 1);
    if (zx_equal(node, zx("</apply_tag>"))) {
      int last = zxv_length(stack) - 1;
      if (last < 0) {
        return zx_bool(0);
      }
      Value item = zx_get(stack, last);
      zx_set(item, "end", offset);
      zxv_append(pending, item);
      zxv_splice(stack, last, 1, zxv_undefined());
    } else {
      Value name = tm_attr(node, zx("name"));
      if (tm_locate(node, zx("<apply_tag "), 0) != 0 || !zxv_is_string(name) ||
          (!zxv_truth(api_text_tag_table_lookup(table, name)) &&
           (!create || !zxv_truth(zx_get(props, name))))) {
        return zx_bool(0);
      }
      zxv_append(stack, zx_props("name", name, "start", offset));
    }
    pos = stop + 1;
  }
  if (zxv_length(stack)) {
    return zx_bool(0);
  }
  int base = api_text_iter_get_offset(it);
  api_text_buffer_insert(b, it, text, -1);
  for (int i = 0; i < zxv_length(pending); i++) {
    Value item = zx_get(pending, i), name = zx_get(item, "name"),
          tag = api_text_tag_table_lookup(table, name);
    if (!zxv_truth(tag)) {
      tag = api_text_buffer_create_tag(b, name, zx_get(props, name));
    }
    tm_change(b, tag, base + zx_number(zx_get(item, "start")),
              base + zx_number(zx_get(item, "end")), 1);
  }
  return zx_bool(1);
}

static Value tm_registry(Value b, Value key) {
  if (zx_equal(key, zx("serializers")) && !zxv_truth(zx_get(b, key))) {
    zx_set(b, key,
           zx_list(zx_props("gtk_name", tm_mime(zx_null()), "builtin", zx_bool(1))));
  }
  return member_list(b, key);
}

// MIME strings are the portable atom identity. A format's user data belongs
// to its registration and is released on replacement or removal.
static Value tm_format(Value b, Value key, Value mime) {
  return tm_named(tm_registry(b, key), mime);
}

static void tm_unregister(Value b, Value key, Value mime) {
  Value format = tm_format(b, key, mime);
  if (zxv_truth(format)) {
    member_remove(b, key, format);
    Value destroy = zx_get(format, "destroy");
    if (zxv_truth(destroy)) {
      zx_call(destroy, zx_get(format, "data"));
    }
  }
}

static Value tm_register(Value b, Value key, Value mime, Value fn, Value data,
                         Value destroy) {
  tm_unregister(b, key, mime);
  zxv_append(tm_registry(b, key), zx_props("gtk_name", mime, "fn", fn, "data", data,
                                           "destroy", destroy, "create", zx_bool(0)));
  return mime;
}

static Value tm_formats(Value b, Value key) {
  Value out = zx_array(), items = tm_registry(b, key);
  for (int i = 0; i < zxv_length(items); i++) {
    zxv_append(out, zx_get(zx_get(items, i), "gtk_name"));
  }
  return out;
}

static Value api_text_buffer_register_serialize_format(Value b, Value mime, Value fn,
                                                       Value data, Value destroy) {
  return tm_register(b, zx("serializers"), mime, fn, data, destroy);
}

static Value api_text_buffer_register_deserialize_format(Value b, Value mime, Value fn,
                                                         Value data, Value destroy) {
  return tm_register(b, zx("deserializers"), mime, fn, data, destroy);
}

static void api_text_buffer_unregister_serialize_format(Value b, Value mime) {
  tm_unregister(b, zx("serializers"), mime);
}

static void api_text_buffer_unregister_deserialize_format(Value b, Value mime) {
  tm_unregister(b, zx("deserializers"), mime);
}

static Value api_text_buffer_get_serialize_formats(Value b) {
  return tm_formats(b, zx("serializers"));
}

static Value api_text_buffer_get_deserialize_formats(Value b) {
  return tm_formats(b, zx("deserializers"));
}

static void api_text_buffer_deserialize_set_can_create_tags(Value b, Value mime,
                                                            Value allow) {
  Value format = tm_format(b, zx("deserializers"), mime);
  if (zxv_truth(format)) {
    zx_set(format, "create", allow);
  }
}

static Value api_text_buffer_deserialize_get_can_create_tags(Value b, Value mime) {
  Value format = tm_format(b, zx("deserializers"), mime);
  return zxv_truth(format) ? zx_get(format, "create") : zx_bool(0);
}

static Value api_text_buffer_serialize(Value b, Value content, Value mime, Value a,
                                       Value end) {
  Value format = tm_format(b, zx("serializers"), mime);
  if (!zxv_truth(format)) {
    return zx_null();
  }
  if (zxv_truth(zx_get(format, "builtin"))) {
    return tm_encode(content, a, end);
  }
  return zx_call(zx_get(format, "fn"), b, content, a, end, zx_get(format, "data"));
}

static Value api_text_buffer_deserialize(Value b, Value content, Value mime, Value it,
                                         Value data, double length) {
  Value format = tm_format(b, zx("deserializers"), mime);
  if (!zxv_truth(format)) {
    return zx_bool(0);
  }
  if (zxv_truth(zx_get(format, "builtin"))) {
    return tm_decode(content, it, data, length, zxv_truth(zx_get(format, "create")));
  }
  return zx_call(zx_get(format, "fn"), b, content, it, data, length,
                 zx_get(format, "create"), zx_get(format, "data"));
}

static Value tm_tagset(Value b, Value key, Value name) {
  Value mime = tm_register(b, key, tm_mime(name), zx_null(), zx_null(), zx_null());
  zx_set(tm_format(b, key, mime), "builtin", zx_bool(1));
  return mime;
}

static Value api_text_buffer_register_serialize_tagset(Value b, Value name) {
  return tm_tagset(b, zx("serializers"), name);
}

static Value api_text_buffer_register_deserialize_tagset(Value b, Value name) {
  return tm_tagset(b, zx("deserializers"), name);
}

static void api_text_iter_free(Value it) {
  zx_set(it, "buffer", zx_null());
  zx_set(it, "offset", zx_null());
}

static Value api_text_iter_get_language(Value it) {
  return tm_style(api_text_iter_get_buffer(it), api_text_iter_get_offset(it),
                  zx("gtk_language"), zx("c"));
}

// Pango markup produces one anonymous text tag for each attribute run.
static Value tm_markup_attrs(Value parent, Value name, Value node) {
  Value attrs = zx_object(), keys = zxv_property_keys(parent);
  for (int i = 0; i < zxv_length(keys); i++) {
    Value key = zx_get(keys, i);
    zx_set(attrs, key, zx_get(parent, key));
  }
  if (zx_equal(name, zx("b"))) {
    zx_set(attrs, "weight", 700);
  } else if (zx_equal(name, zx("i"))) {
    zx_set(attrs, "style", 2);
  } else if (zx_equal(name, zx("u"))) {
    zx_set(attrs, "underline", 1);
  } else if (zx_equal(name, zx("s"))) {
    zx_set(attrs, "strikethrough", zx_bool(1));
  } else if (zx_equal(name, zx("tt"))) {
    zx_set(attrs, "family", "monospace");
  } else if (zx_equal(name, zx("small"))) {
    zx_set(attrs, "scale", 1.0 / 1.2);
  } else if (zx_equal(name, zx("big"))) {
    zx_set(attrs, "scale", 1.2);
  } else if (zx_equal(name, zx("sub")) || zx_equal(name, zx("sup"))) {
    zx_set(attrs, "scale", 1.0 / 1.2);
    zx_set(attrs, "rise", zx_equal(name, zx("sup")) ? 5000 : -5000);
  } else if (zx_equal(name, zx("span"))) {
    Value names = zx_list("lang", "foreground", "background", "weight", "style",
                          "underline", "family", "size", "strikethrough");
    for (int i = 0; i < zxv_length(names); i++) {
      Value key = zx_get(names, i), v = tm_attr(node, key);
      if (zxv_is_string(v)) {
        if (i == 0) {
          key = zx("language");
        }
        if (i == 3 && zx_equal(v, zx("bold"))) {
          v = zx(700);
        }
        if (i == 4 && zx_equal(v, zx("italic"))) {
          v = zx(2);
        }
        if (i == 5 && zx_equal(v, zx("single"))) {
          v = zx(1);
        }
        if (i == 8) {
          v = zx_bool(zx_equal(v, zx("true")));
        }
        zx_set(attrs, key, v);
      }
    }
  } else if (!zx_equal(name, zx("markup"))) {
    return zx_null();
  }
  return attrs;
}

static void api_text_buffer_insert_markup(Value b, Value it, Value markup, double len) {
  Value s = zxv_units(markup, 0, utf8_extent(markup, len, 0)), runs = zx_array(),
        stack = zx_array(), attrs = zx_object();
  int pos = 0;
  while (pos < zxv_length(s)) {
    int next = tm_locate(s, zx("<"), pos);
    if (next < 0) {
      next = zxv_length(s);
    }
    if (pos < next) {
      zxv_append(runs, zx_props("text", tm_xml(zxv_units(s, pos, next - pos), 1),
                                "attrs", attrs));
    }
    if (next == zxv_length(s)) {
      break;
    }
    int stop = tm_locate(s, zx(">"), next);
    if (stop < 0) {
      return;
    }
    Value node = zxv_units(s, next, stop - next + 1);
    if (zxv_char_code(node, 1) == 47) {
      int last = zxv_length(stack) - 1;
      if (last < 0) {
        return;
      }
      Value prev = zx_get(stack, last);
      if (!zx_equal(zx_get(prev, "name"), zxv_units(node, 2, zxv_length(node) - 3))) {
        return;
      }
      attrs = zx_get(prev, "attrs");
      zxv_splice(stack, last, 1, zxv_undefined());
    } else {
      int space = tm_locate(node, zx(" "), 0);
      Value name = zxv_units(node, 1, (space < 0 ? zxv_length(node) - 1 : space) - 1);
      zxv_append(stack, zx_props("name", name, "attrs", attrs));
      attrs = tm_markup_attrs(attrs, name, node);
      if (!zxv_truth(attrs)) {
        return;
      }
    }
    pos = stop + 1;
  }
  if (zxv_length(stack)) {
    return;
  }
  for (int i = 0; i < zxv_length(runs); i++) {
    Value run = zx_get(runs, i),
          tag = api_text_buffer_create_tag(b, zx_null(), zx_get(run, "attrs"));
    api_text_buffer_insert_with_tags(b, it, zx_get(run, "text"), -1, zx_list(tag));
  }
  if (zxv_length(runs)) {
    api_text_buffer_create_tag(b, zx_null(), zx_object());
  }
}

// transfer.h consumes the buffer format registry and supplies the clipboard
// providers. The selection clipboard reads live bounds, ordinary copy snapshots.
static Value api_target_list_new(Value a, double n);
static void api_target_list_add(Value l, Value atom, double flags, double info);
static void api_target_list_add_rich_text_targets(Value l, double info,
                                                  double deserialize, Value b);
static void api_target_list_add_text_targets(Value l, double info);
static double api_clipboard_set_with_owner(Value c, Value a, double n, Value get,
                                           Value clear, Value owner);
static Value api_clipboard_get_owner(Value c);
static void api_clipboard_clear(Value c);
static Value api_clipboard_wait_for_text(Value c);
static double api_selection_data_set_text(Value d, Value text, double n);
static void api_selection_data_set(Value d, Value type, double format, Value data,
                                   double length);

static Value tm_targets(Value b, int paste) {
  Value l = api_target_list_new(zx_null(), 0);
  api_target_list_add(l, zx("GTK_TEXT_BUFFER_CONTENTS"), 1, -1);
  api_target_list_add_rich_text_targets(l, -2, paste, b);
  api_target_list_add_text_targets(l, -3);
  return l;
}

static Value api_text_buffer_get_copy_target_list(Value b) {
  return tm_targets(b, 0);
}

static Value api_text_buffer_get_paste_target_list(Value b) {
  return tm_targets(b, 1);
}

static void tm_supply(Value clipboard, Value data, double info, Value b) {
  Value bounds = zxv_truth(zx_get(b, "snapshot"))
                     ? api_text_buffer_get_bounds(b)
                     : api_text_buffer_get_selection_bounds(b);
  if (!zxv_truth(bounds)) {
    return;
  }
  Value a = zx_get(bounds, "start"), end = zx_get(bounds, "end"),
        target = zx_get(data, "target");
  if (info == -3) {
    api_selection_data_set_text(data, api_text_iter_get_visible_text(a, end), -1);
  } else if (info == -2) {
    Value bytes = api_text_buffer_serialize(b, b, target, a, end);
    if (zxv_truth(bytes)) {
      api_selection_data_set(data, target, 8, bytes, zxv_length(bytes));
    }
  } else {
    api_selection_data_set(data, target, 8, zx_list(b), 1);
  }
}

static void tm_offer(Value b, Value clipboard) {
  Value entries = zx_get(api_text_buffer_get_copy_target_list(b), "entries");
  api_clipboard_set_with_owner(clipboard, entries, zxv_length(entries),
                               zxv_callback(tm_supply), zx_null(), b);
}

static void tm_refresh(Value b) {
  Value clips = zx_get(b, "selectionClips");
  if (!zxv_truth(clips)) {
    return;
  }
  for (int i = 0; i < zxv_length(clips); i++) {
    Value c = zx_get(clips, i);
    if (zxv_truth(api_text_buffer_get_has_selection(b))) {
      tm_offer(b, c);
    } else if (zx_equal(api_clipboard_get_owner(c), b)) {
      api_clipboard_clear(c);
    }
  }
}

static void api_text_buffer_add_selection_clipboard(Value b, Value c) {
  member_add(b, zx("selectionClips"), c);
  tm_refresh(b);
}

static void api_text_buffer_remove_selection_clipboard(Value b, Value c) {
  member_remove(b, zx("selectionClips"), c);
  if (zx_equal(api_clipboard_get_owner(c), b)) {
    api_clipboard_clear(c);
  }
}

static void api_text_buffer_copy_clipboard(Value b, Value c) {
  Value range = api_text_buffer_get_selection_bounds(b);
  if (!zxv_truth(range)) {
    return;
  }
  Value snapshot = api_text_buffer_new(zx_get(b, "table"));
  zx_set(snapshot, "snapshot", zx_bool(1));
  api_text_buffer_insert_range(snapshot, api_text_buffer_get_start_iter(snapshot),
                               zx_get(range, "start"), zx_get(range, "end"));
  tm_offer(snapshot, c);
}

static void api_text_buffer_cut_clipboard(Value b, Value c, Value def) {
  api_text_buffer_copy_clipboard(b, c);
  api_text_buffer_delete_selection(b, zx_bool(1), def);
}

static void api_text_buffer_paste_clipboard(Value b, Value c, Value location,
                                            Value def) {
  Value owner = api_clipboard_get_owner(c), text = api_clipboard_wait_for_text(c);
  if (!zxv_is_string(text)) {
    return;
  }
  api_text_buffer_begin_user_action(b);
  if (!zxv_truth(location)) {
    api_text_buffer_delete_selection(b, zx_bool(1), def);
  }
  Value it = zxv_truth(location) ? api_text_iter_copy(location) : tm_cursor(b);
  if (zxv_truth(owner) && zxv_truth(zx_get(owner, "snapshot")) &&
      zx_equal(zx_get(owner, "table"), zx_get(b, "table"))) {
    api_text_buffer_insert_range_interactive(b, it,
                                             api_text_buffer_get_start_iter(owner),
                                             api_text_buffer_get_end_iter(owner), def);
  } else {
    api_text_buffer_insert_interactive(b, it, text, -1, def);
  }
  api_text_buffer_end_user_action(b);
  dispatch(b, zx("paste-done"), 1, c, zx_null(), zx_null());
}
