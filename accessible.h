#ifndef GTK3_ACCESSIBLE_H
#define GTK3_ACCESSIBLE_H

#define ROLE_DRAWING_AREA 18
#define ROLE_FILLER 20
#define ROLE_FRAME 22
#define ROLE_ICON 25
#define ROLE_LABEL 28
#define ROLE_LAYERED_PANE 29
#define ROLE_PUSH_BUTTON 42
#define ROLE_TABLE 54
#define ROLE_TABLE_CELL 55
#define ROLE_TABLE_COLUMN_HEADER 56
#define ROLE_TEXT 60
#define ROLE_TOGGLE_BUTTON 61
#define ROLE_TREE_TABLE 65
#define STATE_CHECKED 4
#define STATE_DEFUNCT 5
#define STATE_EDITABLE 6
#define STATE_ENABLED 7
#define STATE_EXPANDABLE 8
#define STATE_EXPANDED 9
#define STATE_FOCUSABLE 10
#define STATE_FOCUSED 11
#define STATE_HORIZONTAL 12
#define STATE_MULTI_LINE 15
#define STATE_RESIZABLE 19
#define STATE_SELECTABLE 20
#define STATE_SELECTED 21
#define STATE_SENSITIVE 22
#define STATE_SHOWING 23
#define STATE_SINGLE_LINE 24
#define STATE_TRANSIENT 26
#define STATE_VERTICAL 27
#define STATE_VISIBLE 28
#define STATE_MANAGES_DESCENDANTS 29
#define RELATION_LABEL_FOR 3
#define RELATION_LABELLED_BY 4
#define RELATION_NODE_CHILD_OF 6
#define RELATION_DESCRIBED_BY 14
#define RELATION_NODE_PARENT_OF 16

// ATK roles, states and relations use the numeric identifiers from the public
// ATK headers. Widget objects are cached on widgets, cells on row and column
// identities. Never use a transient model position as the cache key.
static Value accessible(Value w) {
  if (!zxv_truth(w)) {
    return zx_null();
  }
  Value a = zx_get(w, "accessible");
  if (!zxv_truth(a)) {
    a = zx_props("widget", w);
    zx_set(w, "accessible", a);
  }
  return a;
}

static Value a_widget(Value a) {
  return zx_get(a, "widget");
}

static int a_tree(Value a) {
  return zxv_truth(zx_get(a_widget(a), "tree"));
}

static int a_item(Value a) {
  return zxv_truth(zx_get(a, "state")) || zxv_truth(zx_get(a, "column"));
}

static Value accessible_widget(Value a) {
  return a_item(a) ? zx_null() : a_widget(a);
}

static double a_columns(Value a) {
  Value v = a_widget(a);
  int n = 0;
  for (int i = 0; i < n_columns(v); i++) {
    if (zxv_truth(col_get_visible(get_column(v, i)))) {
      n++;
    }
  }
  return n;
}

static double a_rows(Value a) {
  return count(a_widget(a));
}

static int a_col_index(Value a) {
  Value c = zx_get(a, "column"), v = a_widget(a);
  for (int i = 0; i < a_columns(a); i++) {
    if (zx_equal(display_column(v, i), c)) {
      return i;
    }
  }
  return -1;
}

static int a_pos(Value a) {
  Value state = zx_get(a, "state"), v = a_widget(a);
  if (!zxv_truth(state)) {
    return -1;
  }
  refresh(v);
  int i = metric(state, zx("pos"));
  return valid(v, i) && zx_equal(row(v, i), state) ? i : -1;
}

static int a_dead(Value a) {
  return (zxv_truth(zx_get(a, "state")) && a_pos(a) < 0) ||
         (zxv_truth(zx_get(a, "column")) && a_col_index(a) < 0);
}

static Value a_parent(Value a) {
  Value v = a_widget(a);
  if (a_item(a)) {
    return a_dead(a) ? zx_null() : accessible(v);
  }
  return accessible(parent(v));
}

static double a_index(Value a) {
  Value v = a_widget(a);
  if (a_item(a)) {
    if (a_dead(a)) {
      return -1;
    }
    int pos = a_pos(a);
    return a_tree(a) ? (pos + 1) * a_columns(a) + a_col_index(a) : pos;
  }
  Value p = parent(v);
  if (!zxv_truth(p)) {
    return zxv_truth(zx_get(v, "window")) ? 0 : -1;
  }
  return zxv_index(box_children(p), v, 0);
}

static double a_count(Value a) {
  if (a_item(a)) {
    return 0;
  }
  Value v = a_widget(a);
  if (!zxv_truth(zx_get(v, "rows"))) {
    return zxv_length(zx_get(v, "children"));
  }
  return a_tree(a) ? (count(v) + 1) * a_columns(a) : count(v);
}

static Value a_child(Value a, double index) {
  if (!index_ok(index) || index >= a_count(a)) {
    return zx_null();
  }
  Value v = a_widget(a);
  if (!zxv_truth(zx_get(v, "rows"))) {
    return accessible(zx_get(box_children(v), index));
  }
  int tree = a_tree(a), width = tree ? a_columns(a) : 1, i = (int)index / width - tree;
  Value c = tree ? display_column(v, (int)index % width) : zx_null(),
        state = i >= 0 ? row(v, i) : zx_null();
  Value owner = i < 0 ? c : state, cache = zx_get(owner, "accessibleCells");
  if (!zxv_truth(cache)) {
    cache = zx_array();
    zx_set(owner, "accessibleCells", cache);
  }
  for (int k = 0; k < zxv_length(cache); k++) {
    Value child = zx_get(cache, k);
    if (zx_equal(a_widget(child), v) && zx_equal(zx_get(child, "column"), c)) {
      return child;
    }
  }
  Value child = zx_props("widget", v, "state", state, "column", c);
  zxv_append(cache, child);
  return child;
}

static double table_index(Value a, double r, double c) {
  return index_ok(r) && r < a_rows(a) && index_ok(c) && c < a_columns(a)
             ? (r + 1) * a_columns(a) + c
             : -1;
}

static Value table_ref(Value a, double r, double c) {
  return a_child(a, table_index(a, r, c));
}

static Value table_header(Value a, double c) {
  return c < a_columns(a) ? a_child(a, c) : zx_null();
}

static double table_row(Value a, double i) {
  return index_ok(i) && i < a_count(a) ? (int)i / (int)a_columns(a) - 1 : -1;
}

static double table_col(Value a, double i) {
  return index_ok(i) && i < a_count(a) ? (int)i % (int)a_columns(a) : -1;
}

static double a_role(Value a) {
  Value v = a_widget(a);
  if (zxv_is_number(zx_get(a, "role"))) {
    return metric(a, zx("role"));
  }
  if (a_item(a)) {
    return !a_tree(a)                      ? ROLE_ICON
           : zxv_truth(zx_get(a, "state")) ? ROLE_TABLE_CELL
                                           : ROLE_TABLE_COLUMN_HEADER;
  }
  if (zxv_truth(zx_get(v, "rows"))) {
    if (!a_tree(a)) {
      return ROLE_LAYERED_PANE;
    }
    return zxv_truth(view_model(v)) && model_flags(view_model(v)) == 1 ? ROLE_TREE_TABLE
                                                                       : ROLE_TABLE;
  }
  if (zxv_truth(zx_get(v, "window"))) {
    return ROLE_FRAME;
  }
  if (zxv_truth(zx_get(v, "box"))) {
    return ROLE_FILLER;
  }
  if (zxv_truth(zx_get(v, "toggle"))) {
    return ROLE_TOGGLE_BUTTON;
  }
  if (zxv_truth(zx_get(v, "button"))) {
    return ROLE_PUSH_BUTTON;
  }
  if (zxv_truth(zx_get(v, "entry"))) {
    return ROLE_TEXT;
  }
  return zxv_is_string(text_of(v)) ? ROLE_LABEL : ROLE_DRAWING_AREA;
}

static Value layout_text(Value layout) {
  Value cells = renderers(layout);
  for (int j = 0; j < zxv_length(cells); j++) {
    Value c = zx_get(cells, j);
    if (zx_equal(zx_get(c, "kind"), "text") && zxv_truth(zx_get(c, "visible")) &&
        zxv_is_string(text_of(c))) {
      return text_of(c);
    }
  }
  return zx_null();
}

static Value a_content(Value a) {
  Value v = a_widget(a);
  if (a_dead(a)) {
    return zx_null();
  }
  if (a_item(a)) {
    Value c = zx_get(a, "column"), s = zx_get(a, "state"), m = view_model(v);
    if (!zxv_truth(s)) {
      return col_get_title(c);
    }
    if (!zxv_truth(m)) {
      return zx_null();
    }
    Value layout = a_tree(a) ? c : v, node = zx_get(s, "node");
    apply_cells(layout, m, iter_for(m, node), zx_bool(0), zx_bool(0));
    return layout_text(layout);
  }
  if (zxv_truth(zx_get(v, "window"))) {
    return get_title(v);
  }
  return zxv_is_string(text_of(v)) ? text_of(v) : zx_null();
}

static Value a_name(Value a) {
  Value name = zx_get(a, "name");
  if (zxv_is_string(name)) {
    return name;
  }
  int r = a_role(a);
  return r == ROLE_ICON || r == ROLE_TEXT ? zx_null() : a_content(a);
}

static Value a_description(Value a) {
  Value d = zx_get(a, "description");
  return zxv_is_string(d) ? d : zx_null();
}

static void set_a_name(Value a, Value x) {
  zx_set(a, "name", x);
  invalidate_paint(a_widget(a));
  emit_signal(a, zx("visible-data-changed"));
}

static void set_a_desc(Value a, Value x) {
  zx_set(a, "description", x);
  invalidate_paint(a_widget(a));
}

static void set_a_role(Value a, double role) {
  zx_set(a, "role", role);
  invalidate_paint(a_widget(a));
}

// AtkText offsets count Unicode characters, ZX strings use UTF-16 units.
static int a_offset(Value text, int limit, int count_chars) {
  int offset = 0, n = 0;
  while (offset < zxv_length(text) && (limit < 0 || n < limit)) {
    int u = zxv_char_code(text, offset++);
    if (u >= 55296 && u <= 56319 && offset < zxv_length(text)) {
      int low = zxv_char_code(text, offset);
      if (low >= 56320 && low <= 57343) {
        offset++;
      }
    }
    n++;
  }
  return count_chars ? n : offset;
}

static double a_chars(Value a) {
  Value s = a_content(a);
  return zxv_is_string(s) ? a_offset(s, -1, 1) : 0;
}

static Value a_text(Value a, double start, double end) {
  Value s = a_content(a);
  if (!zxv_is_string(s)) {
    return zx("");
  }
  int x = a_offset(s, larger(0, start), 0), y = a_offset(s, end, 0);
  return zxv_units(s, x, larger(0, y - x));
}

static int a_branch(Value a) {
  Value v = a_widget(a);
  return a_tree(a) && a_pos(a) >= 0 && zx_equal(zx_get(a, "column"), expander(v)) &&
         zxv_truth(view_model(v)) && model_flags(view_model(v)) == 1;
}

static Value a_states(Value a) {
  Value states = zx_array(), v = a_widget(a), state = zx_get(a, "state");
  int role = a_role(a), item = a_item(a);
  if (a_dead(a)) {
    return zx_list(STATE_DEFUNCT);
  }
  if (zxv_truth(is_sensitive(v))) {
    zxv_append(states, zx(STATE_ENABLED));
    zxv_append(states, zx(STATE_SENSITIVE));
  }
  if (zxv_truth(visible(v))) {
    zxv_append(states, zx(STATE_VISIBLE));
  }
  int showing = zxv_truth(is_visible(v));
  if (zxv_truth(state) && zxv_truth(zx_get(v, "painted"))) {
    int i = a_pos(a);
    showing = showing && i >= metric(v, zx("firstVisible")) &&
              i <= metric(v, zx("lastVisible"));
  }
  if (showing) {
    zxv_append(states, zx(STATE_SHOWING));
  }
  if (zxv_truth(state) ||
      (!item && (zxv_truth(zx_get(v, "rows")) || zxv_truth(zx_get(v, "button")) ||
                 zxv_truth(zx_get(v, "entry"))))) {
    zxv_append(states, zx(STATE_FOCUSABLE));
  }
  if (zxv_truth(state)) {
    zxv_append(states, zx(STATE_SELECTABLE));
    if (zxv_truth(zx_get(state, "selected"))) {
      zxv_append(states, zx(STATE_SELECTED));
    }
    if (zx_equal(zx_get(v, "focusRow"), state) &&
        (!a_tree(a) || zx_equal(zx_get(v, "focusColumn"), zx_get(a, "column")))) {
      zxv_append(states, zx(STATE_FOCUSED));
    }
    if (a_tree(a)) {
      zxv_append(states, zx(STATE_TRANSIENT));
    }
    if (a_branch(a) && zxv_length(zx_get(zx_get(state, "node"), "kids"))) {
      zxv_append(states, zx(STATE_EXPANDABLE));
      if (zxv_truth(expanded_row(v, visible_path(v, a_pos(a))))) {
        zxv_append(states, zx(STATE_EXPANDED));
      }
    }
  }
  if (role == ROLE_TABLE || role == ROLE_TREE_TABLE) {
    zxv_append(states, zx(STATE_MANAGES_DESCENDANTS));
  }
  if (role == ROLE_TOGGLE_BUTTON && zxv_truth(get_active(v))) {
    zxv_append(states, zx(STATE_CHECKED));
  }
  if (role == ROLE_TEXT) {
    zxv_append(states, zx(STATE_EDITABLE));
  }
  if (role == ROLE_TEXT || role == ROLE_TABLE_CELL) {
    zxv_append(states, zx(STATE_SINGLE_LINE));
  }
  if (role == ROLE_LABEL) {
    zxv_append(states, zx(STATE_MULTI_LINE));
  }
  if (role == ROLE_FRAME) {
    zxv_append(states, zx(STATE_RESIZABLE));
  }
  if (role == ROLE_FILLER) {
    zxv_append(states,
               zx(metric(v, zx("orientation")) ? STATE_VERTICAL : STATE_HORIZONTAL));
  }
  return states;
}

static Value has_state(Value states, double state) {
  return zx_bool(zxv_index(states, zx(state), 0) >= 0);
}

static Value mnemonic_widget(Value label) {
  Value v = zx_get(label, "mnemonic");
  return zxv_truth(v) ? v : zx_null();
}

static void set_mnemonic_widget(Value label, Value v) {
  Value old = mnemonic_widget(label);
  if (zxv_truth(old)) {
    Value labels = zx_get(old, "labels");
    int i = zxv_index(labels, label, 0);
    if (i >= 0) {
      zxv_splice(labels, i, 1, zxv_undefined());
    }
    invalidate_paint(old);
  }
  zx_set(label, "mnemonic", v);
  if (zxv_truth(v)) {
    Value labels = zx_get(v, "labels");
    if (!zxv_truth(labels)) {
      labels = zx_array();
      zx_set(v, "labels", labels);
    }
    zxv_append(labels, label);
    invalidate_paint(v);
  }
}

static double relation_count(Value set) {
  return zxv_length(zx_get(set, "relations"));
}

static Value relation_at(Value set, double i) {
  return index_ok(i) && i < relation_count(set) ? zx_get(zx_get(set, "relations"), i)
                                                : zx_null();
}

static double relation_type(Value r) {
  return metric(r, zx("type"));
}

static Value relation_targets(Value r) {
  return zx_get(r, "targets");
}

static Value relation_by_type(Value set, double type) {
  for (int i = 0; i < relation_count(set); i++) {
    if (relation_type(zx_get(zx_get(set, "relations"), i)) == type) {
      return zx_get(zx_get(set, "relations"), i);
    }
  }
  return zx_null();
}

static Value relation_has(Value set, double type) {
  return zx_bool(zxv_truth(relation_by_type(set, type)));
}

// ATK 2.56 copies the input vector but shares the target objects. Adding a
// second relation of the same type extends the first relation in place.
static Value relation_new(Value targets, double n, double type) {
  if (!zxv_is_array(targets) || !index_ok(n) || n > zxv_length(targets)) {
    return zx_null();
  }
  return zx_props("type", type, "targets", zxv_range(targets, 0, n));
}

static void relation_set_add(Value set, Value relation) {
  Value first = relation_by_type(set, relation_type(relation));
  if (!zxv_truth(first)) {
    zxv_append(zx_get(set, "relations"), relation);
  } else {
    Value targets = relation_targets(first), incoming = relation_targets(relation);
    for (int i = 0; i < zxv_length(incoming); i++) {
      Value target = zx_get(incoming, i);
      if (zxv_index(targets, target, 0) < 0) {
        zxv_append(targets, target);
      }
    }
  }
  Value owner = zx_get(set, "owner");
  if (zxv_truth(owner)) {
    invalidate_paint(a_widget(owner));
  }
}

static void relate(Value set, int type, Value target) {
  if (!zxv_truth(target)) {
    return;
  }
  Value r = relation_by_type(set, type);
  if (!zxv_truth(r)) {
    r = zx_props("type", type, "targets", zx_array());
    zxv_append(zx_get(set, "relations"), r);
  }
  if (zxv_index(relation_targets(r), target, 0) < 0) {
    zxv_append(relation_targets(r), target);
  }
}

static void update_node_relations(Value a, Value set) {
  Value v = a_widget(a), entries = zx_get(set, "relations");
  for (int i = zxv_length(entries) - 1; i >= 0; i--) {
    int type = relation_type(zx_get(entries, i));
    if (type == RELATION_NODE_CHILD_OF || type == RELATION_NODE_PARENT_OF) {
      zxv_splice(entries, i, 1, zxv_undefined());
    }
  }
  if (a_branch(a)) {
    Value node = zx_get(zx_get(a, "state"), "node"), up = zx_get(node, "up"),
          root = accessible(v), m = view_model(v);
    int col = a_col_index(a);
    relate(set, RELATION_NODE_CHILD_OF,
           zx_equal(up, m) ? root
                           : table_ref(root, position_of(v, node_path(m, up)), col));
    Value kids = zx_get(node, "kids");
    for (int i = 0; i < zxv_length(kids); i++) {
      int pos = position_of(v, node_path(m, zx_get(kids, i)));
      if (pos >= 0) {
        relate(set, RELATION_NODE_PARENT_OF, table_ref(root, pos, col));
      }
    }
  }
}

static Value a_relations(Value a) {
  Value v = a_widget(a), set = zx_get(a, "relationSet");
  if (!zxv_truth(set)) {
    set = zx_props("owner", a, "relations", zx_array());
    zx_set(a, "relationSet", set);
  }
  if (a_item(a)) {
    update_node_relations(a, set);
  } else if (zxv_truth(v)) {
    relate(set, RELATION_LABEL_FOR, accessible(mnemonic_widget(v)));
    Value labels = zx_get(v, "labels");
    if (zxv_truth(labels)) {
      for (int i = 0; i < zxv_length(labels); i++) {
        relate(set, RELATION_LABELLED_BY, accessible(zx_get(labels, i)));
      }
    }
  }
  return set;
}

static Value table_selected(Value a, double i) {
  return selected(a_widget(a), i);
}

static Value table_add(Value a, double i) {
  Value v = a_widget(a);
  if (!valid(v, i)) {
    return zx_bool(0);
  }
  select_path(v, i);
  return selected(v, i);
}

static Value table_remove(Value a, double i) {
  Value v = a_widget(a);
  if (!valid(v, i)) {
    return zx_bool(0);
  }
  unselect_path(v, i);
  return zx_bool(!zxv_truth(selected(v, i)));
}

static Value selection_has(Value a, double i) {
  Value v = a_widget(a);
  return selected(v, a_tree(a) ? table_row(a, i) : i);
}

static double selection_size(Value a) {
  return n_selected(a_widget(a)) * (a_tree(a) ? a_columns(a) : 1);
}

static Value selection_ref(Value a, double i) {
  if (!index_ok(i)) {
    return zx_null();
  }
  Value v = a_widget(a);
  int width = a_tree(a) ? a_columns(a) : 1;
  for (int j = 0; j < count(v); j++) {
    if (zxv_truth(selected(v, j))) {
      if (i < width) {
        return a_tree(a) ? table_ref(a, j, i) : a_child(a, j);
      }
      i -= width;
    }
  }
  return zx_null();
}

static Value selection_add(Value a, double i) {
  if (a_tree(a) && a_columns(a) != 1) {
    return zx_bool(0);
  }
  return table_add(a, a_tree(a) ? table_row(a, i) : i);
}

static Value selection_remove(Value a, double i) {
  if (a_tree(a)) {
    return zx_bool(0);
  }
  Value child = selection_ref(a, i);
  return zxv_truth(child) ? table_remove(a, a_pos(child)) : zx_bool(0);
}

static Value selection_clear(Value a) {
  unselect_all(a_widget(a));
  return zx_bool(1);
}

static Value selection_all(Value a) {
  if (a_tree(a)) {
    return zx_bool(0);
  }
  select_all(a_widget(a));
  return zx_bool(1);
}

// Send semantic properties through ZX alongside the actual painted controls.
static Value semantic_id(Value v) {
  Value id = zx_get(v, "semanticId");
  if (!zxv_truth(id)) {
    Value root = top_level(v);
    double serial = metric(root, zx("semanticSerial")) + 1;
    zx_set(root, "semanticSerial", serial);
    id = zx_join("gtk3-widget-", zxv_to_string(zx(serial)));
    zx_set(v, "semanticId", id);
  }
  return id;
}

static void semantic_targets(Value props, Value set, int type, Value key) {
  Value relation = relation_by_type(set, type);
  if (!zxv_truth(relation)) {
    return;
  }
  Value targets = relation_targets(relation), ids = zx("");
  for (int i = 0; i < zxv_length(targets); i++) {
    Value w = accessible_widget(zx_get(targets, i));
    if (zxv_truth(w)) {
      ids = zx_join(ids, zxv_truth(ids) ? zx(" ") : zx(""), semantic_id(w));
    }
  }
  if (zxv_truth(ids)) {
    zx_set(props, key, ids);
  }
}

static void widget_semantics(Value v, Value props) {
  Value a = accessible(v), name = a_name(a), desc = a_description(a);
  int role = a_role(a);
  observe_paint(v);
  zx_set(props, "id", semantic_id(v));
  if (zxv_is_string(name)) {
    zx_set(props, "aria-label", name);
  }
  if (zxv_is_string(desc)) {
    zx_set(props, "aria-description", desc);
  }
  if (!zxv_truth(is_sensitive(v))) {
    zx_set(props, "aria-disabled", zx_bool(1));
  }
  if (zxv_truth(zx_get(a, "relationSet")) || zxv_truth(zx_get(v, "labels"))) {
    Value set = a_relations(a);
    if (!zxv_is_string(zx_get(a, "name"))) {
      semantic_targets(props, set, RELATION_LABELLED_BY, zx("aria-labelledby"));
    }
    semantic_targets(props, set, RELATION_DESCRIBED_BY, zx("aria-describedby"));
  }
  if (role == ROLE_TABLE) {
    zx_set(props, "role", "grid");
  } else if (role == ROLE_TREE_TABLE) {
    zx_set(props, "role", "treegrid");
  } else if (role == ROLE_LAYERED_PANE) {
    zx_set(props, "role", "listbox");
  } else if (role == ROLE_FILLER) {
    zx_set(props, "role", "group");
  } else if (role == ROLE_TEXT) {
    zx_set(props, "role", "textbox");
  } else if (role == ROLE_TOGGLE_BUTTON || role == ROLE_PUSH_BUTTON) {
    zx_set(props, "role", "button");
    if (role == ROLE_TOGGLE_BUTTON) {
      zx_set(props, "aria-pressed", get_active(v));
    }
  }
}

static void item_semantics(Value v, Value state, Value column, Value cell,
                           int disclosure, Value props) {
  int tree = zxv_truth(zx_get(v, "tree"));
  Value layout = tree ? column : v;
  if (disclosure) {
    zx_set(props, "role", "button");
    zx_set(props, "aria-label", layout_text(layout));
    zx_set(props, "aria-expanded",
           expanded_row(v, visible_path(v, metric(state, zx("pos")))));
    return;
  }
  if (tree && zxv_truth(cell)) {
    if (zx_equal(zx_get(cell, "kind"), "active")) {
      zx_set(props, "role", "checkbox");
      zx_set(props, "aria-checked", zx_get(cell, "active"));
    } else {
      zx_set(props, "aria-hidden", zx_bool(1));
    }
    return;
  }
  if (!tree) {
    Value cells = renderers(v);
    for (int i = 0; i < zxv_length(cells); i++) {
      Value first = zx_get(cells, i);
      if (!zxv_truth(zx_get(first, "visible"))) {
        continue;
      }
      if (!zx_equal(cell, first)) {
        zx_set(props, "aria-hidden", zx_bool(1));
        return;
      }
      break;
    }
  }
  // Keep the element ID stable when the host moves keyboard focus on click.
  Value id = zx_join(semantic_id(v), "-row-",
                     zxv_to_string(zx_get(zx_get(state, "node"), "id")));
  if (tree) {
    id = zx_join(id, "-col-",
                 zxv_to_string(zx(zxv_index(zx_get(v, "columns"), column, 0))));
  }
  zx_set(props, "id", id);
  if (zx_equal(zx_get(v, "focusRow"), state) &&
      (!tree || zx_equal(zx_get(v, "focusColumn"), column))) {
    zx_set(v, "activeDescendant", id);
  }
  zx_set(props, "role", tree ? zx("gridcell") : zx("option"));
  zx_set(props, "aria-selected", zx_bool(zxv_truth(zx_get(state, "selected"))));
  Value text = layout_text(layout), cache = zx_get(state, "accessibleCells");
  if (zxv_truth(cache)) {
    for (int i = 0; i < zxv_length(cache); i++) {
      Value a = zx_get(cache, i);
      if (zx_equal(a_widget(a), v) && zx_equal(zx_get(a, "column"), column)) {
        if (zxv_is_string(zx_get(a, "name"))) {
          text = zx_get(a, "name");
        }
        if (zxv_is_string(a_description(a))) {
          zx_set(props, "aria-description", a_description(a));
        }
        break;
      }
    }
  }
  if (zxv_is_string(text)) {
    zx_set(props, "aria-label", text);
  }
  if (tree && zx_equal(column, expander(v)) &&
      zxv_length(zx_get(zx_get(state, "node"), "kids"))) {
    zx_set(props, "aria-expanded",
           expanded_row(v, visible_path(v, metric(state, zx("pos")))));
  }
}
#endif
