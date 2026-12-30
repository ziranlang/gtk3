#ifndef GTK3_RENDER_H
#define GTK3_RENDER_H

static Value activate(Value v) {
  if (zx_equal(zx_get(v, "gtkClass"), "GtkSwitch")) {
    control_set(v, zx("active"), zx_bool(!zxv_truth(get_active(v))));
    return zx_bool(1);
  }
  if (zxv_truth(zx_get(v, "button"))) {
    click(v);
    return zx_bool(1);
  }
  if (zxv_truth(zx_get(v, "entry"))) {
    if (editor_live(v)) {
      edit_submit(v);
    } else {
      emit_signal(v, zx("activate"));
    }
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

#include "paint.h"
#include "inputs.h"

static Value render_node(Value v, double left, double top) {
  Value a = bounds(v);
  double x = metric(a, zx("x")), y = metric(a, zx("y"));
  // ZX layout consumes absolute coordinates from CSS. Child allocations are
  // in the same coordinate space as the box, while CSS offsets are relative.
  Value style = zx_join(
      "position:absolute;box-sizing:border-box;left:", zxv_to_string(zx(x - left)),
      "px;top:", zxv_to_string(zx(y - top)),
      "px;width:", zxv_to_string(zx(alloc_width(v))),
      "px;height:", zxv_to_string(zx(alloc_height(v))),
      "px;font-size:14px;opacity:", zxv_to_string(zx(opacity(v))), ";");
  Value props = zx_object();
  widget_semantics(v, props);
  if (zxv_truth(is_sensitive(v))) {
    style = zx_join(style, "color:#2e3436;");
  } else {
    zx_set(props, "disabled", zx_bool(1));
    style = zx_join(style, "color:#929595;");
  }
  if (zxv_truth(zx_get(v, "button"))) {
    style =
        zx_join(style, "border:1px solid #b6b6b3;border-radius:5px;background-color:",
                zxv_truth(get_active(v)) ? zx("#c5d8ed") : zx("#f6f5f4"), ";");
  } else if (zxv_truth(zx_get(v, "entry"))) {
    style = zx_join(style, "background-color:#fff;border:1px solid "
                           "#b6b6b3;border-radius:5px;padding:6px;");
  } else if (zxv_is_string(text_of(v))) {
    style = zx_join(style, "text-align:center;line-height:",
                    zxv_to_string(zx(alloc_height(v))), "px;");
  }
  if (zxv_truth(zx_get(v, "passThrough"))) {
    style = zx_join(style, "pointer-events:none;");
  }
  zx_set(props, "style", gtk_style_apply(v, style));
  Value face = input_face(v, props);
  if (zxv_truth(face)) {
    return face;
  }
  if (zxv_truth(zx_get(v, "rows")) && zxv_truth(view_model(v)) &&
      (zxv_truth(zx_get(v, "tree")) ? n_columns(v) > 0
                                    : zxv_length(renderers(v)) > 0)) {
    return paint_view(v, props);
  }
  Value items = box_children(v), nodes = zx_array();
  for (int i = 0; i < zxv_length(items); i++) {
    Value child = zx_get(items, i);
    if (zxv_truth(visible(child)) &&
        (!zxv_truth(zx_get(v, "pages")) || zx_equal(zx_get(v, "currentPage"), child)) &&
        zxv_truth(control_get(child, zx("gtk_child_visible"), zx_bool(1)))) {
      zxv_append(nodes, render_node(child, x, y));
    }
  }
  if (zxv_truth(zx_get(v, "entry"))) {
    zx_set(props, "value", text_of(v));
    zx_set(props, "placeholder", zx_get(v, "gtk_placeholder_text"));
    if (!zxv_truth(control_get(v, zx("gtk_visibility"), zx_bool(1)))) {
      zx_set(props, "type", "password");
    }
    if (!zxv_truth(control_get(v, zx("gtk_editable"), zx_bool(1)))) {
      zx_set(props, "readOnly", zx_bool(1));
    }
    zx_set(props, "onInput", zx_bind(edited, v));
    return zx_element("input", props, nodes);
  }
  if (zxv_is_string(text_of(v))) {
    zxv_append(nodes, text_of(v));
  }
  if (zxv_truth(zx_get(v, "button"))) {
    zx_set(props, "onClick", zx_bind(pressed, v));
    return zx_element("button", props, nodes);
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
  allocate(v, rect(0, 0, metric(v, zx("frameWidth")), metric(v, zx("frameHeight"))));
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
  zx_set(v, "frameWidth", w);
  zx_set(v, "frameHeight", h);
  zx_set(v, "redraw", zx_signal(0));
  allocate(v, rect(0, 0, w, h));
  return zx_element("window",
                    zx_props("title", get_title(v), "w", w, "h", h, "bg", "#f6f5f4"),
                    zx_list(zx_binding(window_contents, v)));
}
#endif
