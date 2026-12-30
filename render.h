#ifndef GTK3_RENDER_H
#define GTK3_RENDER_H

static Value activate(Value v) {
  if (zxv_truth(zx_get(v, "button"))) {
    click(v);
    return zx_bool(1);
  }
  if (zxv_truth(zx_get(v, "entry"))) {
    emit_signal(v, zx("activate"));
    return zx_bool(1);
  }
  return zx_bool(0);
}

static void redraw(Value v) {
  Value signal = zx_get(top_level(v), "redraw");
  if (zxv_truth(signal)) {
    zx_set(signal, "value", metric(signal, zx("value")) + 1);
  }
}

static void pressed(Value v) {
  if (zxv_truth(is_sensitive(v)) && zxv_truth(is_visible(v))) {
    activate(v);
    redraw(v);
  }
}

static void edited(Value v, Value input) {
  if (zxv_truth(is_sensitive(v)) && zxv_truth(is_visible(v))) {
    set_text(v, zxv_is_string(input) ? input : zx_get(input, "value"));
    redraw(v);
  }
}

static Value render_node(Value v, double left, double top) {
  Value a = bounds(v);
  double x = metric(a, zx("x")), y = metric(a, zx("y"));
  Value props =
      zx_props("position", "absolute", "left", x - left, "top", y - top, "width",
               alloc_width(v), "height", alloc_height(v), "opacity", opacity(v),
               "box-sizing", "border-box", "font-size", 14, "color", "#2e3436");
  Value items = box_children(v), nodes = zx_array();
  for (int i = 0; i < zxv_length(items); i++) {
    Value child = zx_get(items, i);
    if (zxv_truth(visible(child))) {
      zxv_append(nodes, render_node(child, x, y));
    }
  }
  if (!zxv_truth(is_sensitive(v))) {
    zx_set(props, "disabled", zx_bool(1));
    zx_set(props, "color", "#929595");
  }
  if (zxv_truth(zx_get(v, "entry"))) {
    zx_set(props, "value", text_of(v));
    zx_set(props, "onInput", zx_bind(edited, v));
    zx_set(props, "background-color", "#ffffff");
    zx_set(props, "border", "1px solid #b6b6b3");
    zx_set(props, "border-radius", 5);
    zx_set(props, "padding", 6);
    return zx_element("input", props, nodes);
  }
  if (zxv_is_string(text_of(v))) {
    zxv_append(nodes, text_of(v));
  }
  if (zxv_truth(zx_get(v, "button"))) {
    zx_set(props, "onClick", zx_bind(pressed, v));
    zx_set(props, "border-radius", 5);
    zx_set(props, "border", "1px solid #b6b6b3");
    zx_set(props, "background-color",
           zxv_truth(get_active(v)) ? zx("#c5d8ed") : zx("#f6f5f4"));
    return zx_element("button", props, nodes);
  }
  if (zxv_is_string(text_of(v))) {
    zx_set(props, "text-align", "center");
    zx_set(props, "line-height", alloc_height(v));
  }
  return zx_element("div", props, nodes);
}

static Value render_widget(Value v) {
  if (!zxv_truth(visible(v))) {
    return zx_null();
  }
  return render_node(v, 0, 0);
}

static Value window_contents(Value v) {
  Value signal = zx_get(v, "redraw");
  zx_set(v, "frame", zx_get(signal, "value"));
  allocate(v, rect(0, 0, alloc_width(v), alloc_height(v)));
  return render_widget(v);
}

static Value render_window(Value v) {
  double w = larger(preferred(v, 0), metric(v, zx("defaultWidth"))),
         h = larger(preferred(v, 1), metric(v, zx("defaultHeight")));
  if (w <= 0) {
    w = 200;
  }
  if (h <= 0) {
    h = 200;
  }
  zx_set(v, "redraw", zx_signal(0));
  allocate(v, rect(0, 0, w, h));
  return zx_element("window",
                    zx_props("title", get_title(v), "w", w, "h", h, "bg", "#f6f5f4"),
                    zx_list(zx_binding(window_contents, v)));
}
#endif
