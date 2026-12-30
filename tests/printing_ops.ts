import { exported_pdf } from "./printing_ops-file.c";
import * as g from "ziran/gtk3/view";
import { print } from "ziran";

function status(op: any) {
  print(
    "status",
    g.gtk_print_operation_get_status(op),
    g.gtk_print_operation_get_status_string(op),
    g.gtk_print_operation_is_finished(op),
    g.gtk_print_operation_get_n_pages_to_print(op)
  );
}

function begin(op: any, c: any) {
  let pc = g.gtk_print_context_create_pango_context(c);
  let layout = g.gtk_print_context_create_pango_layout(c);
  print(
    "fonts",
    g.gtk_print_context_get_pango_fontmap(c) === pc.fontMap ? 1 : 0,
    Math.round(pc.resolution * 1000),
    Math.round(layout.context.resolution * 1000),
    layout.width,
    layout.wrap
  );
  print(
    "begin",
    Math.round(g.gtk_print_context_get_width(c) * 1000),
    Math.round(g.gtk_print_context_get_height(c) * 1000),
    g.gtk_print_context_get_dpi_x(c),
    g.gtk_print_context_get_dpi_y(c),
    g.gtk_print_context_get_hard_margins(c, {}),
    g.gtk_print_context_get_cairo_context(c) !== null ? 1 : 0
  );
  g.gtk_print_operation_set_n_pages(op, 4);
}

let pass = 0;

function paginate() {
  pass++;
  print("paginate", pass);
  return pass % 2 === 0;
}

function draw(op: any, c: any, page: number, data: number) {
  print("draw", page, Math.round(g.gtk_print_context_get_width(c) * 1000));
  if (data === 1) {
    g.gtk_print_context_get_cairo_context(c).pdf = "0 0 20 20 re f";
  }
  if (data === 2) {
    g.gtk_print_operation_cancel(op);
  } else {
    g.gtk_print_operation_set_defer_drawing(op);
    g.gtk_print_operation_draw_page_finish(op);
  }
}

function setup(op: any, c: any, page: number, s: any) {
  print("setup", page, s === g.gtk_print_context_get_page_setup(c) ? 1 : 0);
  g.gtk_page_setup_set_left_margin(s, 12, 3);
}

function end(op: any) {
  print("end");
  status(op);
}

function done(op: any, result: number) {
  print("done", result);
  status(op);
}

function ready(p: any) {
  for (let i = 0; i < 4; i++) {
    if (g.gtk_print_operation_preview_is_selected(p, i)) {
      g.gtk_print_operation_preview_render_page(p, i);
    }
  }
  g.gtk_print_operation_preview_end_preview(p);
}

function preview(op: any, p: any, c: any) {
  print("preview", p === op ? 1 : 0);
  g.gtk_print_context_set_cairo_context(c, {}, 144, 96);
  g.g_signal_connect(p, "ready", ready, null);
  return true;
}

export function main() {
  for (let i = 0; i < 4; i++) {
    let op = g.gtk_print_operation_new();
    status(op);
    let s = g.gtk_print_settings_new();
    g.gtk_print_settings_set_print_pages(s, 2);
    g.gtk_print_settings_set_page_ranges(s, [{ start: 1, end: 2 }], 1);
    g.gtk_print_operation_set_current_page(op, 3);
    if (i === 3) {
      g.gtk_print_settings_set_print_pages(s, 1);
    }
    g.gtk_print_settings_set_orientation(s, 1);
    g.gtk_print_operation_set_print_settings(op, s);
    g.gtk_print_operation_set_export_filename(op, "test.pdf");
    g.gtk_print_operation_set_unit(op, i);
    g.gtk_print_operation_set_use_full_page(op, i === 3);
    g.g_signal_connect(op, "status-changed", status, i);
    g.g_signal_connect(op, "begin-print", begin, i);
    g.g_signal_connect(op, "paginate", paginate, i);
    g.g_signal_connect(op, "draw-page", draw, i);
    g.g_signal_connect(op, "request-page-setup", setup, i);
    g.g_signal_connect(op, "end-print", end, i);
    g.g_signal_connect(op, "done", done, i);
    g.g_signal_connect(op, "preview", preview, i);
    print(
      "result",
      g.gtk_print_operation_run(op, i === 0 || i === 3 ? 2 : 3, null, null)
    );
  }
  // A missing print provider must never report a submitted job. Errors are
  // transferred once, either to the supplied output or to get_error().
  let failed = g.gtk_print_operation_new();
  let error: any = {};
  if (
    g.gtk_print_operation_run(failed, 1, null, error) !== 0 ||
    !error.message ||
    g.gtk_print_operation_get_error(failed) !== null
  ) {
    throw new Error("printer error transfer");
  }
  let missing = g.gtk_print_operation_new();
  if (
    g.gtk_print_operation_run(missing, 2, null, null) !== 0 ||
    !g.gtk_print_operation_get_error(missing) ||
    g.gtk_print_operation_get_error(missing) !== null
  ) {
    throw new Error("preview error transfer");
  }
  print(exported_pdf());
}
